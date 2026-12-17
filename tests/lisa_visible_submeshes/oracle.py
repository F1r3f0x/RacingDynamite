"""Compare the authenticated submesh iterator with the complete-owner C body."""
import json
from itertools import product
import struct

import pefile
from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX

from memory_digest import memory_digest
from table_init.contract import (
    BASE, CANDIDATE, OriginalImage, digest, execute, read_word, row, words,
)
from windows_tracking import load_target

ENTRY, CALLER, EDGE, SELECTOR = 0x44c1f0, 0x4466d0, 0x446749, 0x44b480
BODY_HASH = '0b26267f0070d184b76b16662b70832e01263e7dbb759af2ef580b83e948b8b4'
CALLER_HASH = 'c7285c31d959dd649a4898d05b15a6c777d9b11bfb02f76e48c78ad53e5e53c8'
CAMERA, DEPTH, PACKETS = 0x63c5f0, 0x63b600, 0x63c600
OBJECTS, BINDINGS, SHEETS = 0x63c5cc, 0x63c5fc, 0x63c5c8
CURSOR, ACTIVE, MIP = 0x4cdc84, 0x50dd28, 0x4cdc28
POLYGON, VERTICES, REMAINING, DISPATCH = 0x50dddc, 0x50dd8c, 0x50dd6c, 0x49c8e0
CALLS = {'_Lisa_SelectScenePolygonHandlers': SELECTOR}
DATA = {
    '_g_lisaCamera': CAMERA, '_g_lisaDepthCommands': DEPTH, '_g_lisaRasterPacketStorage': PACKETS,
    '_g_lisaVisibleObjects': OBJECTS, '_g_lisaVisibleSubmeshes': BINDINGS,
    '_g_lisaTextureSheets': SHEETS, '_g_lisaSceneCommandCursor': CURSOR,
    '_g_lisaSceneActiveObject': ACTIVE, '_g_lisaSceneMipBinding': MIP,
    '_g_lisaScenePolygon': POLYGON, '_g_lisaSceneVertices': VERTICES,
    '_g_lisaScenePolygonsRemaining': REMAINING, '_g_lisaScenePolygonDispatch': DISPATCH,
}

RAM, SIZE = 0x760000, 0x4000
EYE, OTHER_EYE, QUEUE, RASTER = (RAM + v for v in (0x100, 0x200, 0x400, 0x500))
LIST, SUBMESH, TEXTURES = (RAM + v for v in (0x600, 0x700, 0x800))
OBJECT, MESH, PROJECTED = (RAM + v for v in (0x900, 0xb00, 0x1000))
UNMAPPED = RAM + SIZE
HANDLERS = {opcode: 0x750000 + i * 16 for i, opcode in enumerate((-128, -1, 0, 1, 15, 23, 127))}
MASK = 0xffffffff


def cases():
    for visible, meshes in product((-2147483648, -1, 0, 1, 2, 3),
                                   ((0, -1, 0), (1, 3, 2), (3, 1, -2147483648))):
        yield dict(visible=visible, meshes=meshes)
    for opcode, step in product(HANDLERS, (8, 13, -8, -13)):
        yield dict(opcodes=(opcode, 1, 23), step=step)
    for mode in ('camera', 'shrink', 'grow', 'roots', 'count-zero', 'count-wrap', 'cursor-alias',
                 'base-moves', 'wrapped-vertices', 'aliased-command', 'negative-sheet'):
        yield dict(mode=mode)
    for fault in ('command', 'camera', 'object-list', 'object', 'binding', 'sheet',
                  'vertices-count', 'opcode', 'dispatch', 'terminator'):
        yield dict(fault=fault)


class Oracle(OriginalImage):
    def __init__(self, root):
        super().__init__(root, ENTRY, 239, BODY_HASH, CALLER, EDGE, 502, CALLER_HASH)
        _, raw = load_target(root)
        pe = pefile.PE(data=raw)
        assert pe.get_data(0x4c27b, 10) == bytes.fromhex('0fbe28ff14ade0c84900')
        assert struct.unpack('<Bi', pe.get_data(0x4c1f9, 5)) == (0xe8, SELECTOR - 0x44c1fe)
        symbols = json.loads((root / 'decomp/matching.json').read_bytes())['global_symbols']
        assert all(symbols[name]['va'] == address for name, address in DATA.items())

    def observe(self, variant, case):
        e = self.mapped((), variant)
        e.mem_map(RAM, SIZE)
        e.mem_write(RAM, b'\x5a' * SIZE)
        e.mem_map(0x750000, 4096)
        for address in [*HANDLERS.values(), SELECTOR]:
            e.mem_write(address, b'\xc3')
        mode, fault = case.get('mode'), case.get('fault')
        visible = case.get('visible', 2)
        if mode == 'grow':
            visible = 1
        meshes = case.get('meshes', (3, 1, 2))
        opcodes = case.get('opcodes', (1, -1, 15))
        stride = 0x100
        inputs = {
            CAMERA: EYE, DEPTH: QUEUE, PACKETS: RASTER, OBJECTS: LIST, BINDINGS: SUBMESH,
            SHEETS: TEXTURES, CURSOR: 0x11223344, ACTIVE: 0x22334455, MIP: 0x33445566,
            VERTICES: 0x44556677, POLYGON: 0x55667788, REMAINING: 0x66778899,
            EYE + 0x60: visible, OTHER_EYE + 0x60: 2,
        }
        for i, count in enumerate(meshes):
            mesh, obj = MESH + i * stride, OBJECT + i * 0x30
            vertex_count = i + 1
            if mode == 'wrapped-vertices' and i == 0:
                vertex_count |= 0x40000000
            inputs.update({LIST + i * 4: obj, SUBMESH + i * 8: mesh,
                           SUBMESH + i * 8 + 4: PROJECTED + i * 0x80,
                           obj + 8: i, TEXTURES + i * 4: RAM + 0x2000 + i * 0x10,
                           mesh: vertex_count, mesh + 4: count})
            for j, opcode in enumerate(opcodes):
                e.mem_write(mesh + 8 + (i + 1) * 12 + j * 4, words(0xedca0000 | (opcode & 255)))
        invalid_inputs = {
            'command': (DEPTH, UNMAPPED), 'camera': (CAMERA, UNMAPPED),
            'object-list': (OBJECTS, UNMAPPED), 'object': (LIST, UNMAPPED),
            'binding': (BINDINGS, UNMAPPED), 'sheet': (SHEETS, UNMAPPED),
            'vertices-count': (SUBMESH, UNMAPPED),
            'dispatch': (DISPATCH + 4, UNMAPPED),
        }
        if fault in invalid_inputs:
            address, value = invalid_inputs[fault]
            inputs[address] = value
        if fault == 'opcode':
            # End the readable mesh header immediately before the inaccessible opcode.
            inputs[SUBMESH] = UNMAPPED - 8
            inputs[UNMAPPED - 8] = 0
            inputs[UNMAPPED - 4] = 1
        if mode == 'negative-sheet':
            inputs[OBJECT + 8] = MASK
            inputs[TEXTURES - 4] = RAM + 0x2220
        if mode == 'aliased-command':
            inputs[DEPTH] = CAMERA
            inputs[PACKETS] = EYE
        for opcode, address in HANDLERS.items():
            inputs.setdefault(DISPATCH + opcode * 4, address)
        for address, value in inputs.items():
            e.mem_write(address, words(value))

        trace = []
        completed = set()
        seen = 0
        handler_at = {address: opcode for opcode, address in HANDLERS.items()}

        def call(engine, address, _size, _):
            nonlocal seen
            if address == SELECTOR:
                trace.append(('select', read_word(engine, CAMERA)))
                return
            if address not in handler_at:
                return
            polygon = read_word(engine, POLYGON)
            remaining = read_word(engine, REMAINING)
            active = read_word(engine, ACTIVE)
            trace.append(('handler', handler_at[address], active, polygon, remaining))
            cursor = read_word(engine, CURSOR) + case.get('step', 8)
            engine.mem_write(POLYGON, words(polygon + 4))
            engine.mem_write(CURSOR, words(UNMAPPED if fault == 'terminator' else cursor))
            if fault == 'terminator':
                engine.mem_write(REMAINING, words(1))
                engine.mem_write(EYE + 0x60, words(1))
            if seen == 0:
                if mode == 'camera':
                    engine.mem_write(CAMERA, words(OTHER_EYE))
                elif mode in ('shrink', 'grow'):
                    engine.mem_write(EYE + 0x60, words(0 if mode == 'shrink' else 3))
                elif mode == 'roots':
                    for address, value in ((OBJECTS, LIST + 4), (BINDINGS, SUBMESH + 8),
                                           (SHEETS, TEXTURES - 4)):
                        engine.mem_write(address, words(value))
                elif mode in ('count-zero', 'count-wrap'):
                    engine.mem_write(REMAINING, words(0 if mode == 'count-zero' else 0x80000000))
                elif mode == 'base-moves':
                    engine.mem_write(DEPTH, words(QUEUE + 16))
            if mode == 'count-wrap' and seen == 1:
                engine.mem_write(REMAINING, words(1))
            if mode == 'cursor-alias' and active == OBJECT + 0x30 and active not in completed:
                # The depth-count output aliases the cursor. The signed quotient
                # will be QUEUE, allowing the ensuing reload to terminate there.
                engine.mem_write(CAMERA, words(CURSOR - 0x68))
                engine.mem_write(CURSOR - 8, words(0))
                engine.mem_write(DEPTH, words((cursor - QUEUE * 8) & MASK))
                completed.add(active)
            seen += 1

        def access(engine, _kind, address, width, value, operation):
            if not (BASE <= address < BASE + self.size or RAM <= address < UNMAPPED):
                return
            if operation == 'r':
                value = int.from_bytes(engine.mem_read(address, width), 'little')
            trace.append((operation, address, width, value & MASK))

        e.hook_add(UC_HOOK_CODE, call)
        e.hook_add(UC_HOOK_MEM_WRITE, access, 'w')
        e.hook_add(UC_HOOK_MEM_READ, access, 'r')
        faults = execute(e, ENTRY if variant is None else CANDIDATE)
        if variant is None:
            assert bool(faults) == bool(fault), (case, faults)
        assert len(faults) <= 1
        returned = None if faults else e.reg_read(UC_X86_REG_EAX)
        if not faults:
            assert returned == 0
        final = dict(
            faults=faults, returned=returned, eye_count=read_word(e, EYE + 0x68),
            other_count=read_word(e, OTHER_EYE + 0x68), cursor=read_word(e, CURSOR),
            image=memory_digest(e, BASE, self.size), arena=memory_digest(e, RAM, SIZE),
        )
        return dict(final=final, accesses=trace)

    def compare(self, variants):
        results = []
        for case in cases():
            original = self.observe(None, case)
            observed = {name: self.observe(body, case) for name, body in variants.items()}
            compared = row(json.dumps(case, sort_keys=True), original, observed)
            if not all(compared['comparisons']['candidate'][key]
                       for key in ('final_equal', 'ordered_writes_equal')):
                a, b = original['accesses'], observed['candidate']['accesses']
                for index, (left, right) in enumerate(zip(a, b)):
                    if left != right:
                        print(f'First access difference {case} #{index}: {left} / {right}', flush=True)
                        break
            results.append(compared)
        return results
