"""Compare fixed-camera Lisa3D frames with the authenticated Windows rasterizer."""
import argparse
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

import pefile
from unicorn import Uc, UC_HOOK_CODE, UC_ARCH_X86, UC_MODE_32
from unicorn.x86_const import (
    UC_X86_REG_EAX, UC_X86_REG_EBX, UC_X86_REG_EIP, UC_X86_REG_ESI,
    UC_X86_REG_ESP, UC_X86_REG_FPCW, UC_X86_REG_FPTAG,
)

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools'))
from windows_tracking import load_target

TRACKS = ('AUSTRIA', 'BRAZIL', 'CANADA', 'CARIB', 'ICELAND', 'JAPAN', 'USA')
ASSETS = ROOT / 'build/port-assets/data/LEVELS'
STACK, STOP = 0x90f000, 0x920000
CTX, LIST, COMMANDS = 0x930000, 0x940000, 0x950000
FRAME, TABLE, SHADE, TRANSPARENT, TEXTURE = 0xa00000, 0xa10000, 0xa20000, 0xa30000, 0xb00000
WIDTH, HEIGHT = 320, 200


def words(*values):
    return struct.pack(f'<{len(values)}I', *(v & 0xffffffff for v in values))


def run(cpu, entry, *args, stop=STOP):
    cpu.mem_write(STACK, words(STOP, *args))
    cpu.reg_write(UC_X86_REG_ESP, STACK)
    cpu.emu_start(entry, stop, count=100_000_000)
    if cpu.reg_read(UC_X86_REG_EIP) != stop:
        raise RuntimeError(f'Instruction budget exceeded at {cpu.reg_read(UC_X86_REG_EIP):#x}')


def machine(pe):
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    base = pe.OPTIONAL_HEADER.ImageBase
    cpu.mem_map(base, pe.OPTIONAL_HEADER.SizeOfImage)
    cpu.mem_write(base, pe.get_memory_mapped_image())
    cpu.mem_map(0x900000, 0x400000)
    cpu.reg_write(UC_X86_REG_FPCW, 0x037f)
    cpu.reg_write(UC_X86_REG_FPTAG, 0xffff)
    # Supply the two existing scratch buffers instead of invoking the CRT allocator.
    cpu.mem_write(0x4b3ce4, words(1))
    cpu.mem_write(0x63b518, words(0x910000, 0x911000))
    cpu.reg_write(UC_X86_REG_EAX, WIDTH)
    cpu.reg_write(UC_X86_REG_EBX, HEIGHT)
    cpu.reg_write(UC_X86_REG_ESI, 0)
    run(cpu, 0x44f070)  # Lisa_InitRasterizerTables and all nine callbacks
    cpu.mem_write(CTX, words(LIST, FRAME, 0, TABLE, 0, 0, WIDTH - 1, HEIGHT - 1))
    return cpu


def init_scene(precision=0x027f, *, heap_size=0x300000):
    cpu = machine(pefile.PE(data=load_target(ROOT)[1]))
    # Keep the scene in a separate Windows image so the menu font
    # allocator and its scratch regions cannot overlap the Lisa heap.
    cpu.reg_write(UC_X86_REG_FPCW, precision)
    cpu.mem_map(0x1500000, 0x100000 + heap_size)
    heap = 0x1600000

    def allocate(cpu, pc, size, data):
        nonlocal heap
        count, stride = struct.unpack('<II', cpu.mem_read(cpu.reg_read(UC_X86_REG_ESP)+4, 8))
        cpu.reg_write(UC_X86_REG_EAX, heap)
        heap += (count*stride+15) & ~15
        assert heap < 0x1600000 + heap_size

    cpu.mem_write(0x4692c0, b'\xc3')
    cpu.hook_add(UC_HOOK_CODE, allocate, begin=0x4692c0, end=0x4692c0)
    run(cpu, 0x4468d0)
    camera = cpu.reg_read(UC_X86_REG_EAX)
    assert camera
    return cpu, camera


def bind_track(cpu, track):
    base = ASSETS / track / track
    tex = base.with_suffix('.TEX').read_bytes()
    if not 0 < len(tex) <= 0x200000:
        raise ValueError('Invalid texture bank size')
    cpu.mem_write(TEXTURE, tex)
    for addr, suffix in ((TABLE, '.TAB'), (SHADE, '.SHD')):
        data = base.with_suffix(suffix).read_bytes()
        if len(data) != 65536:
            raise ValueError(f'Invalid {suffix} table')
        cpu.mem_write(addr, data)
    cpu.mem_write(TRANSPARENT, bytes(range(256)) + b''.join(bytes([i]) * 256 for i in range(1, 256)))
    # Run Gfx_SurfaceSetPaletteNative up to DirectDraw's SetEntries call.
    rgb = base.with_suffix('.COL').read_bytes()[8:]
    if len(rgb) != 768:
        raise ValueError('Invalid palette')
    cpu.mem_write(0x512448, words(0x914000))
    cpu.mem_write(0x915000, rgb)
    run(cpu, 0x45c6d0, 0x915000, stop=0x45c718)
    entries = cpu.mem_read(0x512450, 1024)
    return len(tex), bytes(v for i, v in enumerate(entries) if i % 4 != 3)


def compare_packet(cpu, ptr, stream):
    op, offset, lookup, *data = map(int, stream.readline().split())
    lut = (0, TRANSPARENT, SHADE, SHADE)[lookup]
    assert op in (17, 18, 20, 21, 22) and len(data) == 15
    assert cpu.mem_read(ptr, 4) == words(op), (ptr, op, cpu.mem_read(ptr, 4))
    if op in (17, 18, 22):
        command, *xy, uv, texture = struct.unpack('<9i', cpu.mem_read(ptr, 36))
        expected = (command, texture, *xy, *struct.unpack('<6i', cpu.mem_read(uv, 24)))
        data = [v for j, v in enumerate(data) if j >= 9 or j % 3 != 2]
        tail = ptr+36
    else:
        expected = struct.unpack('<17i', cpu.mem_read(ptr, 68))
        tail = ptr+68
    actual = (op, TEXTURE+offset, *data)
    assert actual == expected, (actual, expected)
    assert bool(lut) == (op in (18, 21, 22))
    if lut:
        assert cpu.mem_read(tail, 4) == words(lut), (op, lookup, cpu.mem_read(tail, 4))


def submit(cpu, stream, count, size):
    if not 0 < count <= 4096:
        raise ValueError('Invalid packet count')
    # Each packet gets 96 bytes, including the six pointed-to UV words for affine draws.
    pointers = []
    for i in range(count):
        op, offset, lookup, *data = map(int, stream.readline().split())
        if len(data) != 15 or not 0 <= offset < size or offset % 65536:
            raise ValueError('Invalid triangle or texture offset')
        address = COMMANDS + i * 96
        pointers.append(address)
        lut = {0: 0, 1: TRANSPARENT, 2: SHADE, 3: SHADE}[lookup]
        if op in (17, 18, 22):
            xy = [v for j, v in enumerate(data[:9]) if j % 3 != 2]
            cpu.mem_write(address, words(op, *xy, address + 40, TEXTURE + offset, lut, *data[9:]))
        elif op in (20, 21):
            cpu.mem_write(address, words(op, TEXTURE + offset, *data, lut))
        else:
            raise ValueError(f'Unexpected opcode {op}')
    cpu.mem_write(LIST, words(*pointers, 0))
    cpu.reg_write(UC_X86_REG_ESI, CTX)
    run(cpu, 0x44f0e9)  # Lisa_ExecuteRasterCommands
    if cpu.reg_read(UC_X86_REG_EAX) != 0:
        raise ValueError('Windows dispatcher rejected the packet list')
    return bytes(cpu.mem_read(FRAME, WIDTH * HEIGHT))


def replay(stream):
    pe = pefile.PE(data=load_target(ROOT)[1])
    total = 0
    for track in TRACKS:
        for mode in (0, 1):
            name, flag, count = stream.readline().decode().split()
            if name != track or int(flag) != mode:
                raise ValueError('Unexpected replay order')
            cpu = machine(pe)
            size, palette = bind_track(cpu, track)
            expected = submit(cpu, stream, int(count), size)
            label = f"{track} {'affine' if mode else 'perspective'}"
            if stream.read(768) != palette:
                raise ValueError(f'{label} palette mismatch')
            frame = stream.read(len(expected))
            if len(frame) != len(expected):
                raise ValueError(f'{label} short framebuffer')
            if frame != expected:
                diffs = [i for i, v in enumerate(expected) if v != frame[i]]
                first = diffs[0]
                raise ValueError(f'{label} has {len(diffs)} mismatched pixels. '
                                 f'First at ({first % WIDTH}, {first // WIDTH}), '
                                 f'Windows {expected[first]}, C++ {frame[first]}')
            total += len(frame)
            print(f'{label} matched ({count} packets)')
    if stream.read(1):
        raise ValueError('Unexpected trailing data')
    print(f'Matched {total:,} pixels and {2 * len(TRACKS)} palettes')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--binary', type=Path, default=ROOT / 'port/build-san/rd_phase5b_tests')
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(dir=os.environ['RACING_BUILD_SCRATCH']) as tmp:
        path = Path(tmp) / 'replay.bin'
        subprocess.run([args.binary.resolve(), '--export-replay', path], cwd=ROOT, check=True)
        with path.open('rb') as stream:
            replay(stream)


if __name__ == '__main__':
    main()
