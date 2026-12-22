"""Compare complete Windows texture bindings, including fallback pages and expanded strips."""
from io import BytesIO
import struct
import subprocess

from replay_lisa import ASSETS, TRACKS, TEXTURE, STACK, STOP, UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP, init_scene, words
from replay_rgb_cube import BINARY, LOOKUP

HANDLE, RGB = 0x980000, 0x981000


def compare(name, palette, pixels, levels, width, height, expand):
    request = words(len(pixels), levels, width, height, expand) + palette + pixels
    native = BytesIO(subprocess.check_output([BINARY, '--mips'], input=request))
    cpu, _ = init_scene(heap_size=0x800000)
    cpu.mem_write(0x4693b0, b'\xc3')  # discard temporary span cache at VM exit
    cpu.mem_write(LOOKUP, native.read(262144))  # independently checked in replay_rgb_cube
    cpu.mem_write(0x49c9b4, words(not expand))
    cpu.mem_write(0x49c9ac, words(0))
    cpu.mem_write(HANDLE, words(TEXTURE))
    cpu.mem_write(TEXTURE, pixels)
    cpu.mem_write(RGB, palette)
    cpu.mem_write(STACK, words(STOP, HANDLE, 800, 0, levels, width, height, len(pixels)//256, 0, RGB))
    cpu.reg_write(UC_X86_REG_ESP, STACK)
    cpu.emu_start(0x447280, STOP, timeout=120_000_000)
    assert cpu.reg_read(UC_X86_REG_EIP) == STOP
    assert cpu.reg_read(UC_X86_REG_EAX) == 0
    assert native.read(1) == cpu.mem_read(0x49c9ac, 1)
    binding, = struct.unpack('<I', cpu.mem_read(HANDLE, 4))
    pointers = struct.unpack('<21I', cpu.mem_read(binding-20, 84))
    assert pointers[0] == TEXTURE
    for slot, address in enumerate(pointers):
        if slot >= 5 and (slot-5) % 4:
            assert address == (pointers[slot-1] if expand and levels > 1 else 0)
            continue
        if not address:
            assert slot > 5 and not (expand and levels > 1)
            continue
        size = len(pixels) * (4 if slot >= 5 and expand and levels > 1 else 1)
        original = cpu.mem_read(address, size)
        actual = native.read(size)
        if actual != original:
            offset = next(i for i in range(size) if original[i:i+1] != actual[i:i+1])
            raise AssertionError((name, slot, offset))
    assert not native.read()
    print(name, 'matched', len(pixels), 'source bytes and all 21 bindings')


if __name__ == '__main__':
    for name in TRACKS:
        base = ASSETS / name / name
        palette = base.with_suffix('.COL').read_bytes()[8:776]
        pixels = base.with_suffix('.TEX').read_bytes()
        pixels += bytes(-len(pixels) % 65536)
        compare(name, palette, pixels, 3, 64, 64, False)
    for levels, w, h, rows in ((0, 64, 64, 1), (1, 64, 64, 1), (2, 1, 1, 2),
                                (4, 37, 3, 7), (5, 64, 64, 256)):
        compare(f'levels={levels}', palette, pixels[:rows*256], levels, w, h, True)
