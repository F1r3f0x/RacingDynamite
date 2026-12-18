"""Compare cdecl dump calls, CRT arguments and fault boundaries."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

import pefile
from unicorn import UC_HOOK_MEM_WRITE, UC_PROT_ALL
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_EFLAGS, UC_X86_REG_EIP,
                               UC_X86_REG_ESP)
from port_harness_v2 import (ReusableEmulator, add_scoped_code_hooks, execute_reusable,
                             run_contract_v2)
from port_leaf_contract import check_linked_call
from table_init.contract import (BASE, CANDIDATE, PRESERVED, STACK, STOP, VALUES,
                                 digest, read_word, row, words)
from windows_tracking import load_target

ENTRY, TEXT, SLOT = 0x4161c0, 0x493c90, 0x63a024
OPEN, PRINT, CLOSE = 0x469390, 0x469770, 0x469100
TABLE, ALT, LIST, EMPTY, TYPES = range(0x710000, 0x710500, 256)
CALLS = dict(_fopen=OPEN, _fprintf=PRINT, _fclose=CLOSE)
DATA = dict(_g_menuSplineDumpText=TEXT, _g_pTrackSplinePointers=SLOT)
CASES = dict(failed_open=1, negative=-2**31, zero=0, normal=3, errors=2,
             swap_table=1, replace_row=1, shorten=1, null_row=1, bad_node=1)


class Dump:
    def __init__(self):
        self.target, raw = load_target(ROOT)
        pe = pefile.PE(data=raw)
        assert pe.OPTIONAL_HEADER.ImageBase == BASE
        assert digest(pe.get_data(ENTRY-BASE, 142)) == '27c867585a9e8424cc5acfd1e2c576b259f1f4d07d4433e2389e9165686d1ac5'
        self.image = pe.get_memory_mapped_image()
        self.text = pe.get_data(TEXT-BASE, 74)

    def linked(self, image, path, body, owner, *args):
        driver = (image.parent / 'driver.obj').read_bytes()
        result = check_linked_call(image, path, body, driver, *args)
        address = result['data_targets']['_g_menuSplineDumpText']
        assert pefile.PE(str(image), fast_load=True).get_data(address, 74) == self.text
        return result

    def engine(self, code):
        vm = ReusableEmulator(BASE, self.image, [(TABLE, bytes(4096), UC_PROT_ALL)])
        add_scoped_code_hooks(vm.uc, dict.fromkeys(CALLS.values(), self.crt))
        vm.uc.hook_add(UC_HOOK_MEM_WRITE, self.store)
        return vm, code

    def store(self, uc, kind, address, width, value, data):
        assert STACK-256 <= address <= STACK-width

    def crt(self, uc, address, size, data):
        sp = uc.reg_read(UC_X86_REG_ESP)
        n = {OPEN: 2, CLOSE: 1, PRINT: 4}[address]
        value = 0
        if address == OPEN:
            value = 0 if self.mode == 'failed_open' else 0x12345678
        elif address == PRINT:
            fmt = read_word(uc, sp+8)
            if fmt == TEXT:
                n = 2
            elif fmt == TEXT+28:
                if self.mode == 'swap_table':
                    self.vm.write(SLOT, words(ALT))
                if self.mode == 'replace_row':
                    self.vm.write(TABLE, words(EMPTY))
            elif fmt == TEXT+8 and self.mode == 'shorten':
                self.vm.write(LIST+4, words(0))
            value = 17
        self.calls.append([address] + [read_word(uc, sp+4*i) for i in range(1, n+1)])
        if self.mode == 'errors' and address != OPEN:
            value = 0xffffffff
        uc.reg_write(UC_X86_REG_EAX, value)
        uc.reg_write(UC_X86_REG_ESP, sp+4)
        uc.reg_write(UC_X86_REG_EIP, read_word(uc, sp))

    def observe(self, engine, mode, count):
        vm, code = engine
        self.vm, self.mode, self.calls = vm, mode, []
        vm.reset()
        if code:
            vm.write(CANDIDATE, code)
        vm.write(STACK, words(STOP, count, 0xfeedface))
        vm.write(SLOT, words(TABLE if count > 0 and mode != 'failed_open' else 0))
        vm.write(TABLE, words(0 if mode == 'null_row' else LIST, EMPTY, LIST+4))
        vm.write(ALT, words(LIST+8))
        vm.write(LIST, words(1 if mode == 'bad_node' else TYPES, TYPES+1, TYPES+2, TYPES+3, 0))
        vm.write(TYPES, bytes([128, 255, 0, 127]))
        uc = vm.uc
        faults = execute_reusable(uc, CANDIDATE if code else ENTRY, STOP, 5000)
        if faults:
            assert mode in ('null_row', 'bad_node')
        else:
            assert mode not in ('null_row', 'bad_node')
            assert uc.reg_read(UC_X86_REG_EIP) == STOP and uc.reg_read(UC_X86_REG_ESP) == STACK+4
            assert tuple(uc.reg_read(r) for r in PRESERVED) == VALUES
            assert not uc.reg_read(UC_X86_REG_EFLAGS) & 0x400
        assert uc.mem_read(STACK, 12) == words(STOP, count, 0xfeedface)
        return dict(accesses=self.calls, final=dict(calls=self.calls, faults=faults))

    def compare(self, variants):
        original = self.engine(None)
        engines = {k: self.engine(v) for k, v in variants.items()}
        return [row(mode, self.observe(original, mode, count),
                    {k: self.observe(v, mode, count) for k, v in engines.items()})
                for mode, count in CASES.items()]


if __name__ == '__main__':
    oracle = Dump()
    owner = 'decomp/src/menu.c'
    run_contract_v2('spline-dump-v1', owner, owner, '_main', Path(__file__).with_name('caller.c'),
                    oracle, {'negative': ('const int8_t *node;', 'int8_t', 'uint8_t')},
                    emulated_entry=CANDIDATE, targets=CALLS, data_targets=DATA,
                    check_linked_hook=oracle.linked)
