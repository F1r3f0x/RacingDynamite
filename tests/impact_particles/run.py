"""Observe the collision emitter with retail RNG, conversions and publisher."""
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

ENTRY, RNG, PUBLISH, SOUND = 0x4242b0, 0x446180, 0x434380, 0x43e710
CAMERAS, RACERS, SEED = 0x563d54, 0x5daffc, 0x4bb08c
SCRATCH, POOL = 0x639330, 0x5db040
CARS, CAMERA, END, STRIDE = 0x710000, 0x72c000, 0x730000, 18508
DATA = dict(_g_pVehicleCameraStates=CAMERAS, _g_pGameRacerStates=RACERS,
            _g_raceParticleScratch=SCRATCH)
for i, name in enumerate(('Average', 'VolumeScale', 'ContactFixed', 'Fixed', 'Spread',
                          'Bias', 'SpinRange', 'SpinBias')):
    DATA['_g_raceCollision' + name] = 0x479c00 + 8*i


class Impact(OriginalImage):
    def __init__(self):
        super().__init__(ROOT, ENTRY, 703,
                         'a7d32238fc7484a068222b0d9b3acd270639f84f800a1f9bd00c1e04b2629104',
                         0x422680, 0x422c58, 3989,
                         '8f6a120bb1889e5b124359e01c423522cd7223983c721a90e55a946355b7418d')
        self.runtime = locked_conversion(ROOT, self.image)

    def linked(self, image, path, body, owner, *args):
        driver = (image.parent / 'driver.obj').read_bytes()
        result = check_linked_call(image, path, body, driver, *args)
        pe = pefile.PE(str(image), fast_load=True)
        for name, rva in result['data_targets'].items():
            if name.startswith('_g_raceCollision'):
                start = DATA[name] - BASE
                assert pe.get_data(rva, 8) == self.image[start:start+8]
        return result

    def engine(self, code):
        vm = ReusableEmulator(BASE, self.image, [(CARS, bytes(END-CARS), UC_PROT_ALL)])
        if code:
            vm.uc.mem_write(CANDIDATE, code)
        add_scoped_code_hooks(vm.uc, dict.fromkeys((RNG, PUBLISH, SOUND, FTOL+38), self.on_call))
        for first, last in ((BASE, BASE + len(self.image)), (CARS, END)):
            vm.uc.hook_add(UC_HOOK_MEM_WRITE, self.access, 'write', begin=first, end=last-1)
            vm.uc.hook_add(UC_HOOK_MEM_READ, self.access, 'read', begin=first, end=last-1)
        return vm

    def on_call(self, uc, pc, size, data):
        if pc == RNG:
            self.draws += 1
            if self.redirect == self.draws:
                self.vm.write(RACERS, words(CARS + 3*STRIDE))
            self.trace.append(('rng', read_word(uc, SEED)))
        elif pc == PUBLISH:
            assert read_word(uc, uc.reg_read(UC_X86_REG_ESP) + 4) == SCRATCH
            packet = bytes(uc.mem_read(SCRATCH, 100))
            assert packet[80:] == bytes(range(80, 100))
            self.trace.append(('publish', packet.hex()))
            self.packets += 1
            if self.packets == 1 and self.redirect == 'publish':
                self.vm.write(CAMERAS, words(CAMERA+464))
                self.vm.write(RACERS, words(CARS+STRIDE))
        elif pc == SOUND:
            sp = uc.reg_read(UC_X86_REG_ESP)
            args = struct.unpack('<9I', uc.mem_read(sp + 4, 36))
            self.trace.append(('sound', args))
            self.sounds += 1
            if self.redirect == 'sound':
                self.vm.write(CAMERAS, words(CAMERA+464))
                self.vm.write(RACERS, words(CARS+STRIDE))
            uc.reg_write(UC_X86_REG_EAX, 0xabcdef)
            uc.reg_write(UC_X86_REG_EIP, read_word(uc, sp))
            uc.reg_write(UC_X86_REG_ESP, sp + 4)
        else:
            self.trace.append(('ftol', uc.reg_read(UC_X86_REG_EAX), uc.reg_read(UC_X86_REG_EDX)))

    def access(self, uc, kind, address, width, value, op):
        if op == 'read':
            value = int.from_bytes(uc.mem_read(address, width), 'little')
        self.trace.append((op, address, width, value))

    def observe(self, vm, original, *, pair=(1, 2), impact=-8.125, contact=-2.75,
                seed=1, cw=0x37f, fill=0, redirect=None, fault=None, speed=0.375):
        vm.reset()
        uc = vm.uc
        self.vm, self.trace, self.redirect = vm, [], redirect
        self.packets = self.sounds = self.draws = 0
        vm.write(STACK, words(STOP, *pair))
        uc.reg_write(UC_X86_REG_FPCW, cw)
        shift = -min(0, *pair)
        camera = END-464*pair[1]-440 if fault == 'impact' else CAMERA+464*shift
        cars = END-STRIDE*pair[1]-8 if fault == 'height' else CARS+STRIDE*shift
        for address, value in ((CAMERAS, camera), (RACERS, cars), (SEED, seed)):
            vm.write(address, words(value))
        vm.write(SCRATCH, bytes(range(100)))
        vm.write(POOL, (words(fill) + b'\xa5'*96)*200)
        for i in range(6):
            car = CARS + i*STRIDE
            vm.write(car, struct.pack('<3d', -2.751*i, 8.125*i, 3.501*i))
            vm.write(car+0x640, struct.pack('<2d', speed*i, -speed*(i+1)))
            vm.write(CAMERA+464*i+440, struct.pack('<3d', impact if i == 1 else 0.,
                                                   contact*i, 2.123*i))
        faults = execute_reusable(uc, ENTRY if original else CANDIDATE)
        assert bool(faults) == bool(fault)
        if fault:
            assert faults[0][1] == END
        else:
            assert uc.reg_read(UC_X86_REG_EIP) == STOP and uc.reg_read(UC_X86_REG_ESP) == STACK+4
            assert tuple(uc.reg_read(r) for r in PRESERVED) == VALUES
            assert not uc.reg_read(UC_X86_REG_EFLAGS) & 0x400
            assert uc.reg_read(UC_X86_REG_FPCW) == cw and uc.reg_read(UC_X86_REG_FPTAG) == 0xffff
            assert (self.sounds, self.packets, self.draws) == (1, 6, 36)
            for _ in range(36):
                seed = (214013*seed + 2531011) & 0xffffffff
            assert read_word(uc, SEED) == seed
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
    for pair in ((0, 1), (1, 2), (2, 1), (1, 1), (-1, 1)):
        yield f'indices-{pair}', dict(pair=pair)
    for point in ('sound', 1, 2, 3, 4, 'publish'):
        yield f'redirect-{point}', dict(redirect=point)
    for i, value in enumerate((0., -0., 4369., -4370., 1.5e8, 3e8, 1e300, math.inf, math.nan)):
        yield f'impact-{i}', dict(impact=value)
        yield f'motion-{i}', dict(contact=value, speed=value)
    for fill in (2, 3, 5):
        yield f'full-{fill}', dict(fill=fill)
    for field in ('impact', 'height'):
        yield f'guard-{field}', dict(fault=field)
    for cw in (0x7f, 0x27f, 0x77f, 0xb7f, 0xf7f):
        yield f'precision-{cw}', dict(cw=cw, seed=0xffffffff, speed=-1.123456789)


if __name__ == '__main__':
    oracle = Impact()
    owner = 'decomp/src/race.c'
    run_contract_v2('impact-particles-v1', owner, owner, '_main',
                    Path(__file__).with_name('caller.c'), oracle,
                    {'negative': ('particle->gravity = -614;', '-614', '-615')},
                    emulated_entry=CANDIDATE, data_targets=DATA, runtime=oracle.runtime,
                    check_linked_hook=oracle.linked,
                    targets={'__ftol': FTOL, '_Random_GetUnitFloat': RNG,
                             '_Race_PublishSceneryParticle': PUBLISH, '_Race_PlaySpatialSound': SOUND})
