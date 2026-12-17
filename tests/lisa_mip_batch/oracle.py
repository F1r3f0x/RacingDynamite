"""Compare the expanded/reset mip opcode-17 leaf under authenticated retail addresses."""
import json
from itertools import product
import struct

import pefile
from unicorn import UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE

from memory_digest import memory_digest
from table_init.contract import BASE, CANDIDATE, STACK, OriginalImage, digest, execute, read_word, row, words
from windows_tracking import load_target

ENTRY = 0x44c610
BODY_HASH = '941e65d53dbcc551b9a75c2813ba04415775a496d43ffc70de018fb0cc65a91a'
SELECTOR_HASH = 'd873db15908346f060b65ee79e51727e7918b2f20e3e330a1edeb7989f86cabe'
VARS = {
    'SceneVertices': 0x50dd8c, 'ScenePolygon': 0x50dddc, 'SceneActiveObject': 0x50dd28,
    'SceneCommandCursor': 0x4cdc84, 'SceneMipBinding': 0x4cdc28, 'ScenePolygonsRemaining': 0x50dd6c,
    'SceneOrientationMask': 0x49c9a8, 'DepthBuckets': 0x63b5e8,
    'RasterClipLeftFixed': 0x49ca2c, 'RasterClipTopBound': 0x49ca30,
    'RasterClipRightBound': 0x49ca34, 'RasterClipBottomBound': 0x49ca38,
    'MipBatchCachedVertices': 0x4cdd0c, 'MipBatchSecondVertexWord': 0x4cdbd4,
    'MipBatchThirdVertexWord': 0x4cdc48, 'MipBatchBoundOrArea': 0x4cdc94,
    'MipBatchFirstVertexWord': 0x4cdc8c, 'MipBatchScreenArea': 0x50ddbc,
    'MipBatchUvOrSelectedMip': 0x50dd30, 'MipBatchActivePacket': 0x50ddb0,
    'MipBatchDepth': 0x4cdbc8,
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
    'subpixel': ((256, 256), (256, 320), (320, 256)),
    'clip-edge': ((-1024, 0), (0, 4096), (0, 0)),
    'wrap': ((-2147483648, 0), (0, 2147483647), (2147483647, 0)),
    'shift-wrap': ((256, 256), (256, 256 + (0x10001 << 8)), (256 + (0x2001 << 8), 256)),
    'mul3-wrap': ((256, 256), (256, 256 + (0x10001 << 8)), (256 + (0x4001 << 8), 256)),
}
UVS = {
    'fine': (0, 0, 0, 1024, 1024, 0),            # uv=16 < screen=24 -> mip[-5]
    'fine-23': (0, 0, 0, 256, 5888, 0),          # uv=23 < screen=24 -> mip[-5]
    'eq-screen': (0, 0, 0, 1536, 1024, 0),       # uv=24 == screen=24 -> mip[-4]
    'mid': (0, 0, 0, 2048, 2048, 0),             # uv=64, 24 <= 64 < 96 -> mip[-4]
    'mid-95': (0, 0, 0, 1280, 4864, 0),          # uv=95, 24 <= 95 < 96 -> mip[-4]
    'eq-quad': (0, 0, 0, 2048, 3072, 0),         # uv=96 == screen*4 -> mip[-3]
    'coarse': (0, 0, 0, 4096, 4096, 0),          # uv=256 >= 96 -> mip[-3]
    'zero': (0, 0, 0, 0, 0, 0),                  # uv=0 -> -5 (or -3 on subpixel)
    'neg-mid': (0, 0, 2048, 0, 0, 2048),         # signed uv=-64 -> abs=64 -> mip[-4]
    'int32-min': (0, 0, 0, 0x10000 << 8, 0x8000 << 8, 0),  # uv=INT32_MIN -> mip[-5]
    'huge-uv': (0, 0, 0, 0x10006 << 8, 0x3001 << 8, 0),    # uv=0x30022006 > 0x3001b001
}


def cases():
    for shape in SHAPES:
        yield shape, dict(shapes=(shape,))
    for uv in UVS:
        yield f'uv-{uv}', dict(shapes=('inside',), uvs=(uv,))
    yield 'subpixel-zero-uv', dict(shapes=('subpixel',), uvs=('zero',))
    yield 'shift-wrap-huge-uv', dict(shapes=('shift-wrap',), uvs=('huge-uv',))
    yield 'mul3-wrap-huge-uv', dict(shapes=('mul3-wrap',), uvs=('huge-uv',))
    yield 'mixed-all-mips', dict(shapes=('inside', 'left', 'inside', 'inside'),
                                 uvs=('fine', 'fine', 'mid', 'eq-quad'))
    for first, second in product(('inside', 'left', 'reverse'), ('inside', 'partial', 'left', 'right', 'top', 'bottom', 'reverse', 'quantized', 'clip-edge', 'wrap')):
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
    yield 'wrapped-texture', dict(texture_bases=(0xfffffff0, 0xffffffe0, 0xffffffd0),
                                  shapes=('inside', 'inside', 'inside'),
                                  uvs=('fine', 'mid', 'coarse'))
    yield 'packet-alias-vertices', dict(alias='vertices')
    yield 'packet-alias-live-cursor', dict(alias='cursor')
    yield 'packet-alias-polygon', dict(alias='polygon')


class Oracle(OriginalImage):
    def __init__(self, root):
        # The original caller is indirect through slot 17 selected by Lisa_SelectScenePolygonHandlers.
        self.target, raw = load_target(root)
        image = pefile.PE(data=raw, fast_load=True)
        assert image.OPTIONAL_HEADER.ImageBase == BASE
        self.size = image.OPTIONAL_HEADER.SizeOfImage
        self.image = image.get_memory_mapped_image()
        assert digest(image.get_data(ENTRY - BASE, 1160)) == BODY_HASH
        assert digest(image.get_data(0x4b480, 213)) == SELECTOR_HASH
        assert image.get_data(0x4b52c, 10) == bytes.fromhex('c70524c9490010c64400')
        assert digest(image.get_data(0x4c1f0, 239)) == (
            '0b26267f0070d184b76b16662b70832e01263e7dbb759af2ef580b83e948b8b4')
        assert image.get_data(0x4c27b, 10) == bytes.fromhex('0fbe28ff14ade0c84900')
        names = json.loads((root / 'decomp/matching.json').read_bytes())['global_symbols']
        assert all(names[name]['va'] == address for name, address in DATA.items())

    def observe(self, variant, *, shapes=('inside', 'left', 'inside'), uvs=None, option=210, depth=7712,
                depths=None, mask=0, count=None, terminal=3, fault=None, index_offset=0,
                texture_bases=(0x12340000, 0x23450000, 0x34560000), alias=None):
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
        engine.mem_write(MIP - 20, words(*texture_bases))
        engine.mem_write(OBJECT + 30, struct.pack('<h', option))
        engine.mem_write(BUCKETS, words(*(0x90000000 + i * 4 for i in range(6000))))
        if depths is None:
            depths = (depth // 3, depth // 3 + 1, depth - 2 * (depth // 3) - 1)
        if uvs is None:
            uvs = tuple(('fine', 'mid', 'coarse')[i % 3] for i in range(len(shapes)))
        for i, (shape, uv_name) in enumerate(zip(shapes, uvs)):
            index = i * 3
            engine.mem_write(polygons + 44 * i, words(17, *(index + j + index_offset for j in range(3)),
                                                      *UVS[uv_name], 0x34 + i))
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
