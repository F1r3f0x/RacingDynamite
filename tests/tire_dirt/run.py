"""Wheel dirt with the retail random stream, x87 conversions and publisher."""
import math
import pefile

from pathlib import Path
import struct
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from unicorn import UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE, UC_PROT_ALL
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_EDX, UC_X86_REG_EFLAGS,
                               UC_X86_REG_EIP, UC_X86_REG_ESP, UC_X86_REG_FPCW,
                               UC_X86_REG_FPSW, UC_X86_REG_FPTAG)
from port_leaf_contract import check_linked_call
from font_scan.contract import FTOL, locked_conversion
from port_harness_v2 import (ReusableEmulator, add_scoped_code_hooks, execute_reusable,
                             run_contract_v2)
from table_init.contract import (BASE, CANDIDATE, STACK, STOP, PRESERVED, VALUES,
                                 OriginalImage, digest, read_word, row, words)

ENTRY, RNG, PUBLISH = 0x4333e0, 0x446180, 0x434380
ACTIVE, RACERS, LEADER, SEED = 0x5285c0, 0x5daffc, 0x4949a4, 0x4bb08c
SCRATCH, POOL, COEFF = 0x639330, 0x5db040, 0x47a380
PLAYERS, FORCE, X, Z = 0x552ffc, 0x4949b0, 0x5533b0, 0x553300
CARS, END, STRIDE, ROSTER = 0x710000, 0x730000, 18508, 0x71e000
DATA = dict(_g_ActiveVehicleIndex=ACTIVE, _g_pGameRacerStates=RACERS,
            _g_pGamePlayers=PLAYERS, _g_raceForceDirtDebris=FORCE,
            _g_ghostWheelOffsetX5533B0=X, _g_ghostWheelOffsetZ553300=Z,
            _g_raceParticleScratch=SCRATCH)
for i, name in enumerate(('MinimumSpeed', 'VelocityScale', 'VerticalScale', 'VerticalBias',
                          'FixedScale', 'NoiseRange', 'NoiseBias', 'RotationRange')):
    DATA['_g_raceDirt' + name] = COEFF + 8*i


class TireDirt(OriginalImage):
    def __init__(self):
        super().__init__(ROOT, ENTRY, 1262,
                         'f5c6582aa95cb3f8a27f96f019f6f1ec4586bf519c444fd9cf3ec0cb7f863b27',
                         0x42bc20, 0x42bc60, 81,
                         'd33672defa9982f728dc98c27f56ff5ae48f973912b1aceb3557dadab49af565')
        self.runtime = locked_conversion(ROOT, self.image)

    def linked(self, exe, *args):
        info = check_linked_call(exe, *args)
        pe = pefile.PE(str(exe), fast_load=True)
        for name, rva in info['data_targets'].items():
            if name.startswith('_g_raceDirt'):
                start = DATA[name] - BASE
                assert pe.get_data(rva, 8) == self.image[start:start+8]
        return info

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
            if self.label == 'swap' and self.draws == 2:
                self.vm.write(ACTIVE, words(2))
        elif pc == PUBLISH:
            packet = read_word(uc, uc.reg_read(UC_X86_REG_ESP)+4)
            assert packet == SCRATCH
            self.packets.append(bytes(uc.mem_read(packet, 100)))
            self.trace.append(('publish', packet, self.packets[-1].hex()))
        else:
            self.trace.append(('ftol', uc.reg_read(UC_X86_REG_EAX), uc.reg_read(UC_X86_REG_EDX)))

    def access(self, uc, kind, address, width, value, op):
        if op == 'read' and not (address in (ACTIVE, RACERS, PLAYERS, FORCE) or
                                 Z <= address < X+176 or CARS <= address < END):
            return
        if op == 'read':
            value = int.from_bytes(uc.mem_read(address, width), 'little')
        self.trace.append((op, address, width, value))

    def observe(self, vm, original, label, *, tags=(6, 0, 0, 0), speed=15, disabled=0,
                force=0, angle=0, seed=1, cw=0x37f, fill=0, active=1, model=1,
                coords=(10.25, -2.125, -3.5), x=7, z=-3):
        vm.reset()
        uc = vm.uc
        self.vm, self.label, self.trace, self.packets, self.draws = vm, label, [], [], 0
        vm.write(STACK, words(STOP))
        uc.reg_write(UC_X86_REG_FPCW, cw)
        for addr, val in ((ACTIVE, active), (RACERS, CARS), (LEADER, 0), (PLAYERS, ROSTER),
                          (ROSTER+76, model), (FORCE, force), (SEED, seed)):
            vm.write(addr, words(val))
        vm.write(X+16, words(-2, 5, -11, x))
        vm.write(Z+16, words(9, -13, 4, z))
        vm.write(SCRATCH, bytes(range(100)))
        vm.write(POOL, (words(fill) + b'\xa5'*96)*200)
        racer = CARS + STRIDE
        vm.write(racer, struct.pack('<6d', *coords, 1.75, 0, -7.125))
        vm.write(racer + 0xf8, struct.pack('<d', angle))
        vm.write(racer + 0x118, struct.pack('<d', speed))
        vm.write(racer + 0x150, words(*tags))
        vm.write(racer + 0x270, words(disabled))
        vm.write(racer + 0x360, words(99))
        vm.write(racer + STRIDE, struct.pack('<3d', 11, 12, 13))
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
        assert not faults
        if original:
            contacts = [tag in (6, 16, 26) or force == 1 for tag in tags]
            enabled = speed > 5 and not disabled
            count = 2 * sum(contacts) if enabled else 0
            assert len(self.packets) == count and self.draws == 5*count, label
            if label != 'swap':
                assert read_word(uc, racer+0x360) == (int(contacts[-1]) if enabled else 99)
            for packet in self.packets:
                assert packet[:4] == words(8) and packet[76:] == words(60) + bytes(range(80, 100))
                if label == 'swap':
                    assert packet[4:16] == words(18*1024, 12*1024, 10*1024)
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
    for tag in (-1, 0, 5, 6, 7, 16, 26, 36):
        for wheel in range(4):
            yield f'tag-{tag}-{wheel}', dict(tags=tuple(tag if i == wheel else 0 for i in range(4)))
    for force in (-1, 0, 1, 2):
        yield f'force-{force}', dict(force=force, tags=(0, 6, 16, 26))
    for speed in (-1, 5, math.nextafter(5, 6), math.nan, math.inf):
        yield f'speed-{speed}', dict(speed=speed)
    for disabled in (-1, 1, 2):
        yield f'disabled-{disabled}', dict(disabled=disabled)
    yield 'wrapped', dict(active=0x40000001, model=0x10000001)
    yield 'swap', dict()
    yield 'full-low', dict(fill=2)
    yield 'full-high', dict(fill=9)
    yield 'far', dict(coords=(3503, 0, -3503))
    for precision in (0, 2, 3):
        for rounding in range(4):
            cw = 0x7f | precision << 8 | rounding << 10
            for i, angle in enumerate((0, -0.72, 2.5, math.nan, math.inf)):
                yield f'angle-{cw}-{i}', dict(angle=angle, cw=cw, seed=cw*i, x=-2**31, z=2**31-1)
            yield f'edge-{cw}', dict(angle=0.72, cw=cw, x=12345, z=9876,
                                     coords=(1-12345*math.cos(.72)+9876*math.sin(.72), 0, 0))


if __name__ == '__main__':
    oracle = TireDirt()
    owner = 'decomp/src/race.c'
    run_contract_v2('tire-dirt-v1', owner, owner, '_Race_DispatchVehicleEffects',
                    Path(__file__).with_name('caller.c'), oracle,
                    {'negative': ('output[0] = 8;', '8', '7')},
                    check_linked_hook=oracle.linked, emulated_entry=CANDIDATE, data_targets=DATA, runtime=oracle.runtime,
                    targets={'__ftol': FTOL, '_Random_GetUnitFloat': RNG, '_Race_PublishSceneryParticle': PUBLISH})
