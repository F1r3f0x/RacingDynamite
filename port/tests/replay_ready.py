"""Compare both multiplayer readiness checks to Windows with scripted peers."""
from itertools import product
import subprocess
import sys

from replay_lobby import ROOT, BINARY
from menu_ready.oracle import LOAD, START, Oracle


def cases(b):
    for count in range(8):
        peers = list(range(count))
        for mask in range(1 << count):
            yield dict(mode=3, count=count, active=[1]*count,
                       ready=[(mask >> i) & 1 for i in peers])
        if count:
            packets = [(1, i, word) for i in reversed(peers) for word in (99, b.request, b.request)]
            yield dict(mode=3, count=count, active=[1]*count, rx=packets)
            yield dict(mode=3, count=count, active=[i % 2 for i in peers],
                       rx=[(0, 0, None)] + packets)
    for ticks, peer, marker in product((-1, 0, b.threshold-1, b.threshold, b.threshold+1, 2147483647),
                                       (0, 1), (None, 99, b.request, b.reply)):
        yield dict(mode=4, count=2, ticks=ticks, rx=[(int(marker is not None), peer, marker)])


def row(b, c):
    packets = c.get('rx', [])
    values = [b.phase-1, c['mode'], c['count'], c.get('ticks', 0), 1,
              *(c.get('active', []) + [0]*7)[:7], *(c.get('ready', []) + [0]*23)[:23], len(packets)]
    for status, peer, marker in packets:
        values.extend((peer, marker or 0, 4 if status else 0))
    return ' '.join(map(str, values))


def main(binary):
    rows, expected = [], []
    for barrier in (LOAD, START):
        oracle = Oracle(ROOT, barrier)
        for case in cases(barrier):
            result = oracle.observe(None, case)
            final = result['final']
            assert not final['faults']
            trace = []
            for event in result['accesses']:
                if event[0] == 'receive':
                    trace.append(f'R{event[4]}')
                elif event[0] == 'send':
                    trace.append(f'S{event[3]}/{event[4]}')
            rows.append(row(barrier, case))
            expected.append(trace + list(map(str, (final['phase'], final['ticks'], *final['flags']))))
    invalid = []
    for b, mode, (peer, size) in product((LOAD, START), (3, 4), ((-1, 4), (2, 4), (1, 1), (1, 8))):
        marker = b.request if mode == 3 else b.reply
        base = row(b, dict(mode=mode, count=2, active=[1, 1]))
        invalid.append(f'{base[:-1]}1 {peer} {marker} {size}')
    bad = subprocess.check_output([binary, '--ready'], input='\n'.join(invalid)+'\n', text=True)
    for source, got in zip(invalid, bad.splitlines(), strict=True):
        fields = got.split()
        assert fields[-25] == source.split()[0] and fields[-23:] == ['0']*23, (source, got)
        assert all(not token.startswith('S') for token in fields)
    output = subprocess.check_output([binary, '--ready'], input='\n'.join(rows)+'\n', text=True)
    for source, want, got in zip(rows, expected, output.splitlines(), strict=True):
        assert got.split() == want, (source, want, got)
    print(f'Matched {len(rows)} Windows readiness checks including packet order, retry ticks and slots.')


if __name__ == '__main__':
    main(sys.argv[1] if len(sys.argv) > 1 else BINARY)
