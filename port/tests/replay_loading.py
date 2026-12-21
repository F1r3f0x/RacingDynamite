"""Check every loading progress update against Windows with live panel artwork."""
from itertools import product
import struct
import subprocess
import sys

from replay_driving import ROOT, BINARY

sys.path.insert(0, str(ROOT / 'tests'))
from race_loading.progress import (ProgressOracle, PICTURE, FRAME, WIDTH, SOURCE, PRESENT, SHADE,
                                   BACKGROUND, FONT, SETTINGS, STRIDE, LOAD, words, execute,
                                   UC_X86_REG_FPCW, UC_X86_REG_FPTAG)

STEPS = [0, 0, 5, 12, 18, 25, 30, 34, 40, 46, 52, 60, 70, 75, 78, 81, 84, 90, 95, 100]
TRACKS = ['CANADA', 'USA', 'CARIB', 'BRAZIL', 'AUSTRIA', 'ICELAND', 'JAPAN']


def main():
    oracle = ProgressOracle(ROOT)
    data = ROOT / 'build/port-assets/data'
    system = (data / 'N_SYSGFX.PIC').read_bytes()
    font = (data / 'BALTAZAR/DATA/RED_LITE.LFT').read_bytes()
    advances = struct.unpack_from('<224H', font, 12 + 224*4 + 768)
    labels = [b'LOADING', b'LADE...', b'CARICAMENTO', b'CARGANDO', b'LADDAR', b'CHARGEMENT']
    for (index, track), language in product(enumerate(TRACKS), range(6)):
        stream = subprocess.check_output([BINARY.with_name('rd_camera_tests'), '--loading'],
                                         input=f'{index} {language}\n'.encode())
        frames = [stream[i:i+64000] for i in range(0, len(stream), 64000)]
        width = int(frames.pop())
        layer = frames.pop()
        assert width == sum(advances[c-32] for c in labels[language]), (track, language, width)
        assert len(frames) == len(STEPS) + 1
        assert frames[0] == frames[1] and frames[0] != frames[-2]
        base = ROOT / 'build/port-assets/data/LEVELS' / track / track
        picture, shade = base.with_suffix('.PIC').read_bytes(), base.with_suffix('.PAN').read_bytes()
        assert frames[0][80*320:180*320] == bytes(shade[c] for c in picture[846+80*320:846+180*320])
        # The title pass shades the corners a second time. The cursor follows it.
        for tile in range(4):
            for row in range(20):
                for col in range(20):
                    offset = ((tile//2)*180+row)*320 + (tile%2)*300+col
                    texel = system[846+(tile*20+row)*256+236+col]
                    assert frames[0][offset] == shade[shade[texel*256+picture[846+offset]]]
        for row in range(58):
            for col in range(60):
                offset = (row+1)*320 + 44+col
                texel = system[0xc1e7+row*256+col]
                base_color = shade[texel*256+shade[picture[846+offset]]]
                if 4 <= row+1 < 29:
                    base_color = shade[layer[(row+1-4+50)*320+44+col]*256+base_color]
                assert frames[0][offset] == base_color, (track, row, col)
        # At 0%, the split is at x=106. Inside the restored rectangle the
        # initial input comes exclusively from the original track picture.
        for row in range(27):
            for x in range(104, 295):
                offset = row*320 + x
                expected = picture[846+offset]
                if row >= 4:
                    src_y = row - 4 + (50 if x < 106 else 100)
                    expected = shade[layer[src_y*320+x]*256+expected]
                assert frames[0][offset] == expected, (track, language, row, x)
        # Start with the composed screen, then let Windows restore the label
        # area and apply both real shade blits on every successive update.
        previous = frames[0]
        for step, actual in zip(STEPS[2:], frames[2:-1], strict=True):
            vm = oracle.mapped((step,), None)
            vm.reg_write(UC_X86_REG_FPCW, 0x27f)
            vm.reg_write(UC_X86_REG_FPTAG, 0xffff)
            vm.mem_map(PICTURE, 0x30000)
            vm.mem_write(PICTURE, picture)
            vm.mem_write(0x720000, layer)
            vm.mem_write(0x730000, shade)
            vm.mem_write(FRAME, previous)
            for addr, value in [(BACKGROUND, PICTURE), (STRIDE, 320), (FONT+4, 1),
                                (SETTINGS+0x593, language), (SOURCE, 0x720000), (SHADE, 0x730000)]:
                vm.mem_write(addr, words(value))
            vm.mem_write(WIDTH, b'\xb8' + words(width) + b'\xc3')
            vm.mem_write(PRESENT, b'\xc3')
            assert not execute(vm, LOAD, (step,))
            previous = bytes(vm.mem_read(FRAME, 64000))
            assert actual == previous, (track, step)
    print('Matched 756 Windows loading updates across all seven tracks and six languages')


if __name__ == '__main__':
    main()
