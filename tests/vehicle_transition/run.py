"""Observe the transition producer with retail RNG, conversions and publisher."""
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
import pefile
from port_leaf_contract import check_linked_call
from font_scan.contract import FTOL, locked_conversion
from port_harness_v2 import (ReusableEmulator, add_scoped_code_hooks, execute_reusable,
                             run_contract_v2)
from table_init.contract import (BASE, CANDIDATE, STACK, STOP, PRESERVED, VALUES,
                                 OriginalImage, digest, read_word, row, words)

ENTRY, RNG, PUBLISH, FMOD = 0x443640, 0x446180, 0x434380, 0x46991a
ACTIVE, RACERS, LEADER, SEED = 0x5285c0, 0x5daffc, 0x4949a4, 0x4bb08c
SCRATCH, POOL, PLAYERS = 0x639330, 0x5db040, 0x552ffc
CARS, PLAYER, END, STRIDE = 0x710000, 0x720000, 0x730000, 18508
DATA = dict(_g_ActiveVehicleIndex=ACTIVE, _g_pGameRacerStates=RACERS, _g_pGamePlayers=PLAYERS,
            _g_raceParticleScratch=SCRATCH, _g_raceSmokeFrames=0x497ff8,
            _g_raceTransitionFramesA=0x4983a8, _g_raceTransitionFramesB=0x4983e8,
            _g_raceTransitionBaseFrame=0x498438, _g_raceEffectFrames498118=0x498118)
for i, name in enumerate(('Fixed', 'Bias', 'SizeRange', 'AngleRange', 'AngleBias', 'AngleScale',
                          'BurstSpread', 'BurstBias', 'BurstSize', 'BurstAngle', 'FramePeriod',
                          'FrameScale', 'ChanceRange', 'VelocityScale')):
    DATA['_g_raceTransition' + name] = 0x47ab40 + 8*i


class Transition(OriginalImage):
    def __init__(self):
        super().__init__(ROOT, ENTRY, 3586,
                         'a9d6751c6cfa771542a9ec448997a41c133ff1d41c495cbe0ade115fa37efe4f',
                         0x442ec0, 0x443312, 1119,
                         '8c1836896a34a853e056b2867982ba48b4af1fe35c2d180da1508c0ea155d779')
        self.runtime = locked_conversion(ROOT, self.image)

    def linked(self, image, *args):
        result = check_linked_call(image, *args)
        pe = pefile.PE(str(image), fast_load=True)
        for name, rva in result['data_targets'].items():
            address = DATA[name]
            if address < 0x500000:
                width = 8 if address < 0x480000 else 64 if name.endswith(('FramesA', 'FramesB')) else 16
                start = address - BASE
                assert pe.get_data(rva, width) == self.image[start:start+width]
        return result

    def engine(self, code):
        vm = ReusableEmulator(BASE, self.image, [(CARS, bytes(END-CARS), UC_PROT_ALL)])
        if code:
            vm.uc.mem_write(CANDIDATE, code)
        add_scoped_code_hooks(vm.uc, dict.fromkeys((RNG, PUBLISH, FMOD, FTOL+38), self.on_call))
        for first, last in ((BASE, BASE + len(self.image)), (CARS, END)):
            vm.uc.hook_add(UC_HOOK_MEM_WRITE, self.access, 'write', begin=first, end=last-1)
            vm.uc.hook_add(UC_HOOK_MEM_READ, self.access, 'read', begin=first, end=last-1)
        return vm

    def on_call(self, uc, pc, size, data):
        if pc == RNG:
            self.trace.append(('rng', read_word(uc, SEED)))
        elif pc == PUBLISH:
            assert read_word(uc, uc.reg_read(UC_X86_REG_ESP) + 4) == SCRATCH
            packet = bytes(uc.mem_read(SCRATCH, 100))
            assert packet[92:] == bytes(range(92, 100))
            self.trace.append(('publish', packet.hex()))
            self.packets += 1
            if self.packets == 1 and self.redirect:
                self.vm.write(ACTIVE, words(2))
        elif pc == FMOD:
            self.trace.append(('remainder',))
        else:
            self.trace.append(('ftol', uc.reg_read(UC_X86_REG_EAX), uc.reg_read(UC_X86_REG_EDX)))

    def access(self, uc, kind, address, width, value, op):
        if op == 'read':
            value = int.from_bytes(uc.mem_read(address, width), 'little')
        self.trace.append((op, address, width, value))

    def observe(self, vm, original, *, model=0, state=2, counter=9, energy=50.,
                seed=1, cw=0x37f, fill=0, redirect=False, fault=False):
        vm.reset()
        uc = vm.uc
        self.vm, self.trace, self.packets, self.redirect = vm, [], 0, redirect
        vm.write(STACK, words(STOP))
        uc.reg_write(UC_X86_REG_FPCW, cw)
        for address, value in ((ACTIVE, 1), (RACERS, END-STRIDE if fault else CARS),
                               (PLAYERS, PLAYER), (LEADER, 0), (SEED, seed)):
            vm.write(address, words(value))
        vm.write(SCRATCH, bytes(range(100)))
        vm.write(POOL, (words(fill) + b'\xa5'*96)*200)
        for i in (1, 2):
            car = CARS + i*STRIDE
            vm.write(PLAYER + 76*i, words(model if i == 1 else 3))
            vm.write(car, struct.pack('<6d', -2.75*i, 8.125, 3.5, .25, 0, -.875))
            vm.write(car+0xf8, struct.pack('<4d', -.75, 0, .375*i, 1.25))
            vm.write(car+0x534, struct.pack('<d', energy))
            vm.write(car+0x53c, words(state))
            vm.write(car+0x54c, words(counter))
            vm.write(car+0x5b8, words(-6*i))
        faults = execute_reusable(uc, ENTRY if original else CANDIDATE)
        assert bool(faults) == fault
        if fault:
            assert faults[0][1] == END
        else:
            assert uc.reg_read(UC_X86_REG_EIP) == STOP and uc.reg_read(UC_X86_REG_ESP) == STACK+4
            assert tuple(uc.reg_read(r) for r in PRESERVED) == VALUES
            assert not uc.reg_read(UC_X86_REG_EFLAGS) & 0x400
            assert uc.reg_read(UC_X86_REG_FPCW) == cw and uc.reg_read(UC_X86_REG_FPTAG) == 0xffff
            live = CARS + (2 if redirect else 1)*STRIDE
            count = (counter + 1) & 0xffffffff
            assert read_word(uc, live+0x54c) == count
            burst = state == 2 and count & 10 == 10
            expected = 2 + 10*burst + int(redirect or model == 3)
            draws = 8 + 50*burst
            if model == 8 and not redirect:
                for _ in range(draws):
                    seed = (214013*seed + 2531011) & 0xffffffff
                for _ in range(4):
                    seed = (214013*seed + 2531011) & 0xffffffff
                    if not ((seed >> 16 & 16383) * 100 / 16384 >= energy):
                        expected += 1
                        for _ in range(2):
                            seed = (214013*seed + 2531011) & 0xffffffff
                assert read_word(uc, SEED) == seed
            assert self.packets == expected
        fp = [uc.reg_read(UC_X86_REG_FPCW), uc.reg_read(UC_X86_REG_FPSW) & 0x383f,
              uc.reg_read(UC_X86_REG_FPTAG)]
        return dict(final=dict(faults=faults, fp=fp, seed=read_word(uc, SEED),
                               scratch=uc.mem_read(SCRATCH, 100).hex(),
                               pool=digest(uc.mem_read(POOL-32, 20064)),
                               cars=digest(uc.mem_read(CARS, END-CARS))), accesses=self.trace)

    def compare(self, variants):
        retail = self.engine(None)
        engines = {name: self.engine(code) for name, code in variants.items()}
        cases = []
        for label, args in fixtures():
            original = self.observe(retail, True, **args)
            outcomes = {k: self.observe(vm, False, **args) for k, vm in engines.items()}
            cases.append(row(label, original, outcomes))
        return cases


def fixtures():
    for n in (*range(16), -1, -4, 0x7fffffff):
        yield f'frame-{n}', dict(model=3, counter=n)
    for state in (0, 1, 2, -1):
        yield f'state-{state}', dict(state=state)
    for i, energy in enumerate((-1., 0., 25., 50., 100., math.inf, math.nan)):
        yield f'thrust-{i}', dict(model=8, energy=energy, seed=12345+i)
    seed = 1
    for _ in range(9):
        seed = (214013*seed + 2531011) & 0xffffffff
    yield 'equal', dict(model=8, state=1, energy=(seed >> 16 & 16383)*100/16384)
    yield 'switch', dict(redirect=True)
    yield 'replace', dict(fill=2)
    yield 'reject', dict(fill=3)
    yield 'guard', dict(fault=True)
    for cw in (0x7f, 0x27f, 0x77f, 0xb7f, 0xf7f):
        yield f'precision-{cw}', dict(cw=cw, model=8, seed=0xffffffff)


if __name__ == '__main__':
    oracle = Transition()
    owner = 'decomp/src/race.c'
    run_contract_v2('vehicle-transition-v1', owner, owner, '_Race_UpdateVehicleTransitionParent',
                    Path(__file__).with_name('caller.c'), oracle,
                    {'negative': ('output[22] = 26;', '26', '27')},
                    emulated_entry=CANDIDATE, data_targets=DATA, runtime=oracle.runtime,
                    check_linked_hook=oracle.linked,
                    targets={'__ftol': FTOL, '_Random_GetUnitFloat': RNG,
                             '_Race_PublishSceneryParticle': PUBLISH, '__CIfmod': FMOD})
