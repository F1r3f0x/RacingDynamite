"""Compare every nearest-color result used by the retail track mipmaps."""
from io import BytesIO
import struct
import subprocess

from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
from unicorn.x86_const import UC_X86_REG_EIP, UC_X86_REG_ESP
from replay_lisa import ASSETS, ROOT, STACK, STOP, TRACKS, load_target, pefile, words

BINARY = ROOT / 'port/build-san/rd_phase5b_tests'
CACHE, ULT, OPEN, LOOKUP = 0x448620, 0x478920, 0x469390, 0x4cdd18
PALETTE = 0x910000


def compare(pe, palette, native):
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(pe.OPTIONAL_HEADER.ImageBase, pe.OPTIONAL_HEADER.SizeOfImage)
    cpu.mem_write(pe.OPTIONAL_HEADER.ImageBase, pe.get_memory_mapped_image())
    cpu.mem_map(0x900000, 0x100000)
    cpu.mem_write(PALETTE, palette)
    cpu.mem_write(STACK, words(STOP, 0, PALETTE))
    cpu.reg_write(UC_X86_REG_ESP, STACK)

    def until(address, end):
        cpu.emu_start(address, end, timeout=60_000_000)
        assert cpu.reg_read(UC_X86_REG_EIP) == end
        return cpu.reg_read(UC_X86_REG_ESP) + 4

    # Supply the CRT hexadecimal conversion and force an empty file cache.
    # Run the full Windows cube loop including all 262144 palette searches.
    value, dest, base = struct.unpack('<3I', cpu.mem_read(until(CACHE, ULT), 12))
    assert base == 16
    cpu.mem_write(dest, f'{value:x}'.encode() + b'\0')
    cpu.mem_write(ULT, b'\x8b\x44\x24\x08\xc3')  # return dest
    cpu.mem_write(OPEN, b'\x31\xc0\xc3')  # fopen returns NULL
    path, = struct.unpack('<I', cpu.mem_read(until(ULT, OPEN), 4))
    expected = bytes(cpu.mem_read(path, 32)).split(b'\0')[0]
    assert native.readline() == expected.removeprefix(b'.\\') + b'\n', expected
    until(OPEN, STOP)
    original = bytes(cpu.mem_read(LOOKUP, 262144))
    actual = native.read(262144)
    assert len(actual) == len(original)
    if actual != original:
        i = next(i for i, v in enumerate(actual) if v != original[i])
        raise AssertionError((i, original[i], actual[i]))


def main():
    pe = pefile.PE(data=load_target(ROOT)[1])
    palettes = {name: (ASSETS / name / (name + '.COL')).read_bytes()[8:776] for name in TRACKS}
    palettes['ties'] = bytes([0, 0, 0, 8, 8, 8]) * 128
    native = BytesIO(subprocess.check_output([BINARY, '--rgb-cubes'], input=b''.join(palettes.values())))
    for name, palette in palettes.items():
        compare(pe, palette, native)
        print(name, 'matched the cache name and all 262144 Windows palette indices')
    assert not native.read()


if __name__ == '__main__':
    main()
