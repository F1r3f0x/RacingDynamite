"""Replay the native ground-query fixtures using the same visible meshes."""
from pathlib import Path
import struct
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tests'))
from ground_query.run import Query, cases, OBJECT, MESH, RACERS


def main():
    oracle = Query()
    engine = oracle.engine(None)
    cpu = engine[0].uc
    commands, expected = [], []
    for label, options in cases():
        # Faults and writes beyond the Windows candidate window have no portable ABI.
        if options.get('bad') or options.get('count', 1) > 8:
            continue
        packet = list(oracle.observe(engine, **options)['final']['packet'])
        packet[13] = -1 if packet[0] == -1 else (packet[13]-OBJECT)//64
        n = len(options.get('kinds', (0,)))
        wheel = max(0, options.get('mask', 1))
        command = [options.get(k, 0) for k in ('x', 'y', 'z', 'margin', 'wide')]
        command.extend((wheel, options.get('prior', 0), n))
        for i in range(n):
            obj = OBJECT+64*i
            mesh = MESH+1024*i
            command.extend(struct.unpack('<3i', cpu.mem_read(obj+12, 12)))
            command.extend(struct.unpack('<hh', cpu.mem_read(obj+30, 4)))
            size = 44*(1+options.get('count', 1))
            command.extend((size, *cpu.mem_read(mesh, size)))
        if wheel:
            for j in range(9):
                def contact(offset):
                    return struct.unpack('<I', cpu.mem_read(RACERS+offset+4*(j+wheel*10), 4))[0]
                obj = contact(0x3dc)
                if not obj:
                    break
                index = (obj-OBJECT)//64
                packet.extend((index, (contact(0x47c)-MESH-1024*index)//44-1))
        commands.append(' '.join(map(str, command)))
        expected.append((label, packet))
    output = subprocess.check_output([ROOT / 'port/build-san/rd_ground_tests', '--dump'],
                                     input='\n'.join(commands), text=True)
    for (label, packet), line in zip(expected, output.splitlines(), strict=True):
        actual = list(map(int, line.split()))
        if packet != actual:
            raise ValueError(f'{label} Windows {packet} vs portable {actual}')
    print(f'Matched {len(commands)} Windows ground results and wheel contact lists')


if __name__ == '__main__':
    main()
