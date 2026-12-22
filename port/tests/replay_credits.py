"""Replay all localized idle cards and check live logo placement and blink timing."""
import struct
import subprocess
import sys
from replay_lisa import ROOT, UC_X86_REG_EAX, UC_X86_REG_FPCW, UC_X86_REG_FPTAG, run
from replay_pause_pixels import DATA, sprite_machine, styles


def main():
    binary = sys.argv[1] if len(sys.argv) > 1 else ROOT / 'port/build-san/rd_camera_tests'
    output = subprocess.check_output([binary, '--credits'])
    assert len(output) == 96*192000
    cpu, write, live = sprite_machine(styles(), mini=True)
    cpu.reg_write(UC_X86_REG_FPCW, 0x37f)
    cpu.reg_write(UC_X86_REG_FPTAG, 0xffff)
    cpu.mem_write(0x403e70, b'\xc3')
    layer = 0x9c0000
    write(0x4be8b8, layer)
    write(0x4be840, 0x9d0000)
    system = (DATA / 'N_SYSGFX.PIC').read_bytes()
    shade = (DATA / 'BALTAZAR/DATA/MENU.TAB').read_bytes()
    for index in range(96):
        lang, card = divmod(index, 16)
        write(0x4be60c, lang)
        cpu.mem_write(0x4be598, struct.pack('<d', 1081+168*card))
        run(cpu, 0x40b820)
        run(cpu, 0x4010f0)
        assert not live
        expected = cpu.mem_read(layer, 64000)
        at = index*192000
        actual = output[at:at+64000]
        if actual != expected:
            i = next(i for i in range(64000) if actual[i] != expected[i])
            raise AssertionError((lang, card, i%320, i//320, actual[i], expected[i]))
        frame = output[at+64000:at+128000]
        base = bytearray(output[at+128000:at+192000])
        if card in (1, 2):
            offset, w, h = (0xfb4e, 253, 58) if card == 1 else (0x1354e, 126, 106)
            for y in range(h):
                for x in range(w):
                    i = (125-h//2+y)*320 + (320-w)//2+x
                    base[i] = shade[system[offset+256*y+x]*256+base[i]]
        bottom = 199 if (index+2)*16 % 809 < 500 else 191
        for y in range(68, 200):
            for x in range(20, 300):
                i = y*320+x
                pixel = shade[expected[i]*256+base[i]] if y < bottom else base[i]
                assert frame[i] == pixel, (lang, card, x, y, frame[i], pixel)
    # Menu_ProcessControls consumes the key when the page callback returns 0x441.
    cpu.mem_write(0x409ef0, b'\xc3')  # unrelated cheat code scan
    for scan, action in ((28, 6), (208, 1), (1, -6)):
        cpu.mem_write(0x4be598, struct.pack('<d', 1080.))
        write(0x4be58c, 0)
        run(cpu, 0x409610, scan, action)
        assert cpu.reg_read(UC_X86_REG_EAX) == 0x441
        assert cpu.mem_read(0x4be598, 8) == bytes(8)
        assert cpu.mem_read(0x4be58c, 4) == struct.pack('<I', 1)
    print('Matched 96 Windows credit layers, shaded rows, both logos and blinking prompts.')


if __name__ == '__main__':
    main()
