"""Compare Windows ghost capture words and round-trip a live Canada trial."""
from itertools import product
import json
import os
from pathlib import Path
import random
import struct
import subprocess
import tempfile

from menu_timing import car_route, key_args

from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
from unicorn.x86_const import UC_X86_REG_ESP, UC_X86_REG_FPTAG, UC_X86_REG_EIP, UC_X86_REG_FPCW
from replay_road import ROOT, STACK, STOP, pefile, load_target

BIN = ROOT / 'port/build-san'


def compare_words():
    pe = pefile.PE(data=load_target(ROOT)[1])
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(pe.OPTIONAL_HEADER.ImageBase, pe.OPTIONAL_HEADER.SizeOfImage)
    cpu.mem_write(pe.OPTIONAL_HEADER.ImageBase, pe.get_memory_mapped_image())
    cpu.mem_map(0x900000, 0x80000)
    car, buffer = 0x920000, 0x930000
    for addr, value in [(0x5daffc, car), (0x563d7c, buffer), (0x552f54, 0), (0x563c60, 0)]:
        cpu.mem_write(addr, struct.pack('<I', value))
    cpu.mem_write(0x5285d8, struct.pack('<d', 100))

    def step():
        cpu.mem_write(STACK, struct.pack('<I', STOP))
        cpu.reg_write(UC_X86_REG_ESP, STACK)
        cpu.reg_write(UC_X86_REG_FPTAG, 0xffff)
        cpu.reg_write(UC_X86_REG_FPCW, 0x27f)
        cpu.emu_start(0x445c10, STOP, count=50000)
        assert cpu.reg_read(UC_X86_REG_EIP) == STOP

    rng = random.Random(72)
    rows = []
    for i in range(512):
        count = rng.choice([179, 143, 209, 208, 206, 178, 242])
        pos = [rng.uniform(0, 50000), rng.uniform(-2500, 2500), rng.uniform(0, 50000)]
        angles = [rng.uniform(-15, 15) for _ in range(3)]
        node = rng.choice([-count+1, -count//4, 0, count//4-1, count//4, count-1])
        flags = [i%2, node, i//32%4, i//2%4]
        rows.append(' '.join(map(str, [count, *pos, *angles, *flags])))
        cpu.mem_write(0x5287f8, struct.pack('<i', count))
        cpu.mem_write(car, struct.pack('<3d', *pos))
        for off, angle in zip((0x108, 0xf8, 0x110), angles, strict=True):
            cpu.mem_write(car+off, struct.pack('<d', angle))
        for off, value in zip((0x354, 0x364, 0x374, 0x378), flags, strict=True):
            cpu.mem_write(car+off, struct.pack('<i', value))
        step()
    lines = subprocess.check_output([BIN/'rd_timing_tests', '--capture'],
                                    input='\n'.join(rows), text=True).splitlines()
    expected = struct.iter_unpack('<7h', cpu.mem_read(buffer, len(rows)*14))
    for i, (ref, line) in enumerate(zip(expected, lines, strict=True)):
        assert ref == tuple(map(int, line.split())), (i, ref, line)
    print(f'Matched all seven words for {len(rows)} Windows capture records')

    # Retain a nonzero sentinel so a skipped write is distinguishable from zeros.
    cpu.mem_write(car, bytes(0x380))
    cpu.mem_write(car, struct.pack('<3d', 25601, 2, 25603))
    cpu.mem_write(car + 0x364, struct.pack('<i', -7))
    cpu.mem_write(car + 0x374, struct.pack('<ii', 2, 1))
    cpu.mem_write(0x5287f8, struct.pack('<i', 179))
    rows, expected = [], []
    for index, limit, elapsed in product((0, 1, 21598, 21599), (0, 1, 2), (-1, 0, 1, 2)):
        rows.append(f'{index} {limit} {elapsed}')
        for addr, value in [(0x552f54, index), (0x5530b8, 0), (0x563c60, limit)]:
            cpu.mem_write(addr, struct.pack('<i', value))
        cpu.mem_write(0x5285d8, struct.pack('<d', float('nan') if elapsed == 2 else elapsed))
        slot = buffer + index * 14
        cpu.mem_write(slot, struct.pack('<7h', *range(11, 18)))
        step()
        expected.append(struct.unpack('<ii7h', cpu.mem_read(0x552f54, 4) +
                                      cpu.mem_read(0x5530b8, 4) + cpu.mem_read(slot, 14)))
    lines = subprocess.check_output([BIN/'rd_timing_tests', '--capture-gates'],
                                    input='\n'.join(rows), text=True).splitlines()
    for row, ref, line in zip(rows, expected, lines, strict=True):
        assert ref == tuple(map(int, line.split())), (row, ref, line)
    print(f'Matched Windows capture gates, cursor and disabled flag in {len(rows)} cases')


def trial(folder):
    target, trace, copy = folder/'run.GST', folder/'ticks.jsonl', folder/'copy.GST'
    args = [BIN/'rd_headless', '--ghost-out', target, '--trace-out', trace]
    args.extend(key_args(car_route((28, 28, 208, 208, 28, 205, 28, 28))))
    args += ['--hold', '200', '396', '486', '--hold', '205', '463', '473', '--hold', '208', '486', '541']
    early = subprocess.run([*args, '--ticks', '416'], capture_output=True)
    assert early.returncode == 1 and not target.exists() and b'No time-trial' in early.stderr
    subprocess.run([*args, '--ticks', '546'], check=True, stdout=subprocess.DEVNULL)
    data = target.read_bytes()
    rows = [json.loads(line) for line in trace.read_text().splitlines()]
    assert len(data) == 302412 and data[-2:] == bytes(2)
    assert struct.unpack_from('<3h4s', data) == (2, 0, 182, b'PL1\0')
    samples = list(struct.iter_unpack('<7h', data[10:-2]))
    count = rows[-1]['race_clock']['captured']
    assert count == 134 and len(samples) == 21600
    assert all(sample == (*samples[count-1][:6], 0) for sample in samples[count:])
    for row in rows:
        clock = row.get('race_clock', {})
        n = clock.get('captured', 0)
        if not n:
            continue
        assert clock['countdown'] == -1
        x, y, z = row['racers'][0]['pos']
        assert samples[n-1][:3] == (int(x-25600), int(y), int(z-25600))
    subprocess.run([BIN/'rd_headless', '--ghost-in', target, '--render-ghost', '--ghost-out', copy,
                    '--ticks', str(count), '--trace-out', trace], check=True, stdout=subprocess.DEVNULL)
    assert copy.read_bytes() == data
    for line, sample in zip(trace.read_text().splitlines(), samples[:count], strict=True):
        assert json.loads(line)['ghost_position'] == [sample[0]+25600, sample[1], sample[2]+25600]
    retry = subprocess.run([*args, '--ticks', '546'], capture_output=True)
    assert retry.returncode == 1 and b'Cannot create ghost' in retry.stderr and target.read_bytes() == data
    print(f'Replayed {count} live trial poses and preserved all {len(data)} GST bytes')


if __name__ == '__main__':
    compare_words()
    with tempfile.TemporaryDirectory(dir=os.environ['RACING_BUILD_SCRATCH']) as tmp:
        trial(Path(tmp))
