"""Drive the Windows physics tick with actual Canada grid raycasts at the road edge."""
import math
import struct
import subprocess
import sys

from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ
from unicorn.x86_const import UC_X86_REG_ESP
from replay_lean import ROOT, BIN
from replay_surface import original, pefile, load_target

sys.path.insert(0, str(ROOT/'tests'))
from race_physics_tick.run import PhysicsTickOracle, ENTRY, PKT_BUF, RACERS


def main():
    grid, call, _ = original(pefile.PE(data=load_target(ROOT)[1]),
                             ROOT/'build/port-assets/data/LEVELS/CANADA/CANADA')
    cases = [(25007.3983+dx, 311.098328, 28822.3128+dz, yaw, speed)
             for dx in range(-300, 301, 50) for dz in (-90, 0, 90)
             for yaw, speed in ((2.19912994, 43.84), (.15, 110), (4.6, 0))]
    data = ''.join(' '.join(map(str, case)) + '\n' for case in cases)
    rows = iter(subprocess.check_output([BIN/'rd_scene_tests', '0', '--contact'],
                                       text=True, input=data).splitlines())
    x0, x1, z0, z1 = [1.1 * int(x) for x in next(rows).split()]
    oracle = PhysicsTickOracle()
    vm = oracle.engine(None)
    pending = None

    def setup(uc, addr, size, data):
        x, y, z, yaw, speed = case
        uc.mem_write(RACERS, struct.pack('<6d', x, y, z, 0, 0, 0))
        uc.mem_write(RACERS+0xf8, struct.pack('<d', yaw))
        uc.mem_write(RACERS+0x118, struct.pack('<2d', speed, y-5))
        uc.mem_write(RACERS+0x2fc, struct.pack('<8d', x0, x0, x1, x1, z0, z1, z1, z0))
        uc.mem_write(RACERS+0x5cc, struct.pack('<d', 1+speed/220))

    def query(uc, addr, size, data):
        nonlocal pending
        sp = uc.reg_read(UC_X86_REG_ESP)
        call(0x412fc0, *struct.unpack('<3i', uc.mem_read(sp+4, 12)))
        pending = bytes(grid.mem_read(0x4c53e0, 64))
        materials.append(struct.unpack_from('<i', pending)[0])

    # The physics fixture returns a fixed packet pointer. Substitute the
    # real ray result on the first read after each fixture call.
    def supply(uc, op, addr, size, value, data):
        nonlocal pending
        if pending is not None:
            uc.mem_write(PKT_BUF, pending)
            pending = None

    vm.uc.hook_add(UC_HOOK_CODE, setup, begin=ENTRY, end=ENTRY)
    vm.uc.hook_add(UC_HOOK_CODE, query, begin=0x412fc0, end=0x412fc0)
    vm.uc.hook_add(UC_HOOK_MEM_READ, supply, begin=PKT_BUF, end=PKT_BUF+63)
    half = changed = 0
    for case, line in zip(cases, rows, strict=True):
        materials = []
        state = oracle.observe(vm, True, y=case[1])['final']
        flag = state['fallback_flag'][0]
        assert pending is None and len(materials) == 4 + 4*flag
        half += flag
        changed += materials[:4] != materials[-4:]
        ground, = struct.unpack('<d', vm.uc.mem_read(RACERS+0x120, 8))
        angles = struct.unpack('<2d', vm.uc.mem_read(RACERS+0x108, 16))
        expected = materials[:4] + materials[-4:] + [flag, state['wall'], state['elev'], ground, *angles]
        actual = list(map(float, line.split()))
        assert all(math.isclose(x, y, abs_tol=1e-9, rel_tol=1e-12)
                   for x, y in zip(actual, expected, strict=True)), (case, actual, expected)
    assert 0 < changed <= half < len(cases)
    print(f'Matched {len(cases)} Canada contacts, {half} inner passes and {changed} material changes.')


if __name__ == '__main__':
    main()
