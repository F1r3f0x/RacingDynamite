"""Compare signed torque samples and the exact sequence of output stores."""
from pathlib import Path
import struct
import sys

from unicorn import UC_HOOK_MEM_WRITE, UC_PROT_READ, UC_PROT_WRITE
from unicorn.x86_const import (UC_X86_REG_EIP, UC_X86_REG_ESP, UC_X86_REG_EFLAGS,
                               UC_X86_REG_FPCW, UC_X86_REG_FPTAG)

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]
from port_harness_v2 import ReusableEmulator, run_contract_v2
from font_scan.contract import locked_conversion
from table_init.contract import (BASE, CANDIDATE, STACK, STOP, OriginalImage, digest,
                                 row, words, PRESERVED, VALUES)

ENTRY, OUT = 0x411dc0, 0x700020
DATA = dict(_g_torqueBuilderLeadSlope=0x4793c8, _g_torqueBuilderLeadTwice=0x4793cc,
            _g_torqueBuilderTwice=0x4793d0)


class Torque(OriginalImage):
    def __init__(self):
        super().__init__(ROOT, ENTRY, 734, '7128dc1f9d8227488075e248d008e57f4934a9be93abdceea1fc7b7a1c8f91be',
                         0x41d190, 0x41d57f, 5552, '1f47030f5bb4393daeb4419e9dfef990df08187fbb7debfa180f421a418b9456')
        for site in (0x41d5b1, 0x41d61d, 0x41d665, 0x41d6ad):
            assert self.image[site-BASE:site-BASE+5] == b'\xe8' + words(ENTRY-site-5)

    def engine(self, code):
        vm = ReusableEmulator(BASE, self.image, [(OUT-32, b'\xa5'*464, UC_PROT_READ | UC_PROT_WRITE)])
        if code:
            vm.uc.mem_write(CANDIDATE, code)
        vm.uc.hook_add(UC_HOOK_MEM_WRITE, self.store)
        return vm

    def store(self, uc, kind, address, width, value, data):
        if not STACK-512 <= address <= STACK-width:
            assert width == 2 and address == OUT + 2*len(self.samples)
            self.samples.append(value & 65535)

    def observe(self, vm, entry, args, cw):
        vm.reset()
        frame = words(STOP, *args, OUT)
        vm.write(STACK, frame)
        self.samples = []
        e = vm.uc
        e.reg_write(UC_X86_REG_FPCW, cw)
        e.emu_start(entry, STOP, count=100000)
        assert e.reg_read(UC_X86_REG_FPTAG) == 0xffff and e.reg_read(UC_X86_REG_FPCW) == cw
        assert e.reg_read(UC_X86_REG_EIP) == STOP and e.reg_read(UC_X86_REG_ESP) == STACK+4
        assert e.mem_read(STACK, len(frame)) == frame and not e.reg_read(UC_X86_REG_EFLAGS) & 0x400
        assert tuple(e.reg_read(r) for r in PRESERVED) == VALUES
        return dict(accesses=self.samples, final=digest(e.mem_read(OUT-32, 464)))

    def compare(self, variants):
        original = self.engine(None)
        engines = {k: self.engine(code) for k, code in variants.items()}
        cases = {f'model-{i//3}-row-{i%3}': struct.unpack_from('<8i', self.image, 0x92568+i*32)
                 for i in range(36)}
        cases.update(native_wide=(0, 30, 30, 30, 60, 0, 199, 65539),
                     wide=(-2, -5, 1, 12, 7, 0, 15, 65539), reverse=(8, 1, 5, 2, 3, 4, 0, -1),
                     flat=(0, 1, 0, 2, 4, 3, 4, 0), skip=(0, 10, 9, -3, 3, -4, 6, 7),
                     wrap=(2147483646, 0, -2147483647, 10, -2147483644, 6, -2147483640, -2))
        return [row(f'{label}-{cw:x}', self.observe(original, ENTRY, args, cw),
                    {k: self.observe(vm, CANDIDATE, args, cw) for k, vm in engines.items()})
                for label, args in cases.items() for cw in (0x27f, 0x37f)]


if __name__ == '__main__':
    oracle = Torque()
    run_contract_v2('torque-v1', 'decomp/src/race_torque_builder.c', 'decomp/src/race_vehicle_setup.c',
                    '_Race_SetupVehicles', Path(__file__).with_name('caller.c'), oracle,
                    {'negative': ('*output = (int16_t)y3;', 'y3', 'y2')},
                    emulated_entry=CANDIDATE, targets={'__ftol': 0x46950c}, data_targets=DATA,
                    runtime=locked_conversion(ROOT, oracle.image))
