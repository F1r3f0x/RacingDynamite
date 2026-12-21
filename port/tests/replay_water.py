"""Run the Windows water wreck and snapshot quad updates on the same packets."""
import math
import struct
import subprocess
import sys

from replay_lean import ROOT, BIN

sys.path.insert(0, str(ROOT/'tests'))
from race_vehicle_wreck import run as water
from race_quad import oracle as quad


class Splash(water.VehicleWreckOracle):
    def _hook(self, name):
        original = super()._hook(name)
        if name != '_Race_PublishSceneryParticle':
            return original

        def record(uc, addr, size, data):
            self.packets.append(bytes(uc.mem_read(0x639330, 100)))
            original(uc, addr, size, data)
        return record


def main():
    output = subprocess.check_output([BIN/'rd_scene_tests', '2', '--water'], text=True)
    rows = iter(output.splitlines())
    oracle = Splash()
    oracle.packets = []
    vm = oracle.engine(None)
    oracle.observe(vm, True, age=0, lifetime=80)
    assert len(oracle.packets) == 12
    # The type 7 fixture intercepts moves and hides. Stub the remaining
    # renderer calls and use a separate descriptor block for the panels.
    vm.write(quad.CALLS['_Lisa_SetDynamicObjectMesh'], b'\xc3')
    vm.write(quad.CALLS['_Lisa_UpdateObjectSpatialGrid'], b'\x31\xc0\xc3')
    descriptors = water.DESCS + 512
    vm.write(quad.ROOT, water.words(descriptors))
    for i, packet in enumerate(oracle.packets):
        assert packet[:4] == water.words(9)
        vm.write(water.PART+100*(i+1), packet)

    def run(entry, packet, slot):
        vm.write(water.STACK, water.words(water.STOP, packet, slot))
        vm.uc.reg_write(water.UC_X86_REG_ESP, water.STACK)
        faults = water.execute_reusable(vm.uc, entry, water.STOP)
        assert not faults, (hex(entry), slot, faults, hex(vm.uc.reg_read(water.UC_X86_REG_EIP)))

    def read(address, fmt):
        return struct.unpack('<'+fmt, vm.uc.mem_read(address, struct.calcsize('<'+fmt)))

    for tick in range(80):
        if tick:
            run(water.ENTRY, water.PART, 0)
        expected = [*read(water.PART+20, 'i'), *read(water.RACERS+0x350, 'i'),
                    *read(0x4bb08c, 'I'), *read(water.RACERS, '3d'), *read(water.RACERS+0xf8, 'd')]
        actual = list(map(float, next(rows).split()))
        assert all(math.isclose(a, b, rel_tol=1e-12, abs_tol=1e-10)
                   for a, b in zip(actual, expected, strict=True)), (tick, actual, expected)
        if tick >= 31:
            continue
        for i in range(12):
            packet = water.PART+100*(i+1)
            desc = descriptors+32*i
            vm.write(desc+28, water.words(int(tick > 0)))
            run(quad.BASE+quad.RVA, packet, i)
            expected = [*read(desc+4, '3i'), *read(quad.GEOMETRY+i*800, '36i'),
                        *read(packet+72, 'i'), *read(packet+80, 'i')]
            actual = list(map(int, next(rows).split()))
            assert actual == expected, (tick, i, actual, expected)
            assert read(packet, 'i')[0] == (9 if tick < 30 else 0)
    assert next(rows, None) is None and len(oracle.packets) == 22
    print('Matched 80 Windows water wreck updates and 372 complete splash meshes.')


if __name__ == '__main__':
    main()
