"""Compare particle visibility, full-pool selection and ordered publication."""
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
                                 OriginalImage, digest, row, words)

ENTRY, POOL, TABLE = 0x434380, 0x5db040, 0x4986e0
LEADER, RACERS, SPLIT = 0x4949a4, 0x5daffc, 0x55306c
TIME, LIMIT, OVERRIDE = 0x54f980, 0x47a440, 0x5532b0
PACKET, CARS, OTHER, END = 0x710000, 0x711000, 0x720000, 0x730000
STRIDE = 18508
DATA = dict(_g_SceneryParticles=POOL, _g_raceParticlePriorities=TABLE,
            _g_leaderVehicle=LEADER, _g_pGameRacerStates=RACERS,
            _g_IsSplitScreen=SPLIT, _g_RaceTimer=TIME,
            _g_raceParticleFarTime=LIMIT, _g_raceConfirmDialogActive=OVERRIDE)


class Publisher(OriginalImage):
    def __init__(self):
        super().__init__(ROOT, ENTRY, 497,
                         'f5444319661e34d10caab248995132fedb1e83d08a8813ff4b2942acb8be1569',
                         0x444890, 0x444a4b, 898,
                         'bdc98c468a305c5cd7f319e8fcbc9bdf83ef0332d6cb32c1c7efc1c95f37dff7')
        self.runtime = locked_conversion(ROOT, self.image)
        assert self.image[LIMIT-BASE:LIMIT-BASE+8] == struct.pack('<d', 120)
        assert self.image[TABLE-BASE:TABLE-BASE+48] == words(0, 5, 2, 90, 20, 10, 10, 90, 2, 50, 90, 10)

    def engine(self, code):
        vm = ReusableEmulator(BASE, self.image, [(PACKET, bytes(END-PACKET), UC_PROT_ALL)])
        if code:
            vm.uc.mem_write(CANDIDATE, code)
        add_scoped_code_hooks(vm.uc, {FTOL + 38: self.converted})
        for lo, hi in ((BASE, BASE + len(self.image)), (PACKET, END)):
            vm.uc.hook_add(UC_HOOK_MEM_READ, self.access, 'read', begin=lo, end=hi-1)
            vm.uc.hook_add(UC_HOOK_MEM_WRITE, self.access, 'write', begin=lo, end=hi-1)
        return vm

    def converted(self, uc, pc, size, data):
        self.conversions += 1
        self.trace.append(('ftol', uc.reg_read(UC_X86_REG_EAX), uc.reg_read(UC_X86_REG_EDX)))
        if self.redirect and self.conversions in (1, 3):
            self.vm.write(RACERS, words(OTHER if self.conversions == 1 else CARS))

    def access(self, uc, kind, address, width, value, op):
        if address == SPLIT and self.advance_time:
            self.vm.write(TIME, struct.pack('<d', 120))
        if op == 'read':
            value = int.from_bytes(uc.mem_read(address, width), 'little')
        self.trace.append((op, address, width, value))
        if op == 'write':
            self.writes.append((address, width, value))

    def observe(self, vm, original, label, *, kind=1, x=0, z=0, leader=(0, 0),
                second=(0, 0), split=0, timer=0, override=0, free=0, fill=9,
                minima=(), stale=None, source=PACKET, redirect=False, cw=0x37f,
                df=0, bad_root=False, advance_time=False, expected=0):
        vm.reset()
        self.vm, self.redirect, self.conversions = vm, redirect, 0
        self.advance_time = advance_time
        self.trace, self.writes = [], []
        uc = vm.uc
        vm.write(STACK-4, words(stale if stale is not None else 0x12345678, STOP, source))
        uc.reg_write(UC_X86_REG_FPCW, cw)
        uc.reg_write(UC_X86_REG_EFLAGS, 0x202 | df)
        vm.write(LEADER, words(2))
        vm.write(RACERS, words(END if bad_root else CARS))
        vm.write(SPLIT, words(split))
        vm.write(TIME, struct.pack('<d', timer))
        vm.write(OVERRIDE, words(override))
        for base, slot, (cx, cz) in ((CARS, 2, leader), (CARS, 1, second),
                                    (OTHER, 2, (0, 0)), (OTHER, 1, (0, 9000))):
            vm.write(base + STRIDE * slot, struct.pack('<ddd', cx, 0, cz))
        if stale is not None:
            vm.write(TABLE + fill*4, words(100))
            vm.write(TABLE + kind*4, words(101))
        pool = bytearray(b'\xa5' * 20000)
        for i in range(200):
            t = 0 if i >= free else 2 if i in minima else fill
            struct.pack_into('<I', pool, i*100, t)
        vm.write(POOL, bytes(pool))
        packet = words(kind, x, 17, z, *range(31, 52))
        vm.write(source, packet[:END-source])
        faults = execute_reusable(uc, ENTRY if original else CANDIDATE)
        result = None
        if not faults:
            assert uc.reg_read(UC_X86_REG_EIP) == STOP
            assert uc.reg_read(UC_X86_REG_ESP) == STACK + 4
            assert uc.mem_read(STACK, 8) == words(STOP, source)
            assert tuple(uc.reg_read(r) for r in PRESERVED) == VALUES
            assert uc.reg_read(UC_X86_REG_EFLAGS) & 0x400 == df
            result = uc.reg_read(UC_X86_REG_EAX)
        if original:
            if expected == 'fault':
                assert len(faults) == 1
                assert len(self.writes) == (7 if source == END - 28 else 0)
            else:
                slot = -1 if expected is None else expected
                assert not faults and result == slot & 0xffffffff, (label, result)
                assert [a for a, _, _ in self.writes] == (
                    [] if expected is None else [POOL + 100*slot + 4*i for i in range(25)])
            if label == 'forward-feedback':
                assert uc.mem_read(POOL, 100) == words(*([kind] * 25))
            if redirect:
                assert self.conversions == 4
        fp = [uc.reg_read(UC_X86_REG_FPCW), uc.reg_read(UC_X86_REG_FPSW) & 0x383f,
              uc.reg_read(UC_X86_REG_FPTAG)]
        return dict(final=dict(eax=result, faults=faults, fp=fp,
                               pool=digest(uc.mem_read(POOL-256, 20512)),
                               ram=digest(uc.mem_read(PACKET, END-PACKET))),
                    accesses=self.trace)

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
    for kind in range(12):
        yield f'first-hole-{kind}', dict(kind=kind, free=13, expected=13)
    yield 'last-slot', dict(free=199, expected=199)
    yield 'first-minimum', dict(free=200, minima=(17, 19, 199), expected=17)
    yield 'last-minimum', dict(free=200, minima=(199,), expected=199)
    yield 'equal-priority', dict(free=200, fill=1, expected=None)
    yield 'lower-priority', dict(free=200, expected=None)
    yield 'higher-priority', dict(free=200, kind=3)
    for seed in (-2, -1, 0, 91, 199, 200, 0x7fffffff):
        yield f'stale-{seed}', dict(kind=3, free=200, stale=seed, expected=seed if seed < 200 else None)
    yield 'leader-work-z', dict(free=200, stale=23, z=-2047, split=1, expected=-1)
    yield 'leader-work-x', dict(free=200, stale=17, leader=(-3500, 0), timer=120, expected=None)
    yield 'forward-feedback', dict(kind=3, source=POOL-4, df=0x400)
    yield 'source-ahead', dict(kind=3, source=POOL+4)
    yield 'self-copy', dict(kind=0, source=POOL)
    yield 'short-packet', dict(kind=4, source=END-28, expected='fault')
    yield 'missing-camera', dict(bad_root=True, expected='fault')
    yield 'bypass-camera', dict(kind=3, bad_root=True)
    yield 'cached-and-live', dict(leader=(0, 4000), second=(4000, 0), split=1, redirect=True)
    yield 'split-exact', dict(leader=(5000, 0), split=2, expected=None)
    yield 'second-timer-reload', dict(leader=(3500, 0), second=(2500, 0), split=1, advance_time=True)
    yield 'leader-retained', dict(split=1, second=(2500, 0))
    for sign in (-1, 1):
        for axis in (0, 1):
            for split, limit in ((0, 3500), (1, 2500)):
                for gap in (limit-1, limit, limit+1):
                    coord = sign * (1024*gap + 1023)
                    yield f'edge-{sign}-{axis}-{split}-{gap}', dict(
                        x=coord if axis == 0 else 0, z=coord if axis else 0,
                        kind=8 if split else 2, split=split, leader=(9000, 0) if split else (0, 0),
                        expected=0 if gap < limit else None)
    for i, timer in enumerate((119.999, 120, 120.001, float('nan'), float('inf'), -float('inf'))):
        for flag in (0, 1, 2):
            yield f'timer-{i}-{flag}', dict(leader=(3500, 0), split=1, second=(0, -2500),
                                            override=flag, timer=timer,
                                            expected=0 if flag == 1 or timer >= 120 else None)
    for precision in (0, 2, 3):
        for rounding in range(4):
            cw = 0x7f | precision << 8 | rounding << 10
            for i, camera in enumerate((3499.99, -3499.99, 2**31, 2**32, -2**63,
                                        2**63, float('nan'), float('inf'))):
                yield f'conversion-{cw}-{i}', dict(leader=(camera, -3.9), z=-3073, cw=cw)


if __name__ == '__main__':
    oracle = Publisher()
    owner = 'decomp/src/race.c'
    run_contract_v2('race-publisher-v1', owner, owner, '_Race_SpawnEliminationParticles',
                    Path(__file__).with_name('caller.c'), oracle,
                    {'negative': ('if (priority < least)', '<', '<=')},
                    emulated_entry=CANDIDATE, targets={'__ftol': FTOL},
                    data_targets=DATA, runtime=oracle.runtime)
