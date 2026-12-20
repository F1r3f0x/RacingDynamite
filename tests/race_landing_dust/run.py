"""Landing dust with the retail random stream, x87 conversions and publisher."""
import math
from pathlib import Path
import struct
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from unicorn import UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE, UC_PROT_ALL
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_EDX, UC_X86_REG_EFLAGS,
                               UC_X86_REG_EIP, UC_X86_REG_ESP, UC_X86_REG_FPCW,
                               UC_X86_REG_FPSW, UC_X86_REG_FPTAG)
from font_scan.contract import FTOL, locked_conversion
from port_harness_v2 import (ReusableEmulator, add_scoped_code_hooks, execute_reusable,
                             run_contract_v2)
from table_init.contract import (BASE, CANDIDATE, STACK, STOP, PRESERVED, VALUES,
                                 OriginalImage, digest, read_word, row, words)

ENTRY, RNG, PUBLISH = 0x4338d0, 0x446180, 0x434380
ACTIVE, RACERS, LEADER, SEED = 0x5285c0, 0x5daffc, 0x4949a4, 0x4bb08c
SCRATCH, POOL, FRAMES, COEFF = 0x639330, 0x5db040, 0x497ff8, 0x47a3c0
PLAYERS, WHEELS, SURFACES = 0x552ffc, 0x563da4, 0x497438
CARS, OTHER, END, STRIDE = 0x710000, 0x720000, 0x730000, 18508
ROSTER, GEOMETRY = 0x71e000, 0x71f000
OFFSET = 1.5707963267949
DATA = dict(_g_ActiveVehicleIndex=ACTIVE, _g_pGameRacerStates=RACERS,
            _g_pGamePlayers=PLAYERS, _g_pRaceWheelModelGeometry563DA4=WHEELS,
            _g_skidMaterialAudioData=SURFACES-120, _g_raceSmokeFrames=FRAMES,
            _g_raceParticleScratch=SCRATCH)
for i, name in enumerate(('AngleOffset', 'FixedScale', 'NoiseRange', 'NoiseBias', 'SizeRange')):
    DATA['_g_raceLanding' + name] = COEFF + 8*i


class LandingDust(OriginalImage):
    def __init__(self):
        super().__init__(ROOT, ENTRY, 1727,
                         '94838ed3b0e11a58d468e53a2cbd1fda2daea69656e53d97ca59952a2c14d3fa',
                         0x42bc20, 0x42bc65, 81,
                         'd33672defa9982f728dc98c27f56ff5ae48f973912b1aceb3557dadab49af565')
        self.runtime = locked_conversion(ROOT, self.image)
        assert self.image[COEFF-BASE:COEFF-BASE+40] == struct.pack('<5d', OFFSET, 1024, 2, 1, 50)

    def engine(self, code):
        vm = ReusableEmulator(BASE, self.image, [(CARS, bytes(END-CARS), UC_PROT_ALL)])
        if code:
            vm.uc.mem_write(CANDIDATE, code)
        add_scoped_code_hooks(vm.uc, {RNG: self.on_call, PUBLISH: self.on_call, FTOL+38: self.on_call})
        for first, last in ((BASE, BASE + len(self.image)), (CARS, END)):
            vm.uc.hook_add(UC_HOOK_MEM_READ, self.access, 'read', begin=first, end=last-1)
            vm.uc.hook_add(UC_HOOK_MEM_WRITE, self.access, 'write', begin=first, end=last-1)
        return vm

    def on_call(self, uc, pc, size, data):
        if pc == RNG:
            self.trace.append(('rng', read_word(uc, SEED)))
            self.draws += 1
            if self.draws == 1 and self.label == 'swap':
                self.vm.write(ACTIVE, words(2))
                self.vm.write(RACERS, words(OTHER))
                self.vm.write(PLAYERS, words(ROSTER+512))
                self.vm.write(WHEELS, words(GEOMETRY+512))
            if self.draws == 9 and self.label == 'late-fault':
                self.vm.write(WHEELS, words(END-56))
        elif pc == PUBLISH:
            packet = read_word(uc, uc.reg_read(UC_X86_REG_ESP)+4)
            assert packet == SCRATCH
            self.packets.append(bytes(uc.mem_read(packet, 100)))
            self.trace.append(('publish', packet, self.packets[-1].hex()))
        else:
            self.trace.append(('ftol', uc.reg_read(UC_X86_REG_EAX), uc.reg_read(UC_X86_REG_EDX)))

    def access(self, uc, kind, address, width, value, op):
        if op == 'read':
            value = int.from_bytes(uc.mem_read(address, width), 'little')
        self.trace.append((op, address, width, value))

    def observe(self, vm, original, label, *, surface=1, fallback=0, landing=1, active=1,
                model=1, radius=3, angle=-OFFSET, seed=1, cw=0x37f, fill=0,
                coords=(10.25, -3.5, -12.5, 8.25), y=-2.125, count=4):
        vm.reset()
        uc = vm.uc
        self.vm, self.label, self.trace, self.packets, self.draws = vm, label, [], [], 0
        vm.write(STACK, words(STOP))
        uc.reg_write(UC_X86_REG_FPCW, cw)
        vm.write(ACTIVE, words(active))
        vm.write(RACERS, words(END-0x278-STRIDE if label == 'bad-car' else CARS))
        vm.write(LEADER, words(0))
        vm.write(PLAYERS, words(END-76 if label == 'bad-player' else ROSTER))
        vm.write(WHEELS, words(END-56 if label == 'bad-wheel' else GEOMETRY))
        vm.write(ROSTER+76, words(model))
        vm.write(GEOMETRY+56, words(radius))
        vm.write(ROSTER+512+152, words(3))
        vm.write(GEOMETRY+512+152, words(-7))
        vm.write(SEED, words(seed))
        vm.write(SCRATCH, bytes(range(100)))
        vm.write(POOL, (words(fill) + b'\xa5'*96)*200)
        racer = CARS + STRIDE
        vm.write(racer + 0x278, words(landing))
        vm.write(racer + 0x158, words(surface, fallback))
        for car, centers, height, heading in ((racer, coords, y, angle),
                                               (OTHER+2*STRIDE, (5, 6, 7, 8), 9, -OFFSET)):
            vm.write(car + 0x68, struct.pack('<dd', *centers[:2]))
            vm.write(car + 0x48, struct.pack('<dd', *centers[2:]))
            vm.write(car + 8, struct.pack('<d', height))
            vm.write(car + 0xf8, struct.pack('<d', heading))
        faults = execute_reusable(uc, ENTRY if original else CANDIDATE)
        fp = None
        if not faults:
            assert uc.reg_read(UC_X86_REG_EIP) == STOP and uc.reg_read(UC_X86_REG_ESP) == STACK+4
            assert read_word(uc, STACK) == STOP
            assert tuple(uc.reg_read(r) for r in PRESERVED) == VALUES
            assert not uc.reg_read(UC_X86_REG_EFLAGS) & 0x400
            fp = [uc.reg_read(UC_X86_REG_FPCW), uc.reg_read(UC_X86_REG_FPSW) & 0x383f,
                  uc.reg_read(UC_X86_REG_FPTAG)]
            assert fp[0] == cw and not fp[1] & 0x3800 and fp[2] == 0xffff
        scratch = bytes(uc.mem_read(SCRATCH, 100))
        if original:
            assert len(self.packets) == count and self.draws == 4*count, label
            if label.startswith('bad-') or label == 'late-fault':
                assert len(faults) == 1 and faults[0][1] == END
            else:
                assert not faults, (label, faults)
            assert scratch == (self.packets[-1] if count else bytes(range(100)))
            for i, packet in enumerate(self.packets):
                draws = []
                for _ in range(4):
                    seed = (214013*seed + 2531011) & 0xffffffff
                    draws.append((seed >> 16) & 16383)
                vx, vz, size, growth = draws
                assert packet[:4] == words(1)
                assert packet[16:] == words(int(vx/8-1024), -1024, int(vz/8-1024), 1024, 0,
                                            4, 0, 204, 51200+size*50//16, 2048+growth//8,
                                            FRAMES, *([0]*7), 40) + bytes(range(92, 100))
                if label == 'swap' and i:
                    assert packet[4:16] == words((12, 0, 14)[i-1]*1024, 9216, (6 if i == 1 else 8)*1024)
                if label in ('primary-1', 'replace', 'reject', 'far'):
                    assert (uc.mem_read(POOL+100*i, 100) == packet) == (label in ('primary-1', 'replace'))
            assert read_word(uc, SEED) == seed
        return dict(final=dict(faults=faults, fp=fp, seed=read_word(uc, SEED),
                               scratch=scratch.hex(), pool=digest(uc.mem_read(POOL-32, 20064)),
                               cars=digest(uc.mem_read(CARS, END-CARS))), accesses=self.trace)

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
    for tag in range(40):
        count = 4 if tag in (1, 3, 4, 11, 13, 14, 21, 23, 24) else 0
        yield f'primary-{tag}', dict(surface=tag, fallback=1, count=count)
        yield f'fallback-{tag}', dict(surface=40, fallback=tag, count=count)
    yield 'both-invalid', dict(surface=-1, fallback=40, count=0)
    yield 'negative-primary', dict(surface=-2**31, fallback=24)
    for flag in (-1, 0, 2, 2**31-1):
        yield f'flag-{flag}', dict(landing=flag, count=0)
    yield 'wrapped', dict(active=0x40000001, model=0x10000001)
    yield 'swap', dict()
    yield 'replace', dict(fill=2)
    yield 'reject', dict(fill=9)
    yield 'far', dict(coords=(3503, 0, -3503, 0))
    for field in ('car', 'player', 'wheel'):
        yield 'bad-' + field, dict(count=0)
    yield 'late-fault', dict(count=3)
    for precision in (0, 2, 3):
        for rounding in range(4):
            cw = 0x7f | precision << 8 | rounding << 10
            for i, (angle, radius) in enumerate(((0, -19), (-0.72, 11), (2.5, -2**31),
                                                  (math.nan, 0), (math.inf, 2**31-1))):
                yield f'angle-{cw}-{i}', dict(angle=angle, radius=radius, cw=cw, seed=cw*i)
            yield f'edge-{cw}', dict(angle=3*2**-55, radius=1, cw=cw,
                                    coords=(1+2**-48, -2, -1-2**-48, 2))
            yield f'overflow-{cw}', dict(angle=0.3, cw=cw, y=math.nan,
                                        coords=(2**31, -2**32, math.inf, -math.inf))


if __name__ == '__main__':
    oracle = LandingDust()
    owner = 'decomp/src/race.c'
    run_contract_v2('race-landing-dust-v1', owner, owner, '_Race_DispatchVehicleEffects',
                    Path(__file__).with_name('caller.c'), oracle,
                    {'negative': ('center = (const volatile double *)(racer + (puff < 2', '2', '3')},
                    emulated_entry=CANDIDATE, data_targets=DATA, runtime=oracle.runtime,
                    targets={'__ftol': FTOL, '_Random_GetUnitFloat': RNG, '_Race_PublishSceneryParticle': PUBLISH})
