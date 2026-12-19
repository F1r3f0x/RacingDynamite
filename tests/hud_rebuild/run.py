"""Replay the display hotkey call through the Windows sprite dispatcher."""
from pathlib import Path
import struct
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from unicorn import UC_HOOK_MEM_WRITE, UC_PROT_ALL
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_ECX, UC_X86_REG_EDX,
                               UC_X86_REG_EFLAGS, UC_X86_REG_EIP, UC_X86_REG_ESP)
from port_harness_v2 import (ReusableEmulator, add_scoped_code_hooks, execute_reusable,
                             run_contract_v2)
from table_init.contract import (BASE, CANDIDATE, STACK, PRESERVED, VALUES,
                                 OriginalImage, read_word, row, words)
from hud_assets.run import CALLBACK, COLOR, DATA, HANDLES, PITCH, SHEETS, TABLE

REBUILD_DATA = {name: addr for name, addr in DATA.items()
                if name in ("_g_ActiveFontColor", "_g_raceHudCoordinateTable")
                or (name.startswith("_g_raceHudAsset") and name != "_g_raceHudAssetGridHandles")}
SITE = 0x420fd1
SLOTS = (*range(17), *range(29, 49))


class Rebuild(OriginalImage):
    def __init__(self):
        super().__init__(ROOT, 0x41f410, 1233,
                         '8ac842222ac465a4310589c2e028a602c7820b1982ae46a0fbc27a87611bf7f2',
                         0x420eb0, SITE, 3342,
                         'ac1ffd9a0ffb98fcfd32bfb52c9e80b6b15376e1088d76a6865f0f1e012ebeb2')

    def engine(self, code):
        vm = ReusableEmulator(BASE, self.image, [(CALLBACK, bytes(4096), UC_PROT_ALL)])
        if code:
            vm.uc.mem_write(CANDIDATE, code)
            vm.uc.mem_write(SITE+1, words(CANDIDATE-SITE-5))
        add_scoped_code_hooks(vm.uc, {CALLBACK: self.request})
        vm.uc.hook_add(UC_HOOK_MEM_WRITE, self.store, begin=BASE, end=BASE+self.size-1)
        return vm

    def store(self, uc, kind, address, size, value, data):
        self.trace.append(('write', address, size, value & 0xffffffff))

    def request(self, uc, pc, size, data):
        sp = uc.reg_read(UC_X86_REG_ESP)
        desc, old = struct.unpack('<II', uc.mem_read(sp+4, 8))
        assert STACK-256 <= desc <= STACK-32
        fields = struct.unpack('<8I', uc.mem_read(desc, 32))
        assert fields[0] == fields[3] == 0xcccccccc
        slot = SLOTS[len(self.requests)]
        self.requests.append((old, *fields[1:3], *fields[4:]))
        result = 0 if self.fail else 0xb0000000 + slot
        self.trace.append(('request', self.requests[-1], result))
        if slot >= 14:
            self.expected[slot] = result
        if self.change == len(self.requests):
            self.vm.write(TABLE, words(CALLBACK+512))
            self.vm.write(PITCH, words(-17))
            self.vm.write(0x563bf8, words(0x80000003))
            for i, address in enumerate(SHEETS):
                self.vm.write(address, words(0xfffe0000 + i*7777))
            next_slot = SLOTS[self.change]
            self.expected[next_slot] = 0
            self.vm.write(HANDLES+4*next_slot, words(0))
        uc.reg_write(UC_X86_REG_EAX, result)
        uc.reg_write(UC_X86_REG_ECX, 0xc0decafe)
        uc.reg_write(UC_X86_REG_EDX, 0xabcdef01)
        uc.reg_write(UC_X86_REG_ESP, sp+4)
        uc.reg_write(UC_X86_REG_EIP, read_word(uc, sp))

    def observe(self, vm, original, color, fail=False, change=0, fault=False):
        vm.reset()
        self.vm, self.trace, self.requests = vm, [], []
        self.fail, self.change = fail, change
        self.expected = list(range(101, 150))
        uc = vm.uc
        vm.write(STACK-256, b'\xcc'*256)
        vm.write(STACK, words(0xfeedface))
        vm.write(HANDLES, words(*self.expected))
        vm.write(CALLBACK+512, words(*(i*0x71234567 for i in range(144))))
        for i, address in enumerate(SHEETS):
            vm.write(address, words(0x20000000 + i*0x100000))
        for address, value in ((0x50ebc0, CALLBACK), (COLOR, color),
                               (TABLE, 0 if fault else CALLBACK+512), (PITCH, -1),
                               (0x563bf8, 31)):
            vm.write(address, words(value))
        faults = execute_reusable(uc, SITE, SITE+5)
        assert bool(faults) == fault
        handles = list(struct.unpack('<49I', uc.mem_read(HANDLES, 196)))
        if not fault:
            assert uc.reg_read(UC_X86_REG_EIP) == SITE+5 and uc.reg_read(UC_X86_REG_ESP) == STACK
            assert tuple(uc.reg_read(reg) for reg in PRESERVED) == VALUES
            assert read_word(uc, STACK) == 0xfeedface and not uc.reg_read(UC_X86_REG_EFLAGS) & 0x400
            assert len(self.requests) == 37
            if original:
                assert handles == self.expected
                assert [p[0] for p in self.requests] == [
                    0 if change and i == change else 101+slot for i, slot in enumerate(SLOTS)]
        return dict(accesses=self.trace, final=dict(
            faults=faults, requests=self.requests, handles=handles,
            state=[read_word(uc, a) for a in (*SHEETS, TABLE, COLOR, PITCH, 0x563bf8, 0x553780)]))

    def compare(self, variants):
        retail = self.engine(None)
        engines = {name: self.engine(code) for name, code in variants.items()}
        cases = []
        for label, args in fixtures():
            ref = self.observe(retail, True, **args)
            outputs = {name: self.observe(vm, False, **args) for name, vm in engines.items()}
            cases.append(row(label, ref, outputs))
        return cases


def fixtures():
    for color in (0, 1, 2, -1, 3):
        yield f'color-{color}', dict(color=color)
        yield f'null-{color}', dict(color=color, fail=True)
    for n in range(1, 37):
        yield f'redirect-{n}', dict(color=2, change=n)
    yield 'missing-table', dict(color=3, fault=True)


if __name__ == '__main__':
    run_contract_v2('hud-rebuild-v1', 'decomp/src/race.c', 'decomp/src/input.c',
                    '_Input_ProcessRaceHotkeys', Path(__file__).with_name('caller.c'), Rebuild(),
                    {'negative': ('g_raceHudAssetPitch = 123;', '123', '122')},
                    emulated_entry=CANDIDATE, targets=dict(_Gfx_HandleOpDispatch=0x456d40),
                    data_targets=REBUILD_DATA)
