"""Check the perspective sorter's live reads, publications and cdecl caller."""
from itertools import permutations, product
import json
from pathlib import Path
import random
import sys

from unicorn import UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE, UC_PROT_READ

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

import port_leaf_contract as leaf
from lisa_left_clamp import native_binding  # publish the production packet-loop symbol
from memory_digest import memory_digest
from table_init.contract import BASE, CANDIDATE, STACK, OriginalImage, execute, row, words

OWNER = 'decomp/src/lisa3d.c'
ENTRY, WORK, CURRENT = 0x4512e0, 0x63b580, 0x4b63d0
DATA = {'_g_lisaPerspectiveSortWork': WORK, '_g_lisaPerspectiveCurrentVertex': CURRENT}
RAM, END = 0x760000, 0x761000
PACKET = RAM + 256


def cases():
    # All strict orders, both tie directions and three equal extrema.
    for i, ys in enumerate(product((-257, -256, 0x7fffffff), repeat=3)):
        yield f'order-{i}', ys, PACKET
    for i, ys in enumerate(permutations((-0x80000000, 0, 0x7fffffff))):
        yield f'extreme-{i}', ys, PACKET + 1 + i % 3
    rng = random.Random(0x512e0)
    for i in range(48):
        yield f'random-{i}', tuple(rng.getrandbits(32) for _ in range(3)), PACKET + i % 4
    for address in (WORK - 40, WORK - 8, WORK, WORK + 12, CURRENT - 8, CURRENT):
        for i, ys in enumerate(((8, -3, 2), (1, 1, 1))):
            yield f'alias-{address:x}-{i}', ys, address
    yield 'prefix-unmapped', (42, 42, 42), RAM
    yield 'prefix-unused', (42, 42, 43), RAM
    for size in range(0, 69, 4):
        yield f'available-{size}', (8, -3, 2), END - size


class Oracle(OriginalImage):
    def __init__(self):
        super().__init__(ROOT, ENTRY, 388, 'fdc0e84fb20f541d61abaeaeaa17cb57f9b56fef447b6ae386bab2e62a7ba523',
                         0x4516f0, 0x45171e, 64, '055c0925a29006fab41283b09bd9d16828a428410124c1ad1a1e38787b37e3f1')
        symbols = json.loads((ROOT / 'decomp/matching.json').read_bytes())['global_symbols']
        assert all(symbols[name]['va'] == address for name, address in DATA.items())

    def observe(self, body, ys, packet):
        engine = self.mapped((packet,), body)
        engine.mem_map(RAM, END - RAM)
        engine.mem_write(WORK, b'\xa5' * 84)
        engine.mem_write(CURRENT, b'\x5a' * 20)
        raw = words(0x87654321, 21, 0x76543210,
                    -1, ys[0], 0xff00ff00, 0x80000000, ys[1], 77, 0x7fffffff, ys[2], -3,
                    0x80000001, 19, -20, 21, 0xff112233, 0xabcdef01)
        start = packet - 4
        if RAM <= packet <= END:
            lo, hi = max(start, RAM), min(start + len(raw), END)
            engine.mem_write(lo, raw[lo - start:hi - start])
        else:
            engine.mem_write(start, raw)
        engine.mem_protect(RAM, END - RAM, UC_PROT_READ)
        trace = []

        def access(_, kind, address, width, value, op):
            if (address & ~4095) != (STACK & ~4095):
                trace.append((op, address, width, value & 0xffffffff if op == 'write' else None))

        engine.hook_add(UC_HOOK_MEM_READ, access, 'read')
        engine.hook_add(UC_HOOK_MEM_WRITE, access, 'write')
        faults = execute(engine, ENTRY if body is None else CANDIDATE, (packet,))
        work = bytes(engine.mem_read(WORK, 84))
        current = bytes(engine.mem_read(CURRENT, 20))
        if body is None:
            if packet == RAM and len(set(ys)) == 1:
                assert faults[0][1:] == (RAM - 4, 4)
                assert work == words(-1) + b'\xa5' * 80
            elif END - 68 < packet <= END:
                assert faults and faults[0][1] >= END
            else:
                assert not faults and current == work[:20]
                if packet == PACKET and len(set(ys)) == 1:
                    assert work[20:40] == words(0x87654321, 21, 0x76543210, ys[2], -3)
        return dict(accesses=trace, final=dict(faults=faults, work=work.hex(), current=current.hex(),
                    image=memory_digest(engine, BASE, self.size), ram=memory_digest(engine, RAM, END - RAM)))

    def compare(self, variants):
        results = []
        for name, ys, packet in cases():
            original = self.observe(None, ys, packet)
            outcomes = {key: self.observe(body, ys, packet) for key, body in variants.items()}
            result = row(name, original, outcomes)
            result['inputs'] = dict(y=ys, packet=packet)
            results.append(result)
        return results


if __name__ == '__main__':
    leaf.run('lisa-perspective-sort-v1', OWNER, OWNER, '_Lisa_DrawRasterPerspectiveTriangle',
             Path(__file__).with_name('caller.c'), Oracle(),
             {'negative': ('if (y < (int32_t)pos[first].y8_8) first = i;', '<', '<=')},
             emulated_entry=CANDIDATE, data_targets=DATA)
