"""Observe the control burst with retail RNG, conversions and publisher."""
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

ENTRY, RNG, PUBLISH = 0x443320, 0x446180, 0x434380
SOUND, RESOLVE = 0x43e710, 0x457aa0
ACTIVE, RACERS, LEADER, SEED = 0x5285c0, 0x5daffc, 0x4949a4, 0x4bb08c
SCRATCH, POOL, PLAYERS = 0x639330, 0x5db040, 0x552ffc
CARS, PLAYER, END, STRIDE = 0x710000, 0x720000, 0x730000, 18508
DATA = dict(_g_ActiveVehicleIndex=ACTIVE, _g_pGameRacerStates=RACERS, _g_pGamePlayers=PLAYERS,
            _g_raceParticleScratch=SCRATCH, _g_raceSmokeFrames=0x497ff8)
for i, name in enumerate(('FixedScale', 'Spread', 'Bias', 'SizeRange', 'AngleRange', 'AngleBias')):
    DATA['_g_raceControlBurst' + name] = 0x47ab10 + 8*i


class Burst(OriginalImage):
    def __init__(self):
        super().__init__(ROOT, ENTRY, 790,
                         '97fadb0bca2f041ba8ab51d3efe9453004aa89a116f037a66537211a06c91bca',
                         0x442ec0, 0x442eef, 1119,
                         '8c1836896a34a853e056b2867982ba48b4af1fe35c2d180da1508c0ea155d779')
        self.runtime = locked_conversion(ROOT, self.image)

    def linked(self, image, *args):
        result = check_linked_call(image, *args)
        pe = pefile.PE(str(image), fast_load=True)
        for name, rva in result['data_targets'].items():
            address = DATA[name]
            if address < 0x500000:
                width = 8 if address < 0x480000 else 288
                start = address - BASE
                assert pe.get_data(rva, width) == self.image[start:start+width]
        return result

    def engine(self, code):
        vm = ReusableEmulator(BASE, self.image, [(CARS, bytes(END-CARS), UC_PROT_ALL)])
        if code:
            vm.uc.mem_write(CANDIDATE, code)
        add_scoped_code_hooks(vm.uc, dict.fromkeys((RNG, PUBLISH, SOUND, RESOLVE, FTOL+38), self.on_call))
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
            if self.packets == 1 and self.redirect == 'publish':
                self.vm.write(ACTIVE, words(2))
        elif pc in (SOUND, RESOLVE):
            sp = uc.reg_read(UC_X86_REG_ESP)
            if pc == SOUND:
                self.sounds += 1
                args = struct.unpack('<9I', uc.mem_read(sp + 4, 36))
                result = self.handle
                point = 'sound' + str(self.sounds)
            else:
                args = (read_word(uc, sp + 4),)
                result = PLAYER if self.live else 0
                point = 'resolve'
            self.trace.append((point, args, result))
            if self.redirect == point:
                self.vm.write(ACTIVE, words(2))
            uc.reg_write(UC_X86_REG_EAX, result)
            uc.reg_write(UC_X86_REG_EIP, read_word(uc, sp))
            uc.reg_write(UC_X86_REG_ESP, sp + 4)
        else:
            self.trace.append(('ftol', uc.reg_read(UC_X86_REG_EAX), uc.reg_read(UC_X86_REG_EDX)))

    def access(self, uc, kind, address, width, value, op):
        if op == 'read':
            value = int.from_bytes(uc.mem_read(address, width), 'little')
        self.trace.append((op, address, width, value))

    def observe(self, vm, original, *, model=3, live=False, handle=0x23456,
                seed=1, cw=0x37f, fill=0, redirect=None, fault=False, coord=-8.75):
        self.sounds, self.live, self.handle = 0, live, handle
        vm.reset()
        uc = vm.uc
        self.vm, self.trace, self.packets, self.redirect = vm, [], 0, redirect
        vm.write(STACK, words(STOP))
        uc.reg_write(UC_X86_REG_FPCW, cw)
        for address, value in ((ACTIVE, 1), (RACERS, END-STRIDE-0x50 if fault else CARS),
                               (PLAYERS, PLAYER), (LEADER, 0), (SEED, seed)):
            vm.write(address, words(value))
        vm.write(SCRATCH, bytes(range(100)))
        vm.write(POOL, (words(fill) + b'\xa5'*96)*200)
        for i in (1, 2):
            car = CARS + i*STRIDE
            vm.write(PLAYER + 76*i, words(model if i == 1 else 3))
            vm.write(car, struct.pack('<6d', -2.75*i, 8.125, 3.5, .25, 0, -.875))
            vm.write(car+0xf8, struct.pack('<4d', -.75, 0, .375*i, 1.25))
            vm.write(car+0x48, struct.pack('<2d', coord, 31.875))
            vm.write(car+0x5c4, words(0x10002+i))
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
            loop = not live and (model == 3 or redirect in ('sound1', 'resolve'))
            assert self.sounds == 1 + loop and self.packets == 10
            for _ in range(50):
                seed = (214013*seed + 2531011) & 0xffffffff
            assert read_word(uc, SEED) == seed
            for i in (1, 2):
                selected = 2 if redirect in ('sound1', 'resolve') else 1
                expected = handle if loop and selected == i else 0x10002+i
                assert read_word(uc, CARS+i*STRIDE+0x5c4) == expected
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
    for model in (0, 3, 8, -5, 0x7fffffff):
        for live in (False, True):
            yield f'model-{model}-{live}', dict(model=model, live=live)
    for point in ('sound1', 'resolve', 'sound2', 'publish'):
        yield point, dict(redirect=point, model=0 if point in ('sound1', 'resolve') else 3)
    for i, x in enumerate((0.0, 16777217.9, -2147483648., 2147483649., math.inf, math.nan)):
        yield f'coordinate-{i}', dict(coord=x, handle=0)
    yield 'replace', dict(fill=2)
    yield 'reject', dict(fill=3)
    yield 'guard', dict(fault=True)
    for cw in (0x7f, 0x27f, 0x77f, 0xb7f, 0xf7f):
        yield f'precision-{cw}', dict(cw=cw, model=8, seed=0xffffffff)


if __name__ == '__main__':
    oracle = Burst()
    owner = 'decomp/src/race.c'
    run_contract_v2('control-burst-v1', owner, owner, '_Race_UpdateVehicleTransitionParent',
                    Path(__file__).with_name('caller.c'), oracle,
                    {'negative': ('particle->field_58 = 50;', '50', '51')},
                    emulated_entry=CANDIDATE, data_targets=DATA, runtime=oracle.runtime,
                    check_linked_hook=oracle.linked,
                    targets={'__ftol': FTOL, '_Random_GetUnitFloat': RNG,
                             '_Race_PublishSceneryParticle': PUBLISH, '_Race_PlaySpatialSound': SOUND,
                             '_Audio_ResolveVoiceHandle': RESOLVE})
