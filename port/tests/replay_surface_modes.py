"""Compare native display installation, mode requests and shutdown to Windows."""
import io
import itertools
import random
import struct
import sys

from replay_road import ROOT
from replay_packing import machine
from replay_sprites import native, words
from replay_surface_banks import RECORDS, OBJECT, TABLE, CODE

sys.path.insert(0, str(ROOT / 'tests'))
from surface_clear.open_contract import OpenOracle, Opening
from surface_clear.rebuild_contract import RebuildOracle, Rebuild


def check_modes(stream, cases):
    opening = OpenOracle(ROOT)
    rebuilding = RebuildOracle(ROOT)
    for case in cases:
        action, mode, count, reject = case
        fail = 'SetDisplayMode' if reject else ''
        if action:
            final = rebuilding.observe(None, 0, Rebuild(mode, count, fail))['final']
            result = final['returned'][0]
        else:
            final = opening.observe(None, Opening(mode, count, fail))['final']
            result = final['result']
        assert not final['faults']
        modes = [args for name, args, _ in final['calls'] if name == 'SetDisplayMode']
        assert all(tuple(args[1:]) == (640, 480, 8) for args in modes)
        state = final['state']
        assert stream.read(12) == words(result, len(modes), bool(state[-1])), case
        raw = bytes.fromhex(''.join(state[:3]))
        for i, row in enumerate(struct.iter_unpack('<12I', raw)):
            # A RAM buffer replaces the platform-specific COM pointer.
            expected = words(*row[:11], bool(row[11]))
            actual = stream.read(48)
            assert actual == expected, (case, i, actual.hex(), expected.hex())
        entries = bytes.fromhex(state[3])
        assert stream.read(768) == bytes(v for i, v in enumerate(entries) if i % 4 != 3), case


def main():
    cpu, run, read, _ = machine()
    modes = list(itertools.product((0, 1), (0, 1, -1), range(-1, 7), (0, 1)))
    rng = random.Random(0x45c060)
    masks = [0, (1 << 26) - 1] + [1 << i for i in range(26)] + [rng.getrandbits(26) for _ in range(48)]
    releases = list(itertools.product((2,), (0, 1, -1), masks, (0,)))
    stream = io.BytesIO(native('--surface-modes', modes + releases))
    assert stream.read(4) == words(run(0x45b690))
    entries = (0x45b730, 0x45b740, 0x45bd70, 0x45c060, 0x45c150, 0x45c160, 0x45c1d0,
               0x45c3d0, 0x45c4b0, 0x45c520, 0x45c530, 0x45c680, 0x45c6d0, 0x45c730)
    assert read(0x50eb68, 14) == entries
    assert stream.read(56) == words(*([1] * 14))
    check_modes(stream, modes)
    cpu.mem_write(OBJECT, words(TABLE))
    cpu.mem_write(TABLE + 8, words(CODE))
    cpu.mem_write(CODE, b'\xc2\x04\x00')  # DirectDraw Release
    for case in releases:
        _, mode, mask, _ = case
        cpu.mem_write(0x493728, words(mode))
        for address in (0x512448, 0x512c50, 0x4bac8c):
            cpu.mem_write(address, words(OBJECT))
        for i, address in enumerate(RECORDS):
            cpu.mem_write(address, words(1))
            cpu.mem_write(address + 44, words(OBJECT if (mask >> i) & 1 else 0))
        result = run(entries[3])
        assert stream.read(8) == words(result, bool(read(0x512448)[0])), case
        assert read(0x512c50)[0] == 0
        for address in RECORDS:
            assert stream.read(8) == words(read(address)[0], bool(read(address + 44)[0])), case
    assert not stream.read()
    print('Matched 14 Windows callbacks,', len(modes), 'mode cases and', len(releases), 'shutdown cases')


if __name__ == '__main__':
    main()
