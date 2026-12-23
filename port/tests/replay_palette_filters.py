"""Compare compiled C Lisa_ConvertPaletteRGB24ToRGB32 and Lisa_SelectTextureFilter with Windows."""
from pathlib import Path
import struct
import subprocess
import sys

from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP

from replay_road import ROOT, load_target, pefile

CONVERT = 0x447f10
SELECT = 0x447f40
LOOKUP_GLOBAL = 0x4cdd18  # g_lisaRgbPaletteLookup (262,144-byte RGB666 cube)
BUF = 0x900000
SRC = 0x910000
DST = 0x920000
PAL = 0x930000
STACK = 0x990000
STOP = 0x9a0000


def make_vm():
    _, raw = load_target(ROOT)
    pe = pefile.PE(data=raw)
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(pe.OPTIONAL_HEADER.ImageBase, pe.OPTIONAL_HEADER.SizeOfImage)
    cpu.mem_write(pe.OPTIONAL_HEADER.ImageBase, pe.get_memory_mapped_image())
    cpu.mem_map(0x900000, 0xb0000)
    cpu.mem_write(STOP, b'\xcc')
    return cpu


def main():
    binary = ROOT / 'port/build-san/rd_phase5b_tests'
    cpu = make_vm()
    assets = ROOT / 'build/port-assets/data/LEVELS/AUSTRIA'
    col = (assets / 'AUSTRIA.COL').read_bytes()[8:8 + 768]
    tex = (assets / 'AUSTRIA.TEX').read_bytes()[:64 * 256]

    # Build RGB lookup cube once via the port's existing tested helper.
    lut = subprocess.check_output([binary, '--rgb-cubes'], input=col)
    lut = lut.split(b'\n', 1)[1]
    assert len(lut) == 262144

    # 1. Lisa_ConvertPaletteRGB24ToRGB32: disjoint, in-place overlapping, and preset byte-3.
    palette_cases = [
        (0, 0, bytes((i * 37 + 13) & 255 for i in range(1024))),
        (256, 0, bytes((i * 53 + 7) & 255 for i in range(1024))),
        (0, 0, b''.join(bytes((col[3 * i], col[3 * i + 1], col[3 * i + 2], (i * 19 + 0xa5) & 255))
                        for i in range(256))),
    ]
    payload = bytearray()
    for src_off, dst_off, buf in palette_cases:
        payload += struct.pack('<II', 0, src_off | (dst_off << 16)) + buf
    actual = subprocess.check_output([binary, '--palette-filters'], input=bytes(payload))
    for i, (src_off, dst_off, buf) in enumerate(palette_cases):
        cpu.mem_write(BUF, buf)
        cpu.mem_write(STACK, struct.pack('<III', STOP, BUF + src_off, BUF + dst_off))
        cpu.reg_write(UC_X86_REG_ESP, STACK)
        cpu.emu_start(CONVERT, STOP, count=200000)
        assert cpu.reg_read(UC_X86_REG_EIP) == STOP
        assert cpu.reg_read(UC_X86_REG_EAX) == 0
        want = bytes(cpu.mem_read(BUF, 1024))
        got = actual[i * 1024:(i + 1) * 1024]
        assert got == want, f'palette case {i} mismatch'
    print(f'Matched {len(palette_cases)} Windows Lisa_ConvertPaletteRGB24ToRGB32 cases (including in-place overlap and preserved byte 3)')

    # Build RGB32 palette with Windows converter for filter comparisons.
    cpu.mem_write(BUF, col + bytes(256))
    cpu.mem_write(STACK, struct.pack('<III', STOP, BUF, PAL))
    cpu.reg_write(UC_X86_REG_ESP, STACK)
    cpu.emu_start(CONVERT, STOP, count=200000)
    rgba = bytes(cpu.mem_read(PAL, 1024))

    # 2. Lisa_SelectTextureFilter: distance 0 (2x2) and nonzero (block) on retail Austria tile.
    distances = [0, 1, 2, 3]
    w, h, stride = 64, 64, 256
    tile = tex[:stride * h]
    payload = bytearray()
    for dist in distances:
        payload += struct.pack('<IIiii', 1, dist, w, h, stride) + tile + col + lut
    actual = subprocess.check_output([binary, '--palette-filters'], input=bytes(payload))
    cpu.mem_write(LOOKUP_GLOBAL, lut)
    cpu.mem_write(PAL, rgba)
    for i, dist in enumerate(distances):
        cpu.mem_write(SRC, tile)
        cpu.mem_write(DST, bytes([0x5a]) * len(tile))
        cpu.mem_write(STACK, struct.pack('<IIIIIIIII', STOP, SRC, DST, w, h, stride, PAL, 0, dist))
        cpu.reg_write(UC_X86_REG_ESP, STACK)
        cpu.emu_start(SELECT, STOP, count=5000000)
        assert cpu.reg_read(UC_X86_REG_EIP) == STOP
        want = bytes(cpu.mem_read(DST, len(tile)))
        got = actual[i * len(tile):(i + 1) * len(tile)]
        assert got == want, f'filter dispatch distance={dist} mismatch'
    print(f'Matched {len(distances)} Windows Lisa_SelectTextureFilter dispatches (distances {distances}) on retail Austria tile')


if __name__ == '__main__':
    main()
