"""Drive a live time trial alongside the original Moosejaw recording."""
import json
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

from replay_driving import BINARY, ROOT

sys.path.insert(0, str(ROOT / 'tests'))
from ghost_motion.run import ARRAY, CAR, WHEELS, Motion, read_word


def trial(folder, source):
    output = folder / (source.stem + '-player.GST')
    trace = folder / 'race.jsonl'
    subprocess.run([BINARY, '--race-ghost', source, '--hold', '200', '326', '440',
                    '--ticks', '1050', '--trace-out', trace, '--ghost-out', output],
                   check=True, stdout=subprocess.DEVNULL)
    rows = [json.loads(line) for line in trace.read_text().splitlines()]
    assert len(rows) == 1050
    return rows, output.read_bytes()


def main():
    original = ROOT / 'build/ghosts/original/MOOSEJAW.GST'
    data = original.read_bytes()
    car, track = struct.unpack_from('<hh', data)
    oracle = Motion()
    vm = oracle.engine(None)
    cpu = vm[0].uc
    with tempfile.TemporaryDirectory(dir=os.environ['RACING_BUILD_SCRATCH']) as tmp:
        folder = Path(tmp)
        rows, saved = trial(folder, original)
        assert struct.unpack_from('<hh', saved) == (rows[-1]['race_setup']['players'][0]['car'], track)
        assert saved != data and len(saved) == len(data)
        assert rows[410]['racers'][0]['speed'] > 20
        count = last = 0
        for row in rows:
            rival = row.get('trial_ghost')
            if not rival:
                assert not row.get('race_clock', {}).get('captured', 0)
                continue
            clock = row['race_clock']
            index = rival['record']
            assert clock['countdown'] == -1 and index == clock['captured'] and rival['car'] == car
            assert len(row['racers']) == 1 and not row['racers'][0]['pair_contacts']
            assert row['racers'][0]['rank'] == 3 - rival['result']
            if index == last:
                continue
            last = index
            pose = struct.unpack_from('<6h', data, 10 + index * 14)
            oracle.observe(vm, index=index, sample=pose, elapsed=clock['elapsed'], car=car,
                           counts=(1, 1, 1, 1, 1))
            for part in range(5):
                ref = struct.unpack('<6i', cpu.mem_read(ARRAY + part*32 + 4, 24))
                assert list(ref) == rival['position'] + rival['angles'], (index, ref, rival)
            assert rival['shades'] == [read_word(cpu, CAR+48), read_word(cpu, WHEELS+24)]
            count += 1
        assert count > 300
        # A distant ghost changes the picture but must leave player physics alone.
        copy = bytearray(data)
        for i in range(last+1):
            struct.pack_into('<h', copy, 10 + 14*i, -12000)
        remote = folder / 'far.GST'
        remote.write_bytes(copy)
        far, second = trial(folder, remote)
        assert saved == second
        assert any(a['view_hashes'] != b['view_hashes'] for a, b in zip(rows[360:], far[360:]))
        for extra in (['--trace-out', remote], ['--ghost-in', remote], ['--tap', '28']):
            bad = subprocess.run([BINARY, '--race-ghost', remote, *extra], capture_output=True)
            assert bad.returncode == 2 and remote.read_bytes() == copy
        remote.write_bytes(copy[:-1])
        assert subprocess.run([BINARY, '--race-ghost', remote], capture_output=True).returncode == 1
    print(f'Matched {count} Windows rival poses and shading updates with independent player capture.')


if __name__ == '__main__':
    main()
