"""Type 3 in the particle gateway, including the two independent easing calls."""
from pathlib import Path
import struct
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from unicorn import UC_HOOK_INTR, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE, UC_PROT_ALL
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_ECX, UC_X86_REG_EDX,
                               UC_X86_REG_EFLAGS, UC_X86_REG_EIP, UC_X86_REG_ESP,
                               UC_X86_REG_FPCW, UC_X86_REG_FPSW, UC_X86_REG_FPTAG)
from font_scan.contract import FTOL, locked_conversion
from port_harness_v2 import (ReusableEmulator, add_scoped_code_hooks, execute_reusable,
                             run_contract_v2)
from table_init.contract import (BASE, CANDIDATE, STACK, STOP, PRESERVED, VALUES,
                                 OriginalImage, digest, read_word, row, words)

ENTRY, RNG, PUBLISH, SOUND = 0x42ed60, 0x446180, 0x434380, 0x43e710
MOVE, HIDE, VOICE, EASE = 0x446eb0, 0x447150, 0x457aa0, 0x4358e0
RACERS, LEADER, ACTIVE, SEED = 0x5daffc, 0x4949a4, 0x5285c0, 0x4bb08c
SCRATCH, POOL, COEFF, FRAMES = 0x639330, 0x5db040, 0x47a100, 0x4981a8
CARS, WHEELS, SHADOWS, SPECIAL = 0x5db02c, 0x552fbc, 0x552f20, 0x552f70
ROAD, PLC, MSH, CONFIG = 0x552f60, 0x54f9cc, 0x525e60, 0x5daff4
PLAYERS, SUPPRESS, COUNT, NODES = 0x552ffc, 0x54f930, 0x6192f0, 0x5287f8
HEAP, STRIDE, END = 0x700000, 0x484c, 0x720000
CAR, PART, PAIRS, PLACES, MESH = HEAP+STRIDE, 0x711000, 0x712100, 0x713000, 0x714000
DESCS, OBJECTS, CELLS, SETTINGS, PLAYER = 0x715000, 0x716000, 0x717000, 0x718000, 0x719000
FREQ = 0x63caa4+36+16
CALLS = dict(_Random_GetUnitFloat=RNG, __ftol=FTOL, _Race_PublishSceneryParticle=PUBLISH,
             _Race_PlaySpatialSound=SOUND, _Lisa_MoveDynamicObject=MOVE,
             _Lisa_RemoveObjectFromCell=HIDE, _Audio_ResolveVoiceHandle=VOICE, _Race_LookupEasingSample=EASE)
DATA = dict(_g_pRaceCarDescriptors5DB02C=CARS, _g_pRaceWheelDescriptors552FBC=WHEELS,
            _g_pRaceModel7Descriptors552F70=SPECIAL, _g_pRaceShadowDescriptors552F20=SHADOWS,
            _g_pGameRacerStates=RACERS, _g_ActiveVehicleIndex=ACTIVE, _g_NumRacers=COUNT,
            _g_pVehicleConfigs=CONFIG, _g_pGamePlayers=PLAYERS, _g_TrackSplineCount=NODES,
            _g_pTrackRoadSequence=ROAD, _g_pActivePLC=PLC, _g_pActiveMSH=MSH,
            _g_raceObjectUpdateSuppression54F930=SUPPRESS, _g_raceParticleScratch=SCRATCH,
            _g_raceMovingFrames=FRAMES, _g_raceEffectFrames498118=0x498118)
for i, name in enumerate(('Range', 'Spread', 'Bias', 'FixedScale', 'VerticalRange', 'HalfRange',
                          'SmokeSpread', 'FlareRange', 'FlareBias', 'ProbabilityAge',
                          'ProbabilityBias', 'SmokeOffset', 'VelocityRange', 'VelocityBias',
                          'RiseRange', 'ConfigRange', 'AngleRange', 'HalfPi', 'Zero', 'FullTurn',
                          'PhaseScale', 'Pi', 'NegativePi', 'Separation')):
    DATA['_g_raceMoving'+name] = COEFF + 8*i


def doubles(*values):
    return struct.pack('<'+'d'*len(values), *values)


class Moving(OriginalImage):
    def __init__(self):
        super().__init__(ROOT, ENTRY, 3861,
                         '490a02f9cdaa2e1d7c69dd55b21e2ee96483965f15659766c3f0ec576d9481a7',
                         0x434190, 0x4341c5, 496,
                         '8aeab0935d55d348fbc49352f34a6b9586a6438478cb57de95eae8f35dc29f0e')
        assert self.image[0x3435c:0x34360] == words(self.call - 2)
        assert self.image[COEFF-BASE:COEFF-BASE+192] == doubles(
            100, 12, 6, 1024, 5, 50, 20, 300, 250, .0025, .8, 40, 2, 1, 4, 25, 359,
            1.5707963267949, 0, 6.2831853071796, .025, 3.1415926535898, -3.1415926535898, 120)
        self.runtime = locked_conversion(ROOT, self.image)

    def engine(self, code):
        vm = ReusableEmulator(BASE, self.image, [(HEAP, bytes(END-HEAP), UC_PROT_ALL)],
                              candidate_size=8192)
        if code:
            vm.uc.mem_write(CANDIDATE, code)
        add_scoped_code_hooks(vm.uc, {pc: self.boundary for pc in
                                      (RNG, FTOL+38, PUBLISH, SOUND, MOVE, HIDE, VOICE, EASE)})
        vm.uc.hook_add(UC_HOOK_INTR, self.interrupt)
        for low, high in ((BASE, BASE+len(self.image)), (HEAP, END)):
            vm.uc.hook_add(UC_HOOK_MEM_READ, self.access, 'read', begin=low, end=high-1)
            vm.uc.hook_add(UC_HOOK_MEM_WRITE, self.access, 'write', begin=low, end=high-1)
        return vm

    def interrupt(self, uc, number, data):
        assert number == 0
        self.divide = True
        uc.emu_stop()

    def access(self, uc, kind, addr, width, value, op):
        if op == 'read':
            if COEFF <= addr < COEFF+192:
                return
            value = int.from_bytes(uc.mem_read(addr, width), 'little')
        self.trace.append((op, addr, width, value))

    def boundary(self, uc, pc, size, data):
        sp = uc.reg_read(UC_X86_REG_ESP)
        if pc == FTOL+38:
            self.trace.append(('ftol', uc.reg_read(UC_X86_REG_EAX), uc.reg_read(UC_X86_REG_EDX)))
        elif pc == RNG:
            self.trace.append(('draw', read_word(uc, SEED)))
            self.draws += 1
        elif pc == SOUND:
            args = bytes(uc.mem_read(sp+4, 36))
            self.sounds.append(args)
            self.trace.append(('sound', args.hex()))
            for reg in (UC_X86_REG_EAX, UC_X86_REG_ECX, UC_X86_REG_EDX):
                uc.reg_write(reg, 0xdeadbeef)
            uc.reg_write(UC_X86_REG_ESP, sp+4)
            uc.reg_write(UC_X86_REG_EIP, read_word(uc, sp))
        elif pc == EASE:
            self.fractions.append(bytes(uc.mem_read(sp+4, 8)).hex())
            self.trace.append(('ease', self.fractions[-1]))
            if self.label == 'redirect':
                self.vm.write(RACERS, words(HEAP+STRIDE if len(self.fractions) == 1 else HEAP))
        else:
            arg = read_word(uc, sp+4)
            self.trace.append((pc, arg))
            if pc == PUBLISH:
                assert arg == SCRATCH
                self.packets.append(bytes(uc.mem_read(arg, 100)))
                self.trace.append(('packet', self.packets[-1].hex()))
                if self.label == 'overwrite':
                    self.vm.write(PART+4, words(*([1234]*7)))
            elif pc in (MOVE, HIDE):
                self.objects.append(arg)
                if self.label == 'switch' and len(self.objects) == 2:
                    self.vm.write(WHEELS, words(DESCS-128))

    def observe(self, vm, original, label, *, age=41, life=60, branch=0, seed=1, cw=0x37f,
                node=1, reverse=1, angle=1.25, yaw=-.875, suppress=0, model=7, active=0,
                visible=None, count=2, near=(0, 0, 0), flag=0, block=0, override=0, fill=0,
                saved=(41.3, -13.1, 999.125), coords=(-3100, 101, 5010)):
        vm.reset()
        uc = vm.uc
        self.vm, self.label, self.trace = vm, label, []
        self.packets, self.fractions, self.sounds, self.objects = [], [], [], []
        self.divide, self.draws = False, 0
        uc.reg_write(UC_X86_REG_FPCW, cw)
        for addr, val in ((RACERS, HEAP), (ACTIVE, active), (COUNT, count), (SEED, seed),
                          (LEADER, 0), (CONFIG, SETTINGS), (PLAYERS, PLAYER), (PLAYER+76, model),
                          (SUPPRESS, suppress), (CARS, DESCS-32), (WHEELS, DESCS+32-128),
                          (SHADOWS, DESCS+128), (SPECIAL, DESCS+160), (0x63c5b8, 1),
                          (0x63b5ec, CELLS), (ROAD, PAIRS), (NODES, 12), (PLC, PLACES),
                          (MSH, MESH-12), (0x50ed40, 0), (0x4ba7a4, 1), (FREQ, 44100),
                          (0x50ed4a, 23), (CAR+0x364, node), (CAR+0x528, block),
                          (CAR+0x604, override), (CAR+0x53c, 77)):
            vm.write(addr, words(val))
        vm.write(HEAP, doubles(*near))
        if flag:
            vm.write(HEAP+flag, words(1))
        vm.write(CAR, doubles(-99.75, 20.125, 718.875))
        vm.write(CAR+0xf8, doubles(-.5))
        vm.write(CAR+0x37c, doubles(yaw, *saved))
        for car in (CAR, HEAP):
            vm.write(car+0x298, words(1, 1))
        vm.write(CAR+0x99c, words(0x10017, 0x10018))
        vm.write(SCRATCH, bytes(range(100)))
        vm.write(POOL, (words(fill)+b'\xa5'*96)*200)
        vm.write(PART, words(3, *coords, 1, age, life, branch))
        if visible is None:
            visible = 127 if age == 0 else 0
        for i in range(7):
            obj = OBJECTS+i*64
            on = (visible >> i) & 1
            vm.write(DESCS+i*32, words(obj, i*256, -i, 0, 1, 2, 3, on))
            vm.write(obj+12, words(i*256))
            vm.write(CELLS+i*4, words(obj if on else 0))
        for i in range(-3, 12):
            section = -2 if i == 6 else reverse if i == 5 else 1
            vm.write(PAIRS+24*i, words(1)+doubles(angle)+words(section)+doubles(angle+1))
        vm.write(PLACES+20, words(0, 3, 0, -25500, 20, -25300))
        vm.write(MESH, words(3, 2, 1, 6, 3, 4, 9, 6, 7, 12, 9))
        vm.write(MESH+44, words(0x27ffff, 0, 1, 2))
        vm.write(MESH+88, words(0x280000, -1, -2, -3))
        part = PART
        if label == 'overflow':
            vm.write(MESH+8, words(*([0x7fffffff]*9)))
            vm.write(MESH+88, words(0, 2, 1, 2))
        if label == 'fault-vertex':
            vm.write(MESH+48, words((END-MESH-8)//12))
        if label == 'fallback-skip':
            vm.write(PAIRS-24, words(-2))
        if label == 'empty':
            vm.write(MESH+4, words(0))
        if label == 'rejected':
            vm.write(MESH+44, words(0xffff0000))
        if label == 'fault-part':
            part = END-28
        if label.startswith('fault-') and part == PART and label != 'fault-vertex':
            addr, offset = {'fault-road': (ROAD, 76), 'fault-z': (PLC, 40),
                            'fault-mesh': (MSH, 12), 'fault-car': (CARS, 60),
                            'fault-config': (CONFIG, 256), 'fault-next': (WHEELS, 188)}[label]
            vm.write(addr, words(END-offset))
        vm.write(STACK, words(STOP, part, 199, 0xabcdef))
        faults = execute_reusable(uc, ENTRY if original else CANDIDATE)
        fp = None
        if not faults and not self.divide:
            assert uc.reg_read(UC_X86_REG_EIP) == STOP and uc.reg_read(UC_X86_REG_ESP) == STACK+4
            assert uc.mem_read(STACK, 16) == words(STOP, part, 199, 0xabcdef)
            assert tuple(uc.reg_read(r) for r in PRESERVED) == VALUES
            assert not uc.reg_read(UC_X86_REG_EFLAGS) & 0x400
            fp = [uc.reg_read(UC_X86_REG_FPCW), uc.reg_read(UC_X86_REG_FPSW) & 0x383f,
                  uc.reg_read(UC_X86_REG_FPTAG)]
            assert fp[0] == cw and not fp[1] & 0x3800 and fp[2] == 0xffff
        if original:
            assert self.divide == (label in ('empty', 'rejected')), label
            assert bool(faults) == label.startswith('fault-'), (label, faults)
            if faults:
                assert len(faults) == 1 and faults[0][1] == END, (label, faults)
            elif not self.divide:
                assert uc.mem_read(PART+4, 12) == words(*coords)
                assert uc.mem_read(CAR+0x534, 12) == doubles(100)+words(0)
                assert len(self.fractions) in (0, 2) and len(set(self.fractions)) <= 1
                if age == 0:
                    assert uc.mem_read(CAR+0x37c, 32) == doubles(-.5, -99.75, 20.125, 718.875)
                    assert read_word(uc, FREQ) == 0
                    assert uc.mem_read(HEAP+active*STRIDE+0x298, 8) == words(0, 0)
                    assert read_word(uc, CAR+0x298) == 1-active
                    assert [p[:4] for p in self.packets[:16]] == [words(4)]+[words(5)]*15
                    assert self.sounds[0] == words(0, 2, 4, 0, 0xe000, 22000, 0)+struct.pack(
                        '<ff', int(coords[0]/1024), int(coords[2]/1024))
                if branch == 1 and life-age == 20:
                    assert self.sounds[-1] == words(0, 4, 3, 0, 0xe000, 0, 0)+struct.pack(
                        '<ff', -99, 718)
                    assert [p[:4] for p in self.packets[-10:]] == [words(11)]*10
                if label.startswith('expire'):
                    delayed = not flag and all(not abs(x-y) >= 120 for x, y in zip(near, saved))
                    delayed |= block != 0 and override != 1
                    assert read_word(uc, PART) == (3 if delayed else 0)
                    assert read_word(uc, PART+20) == (59 if delayed else 60)
        final = dict(faults=faults, divide=self.divide, fp=fp, seed=read_word(uc, SEED),
                     draws=self.draws, heap=digest(uc.mem_read(HEAP, END-HEAP)),
                     pool=digest(uc.mem_read(POOL, 20000)), voice=read_word(uc, FREQ),
                     scratch=uc.mem_read(SCRATCH, 100).hex(), fractions=self.fractions,
                     objects=self.objects, packets=len(self.packets))
        return dict(final=final, accesses=digest(repr(self.trace).encode()))

    def compare(self, variants):
        original = self.engine(None)
        engines = {k: self.engine(v) for k, v in variants.items()}
        cases = []
        for label, args in fixtures():
            ref = self.observe(original, True, label, **args)
            outcomes = {k: self.observe(vm, False, label, **args) for k, vm in engines.items()}
            cases.append(row(label, ref, outcomes))
        return cases


def fixtures():
    for age in (-2**31, -5, -1, *range(60)):
        for seed in (1, 5000, 15040):
            yield f'tick-{age}-{seed}', dict(age=age, seed=seed)
    for precision in (0, 2, 3):
        for rounding in range(4):
            cw = 0x7f | precision << 8 | rounding << 10
            for age in (0, 1, 20, 21, 40, 51, 59):
                yield f'precision-{cw}-{age}', dict(cw=cw, age=age, branch=1, seed=cw,
                                                     coords=(2**31-1, 2**31-10, -2**31))
    for node in (0, 9, 10, -3, -10, -2**31, 2**31-1):
        for angle in (0, 1.5707963267949, -9.5, 11, float('nan')):
            for yaw in (4.5, -3.1, float('nan')):
                yield f'road-{node}-{angle}-{yaw}', dict(node=node, angle=angle, yaw=yaw)
    for label in ('overflow', 'empty', 'rejected', 'redirect', 'fault-mesh', 'fault-z',
                  'fault-road', 'fault-part', 'fault-vertex'):
        yield label, dict()
    yield 'fallback', dict(node=-3, reverse=10000)
    yield 'fallback-skip', dict(node=-3, reverse=10000)
    yield 'skip', dict(node=-3, reverse=-2)
    for label in ('fault-config', 'fault-car', 'fault-next', 'switch', 'overwrite'):
        yield label, dict(age=0)
    for active in (0, 1):
        for mask in (0, 127, 53):
            for model in (6, 7):
                for suppress in (0, 1):
                    for age in (0, 59):
                        yield f'objects-{active}-{mask}-{model}-{suppress}-{age}', dict(
                            active=active, visible=mask, model=model, suppress=suppress, age=age)
    for fill in (0, 2, 9):
        yield f'both-{fill}', dict(age=0, life=20, branch=1, fill=fill)
    for n in range(1, 40):
        yield f'precision-offset-{n}', dict(age=20+n, saved=(1e16/n, -1e-99, -1e15*n),
                                            yaw=-n/10, angle=1e-100)
    for axis in range(3):
        for d in (-120, -119, 0, 119.999, 120, float('nan')):
            for flag in (0, 0x354, 0x358, 0x35c):
                saved = (104, 261, 306)
                near = list(saved)
                near[axis] += d
                yield f'expire-{axis}-{d}-{flag}', dict(age=59, saved=saved, near=near, flag=flag)
    for override in (0, 1, 2):
        yield f'expire-self-{override}', dict(age=59, saved=(104, 261, 306), block=1, override=override)
    yield 'scan-after-block', dict(age=59, saved=(104, 261, 306), near=(104, 261, 306), count=3)


if __name__ == '__main__':
    oracle = Moving()
    owner = 'decomp/src/race.c'
    run_contract_v2('race-moving-v1', owner, owner, '_Race_UpdateSceneryParticles',
                    Path(__file__).with_name('caller.c'), oracle,
                    {'negative': ('mean_y = MOVING_ADD(sum_y / count,250);', '250', '249')},
                    emulated_entry=CANDIDATE, data_targets=DATA, runtime=oracle.runtime, targets=CALLS)
