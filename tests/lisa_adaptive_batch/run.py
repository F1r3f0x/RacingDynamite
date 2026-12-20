"""Nonexpanded slot 17. Replay every external access and check native dispatch."""
import json
from pathlib import Path
import struct
import sys
from unittest.mock import patch

import pefile
from unicorn import UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE, UC_PROT_ALL, UC_PROT_READ
from unicorn.x86_const import UC_X86_REG_EFLAGS, UC_X86_REG_EIP, UC_X86_REG_ESP

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

import port_harness_v2 as harness
from lisa_command_tables import bind_packet_loop
from lisa_mip_batch import oracle as expanded
from lisa_mip_batch.oracle import (BUCKETS, CURSOR, GUARD, OBJECT, PACKETS, POLYGONS, RAM,
                                   SELECTOR_HASH, SHAPES, SIZE, VERTICES)
from lisa_visible_submeshes.dispatch import CALLER, ORIGINAL_CALLER, ORIGINAL_SHA, check
from matching_core import Coff
from port_leaf_contract import bind_body
from table_init.contract import BASE, CANDIDATE, STACK, STOP, digest, read_word, row, words
from vendor_runtime import game_map, rename_imports
from windows_tracking import load_target

OWNER = 'decomp/src/lisa3d.c'
SYMBOL = '_Lisa_EmitAdaptiveTexturedBatch'
SELECTOR = '_Lisa_SelectScenePolygonHandlers'
ENTRY = 0x44dc60
BODY_HASH = '65c2d2f5b096919cf7510da72d78e092dffac55139c332815ea603ef6bfaad6b'
VARS = {k: v for k, v in expanded.VARS.items() if not k.startswith('MipBatch')}
VARS.update(AdaptiveBatchCachedVertices=0x50dde4, AdaptiveBatchSecondVertexWord=0x4cdc40,
            AdaptiveBatchThirdVertexWord=0x50dd34, AdaptiveBatchBoundOrArea=0x50dd40,
            AdaptiveBatchFirstVertexWord=0x4cdc30, AdaptiveBatchScreenArea=0x50dd70,
            AdaptiveBatchUvOrSelectedMip=0x50dda0, AdaptiveBatchActivePacket=0x50ddd0,
            AdaptiveBatchDepth=0x4cdc2c, AdaptiveBatchQuantizedU=0x50dd80, AdaptiveBatchQuantizedV=0x50de08)
DATA = {'_g_lisa' + name: address for name, address in VARS.items()}
MIP = 0xd00000
UVS = dict(expanded.UVS, below=(0, 0, 0, 256, 383 << 8, 0),
           equal=(0, 0, 0, 4096, 6144, 0), above=(0, 0, 0, 256, 385 << 8, 0))


def cases():
    yield from expanded.cases()
    for uv in ('below', 'equal', 'above'):
        yield 'sixteen-' + uv, dict(shapes=('inside',), uvs=(uv,))
    yield 'four-level-run', dict(shapes=('inside',) * 4, uvs=('fine', 'mid', 'coarse', 'equal'))
    yield 'matching-descriptors', dict(shapes=('inside',), equal=True)
    yield 'fault-table', dict(shapes=('inside',), fault='table', origin=(16384, 0))
    for u in (-2147483648, -16385, -16384, -1, 0, 16383, 16384, 2147483647):
        for v in (-2147483648, -1, 16384, 2147483647):
            yield f'quantize-{u}-{v}', dict(shapes=('inside',), origin=(u, v))


class Machine:
    def __init__(self, image, body):
        # The fixture maps the entire signed 18-bit U range at a 16-byte stride.
        arena = b'\xa5' * SIZE
        table = b'\x39' * 0x400000
        self.vm = harness.ReusableEmulator(BASE, image, [
            (RAM, arena, UC_PROT_ALL), (MIP - len(table) // 2, table, UC_PROT_READ)])
        self.image = self.vm.track_digest(BASE, image)
        self.arena = self.vm.track_digest(RAM, arena)
        self.entry = ENTRY if body is None else CANDIDATE
        if body is not None:
            assert len(body) <= self.vm.candidate_size
            self.vm.uc.mem_write(CANDIDATE, body)
        self.vm.uc.hook_add(UC_HOOK_MEM_READ, self.access, 'r')
        self.vm.uc.hook_add(UC_HOOK_MEM_WRITE, self.access, 'w')

    def access(self, _, kind, address, width, value, op):
        if address & ~4095 != STACK & ~4095:
            self.trace.append((op, address, width, value & 0xffffffff if op == 'w' else None))

    def observe(self, *, shapes=('inside', 'left', 'inside'), uvs=None, option=210, depth=7712,
                depths=None, mask=0, count=None, terminal=3, fault=None, index_offset=0,
                texture_bases=(0x12340000, 0x23450000, 0x34560000), alias=None, equal=False, origin=None):
        self.vm.reset()
        engine, write = self.vm.uc, self.vm.write
        write(STACK, words(STOP))
        mip = GUARD - 16 if fault == 'table' else MIP
        write(mip - 20, words(*texture_bases, 0x45670000, 0, texture_bases[0] if equal else 0xfffffff0))
        vertices = GUARD if fault == 'vertices' else VERTICES
        polygons = GUARD - 44 if fault == 'next-opcode' else POLYGONS
        cursor = GUARD - 8 if fault == 'next-command' else CURSOR
        packet = {'vertices': VERTICES, 'cursor': VARS['SceneCommandCursor'],
                  'polygon': POLYGONS}.get(alias, GUARD if fault == 'packet' else PACKETS)
        for name, value in {
            'SceneVertices': vertices, 'ScenePolygon': polygons, 'SceneCommandCursor': cursor,
            'SceneActiveObject': GUARD if fault == 'object' else OBJECT,
            'SceneMipBinding': GUARD + 20 if fault == 'mip' else mip,
            'ScenePolygonsRemaining': len(shapes) if count is None else count,
            'SceneOrientationMask': mask, 'DepthBuckets': GUARD if fault == 'bucket' else BUCKETS,
            'RasterClipLeftFixed': 0, 'RasterClipTopBound': 0,
            'RasterClipRightBound': 4096, 'RasterClipBottomBound': 4096,
        }.items():
            write(VARS[name], words(value))
        write(cursor, words(packet))
        write(OBJECT + 30, struct.pack('<h', option))
        write(BUCKETS, words(*(0x90000000 + i * 4 for i in range(6000))))
        if depths is None:
            depths = (depth // 3, depth // 3 + 1, depth - 2 * (depth // 3) - 1)
        if uvs is None:
            uvs = tuple(('fine', 'mid', 'coarse')[i % 3] for i in range(len(shapes)))
        for i, (shape, uv_name) in enumerate(zip(shapes, uvs)):
            index = i * 3
            uv = UVS[uv_name] if origin is None else origin * 3
            write(polygons + 44 * i, words(17, *(index + j + index_offset for j in range(3)),
                                           *uv, 0x34 + i))
            for j, ((x, y), z) in enumerate(zip(SHAPES[shape], depths)):
                write(VERTICES + 12 * (index + j), words(x, y, z))
        if fault != 'next-opcode':
            write(polygons + 44 * len(shapes), words(terminal, 0, 1, 2))

        self.trace = []
        faults = harness.execute_reusable(engine, self.entry)
        if not faults:
            assert engine.reg_read(UC_X86_REG_EIP) == STOP and engine.reg_read(UC_X86_REG_ESP) == STACK + 4
            assert read_word(engine, STACK) == STOP and not engine.reg_read(UC_X86_REG_EFLAGS) & 0x400
            assert tuple(engine.reg_read(r) for r in harness.PRESERVED) == harness.VALUES
        if self.entry == ENTRY:
            if alias == 'cursor':
                # Opcode 22 overwrites the cursor itself before the live reload.
                assert faults and faults[0][1:] == (22 + 8, 4)
            elif fault:
                assert faults and faults[0][1] >= GUARD
            else:
                assert not faults
            if origin and not fault:
                u, v = (n >> 14 for n in origin)
                base = read_word(engine, mip + u * 16)
                assert read_word(engine, PACKETS) == 22
                assert read_word(engine, PACKETS + 32) == (base + ((0x34 + (v << 14)) << 2)) & 0xffffffff
            if equal:
                assert read_word(engine, PACKETS) == 17
                assert read_word(engine, PACKETS + 32) == texture_bases[0] + 0x34
        final = dict(faults=faults, image=self.image.hexdigest(engine), arena=self.arena.hexdigest(engine),
                     globals={name: read_word(engine, address) for name, address in VARS.items()},
                     packets=bytes(engine.mem_read(PACKETS, 36 * 4)).hex())
        return dict(final=final, accesses=self.trace)


class Oracle:
    def __init__(self):
        self.target, raw = load_target(ROOT)
        reference = pefile.PE(data=raw, fast_load=True)
        assert reference.OPTIONAL_HEADER.ImageBase == BASE
        self.image = reference.get_memory_mapped_image().ljust(reference.OPTIONAL_HEADER.SizeOfImage, b'\0')
        assert digest(reference.get_data(ENTRY - BASE, 1352)) == BODY_HASH
        assert digest(reference.get_data(ORIGINAL_CALLER, 239)) == ORIGINAL_SHA
        assert digest(reference.get_data(0x4b480, 213)) == SELECTOR_HASH
        assert reference.get_data(0x4b4c5, 10) == bytes.fromhex('c70524c9490060dc4400')
        symbols = json.loads((ROOT / 'decomp/matching.json').read_bytes())['global_symbols']
        assert all(symbols[name]['va'] == address for name, address in DATA.items())

    def compare(self, variants):
        original = Machine(self.image, None)
        machines = {name: Machine(self.image, body) for name, body in variants.items()}
        results = []
        for name, inputs in cases():
            reference = original.observe(**inputs)
            outcomes = {k: machine.observe(**inputs) for k, machine in machines.items()}
            results.append(dict(row(name, reference, outcomes), inputs=inputs))
        return results


def check_native(image, map_path, function, caller_obj, caller_symbol, symbol, calls, data, runtime):
    assert caller_symbol == CALLER and symbol == SYMBOL and not calls and not runtime
    names = game_map(map_path.read_text())
    linked = pefile.PE(str(image), fast_load=True)
    base, address = linked.OPTIONAL_HEADER.ImageBase, names[symbol]['address']
    assert names[symbol]['owner'].lower() == 'lisa3d.obj'
    body = bind_body(function, address, {}, {n: names[n]['address'] for n in data})
    assert linked.get_data(address - base, len(body)) == body
    _, original = load_target(ROOT)
    reference = pefile.PE(data=original, fast_load=True)
    assert digest(reference.get_data(0x4b480, 213)) == SELECTOR_HASH
    assert reference.get_data(0x4b4c5, 10) == bytes.fromhex('c70524c9490060dc4400')
    selector = Coff(caller_obj).function(SELECTOR)
    selector_address = names[SELECTOR]['address']
    selector_data = {n: names[n]['address'] for _, n, kind in selector[1] if kind == 6}
    assert symbol in selector_data and '_g_lisaScenePolygonDispatch' in selector_data
    selector_body = bind_body(selector, selector_address, {}, selector_data)
    assert linked.get_data(selector_address - base, len(selector_body)) == selector_body
    result = check(ROOT, reference, linked, names, caller_obj)
    return dict(leaf_rva=address - base, leaf_body_sha256=digest(body),
                selector_rva=selector_address - base, selector_body_sha256=digest(selector_body),
                retail_selector_store_rva=0x4b4c5, **result)


if __name__ == '__main__':
    # Publish the packet-loop symbol in the native owner exactly as the production linker does.
    with patch.object(harness, 'rename_imports', lambda raw: rename_imports(bind_packet_loop(raw))):
        harness.run_contract_v2(
            'lisa-adaptive-batch-v1', OWNER, OWNER, CALLER, Path(__file__).with_name('caller.c'), Oracle(),
            {'negative': ('mip_index = ((int32_t)((uint32_t)screen_area << 4) <= uv_area) ? -2 : -3;',
                          '<= uv_area', '< uv_area')},
            emulated_entry=CANDIDATE, data_targets=DATA, check_linked_hook=check_native)
