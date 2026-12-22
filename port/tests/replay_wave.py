"""Compare transition pixels using the Windows gradient builder and both wave routines."""
import os
from pathlib import Path
import subprocess
import tempfile
import sys

from replay_driving import BINARY, ROOT

sys.path.insert(0, str(ROOT / 'tests'))
from transition_wave.oracle import (Wave, MENU, RACE, BUFFER, SCREEN, END, LIGHT, GRADIENT, COLORS,
                                    BLEND, SHADE, INITIAL, MODE, MENU_FB, WIDTH, HEIGHT, STOP, words,
                                    arguments, UC_X86_REG_EIP, UC_X86_REG_FPCW, UC_X86_REG_FPTAG)


def gradient(oracle):
    vm = oracle.mapped((), None)
    vm.mem_map(BUFFER, END - BUFFER)
    # Return the mapped gradient storage from Mem_Calloc.
    vm.mem_write(0x45afb0, b'\xb8' + words(GRADIENT) + b'\xc3')
    vm.emu_start(0x4200e0, STOP, count=40000000)
    assert vm.reg_read(UC_X86_REG_EIP) == STOP and vm.mem_read(LIGHT, 4) == words(GRADIENT)
    return bytes(vm.mem_read(GRADIENT, 324000))


def reference(oracle, width, height, progress, texture, shade):
    menu = oracle.entry == MENU
    vm = oracle.mapped(arguments(oracle.entry, progress), None)
    vm.reg_write(UC_X86_REG_FPCW, 0x27f)
    vm.reg_write(UC_X86_REG_FPTAG, 0xffff)
    vm.mem_map(BUFFER, END - BUFFER)
    screen = BUFFER if menu else SCREEN
    vm.mem_write(screen, INITIAL[:width * height])
    vm.mem_write(GRADIENT, texture)
    vm.mem_write(LIGHT, words(GRADIENT))
    vm.mem_write(COLORS, shade)
    vm.mem_write(BLEND if menu else SHADE, words(COLORS))
    if menu:
        vm.mem_write(0x4be874, words(0))
        vm.mem_write(MODE, words({320: 0, 640: 1, 800: 2}[width]))
        vm.mem_write(MENU_FB, words(screen))
    else:
        vm.mem_write(WIDTH, words(width))
        vm.mem_write(HEIGHT, words(height))
    vm.emu_start(oracle.entry, STOP, count=40000000)
    assert vm.reg_read(UC_X86_REG_EIP) == STOP
    return vm.mem_read(screen, width * height)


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
    texture = gradient(Wave(ROOT, RACE))
    assert subprocess.check_output([BINARY.with_name('rd_camera_tests'), '--gradient']) == texture
    print(f'Matched all {len(texture)} Windows gradient bytes.')
    count = 0
    for entry, file in [(MENU, 'BALTAZAR/DATA/MENU.TAB'), (RACE, 'LEVELS/CANADA/CANADA.PAN')]:
        oracle = Wave(ROOT, entry)
        shade = (ROOT / 'build/port-assets/data' / file).read_bytes()
        for width, height in [(320, 200), (640, 480), (800, 600)]:
            steps = [-1, *range(41), 60, 99]
            if entry == MENU:
                steps.extend([0.01, 13.375, 39.98])
            for progress in steps:
                header = f'{width} {height} {int(entry == MENU)} {progress}\n'.encode()
                got = subprocess.check_output([BINARY.with_name('rd_camera_tests'), '--wave'],
                                              input=header + INITIAL[:width * height] + shade)
                want = reference(oracle, width, height, progress, texture, shade)
                if got != want:
                    differences = [i for i, (a, b) in enumerate(zip(got, want, strict=True)) if a != b]
                    raise AssertionError((header, len(differences), divmod(differences[0], width)))
                count += 1
    print(f'Matched {count} complete Windows menu and race transition frames')
    live()


if __name__ == '__main__':
    main()
