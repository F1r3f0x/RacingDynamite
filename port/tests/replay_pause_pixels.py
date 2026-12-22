"""Compare pause layers and shaded race pixels using Windows fonts and menu code."""
import struct
import subprocess

from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP,
                               UC_X86_REG_FPCW, UC_X86_REG_FPTAG)
from replay_pause_layout import ROOT, STACK, STOP, pefile, load_target, public, calls
from replay_menu_panels import CALLOC, FREE, TAIL, HEAD, BUFFER, MAP, words
from menu_init_data.run import Menu

BINARY = ROOT / 'port/build-san/rd_camera_tests'
DATA = ROOT / 'build/port-assets/data'
FONTS = public['_g_fonts']
HEAP, TILES, PAN, SURFACE = 0x920000, 0x930000, 0x940000, 0x950000
LAYER = SURFACE + 0x25800
FRAME = public['_g_gameSurfaceBuffer']


def styles():
    # Run the menu setup that follows Game_InitFonts. The first ten slots
    # include two reserved for the first pair of HUD fonts.
    init = Menu()
    vm = init.engine(None)
    init.observe(vm)
    data = vm[0].uc.mem_read(FONTS, 1600 * 11)
    assert data[16000:] == bytes([0xcd])*1600
    return [struct.unpack_from('<ii', data, i * 1600 + 12) for i in range(10)] + [(0, 1)] * 7


def sprite_machine(style, mini=False):
    pe = pefile.PE(data=load_target(ROOT)[1])
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    base = pe.OPTIONAL_HEADER.ImageBase
    cpu.mem_map(base, pe.OPTIONAL_HEADER.SizeOfImage)
    cpu.mem_write(base, pe.get_memory_mapped_image())
    cpu.mem_map(0x900000, 0x100000)

    def write(addr, *values):
        cpu.mem_write(addr, words(*values))

    def read(addr, count):
        return struct.unpack('<' + 'i'*count, cpu.mem_read(addr, 4*count))

    def string(addr):
        return bytes(cpu.mem_read(addr, 40)).split(b'\0')[0]

    # Supply the original font slot data and sprite pixels. Keep the x86
    # measure, alignment, text dispatch, panel composition and shade routines.
    write(0x50ebb0, 0x456f60)  # Gfx_SpriteConfigureNative
    write(0x50ebbc, 0x4571b0)  # Gfx_DrawSpriteNative
    write(public['_g_pGameColorLookup'], 0x980000)
    cpu.mem_write(0x980000, b''.join(bytes([i])*256 for i in range(256)))
    write(0x520388, 1000, 0x990000)  # image table capacity and descriptor pointers
    cpu.mem_map(0x1000000, 0x50000)
    next_id = 0

    def sprite(width, height, stride, pixels):
        nonlocal next_id
        ident = next_id + 1
        # Atlas pages have a 256-byte pitch. Keep origins aligned to the
        # same page boundary that Gfx_SubmitSpriteRequest masks out.
        page, cell = divmod(next_id, 96)
        texels = 0x1000000 + page*65536 + cell//12*32*256 + cell%12*20
        if width > 20:
            texels = 0x1040000
        assert height <= 32 and (width <= 20 or width == 28)
        if width > 0:
            for y in range(height):
                cpu.mem_write(texels + y*256, pixels[y*stride:y*stride+width])
        handle, desc = 0x9a0000 + 12*ident, 0x9b0000 + 64*ident
        write(0x990000 + 4*ident, desc)
        write(desc, 0, width, height, 0, texels, 256)
        write(handle, ident, 0, 0)
        next_id = ident
        return handle

    fonts = {i: DATA / f'BALTAZAR/DATA/{name}.LFT' for i, name in enumerate(
        ('RED_DARK', 'RED_LITE', 'BLUEDARK', 'BLUELITE', 'RED_GREY'))}
    if mini:
        fonts[6] = DATA / 'FONTS/MINI.LFT'
        fonts[7] = DATA / 'FONTS/SMALL.LFT'
    for slot, path in fonts.items():
        font = path.read_bytes()
        addr = FONTS + 1600*slot
        write(addr, 1, 0, 0, *style[slot])
        cpu.mem_write(addr + 24, font[6:12])
        cpu.mem_write(addr + 1152, font[1676:2124])
        height, = struct.unpack_from('<H', font, 10)
        for i, offset in enumerate(struct.unpack_from('<224i', font, 12)):
            if offset == -1:
                continue
            width, = struct.unpack_from('<h', font, 1676 + 2*i)
            # Font_Parse publishes presence before attempting sprite allocation.
            # A negative width still changes the advance of aligned text.
            cpu.mem_write(addr + 30 + i, b'\1')
            handle = sprite(width, height, width, font[2124+offset:])
            write(addr + 256 + 4*i, handle)
    picture = (DATA / 'N_SYSGFX.PIC').read_bytes()
    write(public['_g_pCreditIconSprite'], sprite(28, 25, 256, picture[0x41a:]))
    write(public['_g_SystemFonts'], *range(8))
    write(public['_g_pGameSurfaceBuffer'], SURFACE)
    write(public['_g_pShadeTable'], PAN)
    cpu.mem_write(PAN, (DATA / 'LEVELS/CANADA/CANADA.PAN').read_bytes())
    cpu.mem_write(TILES, (DATA / 'MENUBKG.DAT').read_bytes())
    write(BUFFER, TILES)
    write(TAIL, HEAD)
    remap = bytearray(range(256))
    for a, b in zip(bytes.fromhex('c1 c3 c4 d5 d6 fd c0 c2'), bytes.fromhex('f5 bd be b4 bb bc bd f4')):
        remap[a] = b
    cpu.mem_write(MAP, bytes(remap))
    live = []

    def service(uc, pc, size, data):
        a, b, c = read(uc.reg_read(UC_X86_REG_ESP) + 4, 3)
        if pc == CALLOC:
            assert a*b == 24
            live.append(HEAP + len(live)*32)
            uc.reg_write(UC_X86_REG_EAX, live[-1])
        elif pc == FREE:
            assert a == live.pop()
        elif pc == calls['_sprintf']:
            fmt = string(b)
            if fmt == b'%.2d:%.2d:%.2d':
                value = fmt % read(uc.reg_read(UC_X86_REG_ESP)+12, 3)
            else:
                value = fmt % (string(c) if fmt == b'%s' else c)
            uc.mem_write(a, value + b'\0')

    for pc in (CALLOC, FREE, calls['_sprintf']):
        cpu.mem_write(pc, b'\xc3')
        cpu.hook_add(UC_HOOK_CODE, service, begin=pc, end=pc)

    return cpu, write, live


def oracle(style):
    cpu, write, live = sprite_machine(style)

    def render(w, h, lang, selection, prompt, music, credits, *, background=None):
        for key, value in [('gameWidth', w), ('gameHeight', h), ('gameMode', 0),
                           ('raceNetworkState', 2), ('TimeTrialActive', 0), ('IsAttractDemoMode', 0),
                           ('PlayerCarChoice', 0), ('ChampionshipCredits', credits),
                           ('pauseMenuSelection', selection), ('CurrentCdTrackNumber', 7)]:
            write(public['_g_' + key], value)
        write(0x639933, lang)
        write(0x601674, prompt)
        write(6526103, music)
        if background is None:
            background = (bytes(range(256))*((w*h+255)//256))[:w*h]
        assert len(background) == w*h
        cpu.mem_write(FRAME, background)
        write(STACK, STOP)
        cpu.reg_write(UC_X86_REG_ESP, STACK)
        cpu.reg_write(UC_X86_REG_FPTAG, 0xffff)
        cpu.reg_write(UC_X86_REG_FPCW, 0x27f)
        cpu.emu_start(0x438880 if prompt else 0x4383b0, STOP, count=2000000)
        assert cpu.reg_read(UC_X86_REG_EIP) == STOP and not live
        return cpu.mem_read(LAYER, 32000) + cpu.mem_read(FRAME, w*h)
    return render


def main():
    style = styles()
    render = oracle(style)
    cases = [(lang, *case) for lang in range(6) for case in
             [(0, 0, 0, 3), (1, 0, 7, 1), (2, 0, -1, 0), (3, 0, 0, 2),
              (2, 1, 0, 3), (1, 2, 0, 3)]]
    for mode, (w, h) in enumerate([(320, 200), (640, 480), (800, 600)]):
        inputs = str(mode) + '\n' + '\n'.join(' '.join(map(str, row)) for row in cases)
        frames = subprocess.check_output([BINARY, '--pause-pixels'], input=inputs.encode())
        assert frames[:34] == bytes(v for pair in style for v in pair)
        offset = 34
        for case in cases:
            background = frames[offset:offset+w*h]
            offset += w*h
            expected = render(w, h, *case, background=background)
            actual = frames[offset:offset+len(expected)]
            if expected != actual:
                i = next(i for i, (a, b) in enumerate(zip(actual, expected)) if a != b)
                raise ValueError((w, h, case, i, divmod(i, 320), expected[i], actual[i]))
            if case[2]:
                changed = [divmod(i, w) for i, (before, after) in
                           enumerate(zip(background, actual[32000:], strict=True)) if before != after]
                top, left = h // 2 - 15, w // 2 - 160
                assert changed and all(top <= y < top + 34 and left <= x < left + 320 for y, x in changed)
            offset += len(expected)
        assert offset == len(frames)
        print(f'Matched {len(cases)} pause layers and shaded {w}x{h} frames')


if __name__ == '__main__':
    main()
