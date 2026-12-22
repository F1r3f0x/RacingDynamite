"""Compare every nearest-color result used by the retail track mipmaps."""
from io import BytesIO
from pathlib import Path
from tempfile import TemporaryDirectory
import os
import struct
import subprocess

from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
from unicorn.x86_const import UC_X86_REG_EIP, UC_X86_REG_ESP
from replay_lisa import ASSETS, ROOT, STACK, STOP, TRACKS, load_target, pefile, words

BINARY = ROOT / 'port/build-san/rd_phase5b_tests'
CACHE, ULT, OPEN, LOOKUP = 0x448620, 0x478920, 0x469390, 0x4cdd18
PALETTE = 0x910000


def compare(pe, palette, native, cached=None):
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

    # Supply the CRT hexadecimal conversion and optional cached file.
    # Run the full Windows cube loop including all 262144 palette searches.
    value, dest, base = struct.unpack('<3I', cpu.mem_read(until(CACHE, ULT), 12))
    assert base == 16
    cpu.mem_write(dest, f'{value:x}'.encode() + b'\0')
    cpu.mem_write(ULT, b'\x8b\x44\x24\x08\xc3')  # return dest
    cpu.mem_write(OPEN, b'\x31\xc0\xc3')  # fopen returns NULL
    path, = struct.unpack('<I', cpu.mem_read(until(ULT, OPEN), 4))
    expected = bytes(cpu.mem_read(path, 32)).split(b'\0')[0]
    assert native.readline() == expected.removeprefix(b'.\\') + b'\n', expected
    if cached is not None:
        read, close = 0x469170, 0x469100
        cpu.mem_write(OPEN, b'\xb8' + words(1) + b'\xc3')
        args = until(OPEN, read)
        assert struct.unpack('<4I', cpu.mem_read(args, 16)) == (LOOKUP, 1, 262144, 1)
        block = cached[:262144]
        cpu.mem_write(LOOKUP, block)
        cpu.mem_write(read, b'\xb8' + words(len(block)) + b'\xc3')
        cpu.mem_write(close, b'\xc3')
        cpu.mem_write(OPEN, b'\x31\xc0\xc3')
        cpu.ctl_remove_cache(OPEN, OPEN+6)
        until(read, STOP)
    else:
        until(OPEN, STOP)
    original = bytes(cpu.mem_read(LOOKUP, 262144))
    actual = native.read(262144)
    assert len(actual) == len(original)
    if actual != original:
        i = next(i for i, v in enumerate(actual) if v != original[i])
        raise AssertionError((i, original[i], actual[i]))


def profile_cache():
    with TemporaryDirectory() as directory:
        profile = Path(directory)
        command = [BINARY.with_name('racing_dynamite'), '--profile', profile, '--ticks', '8',
                   '--race-ghost', ROOT / 'build/ghosts/original/MOOSEJAW.GST']
        env = dict(os.environ, SDL_VIDEO_DRIVER='dummy', SDL_AUDIO_DRIVER='dummy')

        def trial():
            assert b'race=1' in subprocess.check_output(command, env=env)

        trial()
        settings = profile / 'IGN_WIN.BTZ'
        data = bytearray(settings.read_bytes())
        assert not list(profile.glob('levels/*conv.tab'))
        struct.pack_into('<i', data, 0x15b, 1)
        settings.write_bytes(data)
        trial()
        table, = profile.glob('levels/*conv.tab')
        original = table.read_bytes()
        assert len(original) == 262144
        table.write_bytes(original + b'trailer')
        trial()
        assert table.read_bytes() == original + b'trailer'
        table.write_bytes(original[:-1])
        trial()
        assert table.read_bytes() == original
        print('SDL trial skipped, created, reused and repaired the profile cache')


def main():
    pe = pefile.PE(data=load_target(ROOT)[1])
    palettes = {name: (ASSETS / name / (name + '.COL')).read_bytes()[8:776] for name in TRACKS}
    palettes['ties'] = bytes([0, 0, 0, 8, 8, 8]) * 128
    native = BytesIO(subprocess.check_output([BINARY, '--rgb-cubes'], input=b''.join(palettes.values())))
    for name, palette in palettes.items():
        compare(pe, palette, native)
        print(name, 'matched the cache name and all 262144 Windows palette indices')
    assert not native.read()
    palette = palettes['CANADA']
    with TemporaryDirectory() as folder:
        def load():
            return subprocess.check_output([BINARY, '--cache', folder], input=palette)

        generated = load()
        path, = Path(folder, 'levels').glob('*conv.tab')
        assert path.read_bytes() == generated
        for size in (262143, 262144, 262145):
            cached = bytes([97])*size
            path.write_bytes(cached)
            actual = load()
            assert path.read_bytes() == (generated if size < 262144 else cached)
            compare(pe, palette, BytesIO(b'levels\\' + path.name.encode() + b'\n' + actual), cached)
            print('Matched Windows cache read of', size, 'bytes')


if __name__ == '__main__':
    main()
    profile_cache()
