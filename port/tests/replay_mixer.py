"""Replay the Windows voice kernel, scratch clearing and PCM format dispatch."""
import itertools
import random
import struct
import subprocess

from replay_packing import BINARY, machine
from replay_sprites import words

AUDIO = BINARY.with_name('rd_audio_tests')
DATA, OUT, TABLE = 0x910000, 0x920001, 0x930000
FLAGS = (0x520410, 0x5203d0, 0x5203ec)
VOICE, SAMPLE, BINDING = 0x900000, 0x900100, 0x900200


def compare(mode, cases, reference):
    data = ''.join(' '.join(map(str, case)) + '\n' for case in cases)
    rows = subprocess.check_output([AUDIO, mode], input=data, text=True).splitlines()
    for case, row in zip(cases, rows, strict=True):
        actual = list(map(int, row.split()))
        expected = reference(*case)
        if actual != expected:
            index = next(i for i in range(max(len(actual), len(expected)))
                         if actual[i:i+1] != expected[i:i+1])
            raise ValueError(f'{mode} {case} field {index}: Windows {expected[index:index+1]}, Linux {actual[index:index+1]}')
    print('Matched', len(cases), mode, 'cases')


def main():
    cpu, run, read, _ = machine()
    cpu.mem_write(0x5203d4, words(19, 2, DATA, DATA + 76))
    cpu.mem_write(0x520414, words(DATA + 38))

    def channels(mask, bits, stereo, signed, count, offset):
        cpu.mem_write(DATA, struct.pack('<57H', *((i * 9719 + 32768) & 65535 for i in range(57))))
        for i, flag in enumerate(FLAGS):
            cpu.mem_write(flag, words((mask >> i) & 1))
        cpu.mem_write(0x5203f0, words(stereo))
        cpu.mem_write(0x520404, words(signed, bits))
        cpu.mem_write(OUT - 1, b'\xa5' * 80)
        result = run(0x466150, OUT, count, offset)
        run(0x4660a0)
        return [result, *cpu.mem_read(OUT - 1, 80), *(read(f)[0] for f in FLAGS),
                *struct.unpack('<57h', cpu.mem_read(DATA, 114))]

    cases = [(mask, bits, stereo, signed, n, offset)
             for mask, bits, stereo, signed in itertools.product(range(8), (8, 16), range(2), range(2))
             for n, offset in ((0, 19), (1, 18), (2, 0), (3, 2), (4, 7), (7, 1), (19, 0))]
    compare('--channels', cases, channels)

    cpu.mem_write(0x5203f8, words(TABLE))
    run(0x466030, 65536)
    cpu.mem_write(DATA, bytes((i * 73 + 203) & 255 for i in range(613)))

    def voice(rate, frequency, volume, master, start, length, loops):
        count = rate // 100
        cpu.mem_write(SAMPLE, words(DATA, 613, start, length))
        cpu.mem_write(VOICE, words(SAMPLE, 0, 0, volume, frequency, loops, 0, 0, 0))
        cpu.mem_write(BINDING, words(TABLE, rate, master))
        cpu.mem_write(OUT - 1, bytes(count * 2))
        run(0x465dd0, VOICE, OUT - 1, count, BINDING)
        pos, frac, _, freq, remaining = read(VOICE + 4, 5)
        return [pos, frac, freq, remaining, *struct.unpack(f'<{count}h', cpu.mem_read(OUT - 1, count * 2))]

    rng = random.Random(0x468ee8)
    cases = [(rate, freq, rng.choice((0, 511, 512, 65535, 65536)), rng.choice((0, 48325, 65536)),
              rng.randrange(50), rng.choice((17, 18, 97, 220, 221, 510)), loops)
             for rate in (11025, 22050, 44100, 48000)
             for freq in (1, rate - 1, rate, rate + 1, 32001, 160000)
             for loops in (0, 1, 2, 12, -1)]
    compare('--kernel', cases, voice)


if __name__ == '__main__':
    main()
