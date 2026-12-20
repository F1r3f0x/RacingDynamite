"""Type 5 through retail RNG, FTOL and publication, with observable engine calls."""
from pathlib import Path
import struct
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from unicorn import UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE, UC_PROT_ALL
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_ECX, UC_X86_REG_EDX,
                               UC_X86_REG_EFLAGS, UC_X86_REG_EIP, UC_X86_REG_ESP,
                               UC_X86_REG_FPCW, UC_X86_REG_FPSW, UC_X86_REG_FPTAG)
from font_scan.contract import FTOL, locked_conversion
from port_harness_v2 import (ReusableEmulator, add_scoped_code_hooks, execute_reusable,
                             run_contract_v2)
from table_init.contract import (BASE, CANDIDATE, STACK, STOP, PRESERVED, VALUES,
                                 OriginalImage, digest, read_word, row, words)

ENTRY, RNG, PUBLISH, SOUND = 0x42fc80, 0x446180, 0x434380, 0x43e710
SET, MOVE, UPDATE, LOG, HIDE = 0x447070, 0x446eb0, 0x446f30, 0x45b5c0, 0x447150
GEOMETRY, POINTER, ERRORS = 0x528800, 0x54f994, 0x4993b4
RACERS, LEADER, SEED = 0x5daffc, 0x4949a4, 0x4bb08c
SCRATCH, POOL, COEFF = 0x639330, 0x5db040, 0x47a1c0
DESC, OTHER, CAMERA, END = 0x710000, 0x710100, 0x710200, 0x711000
MIN, MAX, TURN = -2**31, 2**31-1, 0x384000
CALLS = dict(_Random_GetUnitFloat=RNG, __ftol=FTOL, _Race_PublishSceneryParticle=PUBLISH,
             _Race_PlaySpatialSound=SOUND, _Lisa_SetDynamicObjectMesh=SET,
             _Lisa_MoveDynamicObject=MOVE, _Lisa_UpdateObjectSpatialGrid=UPDATE,
             _Log_Printf=LOG, _Lisa_RemoveObjectFromCell=HIDE)
DATA = dict(_g_sceneryGeometryRecords=GEOMETRY, _g_pSceneryObjectDescriptors=POINTER,
            _g_raceParticleErrors=ERRORS, _g_raceParticleScratch=SCRATCH,
            _g_raceEffectFrames498118=0x498118, _g_raceRandomParticleFrames=0x4982a8)
for i, name in enumerate(('PositiveRange', 'FirstBias', 'NegativeRange', 'VertexBias',
                          'EmissionLimit', 'VelocityBias', 'FixedScale', 'SoundRange',
                          'SoundLimit', 'DragScale')):
    DATA['_g_raceRandomParticle' + name] = COEFF + 8*i


class FlyingParts(OriginalImage):
    def __init__(self):
        super().__init__(ROOT, ENTRY, 1652,
                         '47b2ec0e003555ca25fd22b77efb87b386765fbeed9debf9ed4ee38b5d5f6c52',
                         0x434190, 0x4341d7, 496,
                         '8aeab0935d55d348fbc49352f34a6b9586a6438478cb57de95eae8f35dc29f0e')
        assert self.image[0x34364:0x34368] == words(self.call - 2)
        assert self.image[0x99420:0x99444] == b'FEL VID LI_MOVEOBJECT FLYING PARTS\n\0'
        assert self.image[COEFF-BASE:COEFF-BASE+80] == struct.pack(
            '<10d', 5, 8, -5, 4, .85, 1, 1024, 24, 2, 1/1024)
        self.runtime = locked_conversion(ROOT, self.image)

    def engine(self, code):
        vm = ReusableEmulator(BASE, self.image, [(DESC, bytes(END-DESC), UC_PROT_ALL)])
        if code:
            vm.uc.mem_write(CANDIDATE, code)
        add_scoped_code_hooks(vm.uc, {pc: self.boundary for pc in
                                      (RNG, FTOL+38, PUBLISH, SOUND, SET, MOVE, UPDATE, LOG, HIDE)})
        for low, high in ((BASE, BASE+len(self.image)), (DESC, END)):
            vm.uc.hook_add(UC_HOOK_MEM_READ, self.access, 'read', begin=low, end=high-1)
            vm.uc.hook_add(UC_HOOK_MEM_WRITE, self.access, 'write', begin=low, end=high-1)
        return vm

    def access(self, uc, kind, address, width, value, op):
        if op == 'read':
            value = int.from_bytes(uc.mem_read(address, width), 'little')
        self.trace.append((op, address, width, value))
        if self.label == 'redirect' and op == 'write' and address == DESC+4:
            self.vm.write(POINTER, words(OTHER - 32*self.slot))

    def boundary(self, uc, pc, size, data):
        if pc == RNG:
            self.trace.append(('draw', read_word(uc, SEED)))
            self.draws += 1
            return
        if pc == FTOL+38:
            self.trace.append(('ftol', uc.reg_read(UC_X86_REG_EAX), uc.reg_read(UC_X86_REG_EDX)))
            return
        sp = uc.reg_read(UC_X86_REG_ESP)
        count = {SET: 7, SOUND: 9}.get(pc, 1)
        args = struct.unpack('<' + 'I'*count, uc.mem_read(sp+4, count*4))
        self.trace.append(('call', pc, *args))
        self.calls.append(pc)
        if pc == PUBLISH:
            return
        if self.label == 'live':
            if pc == SET:
                self.vm.write(self.packet+4, words(3, 4, 5))
                self.vm.write(self.packet+68, words(2, 49, 99))
            elif pc == UPDATE:
                self.vm.write(self.packet+16, words(1, 2, 3, 4, 5))
                self.vm.write(POINTER, words(OTHER - 32*self.slot))
        uc.reg_write(UC_X86_REG_EAX, self.error & 0xffffffff if pc == UPDATE else 0xaced)
        uc.reg_write(UC_X86_REG_ECX, 0xdeadcafe)
        uc.reg_write(UC_X86_REG_EDX, 0x12345678)
        uc.reg_write(UC_X86_REG_ESP, sp+4)
        uc.reg_write(UC_X86_REG_EIP, read_word(uc, sp))

    def observe(self, vm, original, label, *, slot=2, age=0, limit=1, mode=1, seed=5,
                state=0, error=0, fill=0, cw=0x37f, drag=831, angles=(TURN-1, 0, TURN),
                velocity=(-1347, 511, 7663), draws=None, sound=False):
        vm.reset()
        uc = vm.uc
        self.vm, self.slot, self.label, self.error = vm, slot, label, error
        self.trace, self.calls, self.draws = [], [], 0
        mesh = (GEOMETRY + slot*800) & 0xffffffff
        p = self.packet = POOL + 100*(slot & 255)
        vm.write(POOL, (words(fill) + b'\xa5'*96)*200)
        coords = (-3101, 4025, 2303)
        if label == 'far':
            coords = (3500*1024, 0, 0)
        vm.write(p, words(5, *coords, *velocity, drag, -90, *angles, 1, -1, 1, 197, MAX, mode, age, limit))
        vm.write(mesh, b'\xcc'*800)
        vm.write(POINTER, words((END-20 if label == 'bad-desc' else DESC) - 32*slot))
        vm.write(DESC+28, words(state))
        vm.write(OTHER+28, words(state))
        vm.write(RACERS, words(END if label == 'bad-camera' else CAMERA))
        vm.write(LEADER, words(0))
        vm.write(SEED, words(seed))
        vm.write(SCRATCH, bytes(range(100)))
        vm.write(STACK, words(STOP, p, slot))
        uc.reg_write(UC_X86_REG_FPCW, cw)
        faults = execute_reusable(uc, ENTRY if original else CANDIDATE)
        if not faults:
            assert uc.reg_read(UC_X86_REG_EIP) == STOP and uc.reg_read(UC_X86_REG_ESP) == STACK+4
            assert read_word(uc, STACK) == STOP
            assert tuple(uc.reg_read(r) for r in PRESERVED) == VALUES
            assert not uc.reg_read(UC_X86_REG_EFLAGS) & 0x400
        fp = (uc.reg_read(UC_X86_REG_FPCW), uc.reg_read(UC_X86_REG_FPSW) & 0x383f,
              uc.reg_read(UC_X86_REG_FPTAG))
        scratch = bytes(uc.mem_read(SCRATCH, 100))
        if original:
            if label.startswith('bad-'):
                assert len(faults) == 1 and faults[0][1] == END
            else:
                assert not faults and fp[0] == cw and fp[1] & 0x3800 == 0 and fp[2] == 0xffff
                expired = (MIN if age == MAX else age+1) >= limit
                assert read_word(uc, p) == (0 if expired else 5)
                assert self.calls[-1] == (HIDE if expired else LOG if state and error else UPDATE if state else MOVE)
                if age == 0:
                    assert ('call', SET, DESC, mesh, 0, 200, 0, 0, 0) in self.trace
                if error and state:
                    assert ('call', LOG, 0x499420) in self.trace
                if draws is not None:
                    assert self.draws == draws and (SOUND in self.calls) == sound, label
                if SOUND in self.calls:
                    assert ('call', SOUND, 0, 2, 8, 0, 0x4000, 0, 0, 0xc0400000, 0x40000000) in self.trace
                if label == 'live':
                    assert ('call', HIDE, OTHER) in self.trace
                if label == 'first':
                    assert uc.mem_read(p+36, 12) == words(TURN, TURN-1, 1)
                if PUBLISH in self.calls:
                    assert ('call', PUBLISH, SCRATCH) in self.trace
                    assert scratch[92:] == bytes(range(92, 100))
                    assert read_word(uc, SCRATCH+56) == (0x498118 if mode == 0 else 0x4982a8)
                    if label in ('replace', 'reject', 'far', 'first'):
                        assert (uc.mem_read(POOL, 100) == scratch) == (label in ('replace', 'first'))
                    if mode == 0:
                        assert read_word(uc, SCRATCH+20) == 1
                else:
                    assert scratch == bytes(range(100))
        return dict(final=dict(faults=faults, fp=fp, seed=read_word(uc, SEED), calls=self.calls,
                               root=read_word(uc, POINTER), scratch=scratch.hex(),
                               pool=digest(uc.mem_read(POOL-32, 20064)), mesh=digest(uc.mem_read(mesh, 800)),
                               scene=digest(uc.mem_read(DESC, END-DESC))), accesses=self.trace)

    def compare(self, variants):
        retail = self.engine(None)
        engines = {name: self.engine(code) for name, code in variants.items()}
        cases = []
        for label, args in fixtures():
            original = self.observe(retail, True, label, **args)
            outcomes = {k: self.observe(vm, False, label, **args) for k, vm in engines.items()}
            cases.append(row(label, original, outcomes))
        return cases


def fixtures():
    yield 'first', dict(draws=8, sound=True)
    yield 'quiet', dict(seed=1, draws=8)
    yield 'unscaled', dict(mode=0, draws=7)
    yield 'last', dict(slot=199, limit=4)
    yield 'wrapped-slot', dict(slot=0x40000001)
    yield 'redirect', dict()
    yield 'live', dict(state=1, error=-1, draws=8, sound=True)
    yield 'far', dict(draws=7)
    yield 'reject', dict(fill=9, draws=7)
    yield 'replace', dict(fill=2, draws=8, sound=True)
    yield 'bad-desc', dict()
    yield 'bad-camera', dict()
    for mode in (-1, 0, 1, 2, MAX):
        for draw in (0, 13926, 13927, 16383):
            seed = ((draw << 16) - 2531011)*pow(214013, -1, 2**32) % 2**32
            yield f'emit-{mode}-{draw}', dict(mode=mode, age=1, limit=3, seed=seed)
    # Third draw brackets 2/24 in units of 1/16384 after a successful emission.
    for draw, seed in ((1365, 295742002), (1366, 3457819983)):
        yield f'sound-{draw}', dict(age=1, seed=seed, draws=3, sound=draw == 1365)
    for state, error in ((0, 0), (1, 0), (-1, 1), (2, MIN)):
        for age, limit in ((0, 0), (0, 2), (1, 2), (-1, 1), (4, 3), (MAX, 0), (MAX, MIN)):
            yield f'grid-{state}-{age}-{limit}', dict(age=age, limit=limit, state=state, error=error)
    for precision in (0, 2, 3):
        for rounding in range(4):
            cw = 0x7f | precision << 8 | rounding << 10
            for drag in (MIN, -1025, 0, 1024, MAX):
                yield f'drag-{cw}-{drag}', dict(cw=cw, drag=drag, angles=(MAX, MIN, -2*TURN),
                                                velocity=(MAX, MAX, MIN+5))


if __name__ == '__main__':
    oracle = FlyingParts()
    owner = 'decomp/src/race.c'
    run_contract_v2('race-flying-parts-v1', owner, owner, '_Race_UpdateSceneryParticles',
                    Path(__file__).with_name('caller.c'), oracle,
                    {'negative': ('if (age >= lifetime)', '>=', '>')},
                    emulated_entry=CANDIDATE, targets=CALLS, data_targets=DATA, runtime=oracle.runtime)
