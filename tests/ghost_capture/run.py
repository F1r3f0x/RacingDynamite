"""Compare the live ghost sample writer with the authenticated Windows body."""
from pathlib import Path
import struct
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

import pefile
from unicorn import UC_HOOK_MEM_WRITE, UC_PROT_ALL
from unicorn.x86_const import (UC_X86_REG_EFLAGS, UC_X86_REG_EIP, UC_X86_REG_ESP,
                               UC_X86_REG_FPCW, UC_X86_REG_FPSW, UC_X86_REG_FPTAG)
from port_harness_v2 import ReusableEmulator, add_scoped_code_hooks, execute_reusable, run_contract_v2
from port_leaf_contract import check_linked_call
from table_init.contract import BASE, CANDIDATE, PRESERVED, STACK, STOP, VALUES, OriginalImage, read_word, row, words

ENTRY, NORMALIZE, FTOL = 0x445c10, 0x446330, 0x46950c
CAR, BUFFER, END = 0x800000, 0x801000, 0x850000
INDEX, POINTER = 0x552f54, 0x563d7c
CALLS = {'__ftol': FTOL, '_Math_NormalizeAngleRadians': NORMALIZE}
DATA = {
    '_g_raceTrialLimitFlag563C60': 0x563c60,
    '_g_raceOrderingElapsedTime5285D8': 0x5285d8,
    '_g_pGameRacerStates': 0x5daffc,
    '_g_raceOrderingTrackIndex552F54': INDEX,
    '_g_pRaceOrderingTrackRecords563D7C': POINTER,
    '_g_TrackSplineCount': 0x5287f8,
    '_g_variable5530B8': 0x5530b8,
    '_g_raceCaptureOrigin': 0x47ad38,
    '_g_raceCaptureHeightOffset': 0x47ad40,
    '_g_raceCaptureAngleScale': 0x47ad48,
}


class Capture(OriginalImage):
    def __init__(self):
        super().__init__(ROOT, ENTRY, 516,
                         '1d8460e33bd8ec58f272e92136b3958447a35dff39b351ed2e9cb0f86a09775f',
                         0x422680, 0x4235d8, 0xf95,
                         '8f6a120bb1889e5b124359e01c423522cd7223983c721a90e55a946355b7418d')
        self.runtime = {'__ftol': ('ftol.obj', self.image[FTOL-BASE:FTOL-BASE+39])}

    def linked(self, image, path, body, owner, *args):
        driver = (image.parent / 'driver.obj').read_bytes()
        result = check_linked_call(image, path, body, driver, *args)
        pe = pefile.PE(str(image), fast_load=True)
        for name, rva in result['data_targets'].items():
            if name.startswith('_g_raceCapture'):
                offset = DATA[name] - BASE
                assert pe.get_data(rva, 8) == self.image[offset:offset+8]
        return result

    def engine(self, code):
        image = self.image.ljust(self.size, b'\0')
        heap = b'\xa5' * (END - CAR)
        vm = ReusableEmulator(BASE, image, [(CAR, heap, UC_PROT_ALL)])
        vm.uc.hook_add(UC_HOOK_MEM_WRITE, self.store)
        add_scoped_code_hooks(vm.uc, dict.fromkeys(CALLS.values(), self.on_call))
        return vm, code, vm.track_digest(BASE, image), vm.track_digest(CAR, heap)

    def store(self, uc, kind, address, size, value, data):
        if not STACK-512 <= address < STACK:
            self.trace.append((address, size, value & ((1 << (8*size))-1)))

    def on_call(self, uc, address, size, data):
        arg = uc.mem_read(uc.reg_read(UC_X86_REG_ESP)+4, 8).hex() if address == NORMALIZE else None
        self.trace.append(('call', address, arg))

    def observe(self, engine, *, index=0, pointer=BUFFER, trial=0, elapsed=0., alternate=0,
                position=(25603.75, -1.875, 25595.25), angles=(-7., 14., 0.25),
                lap=3, section=-24, count=100, exception=0, cw=0x37f, fault=False):
        vm, code, image, heap = engine
        vm.reset()
        uc = vm.uc
        self.trace = []
        if code:
            vm.write(CANDIDATE, code)
        vm.write(STACK, words(STOP, 0xabcdef))
        uc.reg_write(UC_X86_REG_FPCW, cw)
        vm.write(0x5285d8, struct.pack('<d', elapsed))
        vm.write(CAR, struct.pack('<3d', *position))
        for offset, angle in zip((0x108, 0xf8, 0x110), angles):
            vm.write(CAR+offset, struct.pack('<d', angle))
        for address, value in ((INDEX, index), (POINTER, pointer), (0x563c60, trial),
                               (0x5daffc, CAR), (0x5287f8, count), (0x5530b8, 0),
                               (CAR+0x354, alternate), (CAR+0x364, section),
                               (CAR+0x374, lap), (CAR+0x378, exception)):
            vm.write(address, words(value))
        faults = execute_reusable(uc, CANDIDATE if code else ENTRY, STOP, 5000)
        assert bool(faults) == fault, faults
        if fault:
            assert faults[0][1:3] == (END, 2)
        else:
            assert uc.reg_read(UC_X86_REG_EIP) == STOP and uc.reg_read(UC_X86_REG_ESP) == STACK+4
            assert tuple(uc.reg_read(r) for r in PRESERVED) == VALUES
            assert not uc.reg_read(UC_X86_REG_EFLAGS) & 0x400
            assert uc.reg_read(UC_X86_REG_FPCW) == cw and uc.reg_read(UC_X86_REG_FPTAG) == 0xffff
            assert read_word(uc, STACK+4) == 0xabcdef
        if trial == 1 or elapsed < 0:
            assert not self.trace
        elif not fault:
            assert sum(event[0] == 'call' for event in self.trace) == 9
        return dict(accesses=self.trace, final=dict(image=image.hexdigest(uc), heap=heap.hexdigest(uc),
                    faults=faults, status=uc.reg_read(UC_X86_REG_FPSW)))

    def compare(self, variants):
        original = self.engine(None)
        engines = {k: self.engine(body) for k, body in variants.items()}
        cases = {
            'zero': {}, 'trial': dict(trial=1, pointer=0), 'negative': dict(elapsed=-0.01, pointer=0),
            'unordered': dict(elapsed=float('nan')), 'negative-zero': dict(elapsed=-0.0),
            'alternate': dict(alternate=-1, trial=2, elapsed=2.5),
            'quarter': dict(section=25), 'past-quarter': dict(section=-26),
            'exception': dict(section=-25, exception=-1), 'negative-count': dict(count=-7),
            'wrap': dict(index=21599), 'past-limit': dict(index=21600), 'before': dict(index=-1),
            'signed-min': dict(section=-0x80000000, count=0x7fffffff, lap=-33),
            'wide': dict(position=(1e30, -4294967297.75, float('nan'))),
            'turns': dict(angles=(0., 6.2831853071796, -12.5663706143592)),
            'single': dict(cw=0x7f), 'double': dict(cw=0x27f),
            'overwrite-index': dict(pointer=INDEX), 'overwrite-base': dict(pointer=POINTER),
            'overwrite-height': dict(pointer=CAR+14),
        }
        cases.update({f'fault-word-{i}': dict(pointer=END-2*i, fault=True) for i in range(7)})
        return [row(label, self.observe(original, **options),
                    {k: self.observe(engine, **options) for k, engine in engines.items()})
                for label, options in cases.items()]


if __name__ == '__main__':
    capture = Capture()
    owner = 'decomp/src/race.c'
    mutation = ('progress *= (uint32_t)*(volatile int32_t *)&g_TrackSplineCount + 10u;', '10u', '11u')
    run_contract_v2('ghost-capture-v1', owner, owner, '_main', Path(__file__).with_name('caller.c'),
                    capture, {'negative': mutation}, emulated_entry=CANDIDATE, targets=CALLS,
                    data_targets=DATA, runtime=capture.runtime, check_linked_hook=capture.linked)
