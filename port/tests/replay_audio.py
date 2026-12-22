"""Replay the synthetic voice pool through IGN_WIN.EXE and compare each mixer tick."""
import argparse
from pathlib import Path
import struct
import subprocess
import sys

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
from unicorn.x86_const import UC_X86_REG_EIP, UC_X86_REG_ESP

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools'))
from windows_tracking import load_target

POOL, TABLE, SAMPLES, LOCK, OUTPUT = 0x900000, 0x910000, 0x920000, 0x930000, 0x931000
STACK, STOP = 0x94f000, 0x950000


def words(*values):
    return struct.pack(f'<{len(values)}I', *(v & 0xffffffff for v in values))


def call(cpu, entry, *args):
    cpu.mem_write(STACK, words(STOP, *args))
    cpu.reg_write(UC_X86_REG_ESP, STACK)
    cpu.emu_start(entry, STOP, count=2_000_000)
    if cpu.reg_read(UC_X86_REG_EIP) != STOP:
        raise RuntimeError(f'Mixer failed to return from {entry:#x}')


def pressure_ticks(cpu, count):
    def read(addr):
        return int.from_bytes(cpu.mem_read(addr, 4), 'little')

    cpu.mem_write(SAMPLES, words(SAMPLES + 128, 97, 0, 97) + bytes([20]) * 64 +
                  words(8, 22050, 0, 8))
    cpu.mem_write(SAMPLES + 128, bytes([17]) * 97)
    for tick in range(4):
        allocated = []
        if tick == 1:
            for slot in range(0, 256, 3):
                cpu.mem_write(POOL + 4 + 36 * slot + 16, words(0))
        if tick in (0, 2):
            # Pop the actual Windows free stack and prepend equal-priority voices.
            for index in reversed(range(read(POOL + 0x2804))):
                addr = read(POOL + 0x2404 + 4 * index)
                allocated.append((addr - POOL - 4) // 36)
                cpu.mem_write(addr, words(SAMPLES, 0, 0, 65536, 22050, -1, 0, 0, read(POOL)))
                cpu.mem_write(POOL, words(addr))
            cpu.mem_write(POOL + 0x2804, words(0))
        yield allocated + mix_tick(cpu, count, 256)


def mix_tick(cpu, count, capacity):
    call(cpu, 0x465f20, LOCK, POOL)  # Audio_MixPoolToOutput
    pcm = struct.unpack(f'<{2 * count}h', cpu.mem_read(OUTPUT, 4 * count))
    state = []
    voice = int.from_bytes(cpu.mem_read(POOL, 4), 'little')
    while voice:
        if len(state) >= capacity * 5:
            raise ValueError('Invalid Windows voice list')
        _, pos, frac, _, freq, loops, _, _, link = struct.unpack('<9I', cpu.mem_read(voice, 36))
        state.extend(((voice - POOL - 4) // 36, pos, frac, freq, loops))
        voice = link
    return [*pcm, *state]


def reference(pe, rate, limit, pressure=False):
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    base = pe.OPTIONAL_HEADER.ImageBase
    cpu.mem_map(base, pe.OPTIONAL_HEADER.SizeOfImage)
    cpu.mem_write(base, pe.get_memory_mapped_image())
    cpu.mem_map(POOL, 0x60000)
    count = rate // 100
    # Signed 16-bit stereo, three disjoint scratch channels and a split device lock.
    cpu.mem_write(0x5203d4, words(count, 2, 0x932000, 0x933000))
    cpu.mem_write(0x5203e8, words((rate << 8) // count))
    cpu.mem_write(0x5203f0, words(1, limit, TABLE, rate))
    cpu.mem_write(0x520404, words(1, 16))
    cpu.mem_write(0x520414, words(0x934000))
    cpu.mem_write(LOCK, words(OUTPUT, OUTPUT + 4 * 73, 73, count - 73))
    call(cpu, 0x466030, 0x20000 // limit)  # Audio_BuildMixerVolumeTable
    call(cpu, 0x465fd0, POOL)  # Audio_InitVoicePool
    if pressure:
        yield from pressure_ticks(cpu, count)
        return
    head = 0
    for i, (freq, loops) in enumerate(((11025, 1), (32001, 8), (44100, 0), (160000, 65), (22050, 0))):
        sample = SAMPLES + 4096 * i
        data = sample + 128
        cpu.mem_write(data, bytes((j * 37 + i * 61) & 255 for j in range(1025)))
        cpu.mem_write(sample, words(data, 1025, 23, 97))
        cpu.mem_write(sample + 16, bytes((j * 19 + 113 * i) & 255 for j in range(64)))
        cpu.mem_write(sample + 80, words(8, 22050, 1 << 28, 8))
        voice = POOL + 4 + 36 * (255 - i)
        cpu.mem_write(voice, words(sample, 0, 0, 65536 - 8192 * i, freq, loops, i - 2, int(i == 2), head))
        head = voice
    cpu.mem_write(POOL, words(head))
    cpu.mem_write(POOL + 0x2804, words(251, 65536))
    for tick in range(16):
        if tick == 2:
            cpu.mem_write(POOL + 0x2808, words(48325))
        yield mix_tick(cpu, count, 5)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--binary', type=Path, default=ROOT / 'port/build-san/rd_audio_tests')
    args = parser.parse_args()
    pe = pefile.PE(data=load_target(ROOT)[1])
    output = subprocess.check_output([args.binary, '--pool-pressure'], text=True)
    for tick, (row, line) in enumerate(zip(reference(pe, 22050, 8, True), output.splitlines(), strict=True)):
        actual = list(map(int, line.split()))
        if actual != row:
            i = next(i for i in range(max(len(actual), len(row))) if actual[i:i+1] != row[i:i+1])
            raise ValueError(f'Full pool tick {tick} field {i}, Windows {row[i:i+1]}, C++ {actual[i:i+1]}')
    print('256 voices matched 4 ticks including 86 released and refilled slots')
    for rate, limit in ((22050, 2), (44100, 3), (48000, 8)):
        output = subprocess.check_output([args.binary, '--ticks', str(rate), str(limit)], text=True)
        total = 0
        for tick, (row, line) in enumerate(zip(reference(pe, rate, limit), output.splitlines(), strict=True)):
            actual = list(map(int, line.split()))
            if actual != row:
                i = next(i for i in range(max(len(actual), len(row))) if actual[i:i+1] != row[i:i+1])
                raise ValueError(f'{rate} Hz tick {tick} field {i}, Windows {row[i:i+1]}, C++ {actual[i:i+1]}')
            for n in row:
                total = (total * 31 + n) & 0xffffffff
        print(f'{rate} Hz, {limit} live voices matched 16 ticks, checksum {total}')


if __name__ == '__main__':
    main()
