"""Compare all pause drawing commands with the original local race screens."""
from itertools import product
import struct
import subprocess
import sys

from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP
from replay_road import ROOT, STACK, STOP, pefile, load_target

sys.path.insert(0, str(ROOT / 'tests'))
from race_pause_menu.oracle import public, calls, nargs

BINARY = ROOT / 'port/build-san/rd_scene_tests'


def layouts():
    for (w, h), lang in product(((320, 200), (640, 480), (800, 600)), range(6)):
        for prompt in (1, 2):
            yield w, h, lang, 0, 2, 0, 0, 0, 3, 3 - prompt, prompt, 0, 2
        for selection, music, credits in product(range(4), (-1, 0, 7), (0, 1, 2, 3)):
            yield w, h, lang, 0, 2, 0, 0, 0, credits, selection, 0, music, 7
        for network, trial, demo, page in product((2, 3, 4), (0, 1), (0, 1), (5, 6)):
            yield w, h, lang, 1, network, trial, demo, page, 3, 1, 0, 2, 2


def main():
    pe = pefile.PE(data=load_target(ROOT)[1])
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(pe.OPTIONAL_HEADER.ImageBase, pe.OPTIONAL_HEADER.SizeOfImage)
    cpu.mem_write(pe.OPTIONAL_HEADER.ImageBase, pe.get_memory_mapped_image())
    cpu.mem_map(0x900000, 0x100000)

    def write(address, *values):
        cpu.mem_write(address, struct.pack('<' + 'I' * len(values), *(v & 0xffffffff for v in values)))

    def read(address, n):
        return struct.unpack('<' + 'i' * n, cpu.mem_read(address, 4 * n))

    def string(address):
        return bytes(cpu.mem_read(address, 30)).split(b'\0')[0]

    def draw(uc, address, size, name):
        args = read(uc.reg_read(UC_X86_REG_ESP) + 4, nargs[name])
        if name == '_Font_GetTextWidth':
            uc.reg_write(UC_X86_REG_EAX, len(string(args[0])) * 9 + args[1])
        elif name == '_Menu_AddBackgroundNode':
            commands.extend(args)
        elif name == '_Menu_ClearBackgroundNodes' and not commands[0]:
            commands[0] = (len(commands) - 1) // 5
        elif name == '_Font_DrawText':
            text, font, x, y = args
            alignment, = read(public['_g_fonts'] + font * 1600 + 4, 1)
            commands.extend((x, y, font, alignment, *string(text), 0))
        elif name == '_Gfx_DrawDispatch':
            commands.extend(read(args[1], 2))
        elif name == '_Race_ShadeBlit':
            assert args[1:4] == (0, 0, 320) and args[9:] == (320, case[0])
            commands.extend((args[6], args[7], args[4]))
        elif name == '_sprintf':
            buf, fmt, arg = args
            value = string(fmt) % (string(arg) if string(fmt) == b'%s' else arg)
            uc.mem_write(buf, value + b'\0')

    for name, addr in calls.items():
        cpu.mem_write(addr, b'\xc3')
        cpu.hook_add(UC_HOOK_CODE, draw, name, begin=addr, end=addr)
    write(public['_g_pGameSurfaceBuffer'], 0x920000)
    write(public['_g_SystemFonts'], *range(8))
    cpu.mem_write(public['_g_fonts'], bytes(1600 * 8))
    fields = ('gameWidth', 'gameHeight', 'gameLanguageId', 'gameMode', 'raceNetworkState',
              'TimeTrialActive', 'IsAttractDemoMode', 'PlayerCarChoice', 'ChampionshipCredits',
              'pauseMenuSelection', 'ConfirmationPromptType', 'AudioCdTrackMode', 'CurrentCdTrackNumber')
    addresses = dict(public, _g_gameLanguageId=0x639933, _g_ConfirmationPromptType=0x601674,
                     _g_AudioCdTrackMode=6526103)
    data = '\n'.join(' '.join(map(str, case)) for case in layouts())
    rows = subprocess.check_output([BINARY, '--pause-layout'], input=data, text=True).splitlines()
    for case, row in zip(layouts(), rows, strict=True):
        for key, value in zip(fields, case, strict=True):
            write(addresses['_g_' + key], value)
        commands = [0]
        write(STACK, STOP)
        cpu.reg_write(UC_X86_REG_ESP, STACK)
        cpu.emu_start(0x438880 if case[10] else 0x4383b0, STOP, count=100000)
        assert cpu.reg_read(UC_X86_REG_EIP) == STOP
        got = list(map(int, row.split()))
        assert got == commands, (case, got, commands)
    print(len(rows), 'Windows pause and confirmation layouts matched in six languages')


if __name__ == '__main__':
    main()
