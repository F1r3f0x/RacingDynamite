"""Compare WinMM probes, capability reads and ordered joystick state writes."""
from pathlib import Path
import struct
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

import pefile
from unicorn import UC_HOOK_MEM_WRITE, UC_HOOK_MEM_READ
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_EFLAGS, UC_X86_REG_EIP,
                               UC_X86_REG_ESP)
from port_harness_v2 import (ReusableEmulator, add_scoped_code_hooks, execute_reusable,
                             run_contract_v2)
from port_leaf_contract import check_linked_call
from table_init.contract import (BASE, CANDIDATE, PRESERVED, STACK, STOP, VALUES,
                                 digest, read_word, row, words)
from windows_tracking import load_target
from unicorn.x86_const import UC_X86_REG_FPCW, UC_X86_REG_FPTAG

ENTRY, DEV, POS, CAPS, SCALE = 0x4596a0, 0x4ba9f0, 0x50f740, 0x50f5a8, 0x50f548
SPAN, SLOT, QUERY = 0x47aee0, 0x64c464, 0x478790
DATA = dict(_g_joystickDevices=DEV, _g_joystickPositions=POS, _g_joystickCapabilities=CAPS,
            _g_joystickScales=SCALE, _g_joystickPercentSpan=SPAN)
DATA['__imp__joyGetDevCapsA@12'] = SLOT
REGIONS = [(DEV, 136), (POS, 104), (CAPS, 404), (SCALE, 96)]


class Init:
    def __init__(self):
        self.target, raw = load_target(ROOT)
        pe = pefile.PE(data=raw)
        assert pe.OPTIONAL_HEADER.ImageBase == BASE
        assert digest(pe.get_data(ENTRY-BASE, 885)) == '511253aa7f271bccc68dd5d54bd9f370b1b10d579a0f405d20e716af3806ad15'
        assert pe.get_data(0x180fa, 5) == bytes.fromhex('e8a1150400')
        assert pe.get_data(SPAN-BASE, 8) == struct.pack('<d', 200)
        self.image = pe.get_memory_mapped_image()

    def linked(self, image, path, body, owner, *args):
        driver = (image.parent / 'driver.obj').read_bytes()
        result = check_linked_call(image, path, body, driver, *args)
        address = result['data_targets']['_g_joystickPercentSpan']
        assert pefile.PE(str(image), fast_load=True).get_data(address, 8) == struct.pack('<d', 200)
        return result

    def engine(self, code):
        vm = ReusableEmulator(BASE, self.image)
        add_scoped_code_hooks(vm.uc, {QUERY: self.query})
        vm.uc.hook_add(UC_HOOK_MEM_WRITE, self.store)
        vm.uc.hook_add(UC_HOOK_MEM_READ, self.read, begin=CAPS, end=CAPS+403)
        return vm, code

    def read(self, uc, kind, address, width, value, data):
        self.trace.append(['read', address, width])

    def store(self, uc, kind, address, width, value, data):
        if STACK-256 <= address <= STACK-width:
            return
        assert any(a <= address <= a+n-width for a, n in REGIONS)
        self.trace.append(['write', address, width, value])

    def query(self, uc, address, size, data):
        sp = uc.reg_read(UC_X86_REG_ESP)
        args = [read_word(uc, sp+i) for i in (4, 8, 12)]
        assert args == [self.calls, CAPS, 404]
        device = self.calls
        self.calls += 1
        status = self.errors[device]
        self.trace.append(['query', args, status, digest(uc.mem_read(CAPS, 404))])
        if not status:
            caps = bytearray([0x41+device]*404)
            for i, offset in enumerate((36, 44, 52, 72, 80, 88)):
                lo, hi = (i+device, 65535-13*i)
                if self.edge:
                    lo, hi = [(0xffffffff, 0), (7, 7), (0, 0xffffffff),
                              (1, 0), (0x80000000, 0x80000001), (10, 13)][i]
                struct.pack_into('<II', caps, offset, lo, hi)
            struct.pack_into('<I', caps, 96, 0xabcd0000+device)
            struct.pack_into('<I', caps, 108, 0xbeef8020-device)
            self.vm.write(CAPS, bytes(caps))
        uc.reg_write(UC_X86_REG_EAX, status)
        uc.reg_write(UC_X86_REG_ESP, sp+16)
        uc.reg_write(UC_X86_REG_EIP, read_word(uc, sp))

    def observe(self, engine, errors, edge):
        vm, code = engine
        self.vm, self.errors, self.edge = vm, errors, edge
        self.trace, self.calls = [], 0
        vm.reset()
        if code:
            vm.write(CANDIDATE, code)
        for address, size in REGIONS:
            vm.write(address, bytes([0xa5])*size)
        vm.write(STACK, words(STOP, 0xfeedface))
        vm.write(SLOT, words(QUERY))
        uc = vm.uc
        assert not execute_reusable(uc, CANDIDATE if code else ENTRY, STOP, 5000)
        assert self.calls == 2
        assert uc.reg_read(UC_X86_REG_EIP) == STOP and uc.reg_read(UC_X86_REG_ESP) == STACK+4
        assert tuple(uc.reg_read(r) for r in PRESERVED) == VALUES
        assert not uc.reg_read(UC_X86_REG_EFLAGS) & 0x400
        assert uc.reg_read(UC_X86_REG_FPCW) == 0x37f and uc.reg_read(UC_X86_REG_FPTAG) == 0xffff
        assert uc.mem_read(STACK, 8) == words(STOP, 0xfeedface)
        state = [uc.mem_read(a, n).hex() for a, n in REGIONS]
        return dict(accesses=self.trace, final=dict(state=state, result=uc.reg_read(UC_X86_REG_EAX)))

    def compare(self, variants):
        original = self.engine(None)
        engines = {k: self.engine(v) for k, v in variants.items()}
        return [row(f'{a}-{b}-{edge}', self.observe(original, (a, b), edge),
                    {k: self.observe(v, (a, b), edge) for k, v in engines.items()})
                for a in (0, 6) for b in (0, 0xa7) for edge in (False, True) if not (a and b and edge)]


if __name__ == '__main__':
    oracle = Init()
    owner = 'decomp/src/joystick.c'
    mutation = ('g_joystickDevices[0].enabled = 1;', '1', '0')
    run_contract_v2('joystick-init-v1', owner, owner, '_main', Path(__file__).with_name('caller.c'),
                    oracle, {'negative': mutation}, emulated_entry=CANDIDATE, data_targets=DATA,
                    check_linked_hook=oracle.linked)
