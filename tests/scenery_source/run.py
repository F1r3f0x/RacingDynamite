"""Scenery sources with the original RNG, publisher and locked FTOL."""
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

ENTRY, RNG, PUBLISH = 0x42b5d0, 0x446180, 0x434380
RACERS, LEADER, SEED = 0x5daffc, 0x4949a4, 0x4bb08c
SCRATCH, POOL, FRAMES, COEFF = 0x639330, 0x5db040, 0x497ff8, 0x479fd8
COUNT, SOURCE, OBJECTS = 0x552f78, 0x525e6c, 0x54f908
ROWS, OTHER, DESCS, CAR, END = 0x710000, 0x711000, 0x712000, 0x714000, 0x715000
DATA = dict(_g_raceWeatherParticleCount552F78=COUNT, _g_raceSceneryParticleSources=SOURCE,
            _g_posAnimatedDescriptors=OBJECTS, _g_raceSmokeFrames=FRAMES, _g_raceParticleScratch=SCRATCH)
for i, name in enumerate(('One', 'SmokeSpread', 'SmokeBias', 'Half', 'Fixed', 'Growth',
                          'Chance', 'SparkSpread', 'SparkBias', 'VelocitySpread', 'Five',
                          'RotationSpread', 'RotationBias', 'BurstBias', 'Two', 'Zero')):
    DATA['_g_raceScenery' + name] = COEFF + 8*i
CALLS = {'__ftol': FTOL, '_Random_GetUnitFloat': RNG, '_Race_PublishSceneryParticle': PUBLISH}


class Scenery(OriginalImage):
    def __init__(self):
        super().__init__(ROOT, ENTRY, 1612,
                         '3e7501c0cf04195e68bf4c40d751e00ae4d3a188977d1645036820f4aa4b78e7',
                         0x434190, 0x4342c2, 496,
                         '8aeab0935d55d348fbc49352f34a6b9586a6438478cb57de95eae8f35dc29f0e')
        self.runtime = locked_conversion(ROOT, self.image)
        assert self.image[COEFF-BASE:COEFF-BASE+128] == struct.pack(
            '<16d', 1, 150, 75, .5, 1024, 3, 10, 100, 50, 20, 5, 7, 4, 25, 2, 0)

    def engine(self, code):
        vm = ReusableEmulator(BASE, self.image, [(ROWS, bytes(END-ROWS), UC_PROT_ALL)])
        if code:
            vm.uc.mem_write(CANDIDATE, code)
        add_scoped_code_hooks(vm.uc, {RNG: self.on_call, PUBLISH: self.on_call, FTOL+38: self.on_call})
        for first, last in ((BASE, BASE + len(self.image)), (ROWS, END)):
            vm.uc.hook_add(UC_HOOK_MEM_READ, self.access, 'read', begin=first, end=last-1)
            vm.uc.hook_add(UC_HOOK_MEM_WRITE, self.access, 'write', begin=first, end=last-1)
        return vm

    def access(self, uc, kind, addr, size, value, op):
        if op == 'read':
            if COEFF <= addr < COEFF+128:
                return  # immutable binary64 operands, checked above
            value = int.from_bytes(uc.mem_read(addr, size), 'little')
        self.trace.append((op, addr, size, value))

    def on_call(self, uc, pc, size, data):
        write = self.vm.write
        label = self.label
        if pc == RNG:
            self.draws += 1
            self.trace.append(('rng', read_word(uc, SEED)))
            if self.draws == 1 and label == 'hold':
                write(ROWS+8, words(0))
            if label.startswith('move') and self.draws <= 5:
                write(OBJECTS, words(DESCS+64*self.draws))
        elif pc == PUBLISH:
            assert read_word(uc, uc.reg_read(UC_X86_REG_ESP)+4) == SCRATCH
            self.packets.append(bytes(uc.mem_read(SCRATCH, 100)))
            self.trace.append(('publish', self.packets[-1].hex()))
            if label == 'redirect':
                write(SOURCE, words(OTHER))
            if label in ('shrink', 'grow'):
                write(COUNT, words(1 if label == 'shrink' else 2))
        else:
            self.trace.append(('ftol', uc.reg_read(UC_X86_REG_EAX), uc.reg_read(UC_X86_REG_EDX)))

    def observe(self, vm, original, label, *, kind=302, timer=2, phase=0, seed=1,
                cw=0x37f, index=1, count=1, fill=0, coords=(-10, 7, 20)):
        vm.reset()
        uc = vm.uc
        self.vm, self.label, self.trace, self.packets, self.draws = vm, label, [], [], 0
        vm.write(STACK, words(STOP, 0xbadf00d))
        uc.reg_write(UC_X86_REG_FPCW, cw)
        for addr, value in ((COUNT, count), (SOURCE, ROWS), (OBJECTS, DESCS),
                            (LEADER, 0), (RACERS, CAR), (SEED, seed)):
            vm.write(addr, words(value))
        vm.write(ROWS, words(index, kind, timer, phase, 1, 305, 50, 2))
        vm.write(OTHER, words(1, 305, 9, 2))
        vm.write(DESCS+36, words(*coords))
        for i in range(1, 6):
            vm.write(DESCS+36+64*i, words(40*i, 50*i, 60*i))
        vm.write(SCRATCH, bytes(range(100)))
        vm.write(POOL, (words(fill) + b'\xa5'*96)*200)
        if label.startswith('bad-row'):
            length = int(label.split('-')[-1])
            vm.write(SOURCE, words(END-length))
            if length:
                vm.write(END-length, words(index, kind)[:length])
        if label.startswith('bad-desc'):
            vm.write(OBJECTS, words(END-32-int(label.split('-')[-1])))
        faults = execute_reusable(uc, ENTRY if original else CANDIDATE)
        fp = None
        if not faults:
            assert uc.reg_read(UC_X86_REG_EIP) == STOP and uc.reg_read(UC_X86_REG_ESP) == STACK+4
            assert uc.mem_read(STACK, 8) == words(STOP, 0xbadf00d)
            assert tuple(uc.reg_read(r) for r in PRESERVED) == VALUES
            assert not uc.reg_read(UC_X86_REG_EFLAGS) & 0x400
            fp = [uc.reg_read(UC_X86_REG_FPCW), uc.reg_read(UC_X86_REG_FPSW) & 0x383f,
                  uc.reg_read(UC_X86_REG_FPTAG)]
            assert fp[0] == cw and not fp[1] & 0x3800 and fp[2] == 0xffff
        scratch = bytes(uc.mem_read(SCRATCH, 100))
        if original:
            if label.startswith('bad-') or label.endswith('-fault'):
                assert len(faults) == 1 and faults[0][1] == END + (4 if label == 'bad-row-0' else 0), (label, faults)
            else:
                assert not faults, (label, faults)
            assert scratch == (self.packets[-1] if self.packets else bytes(range(100)))
            tail = bytes(range(80, 100))
            for packet in self.packets:
                if packet[:4] == words(5):
                    assert packet[80:] == tail and packet[32:36] == words(-460)
                else:
                    assert packet[:4] == words(1) and packet[92:] == bytes(range(92, 100))
                    assert packet[60:88] == bytes(28)
                    if packet[44:48] == words(399):
                        assert packet[20:24] == words(10240) and packet[56:60] == words(FRAMES+144)
                    else:
                        assert packet[44:48] == words(271) and packet[56:60] == words(FRAMES)
                    tail = packet[80:]
            if label == 'hold':
                assert [p[0] for p in self.packets] == [5]
            if label == 'redirect':
                assert read_word(uc, OTHER+8) == 1 and read_word(uc, OTHER+12) == 3
            if label == 'native':
                assert self.draws == 24 and [p[0] for p in self.packets] == [1, 5, 1]
            if label.startswith('phase'):
                assert self.draws == (0 if phase <= 0 else 2 if phase & 1 else 7)
        return dict(final=dict(faults=faults, fp=fp, seed=read_word(uc, SEED),
                               scratch=scratch.hex(), pool=digest(uc.mem_read(POOL-32, 20064)),
                               rows=digest(uc.mem_read(ROWS, END-ROWS))), accesses=self.trace)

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
    for kind in (-1, 301, 303, 304, 306, 2**31-1):
        yield f'ignore-{kind}', dict(kind=kind)
    for seed in (1, 14, 219, 15040, 0xffffffff):
        for timer in (-2**31, -1, 0, 1, 2, 2**31-1):
            yield f'smoke-{seed}-{timer}', dict(seed=seed, timer=timer)
    for phase in (-1, *range(18), 2**31-1):
        yield f'phase-{phase}', dict(kind=305, phase=phase)
    for timer in (39, 40, 41, 2**31-1):
        yield f'start-{timer}', dict(kind=305, timer=timer)
    for count in (-1, 0):
        yield f'empty-{count}', dict(count=count)
    for length in (0, 4, 8):
        yield f'bad-row-{length}', dict()
    for kind in (302, 305):
        args = dict(kind=kind, phase=2, seed=219)
        for offset in (4, 8, 12):
            yield f'bad-desc-{kind}-{offset}', args
        for precision in (0, 2, 3):
            for rounding in range(4):
                cw = 0x7f | precision << 8 | rounding << 10
                yield f'edge-{kind}-{cw}', dict(args, cw=cw, coords=(-2**31, 2**31-1, -2097152))
        yield f'move-{kind}', args
    yield 'move-spark', dict(timer=0, seed=219)
    yield 'native', dict(count=2, seed=219)
    yield 'wrapped', dict(index=0x40000001)
    yield 'full', dict(fill=9, seed=219)
    yield 'far', dict(coords=(3500, 0, 1))
    yield 'shrink', dict(count=2)
    for label in ('grow', 'redirect', 'hold'):
        yield label, dict()


if __name__ == '__main__':
    oracle = Scenery()
    owner = 'decomp/src/race.c'
    run_contract_v2('scenery-source-v1', owner, owner, '_Race_UpdateSceneryParticles',
                    Path(__file__).with_name('caller.c'), oracle,
                    {'negative': ('g_raceParticleScratch.field_2c = 399;', '399', '398')},
                    emulated_entry=CANDIDATE, data_targets=DATA, runtime=oracle.runtime, targets=CALLS)
