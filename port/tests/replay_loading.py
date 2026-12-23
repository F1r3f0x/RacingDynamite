"""Check every loading progress update against Windows with live panel artwork."""
from itertools import product
import struct
import subprocess
import sys

from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_ESP
from replay_lisa import run
from replay_pause_pixels import sprite_machine, styles
from replay_driving import ROOT, BINARY

sys.path.insert(0, str(ROOT / 'tests'))
from race_loading.progress import (PICTURE, FRAME, SOURCE, PRESENT, SHADE,
                                   BACKGROUND, SETTINGS, STRIDE, LOAD,
                                   UC_X86_REG_FPCW, UC_X86_REG_FPTAG)

STEPS = [0, 0, 5, 12, 18, 25, 30, 34, 40, 46, 52, 60, 70, 75, 78, 81, 84, 90, 95, 100]
TRACKS = ['CANADA', 'USA', 'CARIB', 'BRAZIL', 'AUSTRIA', 'ICELAND', 'JAPAN']


def loading_screen(system):
    cpu, write, live = sprite_machine(styles())
    layer, atlas, col = 0x1100000, 0x1180000, 0x11d0000
    cpu.mem_map(layer, 0xe0000)
    cpu.mem_map(PICTURE, 0x30000)
    write(STRIDE, 320)
    write(0x563c10, 200)
    write(SOURCE, layer)
    write(SHADE, 0x730000)
    write(BACKGROUND, PICTURE)
    write(0x54f900, col)
    write(0x563c58, 0x9a5000)
    write(0x9a5000, 236, 0, 20, 20)
    # Register the original four corner sprites and cursor at 256-byte pitch.
    for i in range(5):
        w, h, offset = (61, 58, 0xc1e7) if i == 4 else (20, 20, 846+236+i*20*256)
        ident, pixels = 800+i, atlas + i*65536
        desc, handle = 0x9b0000+64*ident, 0x9a0000+12*ident
        for row in range(h):
            start = offset + row*256
            cpu.mem_write(pixels + row*256, system[start:start+w])
        write(0x990000 + 4*ident, desc)
        write(desc, 0, w, h, 0, pixels, 256)
        write(handle, ident, 0, 0)
        write(0x552d84 if i == 4 else 0x54f960+i*4, handle)

    def capture(vm, address, size, data):
        if address == PRESENT:
            events.append(bytes(vm.mem_read(FRAME, 64000)))
        else:
            ptr, = struct.unpack('<I', vm.mem_read(vm.reg_read(UC_X86_REG_ESP)+4, 4))
            events.append(bytes(vm.mem_read(ptr, 768)))

    for pc in (PRESENT, 0x456c40):
        cpu.mem_write(pc, b'\xc3')
        cpu.hook_add(UC_HOOK_CODE, capture, begin=pc, end=pc)

    def compose(track, language, picture, shade, palette):
        nonlocal events
        events = []
        cpu.reg_write(UC_X86_REG_FPCW, 0x27f)
        cpu.reg_write(UC_X86_REG_FPTAG, 0xffff)
        cpu.mem_write(PICTURE, picture)
        cpu.mem_write(0x730000, shade)
        cpu.mem_write(col, palette)
        cpu.mem_write(layer, b'\xaa' * 480000)
        write(SETTINGS + 0x593, language)
        write(0x552fc4, track)
        run(cpu, 0x418650)
        assert len(events) == 3 and not live
        for step in STEPS[2:]:
            run(cpu, LOAD, step)
        assert len(events) == 1 + len(STEPS)
        return events, bytes(cpu.mem_read(layer, 64000))

    events = []
    return compose


def main():
    data = ROOT / 'build/port-assets/data'
    system = (data / 'N_SYSGFX.PIC').read_bytes()
    compose = loading_screen(system)
    font = (data / 'BALTAZAR/DATA/RED_LITE.LFT').read_bytes()
    advances = struct.unpack_from('<224H', font, 12 + 224*4 + 768)
    labels = [b'LOADING', b'LADE...', b'CARICAMENTO', b'CARGANDO', b'LADDAR', b'CHARGEMENT']
    for (index, track), language in product(enumerate(TRACKS), range(6)):
        stream = subprocess.check_output([BINARY.with_name('rd_camera_tests'), '--loading'],
                                         input=f'{index} {language}\n'.encode())
        # The first advancing race tick presents the cleared surface after the loading flips.
        stride = 768 + 64000
        end = stride * (len(STEPS) + 1)
        frames = [stream[i+768:i+stride] for i in range(0, end, stride)]
        layer, width = stream[end:end+64000], int(stream[end+64000:])
        assert width == sum(advances[c-32] for c in labels[language]), (track, language, width)
        assert len(frames) == len(STEPS) + 1
        assert frames[0] == frames[1] and frames[0] != frames[-2]
        assert frames[-1] == bytes(64000), (track, language, 'first race presentation')
        base = ROOT / 'build/port-assets/data/LEVELS' / track / track
        picture, shade = base.with_suffix('.PIC').read_bytes(), base.with_suffix('.PAN').read_bytes()
        events, strips = compose(index, language, picture, shade, base.with_suffix('.COL').read_bytes())
        assert strips == layer, (track, language, 'progress strips')
        for i, (actual, wanted) in enumerate(zip(frames[:-1], events[1:], strict=True)):
            assert stream[i*stride:i*stride+768] == events[0], (track, language, i, 'palette')
            if actual != wanted:
                diffs = [(i%320, i//320, a, b) for i, (a, b) in enumerate(zip(actual, wanted)) if a != b]
                raise AssertionError((track, language, i, len(diffs), diffs[:6]))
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
    print('Matched 840 complete Windows loading frames and palettes across seven tracks and six languages.')


if __name__ == '__main__':
    main()
