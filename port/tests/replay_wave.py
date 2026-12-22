"""Compare transition pixels using the Windows gradient builder and both wave routines."""
import argparse
import json
import os
from pathlib import Path
import subprocess
import tempfile
import sys
import zlib

from replay_driving import BINARY, ROOT

sys.path[:0] = [str(ROOT / 'tests'), str(ROOT / 'tools')]
from port_cd import compile_win32_helper
from transition_wave.oracle import (Wave, MENU, RACE, BUFFER, END, LIGHT, GRADIENT, COLORS,
                                    BLEND, INITIAL, LOOKUP, MODE, MENU_FB, STOP, words,
                                    arguments, UC_X86_REG_EIP, UC_X86_REG_FPCW, UC_X86_REG_FPTAG)

RESOLUTIONS = [(320, 200), (640, 480), (800, 600)]


def gradient(oracle):
    vm = oracle.mapped((), None)
    vm.mem_map(BUFFER, END - BUFFER)
    # Return the mapped gradient storage from Mem_Calloc.
    vm.mem_write(0x45afb0, b'\xb8' + words(GRADIENT) + b'\xc3')
    vm.emu_start(0x4200e0, STOP, count=40000000)
    assert vm.reg_read(UC_X86_REG_EIP) == STOP and vm.mem_read(LIGHT, 4) == words(GRADIENT)
    return bytes(vm.mem_read(GRADIENT, 324000))


def menu_reference(oracle, width, height, progress, texture, shade):
    vm = oracle.mapped(arguments(MENU, progress), None)
    vm.reg_write(UC_X86_REG_FPCW, 0x27f)
    vm.reg_write(UC_X86_REG_FPTAG, 0xffff)
    vm.mem_map(BUFFER, END - BUFFER)
    vm.mem_write(BUFFER, INITIAL[:width * height])
    vm.mem_write(GRADIENT, texture)
    vm.mem_write(LIGHT, words(GRADIENT))
    vm.mem_write(COLORS, shade)
    vm.mem_write(BLEND, words(COLORS))
    vm.mem_write(0x4be874, words(0))
    vm.mem_write(MODE, words(RESOLUTIONS.index((width, height))))
    vm.mem_write(MENU_FB, words(BUFFER))
    vm.emu_start(MENU, STOP, count=40000000)
    assert vm.reg_read(UC_X86_REG_EIP) == STOP
    return vm.mem_read(BUFFER, width * height)


def race_reference(texture):
    source = (ROOT / 'decomp/src/race.c').read_text()
    start = source.index('const double g_raceWaveCoefficients[5]')
    end = source.index('/* @original Race_ShadeBlit', start)
    harness = Path(__file__).with_name('replay_wave_race.c').read_text()
    exe = compile_win32_helper('race-wave-hardware', harness.replace('/* RACE_WAVE_BODY */', source[start:end]),
                              ['KERNEL32.LIB'])
    output = subprocess.check_output(['wine', exe], input=texture, timeout=60,
                                     env=dict(os.environ, WINEDEBUG='-all'))
    anchor, *lines = output.splitlines()
    # This full-buffer CRC was measured with the authenticated original
    # bytes, including the native x87 rounding at the wave edge.
    assert anchor == b'1395524009'
    records = [tuple(map(int, line.split())) for line in lines]
    cases = [(w, h, step) for w, h in RESOLUTIONS for step in range(-1, 101)]
    assert [record[:3] for record in records] == cases
    return records


def race_frames(records):
    for width, height, progress, expected in records:
        size = width * height
        header = f'{width} {height} 0 {progress}\n'.encode()
        frame = subprocess.check_output([BINARY.with_name('rd_camera_tests'), '--wave'],
                                        input=header + INITIAL[:size] + LOOKUP)
        assert len(frame) == size
        actual = zlib.crc32(frame + INITIAL[size:])
        assert actual == expected, (width, height, progress, expected, actual)
    print(f'Matched {len(records)} race wave frame checksums against native Windows x87.')


def live():
    with tempfile.TemporaryDirectory(dir=os.environ['RACING_BUILD_SCRATCH']) as folder:
        def frame(ticks):
            out = Path(folder) / f'{ticks}.tga'
            subprocess.run([BINARY, '--ticks', str(ticks), '--frame-out', out,
                            *(['--tap', '28'] * 4)], check=True)
            data = out.read_bytes()
            palette, pixels = data[18:786], data[786:]
            if ticks == 90:
                # Race_RenderViewportFrame applies the four corners after the opening
                # wave. Its covered rows use PAN row 20 before this pass.
                assets = ROOT / 'build/port-assets/data'
                system = (assets / 'N_SYSGFX.PIC').read_bytes()[846:]
                table = (assets / 'LEVELS/CANADA/CANADA.PAN').read_bytes()
                assert set(table[20*256:21*256]) == {0}
                expected = bytearray(64000)
                for tile in range(4):
                    for y in range(20):
                        for x in range(20):
                            src = system[(tile*20 + y)*256 + 236 + x]
                            offset = (tile//2*180+y)*320 + tile%2*300 + x
                            expected[offset] = table[src*256]
                assert pixels[:6400] == expected[:6400] and pixels[-6400:] == expected[-6400:]
            return bytes(max(palette[i*3:i*3+3]) for i in pixels)

        closing, closed, opening, grid = map(frame, (32, 50, 90, 160))
        assert max(closing[:20*320]) == 0 and max(closing[180*320:]) == 0
        for image in (closing, opening):
            assert max(image[80*320:120*320]) > 100
        assert not any(closed) and max(grid[:20*320]) > 100
    print('Checked live menu close, blackout and Canada grid reveal')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--report', type=Path, help='Save the matched Windows race wave checksums')
    args = parser.parse_args()
    texture = gradient(Wave(ROOT, RACE))
    assert subprocess.check_output([BINARY.with_name('rd_camera_tests'), '--gradient']) == texture
    print(f'Matched all {len(texture)} Windows gradient bytes.')
    count = 0
    oracle = Wave(ROOT, MENU)
    shade = (ROOT / 'build/port-assets/data/BALTAZAR/DATA/MENU.TAB').read_bytes()
    for width, height in RESOLUTIONS:
        for progress in [-1, *range(41), 60, 99, 0.01, 13.375, 39.98]:
            header = f'{width} {height} 1 {progress}\n'.encode()
            got = subprocess.check_output([BINARY.with_name('rd_camera_tests'), '--wave'],
                                          input=header + INITIAL[:width * height] + shade)
            want = menu_reference(oracle, width, height, progress, texture, shade)
            if got != want:
                differences = [i for i, (a, b) in enumerate(zip(got, want, strict=True)) if a != b]
                raise AssertionError((header, len(differences), divmod(differences[0], width)))
            count += 1
    print(f'Matched {count} complete Windows menu transition frames.')
    records = race_reference(texture)
    race_frames(records)
    live()
    if args.report:
        args.report.write_text(json.dumps(dict(menu_frames=count, race_frames=len(records), checksums=records),
                                          indent=2) + '\n')


if __name__ == '__main__':
    main()
