"""Compare track edge extraction and wall response to Windows."""
import math
import random
import struct
import subprocess
import sys

from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
from unicorn.x86_const import (UC_X86_REG_ESP, UC_X86_REG_FPTAG, UC_X86_REG_EIP,
                              UC_X86_REG_EAX, UC_X86_REG_FPCW)
from replay_road import ROOT, STACK, STOP, pefile, load_target

sys.path.insert(0, str(ROOT / 'tests'))
from race_dynamics_clearance.run import CASES, ClearanceOracle

BIN = ROOT / 'port/build-san'


def extra_edge_cases():
    tri = [(0, 0, 0), (100, 0, 0), (0, 0, 100)]
    extra = []
    # Exact mode=0 vertical limits for all 7 tracks (0..6): 350, 350, 200, 450, 350, 350, 125.
    limits = (350, 350, 200, 450, 350, 350, 125)
    for track, lim in enumerate(limits):
        for dy in (lim - 1, lim):
            extra.append((f'track-{track}-dy-{dy}', dict(
                x=0, y=0, z=0, track=track, mode=0,
                objs=[dict(px=0, py=dy, pz=0, opt_a=0, mat=0, verts=tri, tris=[(0, 0, 1, 2)])])))
    # mode=1 vertical limit (2500) and horizontal limit (700).
    for dy, px in ((2499, 699), (2500, 699), (0, 700)):
        extra.append((f'mode1-dy-{dy}-px-{px}', dict(
            x=0, y=0, z=0, track=6, mode=1,
            objs=[dict(px=px, py=dy, pz=0, opt_a=0, mat=0, verts=tri, tris=[(0, 0, 1, 2)])])))
    # Material filter boundaries in both mode=0 and mode=1.
    for mode in (0, 1):
        for mat in (0, 39, 40, 99, 100, 101, 109, 110, 131, 132):
            extra.append((f'mode-{mode}-mat-{mat}', dict(
                x=0, y=0, z=0, track=0, mode=mode,
                objs=[dict(px=0, py=0, pz=0, opt_a=0, mat=mat, verts=tri, tris=[(mat, 0, 1, 2)])])))
    # option_a boundary: 99 included vs 100 skipped.
    for opt in (99, 100):
        extra.append((f'opt-{opt}', dict(
            x=0, y=0, z=0, track=0, mode=0,
            objs=[dict(px=0, py=0, pz=0, opt_a=opt, mat=0, verts=tri, tris=[(0, 0, 1, 2)])])))
    # Reversed shared edge cancellation (< 16 tolerance cancelled vs >= 16 kept).
    for shift in (15, 16):
        extra.append((f'cancel-shift-{shift}', dict(
            x=0, y=0, z=0, track=0, mode=0,
            objs=[dict(px=0, py=0, pz=0, opt_a=0, mat=0,
                       verts=[(0, 0, 0), (100, 0, 0), (0, 0, 100), (100 + shift, 0, 100)],
                       tris=[(0, 0, 1, 2), (0, 2, 1, 3)])])))
    return extra


def edges():
    all_cases = list(CASES) + extra_edge_cases()
    win = ClearanceOracle()
    vm = win.engine(None)
    rows, refs = [], []
    for name, case in all_cases:
        out = win.observe(vm, True, **case)['final']
        refs.append([out['ret'], *out['out']])
        row = [case[k] for k in ('x', 'y', 'z', 'track', 'mode')]
        row.extend([0, 0, len(case['objs'])])
        for obj in case['objs']:
            verts = obj['verts']
            tris = obj.get('tris', [(obj['mat'], 0, 1, 2)])
            mesh = struct.pack('<ii', len(verts), len(tris))
            for vertex in verts:
                mesh += struct.pack('<3i', *vertex)
            for m, a, b, c in tris:
                mesh += struct.pack('<4I28x', m << 16, a, b, c)
            row.extend([obj['px'], obj['py'], obj['pz'], obj['opt_a'], 0, len(mesh), *mesh])
        rows.append(' '.join(map(str, row)))
    lines = subprocess.check_output([BIN/'rd_ground_tests', '--edges'],
                                    input='\n'.join(rows), text=True).splitlines()
    for (name, _), ref, line in zip(all_cases, refs, lines, strict=True):
        assert ref == list(map(float, line.split())), (name, ref, line)
    print(f'Matched {len(lines)} Windows clearance edge lists')


def response():
    pe = pefile.PE(data=load_target(ROOT)[1])
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(pe.OPTIONAL_HEADER.ImageBase, pe.OPTIONAL_HEADER.SizeOfImage)
    cpu.mem_write(pe.OPTIONAL_HEADER.ImageBase, pe.get_memory_mapped_image())
    cpu.mem_map(0x900000, 0x40000)
    car, walls = 0x920000, 0x921000

    def call(entry, payload):
        cpu.mem_write(STACK, struct.pack('<I', STOP) + payload)
        cpu.reg_write(UC_X86_REG_ESP, STACK)
        cpu.reg_write(UC_X86_REG_FPCW, 0x27f)
        cpu.reg_write(UC_X86_REG_FPTAG, 0xffff)
        cpu.emu_start(entry, STOP, count=50000)
        assert cpu.reg_read(UC_X86_REG_EIP) == STOP
        return cpu.reg_read(UC_X86_REG_EAX)

    rows, refs = [], []
    u = random.Random(428).uniform
    for i in range(480):
        angle, yaw, vx, vz, scale = u(-3,3), u(-2,2), u(-30,30), u(-30,30), u(1,1.9)
        count = i % 6
        segments = [u(-95,95) for _ in range(count*4)]
        row = [angle, yaw, vx, vz, scale, count, *segments]
        rows.append(' '.join(map(str, row)))
        cpu.mem_write(car, bytes(464))
        cpu.mem_write(car, struct.pack('<3d', 1200, 8000, .6))
        cpu.mem_write(car+0x28, struct.pack('<2d', angle, yaw))
        cpu.mem_write(car+0x78, struct.pack('<2d', vx, vz))
        cpu.mem_write(car+0xf0, struct.pack('<9d', -2,-2,2,2,-1,1,1,-1,4))
        if count:
            cpu.mem_write(walls, struct.pack(f'<{len(segments)}d', *segments))
        call(0x40fee0, struct.pack('<Id', car, scale))
        result = call(0x40f960, struct.pack('<III', car, walls, count))
        refs.append([result, *(struct.unpack('<d', cpu.mem_read(car+off, 8))[0]
                               for off in (0x68, 0x70, 0x78, 0x80, 0x30, 0x1b8))])
    lines = subprocess.check_output([BIN/'rd_dynamics_tests', '--walls'],
                                    input='\n'.join(rows), text=True).splitlines()
    for i, (ref, line) in enumerate(zip(refs, lines, strict=True)):
        for expected, actual in zip(ref, map(float, line.split()), strict=True):
            if not math.isclose(expected, actual, abs_tol=1e-9, rel_tol=1e-11):
                raise AssertionError((i, ref, line))
    hits = sum(r[0] for r in refs)
    impulses = sum(r[-1] > 0 for r in refs)
    assert 0 < impulses < hits < len(lines)
    print(f'Matched {len(lines)} Windows wall cases including {hits} contacts and {impulses} impacts')


if __name__ == '__main__':
    edges()
    response()
