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
    # Pass one visible object to the Windows triangle routine. The portable
    # scene receives the whole course, with all Iceland emitters active.
    oracle = leaf.CollisionLeafOracle()
    vm = oracle.engine(None)
    oracle.observe(vm, True)
    mesh = 0x810000
    vm.uc.mem_map(mesh, 0x10000)
    vm.write(leaf.CAMERA + 0x60, leaf.words(1))
    vm.write(leaf.VISIBLE, leaf.words(leaf.OBJ0))
    count = 0
    for track, name in [(0, 'CANADA'), (1, 'USA'), (2, 'CARIB'), (3, 'BRAZIL'), (5, 'ICELAND'), (6, 'JAPAN')]:
        base = ROOT/'build/port-assets/data/LEVELS'/name/name
        data = base.with_suffix('.MSH').read_bytes()
        placements = base.with_suffix('.PLC').read_bytes()
        rows, expected = [], []
        for off, kind, x, y, z in struct.iter_unpack('<5i', placements[4:]):
            kind &= 0xfff  # The upper PLC bits hold placement attributes.
            if kind not in (300, 302, 303, 305):
                continue
            x += 25600
            z += 25600
            n, faces = struct.unpack_from('<II', data, 4*off)
            vm.write(mesh, data[4*off:4*off+8+n*12+faces*44])
            oracle._write_obj(vm, leaf.OBJ0, 1, mesh, x, y, z, kind, 0)
            probes = list(product([-80, -79, -46, -1, 0, 37, 79, 80], [0], [-72, -35, 0, 26, 70]))
            if kind == 300:
                probes.extend(product([-30, -29, 0, 29, 30], [-190, -189, -30, -29, 29, 30, 189, 190], [0]))
            for dx, dy, dz in probes:
                point = (x+dx, y+dy, z+dz)
                vm.write(leaf.STACK, leaf.words(leaf.STOP, *point, 0))
                vm.uc.reg_write(leaf.UC_X86_REG_ESP, leaf.STACK)
                leaf.execute_reusable(vm.uc, leaf.ENTRY, leaf.STOP)
                code, = struct.unpack('<i', vm.uc.mem_read(leaf.STATE_VA, 4))
                assert code in (-1, kind)
                event = code-300 if code != -1 else 0
                if code == 300 or (kind == 300 and track == 5 and max(abs(dx), abs(dy), abs(dz)) < 30):
                    event = 300
                if code == 305:
                    event = int(abs(dx) < 80 and abs(dz) < 80)
                rows.append(' '.join(map(str, point)))
                expected.append(event)
        output = subprocess.check_output([BIN/'rd_scene_tests', str(track), '--footprints'],
                                         input='\n'.join(rows), text=True)
        for row, actual, wanted in zip(rows, map(int, output.split()), expected, strict=True):
            assert actual == wanted, (name, row, actual, wanted)
            count += 1
    print(f'Matched {count} hazard probes using original course triangles.')


def rolling_footprints():
    # The fourteen boulders overlap. Supply the entire group in placement
    # order so each probe can also hit the neighbouring object's triangle.
    oracle = leaf.CollisionLeafOracle()
    vm = oracle.engine(None)
    oracle.observe(vm, True)
    mesh = 0x810000
    vm.uc.mem_map(mesh, 0x10000)
    base = ROOT/'build/port-assets/data/LEVELS/AUSTRIA/AUSTRIA'
    data = base.with_suffix('.MSH').read_bytes()
    objects, points = [], []
    for off, kind, x, y, z in struct.iter_unpack('<5i', base.with_suffix('.PLC').read_bytes()[4:]):
        if kind & 0xfff != 304:
            continue
        x += 25600
        z += 25600
        n, faces = struct.unpack_from('<II', data, 4*off)
        size = 8 + n*12 + faces*44
        vm.write(mesh, data[4*off:4*off+size])
        obj = leaf.OBJ0 + 64*len(objects)
        oracle._write_obj(vm, obj, len(objects)+1, mesh, x, y, z, 304, 0)
        objects.append(obj)
        mesh += size
        for dx, dz in product([-120, -80, -40, 0, 40, 80, 120], repeat=2):
            points.append((x+dx, y, z+dz))
    assert len(objects) == 14
    vm.write(leaf.CAMERA+0x60, leaf.words(len(objects)))
    vm.write(leaf.VISIBLE, leaf.words(*objects))
    rows = '\n'.join(' '.join(map(str, point)) for point in points)
    output = subprocess.check_output([BIN/'rd_scene_tests', '4', '--footprints'], input=rows, text=True)
    hits = 0
    for point, actual in zip(points, map(int, output.split()), strict=True):
        vm.write(leaf.STACK, leaf.words(leaf.STOP, *point, 0))
        vm.uc.reg_write(leaf.UC_X86_REG_ESP, leaf.STACK)
        assert not leaf.execute_reusable(vm.uc, leaf.ENTRY, leaf.STOP)
        code, = struct.unpack('<i', vm.uc.mem_read(leaf.STATE_VA, 4))
        assert code in (-1, 304) and actual == max(code, 0), (point, code, actual)
        hits += actual == 304
    assert 0 < hits < len(points)
    print(f'Matched {len(points)} Austria hazard probes including {hits} hits.')


def main():
    footprints()
    rolling_footprints()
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
