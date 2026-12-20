"""Environmental emitters with the original RNG, publisher and locked FTOL."""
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

ENTRY, RNG, PUBLISH = 0x42acb0, 0x446180, 0x434380
RACERS, LEADER, SEED = 0x5daffc, 0x4949a4, 0x4bb08c
SCRATCH, POOL, FRAMES, COEFF = 0x639330, 0x5db040, 0x497ff8, 0x479f68
COUNT, SOURCE, OBJECTS, POS = 0x563d78, 0x563c68, 0x54f908, 0x553064
PRIMARY, SECONDARY, MODE = 0x563be0, 0x553084, 0x527f6c
ROWS, OTHER, DESCS, FLAGS, CAR, END = 0x710000, 0x711000, 0x712000, 0x713000, 0x714000, 0x715000
DATA = dict(_g_raceEnvironmentalCount563D78=COUNT, _g_raceEnvironmentalSources=SOURCE,
            _g_posAnimatedDescriptors=OBJECTS, _g_raceTrackPositions553064=POS,
            _g_raceSetting563BE0=PRIMARY, _g_raceSetting553084=SECONDARY, _g_gameMode527F6C=MODE,
            _g_raceSmokeFrames=FRAMES, _g_raceParticleScratch=SCRATCH)
for i, name in enumerate(('GateRange', 'GateBase', 'JitterRange', 'JitterBias', 'SizeRange',
                          'Half', 'Fixed', 'One', 'SpurRange', 'SpurBias', 'DropRange',
                          'WideRange', 'SlowRange', 'DropBias')):
    DATA['_g_raceEnv' + name] = COEFF + 8*i
CALLS = {'__ftol': FTOL, '_Random_GetUnitFloat': RNG, '_Race_PublishSceneryParticle': PUBLISH}


class Environment(OriginalImage):
    def __init__(self):
        super().__init__(ROOT, ENTRY, 2322,
                         '2118eee77155f054ba67efc82717cf8fc7ea0d74ee22fdeb8c5647d2451731d2',
                         0x434190, 0x4342b4, 496,
                         '8aeab0935d55d348fbc49352f34a6b9586a6438478cb57de95eae8f35dc29f0e')
        self.runtime = locked_conversion(ROOT, self.image)
        assert self.image[COEFF-BASE:COEFF-BASE+112] == struct.pack(
            '<14d', 3, 2, 100, 250, 150, .5, 1024, 1, 4, 9, 10, 40, 15, 75)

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
            if COEFF <= addr < COEFF+112:
                return  # immutable binary64 operands, checked above
            value = int.from_bytes(uc.mem_read(addr, size), 'little')
        self.trace.append((op, addr, size, value))

    def on_call(self, uc, pc, size, data):
        write = self.vm.write
        label = self.label
        if pc == RNG:
            self.draws += 1
            self.trace.append(('rng', read_word(uc, SEED)))
            if label.startswith('jitter'):
                if self.draws == 1:
                    write(ROWS+4, words(-46))
                elif self.draws == 3:
                    write(OBJECTS, words(DESCS+64))
                elif self.draws == 4:
                    write(OBJECTS, words(END-44 if label == 'jitter-fault' else DESCS+128))
                    if label == 'jitter-one':
                        write(ROWS+4, words(1))
            if self.draws == 1 and label in ('redirect', 'hold', 'timer-fault'):
                write(SOURCE, words(END-8 if label == 'timer-fault' else OTHER))
            if self.draws == 1 and label.startswith('stale'):
                write(ROWS+4, words(42))
            if self.draws == 7 and label == 'retain':
                write(ROWS+16, words(42))
        elif pc == PUBLISH:
            assert read_word(uc, uc.reg_read(UC_X86_REG_ESP)+4) == SCRATCH
            self.packets.append(bytes(uc.mem_read(SCRATCH, 100)))
            self.trace.append(('publish', self.packets[-1].hex()))
            if label == 'reset':
                write(SOURCE, words(OTHER))
            if label == 'reset-fault':
                write(SOURCE, words(END-8))
            if label in ('shrink', 'grow'):
                write(COUNT, words(1 if label == 'shrink' else 2))
        else:
            self.trace.append(('ftol', uc.reg_read(UC_X86_REG_EAX), uc.reg_read(UC_X86_REG_EDX)))

    def observe(self, vm, original, label, *, kind=0, timer=31, seed=1, cw=0x37f,
                primary=1, secondary=1, mode=0, flag=-1, index=1, count=1, fill=0,
                coords=(-10, 7, 20), canary=0xabababab, second=8):
        vm.reset()
        uc = vm.uc
        self.vm, self.label, self.trace, self.packets, self.draws = vm, label, [], [], 0
        vm.write(STACK-128, words(*([canary]*32), STOP, 0xbadf00d))
        if label.startswith('stale'):
            vm.write(STACK-128, words(*range(29), canary, 0x12345678, 0x98765432))
        uc.reg_write(UC_X86_REG_FPCW, cw)
        for addr, value in ((PRIMARY, primary), (SECONDARY, secondary), (MODE, mode),
                            (COUNT, count), (SOURCE, ROWS), (OBJECTS, DESCS), (POS, FLAGS),
                            (LEADER, 0), (RACERS, CAR), (SEED, seed), (FLAGS+4, flag)):
            vm.write(addr, words(value))
        vm.write(ROWS, words(index, kind, timer, 1, second, 31))
        vm.write(OTHER, words(0, 1, 0 if label == 'hold' else 40))
        vm.write(DESCS+36, words(*coords))
        vm.write(DESCS+100, words(40, 50, 60))
        vm.write(DESCS+164, words(70, 80, 90))
        vm.write(SCRATCH, bytes(range(100)))
        vm.write(POOL, (words(fill) + b'\xa5'*96)*200)
        if label.startswith('bad-row'):
            length = int(label.split('-')[-1])
            vm.write(SOURCE, words(END-length))
            if length:
                vm.write(END-length, words(index, kind)[:length])
        if label.startswith('bad-desc'):
            vm.write(OBJECTS, words(END-32-int(label.split('-')[-1])))
        if label == 'bad-pos':
            vm.write(POS, words(END-4))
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
                assert len(faults) == 1 and faults[0][1] == END, (label, faults)
            else:
                assert not faults, (label, faults)
            assert scratch == (self.packets[-1] if self.packets else bytes(range(100)))
            for packet in self.packets:
                assert packet[:4] == words(1) and packet[92:] == bytes(range(92, 100))
                assert packet[60:88] == bytes(28)
            draws = []
            for _ in range(self.draws):
                seed = (214013*seed + 2531011) & 0xffffffff
                draws.append(((seed >> 16) & 16383) / 16384)
            assert read_word(uc, SEED) == seed
            timer_now = read_word(uc, ROWS+8)
            if label.startswith('gate'):
                enabled = ((kind in (0, 1) and primary == 1) or
                           (kind in (6, -46) and primary == secondary == 1) or
                           (kind == 3 and (mode != 2 or flag == -1)) or kind in (8, 9))
                ticks = (timer + enabled) & 0xffffffff
                span, base = {3: (4, 3), 8: (10, 10), 9: (15, 15)}.get(kind, (3, 2))
                emit = enabled and ticks < 2**31 and ticks > draws[0]*span + base
                assert timer_now == (0 if emit else ticks)
                assert self.draws == enabled + emit*(6 if kind in (8, 9) else 5)
                assert len(self.packets) == emit
            if label.startswith('stale') or label in ('retain', 'redirect', 'jitter', 'jitter-one'):
                expected = canary+4 if label.startswith('stale') else 4 if label == 'jitter' else 5
                assert scratch[36:40] == words(expected)
            if label in ('jitter', 'jitter-one'):
                assert self.draws == 9
                assert scratch[4:16] == words(*(int(d*100 + b) << 10 for d, b in
                                               zip(draws[1:4], (240, -100, 340))))
            if label in ('redirect', 'reset', 'hold'):
                assert timer_now == timer+1 and read_word(uc, OTHER+8) == 0
                assert len(self.packets) == (label != 'hold')
            if label in ('grow', 'shrink'):
                assert len(self.packets) == (2 if label == 'grow' else 1)
            if label in ('far', 'full', 'replace'):
                assert timer_now == 0 and (uc.mem_read(POOL, 100) == scratch) == (label == 'replace')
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
    for kind in (-46, 0, 1, 3, 6, 8, 9):
        for seed in (1, 15040, 0x12345678):
            for timer in (-2**31, -1, *range(32), 2**31-1):
                yield f'gate-{kind}-{seed}-{timer}', dict(kind=kind, seed=seed, timer=timer)
        for primary in (-1, 0, 1, 2):
            for secondary in (-1, 0, 1, 2):
                yield f'gate-settings-{kind}-{primary}-{secondary}', dict(
                    kind=kind, primary=primary, secondary=secondary)
        for offset in (4, 8, 12):
            yield f'bad-desc-{kind}-{offset}', dict(kind=kind)
        for precision in (0, 2, 3):
            for rounding in range(4):
                cw = 0x7f | precision << 8 | rounding << 10
                yield f'edge-{kind}-{cw}', dict(kind=kind, seed=cw, cw=cw,
                                                coords=(-2**31, 2**31-1, -2097152))
    for kind in (-2**31, -1, 2, 4, 5, 7, 10, 357, 2**31-1):
        yield f'gate-ignore-{kind}', dict(kind=kind)
    for mode in (-1, 0, 2, 3):
        for flag in (-1, 0, 1):
            yield f'gate-pos-{mode}-{flag}', dict(kind=3, mode=mode, flag=flag)
    for count in (-1, 0):
        yield f'empty-{count}', dict(count=count)
    for length in (0, 4, 8):
        yield f'bad-row-{length}', dict()
    yield 'bad-pos', dict(kind=3, mode=2)
    yield 'wrapped', dict(kind=3, mode=2, index=0x40000001)
    yield 'replace', dict(fill=2)
    yield 'full', dict(fill=9)
    yield 'far', dict(coords=(3500, 0, 1))
    yield 'shrink', dict(count=2)
    yield 'retain', dict(kind=1, second=0, count=2)
    for value in (0, 0xabababab, 0x7fffffff, 0xfffffffe):
        yield f'stale-{value}', dict(canary=value)
    for rounding in range(4):
        yield f'jitter-edge-{rounding}', dict(cw=0x7f | rounding << 10, coords=(2**31-1, 0, 0))
    for label in ('grow', 'redirect', 'hold', 'reset', 'reset-fault', 'timer-fault',
                  'jitter', 'jitter-one', 'jitter-fault'):
        yield label, dict()


if __name__ == '__main__':
    oracle = Environment()
    owner = 'decomp/src/race.c'
    run_contract_v2('race-environment-v1', owner, owner, '_Race_UpdateSceneryParticles',
                    Path(__file__).with_name('caller.c'), oracle,
                    {'negative': ('particle->field_2c = kind == 8 ? 53 : 40;', '53', '52')},
                    emulated_entry=CANDIDATE, data_targets=DATA, runtime=oracle.runtime, targets=CALLS)
