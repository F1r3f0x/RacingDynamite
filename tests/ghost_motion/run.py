"""Compare ghost pose, mesh animation and spatial callbacks with Windows."""
from pathlib import Path
import struct
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

import pefile
from unicorn import UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE, UC_PROT_ALL
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_ECX, UC_X86_REG_EDX,
                               UC_X86_REG_EFLAGS, UC_X86_REG_EIP, UC_X86_REG_ESP,
                               UC_X86_REG_FPCW, UC_X86_REG_FPSW, UC_X86_REG_FPTAG)
from port_harness_v2 import ReusableEmulator, add_scoped_code_hooks, execute_reusable, run_contract_v2
from port_leaf_contract import check_linked_call
from table_init.contract import (BASE, CANDIDATE, PRESERVED, STACK, STOP, VALUES,
                                 OriginalImage, read_word, row, words)

ENTRY, FTOL, MOVE, UPDATE, LOG = 0x445940, 0x46950c, 0x446eb0, 0x446f30, 0x45b5c0
CAR, WHEELS, MODELS, DESC = 0x6016a0, 0x525ea0, 0x552e60, 0x525e40
HEAP, ARRAY, SAMPLE, END = 0x800000, 0x801000, 0x802000, 0x803000
CALLS = dict(__ftol=FTOL, _Lisa_MoveDynamicObject=MOVE, _Lisa_UpdateObjectSpatialGrid=UPDATE,
             _Log_Printf=LOG)
DATA = dict(_g_raceTrialLimitFlag563C60=0x563c60, _g_raceOrderingElapsedTime5285D8=0x5285d8,
            _g_raceOrderingTrackIndex552F54=0x552f54, _g_pRaceOrderingTrackRecords563D7C=0x563d7c,
            _g_ghostCarId563D30=0x563d30, _g_ghostDescriptors525E40=DESC, _g_ghostCarMesh6016A0=CAR,
            _g_ghostWheelMeshes525EA0=WHEELS, _g_ghostWheelModels552E60=MODELS,
            _g_ghostRecordAngleScale=0x47ad00, _g_ghostAnimationScale=0x47ad08,
            _g_ghostAnimationAmplitude=0x47ad10, _g_ghostWheelPhaseShift=0x47ad18,
            _g_ghostRadiansToDegrees=0x47ad20, _g_ghostDescriptorAngleScale=0x47ad28,
            _g_ghostDiagnosticText=0x499744)


class Motion(OriginalImage):
    def __init__(self):
        super().__init__(ROOT, ENTRY, 713,
                         '8236d03323dacbf68a9cadffac4a49ea3f41f6daaa09abf2f56fcde1d38a71ef',
                         0x4177ee, 0x4177ee, 28,
                         'e40b552bb9a32aa2ca118fe6e041bcca44d85fecba93820670a13f7d0cea4cca')
        self.runtime = {'__ftol': ('ftol.obj', self.image[FTOL-BASE:FTOL-BASE+39])}

    def linked(self, image, path, body, owner, *args):
        result = check_linked_call(image, path, body, (image.parent / 'driver.obj').read_bytes(), *args)
        pe = pefile.PE(str(image), fast_load=True)
        for name, rva in result['data_targets'].items():
            offset = DATA[name] - BASE
            if DATA[name] < 0x500000:
                size = 80 if DATA[name] == 0x499744 else 8
                assert pe.get_data(rva, size) == self.image[offset:offset+size]
        return result

    def engine(self, code):
        image = self.image.ljust(self.size, b'\0')
        heap = b'\xa5' * (END - HEAP)
        vm = ReusableEmulator(BASE, image, [(HEAP, heap, UC_PROT_ALL)])
        add_scoped_code_hooks(vm.uc, dict.fromkeys(CALLS.values(), self.callback))
        vm.uc.hook_add(UC_HOOK_MEM_WRITE, self.access, 'write', begin=BASE, end=END-1)
        vm.uc.hook_add(UC_HOOK_MEM_READ, self.access, 'read', begin=0x500000, end=END-1)
        return vm, code, vm.track_digest(BASE, image), vm.track_digest(HEAP, heap)

    def access(self, uc, kind, addr, width, value, op):
        if op == 'read':
            value = int.from_bytes(uc.mem_read(addr, width), 'little')
        self.trace.append((op, addr, width, value & ((1 << (8*width))-1)))

    def callback(self, uc, pc, size, data):
        if pc == FTOL:
            self.trace.append(('ftol',))
            return
        sp = uc.reg_read(UC_X86_REG_ESP)
        arg = read_word(uc, sp+4)
        self.trace.append(('call', pc, arg))
        if self.swap:
            self.vm.write(DESC, words(read_word(uc, DESC) ^ 0x100))
            self.vm.write(SAMPLE, b'\0'*14)
        uc.reg_write(UC_X86_REG_EAX, self.error if pc == UPDATE else 0xffffffff)
        uc.reg_write(UC_X86_REG_ECX, 0xabcd)
        uc.reg_write(UC_X86_REG_EDX, 0xfeed)
        uc.reg_write(UC_X86_REG_EIP, read_word(uc, sp))
        uc.reg_write(UC_X86_REG_ESP, sp+4)

    def observe(self, engine, *, index=3, trial=0, elapsed=0., car=5, cw=0x37f, error=0,
                states=(0, 1, 2, -1, 0), swap=False, counts=(3, 0, 1, -1, 4),
                sample=(-32768, 32767, -1, 1024, -512, 6711), bad=None):
        vm, code, image, heap = engine
        vm.reset()
        uc = vm.uc
        self.vm, self.error, self.swap, self.trace = vm, error, swap, []
        if code:
            vm.write(CANDIDATE, code)
        vm.write(STACK, words(STOP, 123))
        uc.reg_write(UC_X86_REG_FPCW, cw)
        vm.write(0x5285d8, struct.pack('<d', elapsed))
        base = END-6 if bad == 'record' else SAMPLE
        for addr, val in ((0x552f54, index), (0x563d7c, 0 if trial == 1 else base-14*index),
                          (0x563c60, trial), (0x563d30, car), (DESC, END-48 if bad == 'pose' else ARRAY)):
            vm.write(addr, words(val))
        vm.write(SAMPLE, struct.pack('<7h', *sample, 1234))
        vm.write(CAR, words(2, counts[0]))
        for i, count in enumerate(counts[1:]):
            model = HEAP + 16*i
            vm.write(model, words(i, count))
            vm.write(MODELS+16*car+4*i, words(END if bad == 'wheel' and i == 2 else model))
        for i, state in enumerate(states):
            for start in (ARRAY, ARRAY+0x100):
                vm.write(start+32*i+28, words(state))
        faults = execute_reusable(uc, CANDIDATE if code else ENTRY, STOP, 50000)
        assert bool(faults) == bool(bad)
        if not faults:
            assert uc.reg_read(UC_X86_REG_EIP) == STOP and uc.reg_read(UC_X86_REG_ESP) == STACK+4
            assert tuple(uc.reg_read(r) for r in PRESERVED) == VALUES
            assert not uc.reg_read(UC_X86_REG_EFLAGS) & 0x400
            assert uc.reg_read(UC_X86_REG_FPCW) == cw and uc.reg_read(UC_X86_REG_FPTAG) == 0xffff
            assert read_word(uc, STACK+4) == 123
            if trial == 1:
                assert self.trace == [('read', 0x563c60, 4, 1)]
            else:
                assert self.trace.count(('ftol',)) == 8
                assert sum(t[0] == 'call' for t in self.trace) == 5 + (sum(map(bool, states)) if error else 0)
        return dict(accesses=self.trace, final=dict(image=image.hexdigest(uc), heap=heap.hexdigest(uc),
                    faults=faults, status=uc.reg_read(UC_X86_REG_FPSW) & 0x383f))

    def compare(self, variants):
        original = self.engine(None)
        engines = {k: self.engine(body) for k, body in variants.items()}
        cases = dict(limit=dict(trial=1), mixed={}, first=dict(car=0, index=0, states=[0]*5),
                     errors=dict(car=10, index=21599, states=[1]*5, error=1),
                     redirect=dict(swap=True, error=0xffffffff, index=-1, trial=2),
                     wrapped=dict(car=-1, counts=[0x66666667, -2, 0, 2, 1]),
                     capacity=dict(counts=[398, 103, 102, 102, 101]),
                     signed=dict(sample=(32767, -32768, 0, -32768, 32767, -1)))
        for bad in ('record', 'wheel', 'pose'):
            cases[bad] = dict(bad=bad)
        for cw in (0x7f, 0x27f, 0x37f, 0x77f, 0xb7f, 0xf7f):
            for t in (-9., 4.71238898038469, 123.456, 1e30, float('inf'), float('nan')):
                cases[f'{cw}-{t}'] = dict(cw=cw, elapsed=t)
        return [row(label, self.observe(original, **opts),
                    {k: self.observe(engine, **opts) for k, engine in engines.items()})
                for label, opts in cases.items()]


if __name__ == '__main__':
    motion = Motion()
    owner = 'decomp/src/race_ghost_motion.c'
    mutation = ('px = record->x + 25600;', '25600', '25601')
    run_contract_v2('ghost-motion-v1', owner, owner, '_main', Path(__file__).with_name('caller.c'),
                    motion, {'negative': mutation}, emulated_entry=CANDIDATE, targets=CALLS,
                    data_targets=DATA, runtime=motion.runtime, check_linked_hook=motion.linked)
