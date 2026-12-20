"""Exercise the preview CALL with a seeded incoming numeric cache."""
from pathlib import Path
import struct
import sys

from unicorn import UC_HOOK_MEM_WRITE, UC_PROT_ALL
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP,
                               UC_X86_REG_EFLAGS)

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]
from port_harness_v2 import ReusableEmulator, add_scoped_code_hooks, run_contract_v2
from table_init.contract import (BASE, CANDIDATE, STACK, PRESERVED, VALUES, OriginalImage,
                                 digest, read_word, row, words)

CALL = 0x410a71
STATE, MODE, ACTIVE = 0x4c4fc8, 0x4c4e58, 0x4c4e54
PAGE, ITEMS, VALUES_BASE = 0x710000, 0x710100, 0x710200
FLAGS, KEYS, MASK = 0x710300, 0x710400, 0x710500
EDITOR, TEXT, TABLE = 0x710600, 0x710700, 0x710800
PAGE_KEY, ITEM_KEY = 0x710900, 0x710910
REFRESH, SAVE, TRANSITION = 0x411b40, 0x411520, 0x411640
CALLS = dict(_Menu_ConsumeControlFlag=0x411590, _Menu_RefreshWidgetSprite=REFRESH,
             _Menu_SaveVehiclePreviewState=SAVE, _Menu_TransitionPage=TRANSITION)
DATA = dict(_g_menuPageRuntime=STATE, _g_menuVehiclePreviewMode=MODE,
            _g_menuVehiclePrevSelection=0x4c4e44, _g_menuActiveKeys=ACTIVE, _g_menuScanText=0x4932c8)


class Controls(OriginalImage):
    def __init__(self):
        super().__init__(ROOT, 0x410d80, 1940,
                         '7adc62baa5eed800a9ea72d0f8c907879859e02c70482d7173962446ea3c5ee4',
                         0x4109d0, CALL, 287,
                         '25e0002c6867cbfe9a11e027cb2d6a8dc0c1117587078042304b8e66ef7467b2')

    def engine(self, code):
        vm = ReusableEmulator(BASE, self.image, [(PAGE, bytes(4096), UC_PROT_ALL)])
        if code:
            vm.uc.mem_write(CANDIDATE, code)
            vm.uc.mem_write(CALL+1, words(CANDIDATE-CALL-5))
        add_scoped_code_hooks(vm.uc, {pc: self.service for pc in
                                      (REFRESH, SAVE, TRANSITION, PAGE_KEY, ITEM_KEY)})
        vm.uc.hook_add(UC_HOOK_MEM_WRITE, self.store)
        return vm

    def store(self, uc, kind, addr, width, value, data):
        if not STACK-512 <= addr < self.sp:
            self.trace.append(('write', addr, width, value & ((1 << (width*8))-1)))

    def service(self, uc, pc, size, data):
        sp = uc.reg_read(UC_X86_REG_ESP)
        masks = {REFRESH: (32, 32, 32), TRANSITION: (16,), SAVE: (),
                 PAGE_KEY: (8, 8), ITEM_KEY: (32, 32)}
        args = [read_word(uc, sp+4*i) & ((1 << bits)-1)
                for i, bits in enumerate(masks[pc], 1)]
        self.trace.append(('call', pc, args))
        if pc == ITEM_KEY:
            self.vm.write(VALUES_BASE, words(7))
        uc.reg_write(UC_X86_REG_EAX, 0x441 if pc == PAGE_KEY and self.consume else 0)
        uc.reg_write(UC_X86_REG_ESP, sp+4)
        uc.reg_write(UC_X86_REG_EIP, read_word(uc, sp))

    def observe(self, vm, action=0, scan=17, mode=0, editor=0, value=2, selected=0,
                enabled=7, numeric=True, cache=123, mask=None, callback=0, later=False,
                align=0, length=2):
        vm.reset()
        self.vm, self.trace, self.consume = vm, [], callback == 2
        uc = vm.uc
        self.sp = sp = STACK+align
        uc.reg_write(UC_X86_REG_ESP, sp)
        vm.write(sp, words(0x12345678))
        slot = sp-4-0x104
        vm.write(slot-4, words(0xaaaa5555, cache, 0xbbbb6666))
        vm.write(STATE, bytes(0x372))
        vm.write(STATE, b'abcd'[:length])
        vm.write(STATE+0x104, words(selected))
        vm.write(STATE+0x114, words(TABLE, FLAGS, MASK if mask is not None else 0))
        vm.write(STATE+0x174, words(length))
        vm.write(STATE+0x2d0, words(PAGE))
        vm.write(MODE, words(mode)[:2])
        vm.write(ACTIVE, words(KEYS))
        vm.write(PAGE, words(0, PAGE_KEY if callback else 0, KEYS, 3, ITEMS, selected))
        vm.write(TABLE, words(ITEM_KEY))
        vm.write(VALUES_BASE, words(value, 8, -1))
        for i in range(3):
            vm.write(ITEMS+28*i, struct.pack('<IiiIhIIh',
                     VALUES_BASE+4*i if numeric or i else 0, -3, 9, 0,
                     1 if callback else -1, 0x12345678, EDITOR if editor else 0,
                     (enabled >> i) & 1))
        vm.write(EDITOR+4, words(TEXT))
        vm.write(EDITOR+16, bytes([5, 0, 0, 0, editor, 0]))
        vm.write(TEXT, b'abcde\0')
        if scan is not None:
            vm.write(FLAGS+scan, b'\xff')
            vm.write(KEYS+scan, bytes([action & 255]))
            if mask:
                vm.write(MASK+scan, b'\x01')
        if later:
            vm.write(FLAGS+255, b'\x01')
            vm.write(KEYS+255, b'\x03')
        uc.emu_start(CALL, CALL+5, count=100000)
        assert uc.reg_read(UC_X86_REG_EIP) == CALL+5 and uc.reg_read(UC_X86_REG_ESP) == sp
        assert tuple(uc.reg_read(r) for r in PRESERVED) == VALUES
        assert read_word(uc, sp) == 0x12345678 and not uc.reg_read(UC_X86_REG_EFLAGS) & 0x400
        return dict(accesses=self.trace, final=dict(cache=read_word(uc, slot),
                    public=digest(uc.mem_read(0x4c4e44, 0x500)), fixture=digest(uc.mem_read(PAGE, 4096))))

    def compare(self, variants):
        original = self.engine(None)
        engines = {name: self.engine(code) for name, code in variants.items()}
        cases = []
        for i, params in enumerate(fixtures()):
            ref = self.observe(original, **params)
            if 'cache' in params:
                assert ref['final']['cache'] == params['cache'] & 0xffffffff
                assert sum(a[1] == REFRESH for a in ref['accesses']) == 4 + (params['cache'] != 8)
            cases.append(row(f'{i}-{params}', ref, {
                name: self.observe(vm, **params) for name, vm in engines.items()}))
        return cases


def fixtures():
    yield dict(scan=None)
    for align in range(0, 16, 4):
        for cache in (0, 8, -1, 0x80000000):
            yield dict(action=1, numeric=False, cache=cache, align=align)
    for action in range(-7, 8):
        for value in (-2147483648, -3, 1, 9, 2147483647):
            yield dict(action=action, value=value)
        for enabled in (0, 1, 4, 7):
            yield dict(action=action, enabled=enabled, selected=2)
        for callback in (1, 2):
            yield dict(action=action, callback=callback, later=True)
        yield dict(action=action, numeric=False)
    for scan in range(256):
        for mask in (None, False, True):
            yield dict(mode=3, editor=3, scan=scan, mask=mask, later=scan < 255)
    for mode in (0, 1, 2):
        for scan in (14, 30, 83, 84):
            for action in (-6, 0, 6):
                for length in (0, 2, 4):
                    yield dict(mode=mode, editor=1, scan=scan, action=action, length=length)
    yield dict(action=6, editor=3)


if __name__ == '__main__':
    run_contract_v2('menu-controls-v1', 'decomp/src/menu.c', 'decomp/src/menu.c',
                    '_Menu_UpdateVehiclePreview', Path(__file__).with_name('caller.c'), Controls(),
                    {'negative': ('VALUE(value) = item->maximum;', 'maximum', 'minimum')},
                    emulated_entry=CANDIDATE, targets=CALLS, data_targets=DATA)
