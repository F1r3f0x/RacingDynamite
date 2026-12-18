"""Stage 3 HUD construction through the original layout selector and dispatch."""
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
                                 OriginalImage, digest, read_word, row, words)

ENTRY, SITE, SELECT, CALLBACK = 0x41e990, 0x418c83, 0x41f3a0, 0x710000
COLOR, TABLE, PITCH, HANDLES = 0x54f9d4, 0x563d8c, 0x5285cc, 0x5285e0
CALLS = dict(_Race_SelectHudLayout=SELECT, _Gfx_HandleOpDispatch=0x456d40)
DATA = dict(
    _g_ActiveFontColor=0x54f9d4,
    _g_pCreditIconSprite=0x5287e8,
    _g_pSysG2Pic=0x553088,
    _g_pSysGfxPic=0x54f998,
    _g_raceHudAlternateHandles=0x5287b8,
    _g_raceHudAlternateSource=0x60166c,
    _g_raceHudAssetCoordinateCompact=0x497c28,
    _g_raceHudAssetCoordinateStandard=0x497c98,
    _g_raceHudAssetCoordinateWide=0x497d08,
    _g_raceHudAssetGridHandles=0x528764,
    _g_raceHudAssetHandles=0x5285e0,
    _g_raceHudAssetPitch=0x5285cc,
    _g_raceHudAssetSecondaryBase=0x563d50,
    _g_raceHudAssetSecondarySource=0x54f990,
    _g_raceHudAssetSecondarySourceStandard=0x54f910,
    _g_raceHudAssetSecondarySourceWide=0x54f950,
    _g_raceHudAssetSourceA=0x563c08,
    _g_raceHudAssetSourceB=0x563c00,
    _g_raceHudAssetSourceBaseA=0x563bdc,
    _g_raceHudAssetSourceBaseB=0x563bd8,
    _g_raceHudAssetSourceWideA=0x601660,
    _g_raceHudAssetSourceWideB=0x601670,
    _g_raceHudAssetTable=0x563d8c,
    _g_raceHudAssetTableCompact=0x4974f8,
    _g_raceHudAssetTableStandard=0x497738,
    _g_raceHudAssetTableWide=0x497978,
    _g_raceHudAssetTilePitch=0x563bf8,
    _g_raceHudCoordinateTable=0x553780,
    _g_raceHudMarkerHandle=0x5287f4,
    _g_raceHudPanelHandle=0x528794,
    _g_raceHudResultHandles=0x5286f4,
    _g_raceHudSecondaryPanelHandles=0x528798,
    _g_raceHudSmallGridHandles=0x52873c,
    _g_raceHudSystemGridHandles=0x52870c,
    _g_raceHudTallHandle=0x5287ec,
    _g_raceHudWideTallHandle=0x5287f0,
)
SHEETS = (0x563c08, 0x563c00, 0x601660, 0x601670, 0x54f990, 0x54f910, 0x54f950,
          0x54f998, 0x553088, 0x60166c, 0x563bdc, 0x563bd8, 0x563d50)


class Assets(OriginalImage):
    def __init__(self):
        super().__init__(ROOT, ENTRY, 2574,
                         'f375c4a24a933fca7575252548f3ab9db1f15b60515872bb62f86a84e08ebe81',
                         0x418c40, SITE, 386,
                         '62bda8d486aa464ff4e2fe36eaf1f21036acfe9c9fd3298d56d5aea6ed7e9320')

    def engine(self, code):
        vm = ReusableEmulator(BASE, self.image, [(CALLBACK, bytes(4096), UC_PROT_ALL)])
        if code:
            vm.uc.mem_write(CANDIDATE, code)
            vm.uc.mem_write(SITE+1, words(CANDIDATE-SITE-5))
        add_scoped_code_hooks(vm.uc, {CALLBACK: self.request, SELECT: self.select})
        vm.uc.hook_add(UC_HOOK_MEM_WRITE, self.store, begin=BASE, end=BASE+self.size-1)
        return vm

    def store(self, uc, kind, address, size, value, data):
        self.trace.append(('write', address, size, value & 0xffffffff))

    def select(self, uc, pc, size, data):
        self.trace.append(('layout', read_word(uc, COLOR), read_word(uc, TABLE)))

    def request(self, uc, pc, size, data):
        sp = uc.reg_read(UC_X86_REG_ESP)
        desc, old = struct.unpack('<II', uc.mem_read(sp+4, 8))
        assert STACK-256 <= desc <= STACK-32 and not old
        if not self.requests:
            self.descriptor = desc
        assert desc == self.descriptor
        fields = struct.unpack('<8I', uc.mem_read(desc, 32))
        assert fields[0] == fields[3] == 0xcccccccc
        payload = fields[1:3] + fields[4:]
        self.requests.append(payload)
        n = len(self.requests)
        result = 0 if self.fail in (n, -1) else 0xb0000000 + n
        self.trace.append(('request', payload, result))
        if self.change == n:
            self.vm.write(TABLE, words(CALLBACK+512))
            self.vm.write(PITCH, words(-17))
            self.vm.write(0x563bf8, words(0x80000003))
            for i, address in enumerate(SHEETS):
                self.vm.write(address, words(0xfffe0000 + i*7777))
        uc.reg_write(UC_X86_REG_EAX, result)
        uc.reg_write(UC_X86_REG_ECX, 0xc0decafe)
        uc.reg_write(UC_X86_REG_EDX, 0xabcdef01)
        uc.reg_write(UC_X86_REG_ESP, sp+4)
        uc.reg_write(UC_X86_REG_EIP, read_word(uc, sp))

    def observe(self, vm, original, color, layout, fail=0, change=0, fault=False):
        vm.reset()
        self.vm, self.trace, self.requests = vm, [], []
        self.fail, self.change = fail, change
        uc = vm.uc
        vm.write(STACK-256, b'\xcc'*256)
        vm.write(STACK, words(0xfeedface))
        vm.write(HANDLES, b'\xa5' * (0x5287f8-HANDLES))
        vm.write(CALLBACK+512, words(*(i*0x71234567 for i in range(144))))
        for i, address in enumerate(SHEETS):
            vm.write(address, words(0x20000000 + i*0x100000))
        for address, value in ((0x50ebc0, CALLBACK), (COLOR, color), (0x552fc0, 1),
                               (0x527f28, 2), (0x55306c, 1), (0x563c80+52, layout),
                               (TABLE, 0 if fault else CALLBACK+512), (PITCH, -1),
                               (0x563bf8, 31)):
            vm.write(address, words(value))
        faults = execute_reusable(uc, SITE, SITE+5)
        assert bool(faults) == fault
        if not fault:
            assert uc.reg_read(UC_X86_REG_EIP) == SITE+5 and uc.reg_read(UC_X86_REG_ESP) == STACK
            assert tuple(uc.reg_read(reg) for reg in PRESERVED) == VALUES
            assert read_word(uc, STACK) == 0xfeedface and not uc.reg_read(UC_X86_REG_EFLAGS) & 0x400
            assert len(self.requests) == 98
            if original:
                assert self.requests[90] == self.requests[91]
                assert read_word(uc, 0x5287d0) == (0 if fail in (-1, 93) else 0xb000005d)
                assert uc.mem_read(HANDLES+68, 48) == b'\xa5'*48
        return dict(accesses=self.trace, final=dict(
            faults=faults, requests=digest(b''.join(words(*p) for p in self.requests)),
            handles=digest(uc.mem_read(HANDLES, 0x5287f8-HANDLES)),
            state=[read_word(uc, a) for a in (*SHEETS, TABLE, COLOR, PITCH, 0x563bf8,
                                              0x553780, 0x553770, 0x527f2c)]))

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
    for color in (0, 1, 2, -1, 3, -2**31):
        for layout in (0, 1, 2, 4):
            yield f'color-{color}-layout-{layout}', dict(color=color, layout=layout)
    for n in (-1, 1, 4, 5, 13, 17, 21, 37, 77, 82, 91, 92, 93, 98):
        yield f'null-{n}', dict(color=0, layout=1, fail=n)
    for n in (1, 4, 5, 13, 14, 17, 20, 21, 33, 37, 43, 55, 67, 77, 81, 83, 89, 91, 92, 97):
        yield f'redirect-{n}', dict(color=2, layout=0, change=n)
    yield 'missing-table', dict(color=3, layout=2, fault=True)


if __name__ == '__main__':
    owner = 'decomp/src/race.c'
    run_contract_v2('hud-assets-v1', owner, owner, '_Race_LoadStage3',
                    Path(__file__).with_name('caller.c'), Assets(),
                    {'negative': ('g_raceHudAssetPitch = 123;', '123', '122')},
                    emulated_entry=CANDIDATE, targets=CALLS, data_targets=DATA)
