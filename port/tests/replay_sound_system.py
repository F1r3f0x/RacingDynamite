"""Compare sound lifecycle, device failure and mixer volume tables with Windows."""
import io
import itertools
import random
import struct
import subprocess

from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_ESP
from replay_packing import machine, BINARY
from replay_sprites import words

CALLS = (0x458260, 0x467920, 0x465df0, 0x465fd0, 0x4678b0,
         0x465fa0, 0x458280, 0x467510, 0x465f20, 0x4677f0)
CONFIG, LOCK, TABLE = 0x920000, 0x920100, 0x930000
INITIALIZED, DISABLED, IDS = 0x4ba7a4, 0x50ed40, 0x50ed48
DEVICE, MIXER = 0x63c620, 0x63c670
AUDIO = BINARY.with_name('rd_audio_tests')


def main():
    cpu, run, read, _ = machine()
    trace = []

    def driver(vm, address, size, data):
        nonlocal locks
        op = CALLS.index(address)
        trace.append(op)
        reply = int(op != fail)
        if op == 7:
            reply = LOCK if locks else 0
            locks = max(0, locks - 1)
        elif op == 8:
            assert read(vm.reg_read(UC_X86_REG_ESP) + 4, 2) == (LOCK, 0x63caa0)
        elif op == 3:
            assert read(vm.reg_read(UC_X86_REG_ESP) + 4)[0] == 0x63caa0
        vm.reg_write(UC_X86_REG_EAX, reply)

    for entry in CALLS:
        cpu.mem_write(entry, b'\xc3')
        cpu.hook_add(UC_HOOK_CODE, driver, begin=entry, end=entry)
    cases = [(*flags, *config) for flags in itertools.product((-1, 0, 1), (0, 1), (-1, 0, 1, 2), (0, 1, 4))
             for config in [(22050, 5, 100, 2), (44100, 10, 100, 6), (48000, 7, 17, 32)]]
    data = ''.join(' '.join(map(str, case)) + '\n' for case in cases)
    rows = subprocess.check_output([AUDIO, '--sound-system'], input=data, text=True)
    for case, row in zip(cases, rows.splitlines(), strict=True):
        initial, disabled, fail, locks, rate, latency, channels, voices = case
        cpu.mem_write(DEVICE, words(rate, 16, 1, rate // 100, 1, 0, 0, 0))
        cpu.mem_write(MIXER, bytes(24))
        cpu.mem_write(CONFIG, words(latency, channels, voices))
        cpu.mem_write(INITIALIZED, words(initial))
        cpu.mem_write(DISABLED, words(disabled))
        cpu.mem_write(IDS, struct.pack('<h', -13) * 256)
        trace.clear()
        start = run(0x4577a0, CONFIG)
        mix = run(0x457890)
        initialized, = struct.unpack('<i', cpu.mem_read(INITIALIZED, 4))
        stop = run(0x4578d0)
        final, = struct.unpack('<i', cpu.mem_read(INITIALIZED, 4))
        want = [*trace, start, mix, initialized, stop, final, read(DISABLED)[0],
                *read(DEVICE + 24, 2), *struct.unpack('<hh5i', cpu.mem_read(MIXER, 24)),
                struct.unpack('<256h', cpu.mem_read(IDS, 512)).count(0)]
        assert list(map(int, row.split())) == want, (case, row, want)
    print('Matched', len(cases), 'Windows sound initialization, mix and shutdown sequences')

    rng = random.Random(0x465d90)
    cursors = [(frequency, pos, frac, divisor, alias)
               for frequency, divisor, alias in itertools.product(
                   (0, 1, 22050, 160000, 0xffffffff), (1, 25600, 25658, 0xffffffff), range(2))
               for pos, frac in [(0, 0), (0xffffffff, 0xffffffff), (0x80000000, 0xfffffff0)]]
    cursors.extend((rng.getrandbits(32), rng.getrandbits(32), rng.getrandbits(32),
                    rng.randrange(1, 1 << 32), rng.randrange(2)) for _ in range(1024))
    data = ''.join(' '.join(map(str, case)) + '\n' for case in cursors)
    rows = subprocess.check_output([AUDIO, '--voice-cursor'], input=data, text=True)
    for case, row in zip(cursors, rows.splitlines(), strict=True):
        frequency, pos, frac, divisor, alias = case
        cpu.mem_write(CONFIG, words(pos, frac))
        high = run(0x465dc0, pos, frac)
        step = run(0x465d90, frequency, CONFIG, CONFIG if alias else CONFIG + 4, divisor)
        assert tuple(map(int, row.split())) == (high, step, *read(CONFIG, 2)), case
    print('Matched', len(cursors), 'high products and virtual voice cursor advances')

    cpu.mem_write(0x5203f8, words(TABLE))
    steps = [0x20000 // limit for limit in range(2, 257)]
    results = io.BytesIO(subprocess.check_output([AUDIO, '--volume-table'],
                                                input='\n'.join(map(str, steps)).encode()))
    for step in steps:
        run(0x466030, step)
        assert results.read(65536) == cpu.mem_read(TABLE, 65536), step
    assert not results.read()
    print('Matched all 32,768 volume entries for each voice limit from 2 to 256')


if __name__ == '__main__':
    main()
