"""Compare the default opcode-17 leaf under the authenticated retail addresses."""
import json
from itertools import product
import struct

import pefile
from unicorn import UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE

from memory_digest import memory_digest
from table_init.contract import BASE, CANDIDATE, STACK, OriginalImage, digest, execute, read_word, row, words
from windows_tracking import load_target

ENTRY = 0x44c2e0
BODY_HASH = '6333c02ff7ef7b699f6b8fbdd143316e953ca68cafdc0240a16dc54ff606d5a5'
VARS = {
    'SceneVertices': 0x50dd8c, 'ScenePolygon': 0x50dddc, 'SceneActiveObject': 0x50dd28,
    'SceneCommandCursor': 0x4cdc84, 'SceneMipBinding': 0x4cdc28, 'ScenePolygonsRemaining': 0x50dd6c,
    'SceneOrientationMask': 0x49c9a8, 'DepthBuckets': 0x63b5e8,
    'RasterClipLeftFixed': 0x49ca2c, 'RasterClipTopBound': 0x49ca30,
    'RasterClipRightBound': 0x49ca34, 'RasterClipBottomBound': 0x49ca38,
    'DefaultCachedVertices': 0x4cdc1c, 'DefaultSecondVertexWord': 0x50dd94,
    'DefaultThirdVertexWord': 0x4cdbe0, 'DefaultBoundOrArea': 0x50dd90,
    'DefaultFirstVertexWord': 0x4cdbd8, 'DefaultActivePacket': 0x50dd78,
    'DefaultDepth': 0x50ddb4,
}
DATA = {'_g_lisa' + name: address for name, address in VARS.items()}

RAM, SIZE = 0x760000, 0x10000
VERTICES, POLYGONS, OBJECT, MIP, CURSOR, PACKETS, BUCKETS = (
    RAM + offset for offset in (0x100, 0x500, 0x900, 0xa20, 0xb00, 0xc00, 0x2000)
)
GUARD = RAM + SIZE
SHAPES = {
    'inside': ((256, 256), (256, 1280), (1280, 256)),
    'partial': ((-256, 256), (256, 1280), (1280, 256)),
    'left': ((-1024, 256), (-1024, 1280), (-256, 256)),
    'right': ((4352, 256), (4352, 1280), (5120, 256)),
    'top': ((256, -1280), (256, -256), (1280, -1280)),
    'bottom': ((256, 4352), (256, 5120), (1280, 4352)),
    'reverse': ((256, 256), (1280, 256), (256, 1280)),
    'quantized': ((1, 1), (1, 15), (15, 1)),
    'clip-edge': ((-1024, 0), (0, 4096), (0, 0)),
    'wrap': ((-2147483648, 0), (0, 2147483647), (2147483647, 0)),
}


def cases():
    for shape in SHAPES:
        yield shape, dict(shapes=(shape,))
    for first, second in product(('inside', 'left', 'reverse'), SHAPES):
        yield f'{first}-{second}', dict(shapes=(first, second, 'inside'))
    for option, depth in product((-32768, 99, 100, 209, 210, 211), (600, 601, 1343, 1344, 1472, 95999, 97568)):
        yield f'option-{option}-sum-{depth}', dict(option=option, depth=depth)
    for mask in (1, 0x80000000, -1):
        yield f'mask-{mask}', dict(mask=mask, shapes=('inside', 'reverse', 'quantized'))
    for count, opcode in product((-2147483648, -1, 0, 1, 4), (3, 0x8bad0011)):
        yield f'count-{count}-opcode-{opcode}', dict(count=count, terminal=opcode)
    for fault in ('vertices', 'packet', 'next-command', 'mip', 'object', 'bucket'):
        yield f'fault-{fault}', dict(fault=fault)
    yield 'fault-next-opcode-at-exhaustion', dict(fault='next-opcode', shapes=('inside',))
    yield 'wrapped-index-and-depth', dict(index_offset=0xc0000000, depths=(0x7fffffff, 0x7fffffff, 603))
    yield 'wrapped-texture', dict(texture_base=0xfffffff0)
    yield 'packet-alias-vertices', dict(alias='vertices')
    yield 'packet-alias-live-cursor', dict(alias='cursor')
    yield 'packet-alias-polygon', dict(alias='polygon')


class Oracle(OriginalImage):
    def __init__(self, root):
        # The original caller is indirect. Authenticate its body and table entry separately.
        self.target, raw = load_target(root)
        image = pefile.PE(data=raw, fast_load=True)
        assert image.OPTIONAL_HEADER.ImageBase == BASE
        self.size = image.OPTIONAL_HEADER.SizeOfImage
        self.image = image.get_memory_mapped_image()
        assert digest(image.get_data(ENTRY - BASE, 815)) == BODY_HASH
        assert digest(image.get_data(0x4c1f0, 239)) == (
            '0b26267f0070d184b76b16662b70832e01263e7dbb759af2ef580b83e948b8b4')
        assert image.get_data(0x9c8e0 + 17 * 4, 4) == words(ENTRY)
        assert image.get_data(0x4c27b, 10) == bytes.fromhex('0fbe28ff14ade0c84900')
        names = json.loads((root / 'decomp/matching.json').read_bytes())['global_symbols']
        assert all(names[name]['va'] == address for name, address in DATA.items())

    def observe(self, variant, *, shapes=('inside', 'left', 'inside'), option=210, depth=7712,
                depths=None, mask=0, count=None, terminal=3, fault=None, index_offset=0,
                texture_base=0x12340000, alias=None):
        engine = self.mapped((), variant)
        engine.mem_map(RAM, SIZE)
        engine.mem_write(RAM, b'\xa5' * SIZE)
        vertices = GUARD if fault == 'vertices' else VERTICES
        polygons = GUARD - 44 if fault == 'next-opcode' else POLYGONS
        cursor = GUARD - 8 if fault == 'next-command' else CURSOR
        packet = {'vertices': VERTICES, 'cursor': VARS['SceneCommandCursor'],
                  'polygon': POLYGONS}.get(alias, GUARD if fault == 'packet' else PACKETS)
        for name, value in {
            'SceneVertices': vertices, 'ScenePolygon': polygons, 'SceneCommandCursor': cursor,
            'SceneActiveObject': GUARD if fault == 'object' else OBJECT,
            'SceneMipBinding': GUARD + 20 if fault == 'mip' else MIP,
            'ScenePolygonsRemaining': len(shapes) if count is None else count,
            'SceneOrientationMask': mask, 'DepthBuckets': GUARD if fault == 'bucket' else BUCKETS,
            'RasterClipLeftFixed': 0, 'RasterClipTopBound': 0,
            'RasterClipRightBound': 4096, 'RasterClipBottomBound': 4096,
        }.items():
            engine.mem_write(VARS[name], words(value))
        engine.mem_write(cursor, words(packet))
        engine.mem_write(MIP - 20, words(texture_base))
        engine.mem_write(OBJECT + 30, struct.pack('<h', option))
        engine.mem_write(BUCKETS, words(*(0x90000000 + i * 4 for i in range(6000))))
        if depths is None:
            depths = (depth // 3, depth // 3 + 1, depth - 2 * (depth // 3) - 1)
        for i, shape in enumerate(shapes):
            index = i * 3
            engine.mem_write(polygons + 44 * i, words(17, *(index + j + index_offset for j in range(3)),
                                                      0, 0, 0, 512, 512, 0, 0x34 + i))
            for j, ((x, y), z) in enumerate(zip(SHAPES[shape], depths)):
                engine.mem_write(VERTICES + 12 * (index + j), words(x, y, z))
        if fault != 'next-opcode':
            engine.mem_write(polygons + 44 * len(shapes), words(terminal, 0, 1, 2))

        trace = []

        def memory(_, access, address, width, value, op):
            if STACK & ~4095 <= address < (STACK & ~4095) + 4096:
                return
            trace.append((op, address, width, value & ((1 << (8 * width)) - 1) if op == 'w' else None))

        engine.hook_add(UC_HOOK_MEM_READ, memory, 'r')
        engine.hook_add(UC_HOOK_MEM_WRITE, memory, 'w')
        faults = execute(engine, ENTRY if variant is None else CANDIDATE)
        if variant is None and fault:
            assert faults and faults[0][1] >= GUARD
        final = dict(faults=faults, retail=memory_digest(engine, BASE, self.size),
                     arena=memory_digest(engine, RAM, SIZE),
                     globals={name: read_word(engine, address) for name, address in VARS.items()},
                     packets=bytes(engine.mem_read(PACKETS, 36 * 4)).hex())
        return dict(final=final, accesses=trace)

    def compare(self, variants):
        results = []
        for name, inputs in cases():
            original = self.observe(None, **inputs)
            outcomes = {variant: self.observe(body, **inputs) for variant, body in variants.items()}
            result = row(name, original, outcomes)
            result['inputs'] = inputs
            results.append(result)
        return results
