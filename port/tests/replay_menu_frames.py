"""Compare complete indexed menu frames with Menu_DrawPageFrame on the same backdrop."""
import struct
import subprocess
import sys

from replay_lisa import ROOT, UC_X86_REG_ESP, machine, pefile, load_target, UC_X86_REG_FPCW, UC_X86_REG_FPTAG, run, words
from replay_pause_pixels import DATA, sprite_machine, styles
from replay_widgets import STATE, ROOTS, FONTS, MODE

FRAME, LAYER, BG, SHADE = 0x9c0000, 0x9d0000, 0x9e0000, 0x9f0000
ART = DATA / 'BALTAZAR/DATA'


def reference(cars=None, script=None, audio=None):
    cpu, write, live = sprite_machine(styles(), mini=True)
    cpu.reg_write(UC_X86_REG_FPCW, 0x37f)
    cpu.reg_write(UC_X86_REG_FPTAG, 0xffff)
    for pc in (0x4576b0, 0x410930, 0x403e70, 0x40c740):
        cpu.mem_write(pc, b'\x31\xc0\xc3')
    run(cpu, 0x404a60)
    # The original refreshes lock flags before registering the selected track.
    # Return its existing preloaded handle from Gfx_HandleOpDispatch.
    cpu.mem_write(0x456d40, b'\x8b\x44\x24\x08\xc3')
    write(0x4be840, FRAME)
    write(0x4be8b8, LAYER)
    write(0x4be81c, BG)
    write(0x4be610, SHADE)
    cpu.mem_write(SHADE, (ART / 'MENU.TAB').read_bytes())
    cpu.mem_map(0x1100000, 52*65536)
    # Edge buffers for the Windows scaled sprite rasterizer.
    cpu.mem_map(0x760000, 0x20000)
    write(0x51aa5c, 0x761000, 0x764000, 0x767000)
    write(0x51a9d8, 0x76a000, 0x76d000, 0x770000)
    serial = 0

    def sprite(data, offset, width, height, pitch, ox=0, oy=0):
        nonlocal serial
        address = 0x1100000 + serial*65536
        ident = 800 + serial
        serial += 1
        for y in range(height):
            start = offset+y*pitch
            cpu.mem_write(address+y*256, data[start:start+width])
        handle, desc = 0x9a0000+12*ident, 0x9b0000+64*ident
        write(0x990000+4*ident, desc)
        write(desc, 0, width, height, 0, address, 256)
        write(handle, ident, ox, oy)
        return handle

    system = (DATA / 'N_SYSGFX.PIC').read_bytes()
    write(0x563c58, 0x9a5000)
    write(0x9a5000, 0, 0, 20, 20)
    for i in range(4):
        write(0x54f960+4*i, sprite(system, 846+236+20*256*i, 20, 20, 256))
    write(0x4be824, sprite(system, 0xfb4e, 253, 58, 256, 0x7e80, 0x1d00))
    write(0x4be844, sprite(system, 0x1354e, 126, 106, 256, 0x3f00, 0x3500))
    write(0x4bf558, sprite((ART / 'IGN_LOGO.PIC').read_bytes(), 846, 173, 57, 173))
    flags = (ART / 'FLAGGOR.PIC').read_bytes()
    handles = [sprite(flags, 846+61*53*i, 61, 53, 61) for i in range(12)]
    tracks = (ART / 'TRK_SPR.PIC').read_bytes()
    previews = [sprite(tracks, 846+115*99*i, 115, 99, 115, 0x3980, 0x3980) for i in range(7)]
    for i in range(12):
        offset = 846 + i//4 * 44 * 256 + i%4 * 51
        write(0x4be7d0 + 4*i, sprite(system, offset, 51, 44, 256, 25*256, 22*256))
    # Render one snapshot. The packet replay covers the callbacks after composition.
    for address in (0x40cec0, 0x40d200):
        cpu.mem_write(address, bytes([0xc3]))
    slots = (23, 22, 20, 18, 17, 16, 15, 19, 14, 10, 11, 12, 13, 7, 8, 9, 21, 3, 4, 5, 6, 24, 0, 1, 2)

    if cars:
        cars.install(cpu, sprite, write)
    # The previous language screen left the sprite target and lookup
    # configured. During playback the background routine returns early.
    run(cpu, 0x456cc0, FRAME, 320, 320, 200, 8)
    write(0x63f2d8, SHADE)
    if script:
        from unicorn import UC_HOOK_CODE

        def advance(cpu, *_):
            cpu.mem_write(BG, script())

        cpu.hook_add(UC_HOOK_CODE, advance, begin=0x40c740, end=0x40c740)
    if audio is not None:
        from unicorn import UC_HOOK_CODE
        for pc in (0x403e70, 0x40c740):
            cpu.hook_add(UC_HOOK_CODE, lambda cpu, address, *_: audio.append(address), begin=pc, end=pc)
    previous = None

    def render(lang, page, selected, variant, timer, now, profile, background, *, intro=0., delta=0.,
               redraw=None, draft=b'ABZ'):
        addr = [ROOTS[lang] - (24-i)*24 for i in range(25)]
        addr[24] = ROOTS[0]
        write(0x4be768, *(addr[i] for i in slots))
        cpu.mem_write(0x4bf580, profile)
        write(0x4be60c, lang)
        write(0x49373c, now)
        cpu.mem_write(0x4be598, timer)
        write(0x4bf564, int(variant == 2))
        edit = variant if variant in (1, 3) else 0
        cpu.mem_write(STATE+0x36c, struct.pack('<H', edit))
        write(MODE, edit)
        cpu.mem_write(STATE, draft + b'\0' if edit == 1 else bytes(4))
        write(STATE+0x174, len(draft) if edit == 1 else 0)
        nonlocal previous
        write(0x4be58c, int(page != 14 or previous != 14) if redraw is None else redraw)
        previous = page
        write(STATE+0x104, selected, 320, 200)
        write(STATE+0x130, FONTS, 1, 0)
        write(STATE+0x2d0, addr[page])
        write(STATE+0x358, addr[page])
        write(addr[page]+20, selected)
        write(0x4be618, *(handles[i+6*(i == lang)] for i in range(5)))
        if page == 14:
            write(0x4be568, 1)
            write(0x50f9e4, 3 if variant < 16 else 4)
            write(0x4be718, int(variant >= 22))
            write(0x50f7a8, (variant - 10) % 6)
        if page == 18:
            items, = struct.unpack('<I', cpu.mem_read(addr[page]+16, 4))
            cpu.mem_write(items+26, struct.pack('<h', variant != 4))
        timer = variant - 100 + 27 if variant >= 100 else 0
        write(0x4be724, timer)
        if page == 15:
            slot = 0 if 0 < timer < 200 else selected
            write(0x4bf55c, previews[(1, 2, 3, 6, 4, 0, 5)[slot]])
            options, = struct.unpack('<I', cpu.mem_read(addr[9]+16, 4))
            write(options+8, profile[0x587])
            write(0x4be728, 1)
        if page in (16, 17):
            cars.prepare(addr, struct.unpack_from("<i", profile, 64 + 4*(17-page))[0], variant)
        cpu.mem_write(0x4be850, struct.pack('<d', intro))
        if script or audio is not None:
            cpu.mem_write(0x4beb40, struct.pack('<d', delta))
        cpu.mem_write(BG, background)
        run(cpu, 0x409fb0)
        run(cpu, 0x4010f0)
        assert not live
        if script:
            return cpu.mem_read(FRAME, 64000), struct.unpack('<d', cpu.mem_read(0x4bf570, 8))[0]
        return cpu.mem_read(FRAME, 64000)
    return render


def lobby_cases():
    for lang in range(6):
        for variant in range(10, 28):
            yield lang, 14, 0, variant, 0
        yield lang, 14, 0, 27, 0


def cases():
    for lang in (0, 2, 3, 4):
        yield lang, 24, 0, 0, 0
    for lang in range(6):
        for page, count in enumerate((2, 2, 2, 1, 1, 1, 1, 8, 8, 3, 6, 3, 7, 7, 0, 5, 0, 0, 4, 0, 2, 2, 7, 5)):
            for selected in range(count):
                yield lang, page, selected, 0, 0
        for page in (7, 8):
            yield lang, page, 0, 2, 0
            yield lang, page, 1, 3, 0
        for page in (12, 13):
            yield lang, page, 0, 1, 0
        yield lang, 18, 1, 4, 0
        for tier in (1, 2):
            for selected in range(5+tier):
                yield lang, 15, selected, 4+tier, 0
        for step in range(14):
            yield lang, 15, 1, 101+step*27, 0
        for card in range(16):
            yield lang, 23, 0, 0, 1080 + 168*card
    yield from lobby_cases()


def dispatch(binary):
    cpu = machine(pefile.PE(data=load_target(ROOT)[1]))
    inputs, expected = [], bytearray()
    for x in (-2147483648, -11, 0, 1, 160, 251, 320, 2147483647):
        for y in (-1, 0, 90, 136, 200, 2147483647):
            for transform in (None, (0., 0.), (.125, -1.25), (1., 3.14), (2.75, .75)):
                handle = (x+y) & 0xffffffff
                scale, angle = transform or (1., 0.)
                inputs.append(f'{int(bool(transform))} {handle} {x} {y} {scale} {angle}')
                args = struct.unpack('<II', struct.pack('<ff', scale, angle)) if transform else ()
                run(cpu, 0x40b7d0 if transform else 0x40b7a0, handle, x, y, *args, stop=0x456d20)
                sp = cpu.reg_read(UC_X86_REG_ESP)
                image, pos, xf = struct.unpack('<3I', cpu.mem_read(sp+4, 12))
                expected.extend(words(image) + cpu.mem_read(pos, 8) + words(int(bool(xf))))
                expected.extend(cpu.mem_read(xf, 8) if xf else struct.pack('<ff', 1., 0.))
    actual = subprocess.check_output([binary, '--menu-sprites'], input=('\n'.join(inputs)+'\n').encode())
    assert actual == expected
    print(f'Matched {len(inputs)} Windows sprite dispatches.')


def main():
    binary = sys.argv[1] if len(sys.argv) > 1 else ROOT / 'port/build-san/rd_camera_tests'
    dispatch(binary)
    inputs = list(cases())
    frames = subprocess.check_output([binary, '--menu-frames'],
                                     input=''.join('%d %d %d %d %d\n' % row for row in inputs).encode())
    render = reference()
    pos = 0
    for i, (lang, page, selected, variant, idle) in enumerate(inputs):
        profile = frames[pos:pos+1431]
        timer = frames[pos+1431:pos+1439]
        pos += 1439
        actual = frames[pos:pos+64000]
        pos += 64000
        background = bytes(64000)
        if page != 24:
            background = frames[pos:pos+64000]
            pos += 64000
        expected = render(lang, page, selected, variant, timer, (i+1)*16, profile, background)
        if actual != expected:
            diffs = [(n%320, n//320, a, b) for n,(a,b) in enumerate(zip(actual, expected)) if a != b]
            raise AssertionError((inputs[i], len(diffs), diffs[:5]))
    assert pos == len(frames)
    print(f'Matched {len(inputs)} complete Windows menu frames.')


if __name__ == '__main__':
    main()
