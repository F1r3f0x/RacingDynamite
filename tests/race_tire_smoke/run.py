"""Observe the tire-smoke producer with retail RNG, conversions and publisher."""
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

ENTRY, RNG, PUBLISH = 0x433f90, 0x446180, 0x434380
ACTIVE, RACERS, LEADER, SEED = 0x5285c0, 0x5daffc, 0x4949a4, 0x4bb08c
SCRATCH, POOL, FRAMES, COEFF = 0x639330, 0x5db040, 0x497ff8, 0x47a3e8
CARS, OTHER, END, STRIDE = 0x710000, 0x720000, 0x730000, 18508
DATA = dict(_g_ActiveVehicleIndex=ACTIVE, _g_pGameRacerStates=RACERS,
            _g_raceParticleScratch=SCRATCH, _g_raceSmokeFrames=FRAMES)
for i, name in enumerate(('MinimumSpeed', 'ProbabilityScale', 'RandomRange', 'FixedScale',
                          'VerticalRange', 'VerticalBias', 'SizeRange', 'GrowthRange', 'GrowthScale')):
    DATA['_g_raceSmoke' + name] = COEFF + 8*i


class TireSmoke(OriginalImage):
    def __init__(self):
        super().__init__(ROOT, ENTRY, 509,
                         '7bdf5aabd900f30b82ffc64f4da11826c843fcaa999cf4aee23c726edbe43c16',
                         0x42bc20, 0x42bc6a, 81,
                         'd33672defa9982f728dc98c27f56ff5ae48f973912b1aceb3557dadab49af565')
        self.runtime = locked_conversion(ROOT, self.image)
        assert self.image[COEFF-BASE:COEFF-BASE+72] == struct.pack(
            '<9d', 20, .001, 70, 1024, .5, 1, 150, 2, .125)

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
            if self.draws == 1 and self.redirect:
                self.vm.write(ACTIVE, words(2))
                self.vm.write(RACERS, words(OTHER if self.redirect == 'swap' else END))
        elif pc == PUBLISH:
            packet = read_word(uc, uc.reg_read(UC_X86_REG_ESP) + 4)
            assert packet == SCRATCH
            self.trace.append(('publish', packet, digest(uc.mem_read(packet, 100))))
        else:
            self.trace.append(('ftol', uc.reg_read(UC_X86_REG_EAX), uc.reg_read(UC_X86_REG_EDX)))

    def access(self, uc, kind, address, width, value, op):
        if op == 'read':
            if address == CARS + STRIDE + 0x118 and self.speeds:
                self.vm.write(address, struct.pack('<d', self.speeds.pop(0)))
            value = int.from_bytes(uc.mem_read(address, width), 'little')
        self.trace.append((op, address, width, value))

    def observe(self, vm, original, label, *, surface=4, fallback=0, speed=300, blocker=0,
                seed=1, cw=0x37f, df=0, redirect=None, speeds=(), fill=0, active=1,
                coords=(-2.5, 1.25, 3.125), expected=4):
        vm.reset()
        uc = vm.uc
        self.vm, self.trace, self.draws = vm, [], 0
        self.redirect, self.speeds = redirect, list(speeds)
        vm.write(STACK, words(STOP))
        uc.reg_write(UC_X86_REG_FPCW, cw)
        uc.reg_write(UC_X86_REG_EFLAGS, 0x202 | df)
        vm.write(ACTIVE, words(active))
        vm.write(RACERS, words(CARS))
        vm.write(LEADER, words(0))
        vm.write(SEED, words(seed))
        vm.write(SCRATCH, bytes(range(100)))
        vm.write(POOL, (words(fill) + b'\xa5'*96)*200)
        racer = CARS + STRIDE
        vm.write(racer + 0x158, words(surface, fallback))
        vm.write(racer + 0x118, struct.pack('<d', speed))
        vm.write(racer + 0x270, words(blocker))
        for base, (x, y, z) in ((racer, coords), (OTHER + 2*STRIDE, (8.75, -7, 123))):
            vm.write(base + 0x48, struct.pack('<dd', x, z))
            vm.write(base + 8, struct.pack('<d', y))
        faults = execute_reusable(uc, ENTRY if original else CANDIDATE)
        if not faults:
            assert uc.reg_read(UC_X86_REG_EIP) == STOP and uc.reg_read(UC_X86_REG_ESP) == STACK+4
            assert read_word(uc, STACK) == STOP
            assert tuple(uc.reg_read(r) for r in PRESERVED) == VALUES
            assert uc.reg_read(UC_X86_REG_EFLAGS) & 0x400 == df
        scratch = bytes(uc.mem_read(SCRATCH, 100))
        if original:
            assert self.draws == expected, (label, self.draws)
            assert len(faults) == int(redirect == 'fault' or active == -1)
            if redirect == 'fault':
                assert scratch == words(1) + bytes(range(4, 100))
            elif self.draws < 4:
                assert scratch == bytes(range(100))
            else:
                assert self.draws == 4 and scratch[92:] == bytes(range(92, 100))
                assert read_word(uc, SCRATCH+56) == FRAMES
                assert [a for op, a, *_ in self.trace if op == 'publish'] == [SCRATCH]
                if redirect == 'swap':
                    assert scratch[4:16] == words(8960, -7168, 125952)
                if label in ('replace', 'reject', 'far'):
                    assert (uc.mem_read(POOL, 100) == scratch) == (label == 'replace')
        fp = [uc.reg_read(UC_X86_REG_FPCW), uc.reg_read(UC_X86_REG_FPSW) & 0x383f,
              uc.reg_read(UC_X86_REG_FPTAG)]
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


def seed_for(draw):
    # Invert one step of the game's CRT recurrence for a chosen 14-bit draw.
    return ((draw << 16) - 2531011) * pow(214013, -1, 2**32) % 2**32


def fixtures():
    for tag in range(40):
        expected = 4 if tag in (4, 14, 24) else 0
        yield f'primary-{tag}', dict(surface=tag, fallback=24, expected=expected)
        yield f'fallback-{tag}', dict(surface=40, fallback=tag, expected=expected)
    yield 'both-invalid', dict(surface=-1, fallback=40, expected=0)
    yield 'negative-primary', dict(surface=-2**31, fallback=24, df=0x400)
    yield 'blocked', dict(blocker=-1, expected=0)
    yield 'wrapped-selector', dict(active=0x40000001)
    yield 'missing-racer', dict(active=-1, expected=0)
    yield 'reload', dict(redirect='swap')
    yield 'partial', dict(redirect='fault', expected=1)
    yield 'changed-speed', dict(speeds=(300, 21, 21), seed=seed_for(8192), expected=1)
    yield 'mixed-speed', dict(speeds=(21, 300, 21), seed=seed_for(1024))
    yield 'unordered-product', dict(speeds=(21, math.nan, 21))
    yield 'replace', dict(fill=2)
    yield 'reject', dict(fill=9)
    yield 'far', dict(coords=(3500, 1, 0))
    for i, speed in enumerate((-math.inf, -300, 0, 19.99, 20, math.nan)):
        yield f'speed-{i}', dict(speed=speed, expected=0)
    yield 'just-above', dict(speed=math.nextafter(20, math.inf), seed=seed_for(0))
    yield 'infinite', dict(speed=math.inf, seed=seed_for(16383))
    # At 175 the binary64 probability and 70 * 7168 / 16384 both equal 30.625.
    for draw in (7167, 7168, 7169):
        yield f'threshold-{draw}', dict(speed=175, seed=seed_for(draw), expected=4 if draw < 7168 else 1)
    for precision in (0, 2, 3):
        for rounding in range(4):
            cw = 0x7f | precision << 8 | rounding << 10
            yield f'rounded-{cw}', dict(cw=cw, speed=175, seed=seed_for(7168), expected=4 if rounding == 2 else 1)
            for i, coords in enumerate(((1.99999, -3.99999, -0.0009), (2**21, -2**53, 2**54),
                                        (math.nan, math.inf, -math.inf))):
                yield f'position-{cw}-{i}', dict(surface=24, coords=coords, cw=cw, seed=seed_for(16383))


if __name__ == '__main__':
    oracle = TireSmoke()
    owner = 'decomp/src/race.c'
    run_contract_v2('race-tire-smoke-v1', owner, owner, '_Race_DispatchVehicleEffects',
                    Path(__file__).with_name('caller.c'), oracle,
                    {'negative': ('if (surface != 4 && surface != 14 && surface != 24)', '24', '25')},
                    emulated_entry=CANDIDATE, data_targets=DATA, runtime=oracle.runtime,
                    targets={'__ftol': FTOL, '_Random_GetUnitFloat': RNG, '_Race_PublishSceneryParticle': PUBLISH})
