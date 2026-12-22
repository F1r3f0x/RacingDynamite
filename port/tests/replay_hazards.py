"""Compare scenery clocks, crash spins and terrain impulses with Windows."""
from itertools import product
import math
import struct
import subprocess
import sys

from replay_lean import BIN, ROOT

sys.path.insert(0, str(ROOT / 'tests'))
from race_collision_leaf import run as leaf
from race_physics_tick.run import PhysicsTickOracle
from scenery_source.run import FRAMES, ROWS, Scenery


def run(mode, rows):
    data = '\n'.join(' '.join(map(str, row)) for row in rows)
    return subprocess.check_output([BIN/'rd_dynamics_tests', mode],
                                   input=data, text=True).splitlines()


def footprints():
    # Visibility order belongs to the renderer. Feed the same ordered
    # candidates to the original triangle leaf as the Linux race uses.
    oracle = leaf.CollisionLeafOracle()
    vm = oracle.engine(None)
    oracle.observe(vm, True)
    mesh_start = 0x810000
    vm.uc.mem_map(mesh_start, 0x10000)
    vm.write(leaf.STACK, leaf.words(leaf.STOP, 0, 0, 0, 0))
    count = 0
    for track, name in enumerate(('CANADA', 'USA', 'CARIB', 'BRAZIL', 'AUSTRIA', 'ICELAND', 'JAPAN')):
        base = ROOT/'build/port-assets/data/LEVELS'/name/name
        data = base.with_suffix('.MSH').read_bytes()
        placements = base.with_suffix('.PLC').read_bytes()
        objects, points = {}, []
        mesh = mesh_start
        for placement, (off, word, x, y, z) in enumerate(struct.iter_unpack('<5i', placements[4:])):
            kind = word & 0xfff
            if not 300 <= kind < 350:
                continue
            x += 25600
            z += 25600
            n, faces = struct.unpack_from('<II', data, 4*off)
            size = 8 + n*12 + faces*44
            vm.write(mesh, data[4*off:4*off+size])
            obj = leaf.OBJ0 + 64*len(objects)
            oracle._write_obj(vm, obj, placement, mesh, x, y, z, kind, 0)
            objects[placement] = (obj, kind, x, y, z)
            mesh += size
            if kind == 304:
                probes = list(product(range(-120, 121, 40), [0], range(-120, 121, 40)))
                probes.extend(product([-80, 0, 80], [-196, -190, -189, 189, 190, 196], [-80, 0, 80]))
            else:
                probes = list(product([-80, -79, -46, -1, 0, 37, 79, 80], [0], [-72, -35, 0, 26, 70]))
                if kind == 300:
                    probes.extend(product([-30, -29, 0, 29, 30], [-190, -189, -30, -29, 29, 30, 189, 190], [0]))
            points.extend((x+dx, y+dy, z+dz) for dx, dy, dz in probes)
        rows = '\n'.join(' '.join(map(str, point)) for point in points)
        output = subprocess.check_output([BIN/'rd_scene_tests', str(track), '--footprints'],
                                         input=rows, text=True)
        for point, line in zip(points, output.splitlines(), strict=True):
            actual, *visible = map(int, line.split())
            px, py, pz = point
            impact = 0
            query = False
            for _, kind, x, y, z in objects.values():
                if px-x >= 200 or pz-z >= 200:
                    continue
                if track == 5 and kind == 300:
                    if max(abs(px-x), abs(py-y), abs(pz-z)) < 30:
                        impact = 300
                    continue
                query = True
                break
            expected = impact
            if query:
                vm.write(leaf.VISIBLE, leaf.words(*(objects[i][0] for i in visible)))
                vm.write(leaf.CAMERA+0x60, leaf.words(len(visible)))
                vm.write(leaf.STACK, leaf.words(leaf.STOP, *point, 0))
                vm.uc.reg_write(leaf.UC_X86_REG_ESP, leaf.STACK)
                assert not leaf.execute_reusable(vm.uc, leaf.ENTRY, leaf.STOP)
                code, = struct.unpack('<i', vm.uc.mem_read(leaf.STATE_VA, 4))
                if code in (300, 304):
                    expected = code
                elif not impact and 301 <= code <= 303:
                    expected = code-300
                elif not impact and code == 305:
                    expected = int(any(kind == 305 and abs(px-x) < 80 and abs(pz-z) < 80
                                       for _, kind, x, _, z in objects.values()))
            assert actual == expected, (name, point, visible, actual, expected)
        count += len(points)
    print(f'Matched {count} hazard probes against the Windows triangle routine in visible-object order.')


def main():
    footprints()
    scenery = Scenery()
    vm = scenery.engine(None)
    rows = list(product([302, 305], [0, 1, 2, 39, 40, 41], [0, 1, 2, 14, 15], [1, 14, 219]))
    rows += list(product([300, 301, 303, 304, 306], [0, 41], [0, 2], [1]))
    rows += list(product([302, 305], [-1, 2**31-1], [-1, 0, 2**31-1], [219]))
    smoke = sparks = paired = 0
    for args, line in zip(rows, run('--emitters', rows), strict=True):
        kind, timer, phase, seed = args
        result = scenery.observe(vm, True, 'portable', kind=kind, timer=timer, phase=phase,
                                 seed=seed, cw=0x27f)
        clock = struct.unpack('<ii', vm.uc.mem_read(ROWS+8, 8))
        expected = [*clock, result['final']['seed']]
        paired += len(scenery.packets) == 2
        for packet in scenery.packets:
            words = struct.unpack('<25i', packet)
            expected.extend(words[:9])
            if words[0] == 5:
                sparks += 1
                expected.extend((*words[12:16], words[19]))
            else:
                assert words[0] == 1 and words[14] in (FRAMES, FRAMES + 144)
                smoke += 1
                expected.extend((words[9], *words[11:14], (words[14] - FRAMES)//16, words[22]))
        assert list(map(int, line.split())) == expected, (args, expected, line)
    assert smoke and sparks and paired
    print(f'Matched {len(rows)} Windows scenery clocks, {smoke} smoke and {sparks} spark packets, '
          f'including {paired} paired emissions.')

    oracle = PhysicsTickOracle()
    vm = oracle.engine(None)
    impacts = list(product([300, 304], [-1850, -153.125, -.0009, 0, 51, 322.875]))
    for (code, height), line in zip(impacts, run('--impact', impacts), strict=True):
        result = oracle.observe(vm, True, src_cnt=1, ground_code=code, y=height)
        packet, = [e for e in result['accesses'] if e[0] == 'particle']
        wreck, _, tumble = result['final']['flags']
        assert tuple(map(int, line.split())) == (wreck, tumble, *packet[1:8])
        if code == 300:
            assert packet[8] == 1
    print('Matched twelve Windows scenery wreck requests including fractional heights.')
    # The Windows physics fixture returns a constant for every random draw.
    # Select seeds whose two successive samples match for the bounce case.
    def repeated():
        for seed in range(200000):
            first = (seed * 214013 + 2531011) & 0xffffffff
            second = (first * 214013 + 2531011) & 0xffffffff
            if (first >> 16 & 16383) == (second >> 16 & 16383):
                yield seed, (first >> 16 & 16383) / 16384

    samples = dict(repeated())
    assert samples
    cases = [(0, step, 0, 12, 1) for step in range(1, 81)]
    cases += [(event, 0, 0, speed, 1) for event, speed in product([1, 3], [-9, -2, 0, 12])]
    cases += [(2, 0, 0, speed, seed) for seed, speed in product(samples, [-9, 0, 12])]
    cases += [(0, 0, 199, 12, 1)]
    for case, line in zip(cases, run('--terrain', cases), strict=True):
        event, spin, crush, speed, seed = case
        result = oracle.observe(vm, True, src_cnt=int(bool(event)), ground_code=300+event,
                                spin=spin, timer558=crush, speed=speed, rand=samples.get(seed, .25))
        f = result['final']
        expected = (f['spin'], f['pitch'], f['mesh_state'][0], f['speed'], f['air'], f['cam_speed'])
        for a, b in zip(expected, map(float, line.split()), strict=True):
            assert math.isclose(a, b, abs_tol=5.1e-7), (case, expected, line)
    print(f'Matched {len(cases)} Windows spin, bounce, flattening and recovery updates.')
    for track, count in [(0, 4), (1, 6), (2, 4), (3, 2), (5, 7), (6, 1)]:
        assert int(subprocess.check_output([BIN/'rd_scene_tests', str(track), '--hazards'])) == count
    print('Checked 24 placed hazards on six tracks.')


if __name__ == '__main__':
    main()
