"""Compare each reset perspective handler at retail addresses, including external read order."""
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
from font_scan.contract import FTOL, locked_conversion
from lisa_adaptive_batch.run import MIP, UVS, cases as adaptive_cases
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
SELECTOR = '_Lisa_SelectScenePolygonHandlers'
# Entry, extent, body digest, and the selector instruction that replaces this slot.
LEAVES = {
    17: (0x44e1b0, 1869, '92a30fb0e0d93b6a0383ca1f43f998d4568cedf036be1f96b6c64d45c378c0f7', 0x4b4df),
    21: (0x44e900, 1902, 'efcbb60b78b5d46339be4a57b2ed9fa8ddc57944d3b9f857d70a7cfddcbfa767', 0x4b500),
}
VARS = {k: v for k, v in expanded.VARS.items() if not k.startswith('MipBatch')}
VARS.update(SceneResetState=0x49c9ac, SceneDepthBlendStep=0x47aea0)
SCRATCH = {
    'CachedVertices': (0x4cdbec, 0x4cdbcc), 'SecondVertexWord': (0x4cdbb4, 0x4cdce0),
    'ThirdVertexWord': (0x50de00, 0x50ddc4), 'BoundScratch': (0x4cdc54, 0x4cdc9c),
    'FirstVertexWord': (0x50dd7c, 0x4cdc50), 'BoundOrArea': (0x50ddd8, 0x4cdbac),
    'Depth': (0x50dd58, 0x50ddb8), 'ScreenArea': (0x50dd50, 0x4cdc58),
    'UvOrSelectedMip': (0x4cdba8, 0x4cdc38), 'Material': (0x50dd74, 0x4cdcdc),
    'ActivePacket': (0x50ddc0, 0x50ddf4), 'MeanDepth': (0x4cdbd0, 0x50dd54),
    'DepthBlend': (0x50dd44, 0x50dd98), 'ThirdDepth': (0x4cdc90, 0x4cdbf0),
    'QuantizedU': (0x50dd38, 0x50dd60), 'QuantizedV': (0x50ddec, 0x4cdbdc),
}


def cases():
    yield from adaptive_cases()
    for reset in (-1, 0, 1, 2):
        yield f'reset-{reset}', dict(reset=reset, option=200, shapes=('inside',) * 4,
                                      uvs=('fine', 'mid', 'coarse', 'equal'))
    for u in (-2147483648, -16385, -16384, -1, 0, 16383, 16384, 2147483647):
        for v in (-2147483648, -1, 16384, 2147483647):
            yield f'tiled-{u}-{v}', dict(shapes=('inside',), option=200, origin=(u, v))
    yield 'perspective-matching-descriptors', dict(shapes=('inside',), option=200, equal=True)
    yield 'perspective-table-fault', dict(shapes=('inside',), option=200, fault='table', origin=(16384, 0))
    for material in (-32768, 99, 100, 199, 200, 201, 210, 299, 300, 301, 302, 303, 32767):
        for depth in (480, 481, 600, 719, 720, 721):
            total = 16 * depth + 15
            yield f'material-{material}-{depth}', dict(shapes=('inside',), option=material,
                                                       depths=(-121, 9876, total - 9755))
    for depth in range(481, 721):
        # Large signed products expose precision lost by spilling before FTOL.
        yield f'blend-step-{depth}', dict(shapes=('inside',), option=300,
            depths=(0x7ff00001, -0x7fe00000, depth * 16 - 0x100001))
    for control in (0x27f, 0x37f, 0x77f, 0xb7f, 0xf7f):
        for depth in (481, 599, 719, 720):
            yield f'blend-{control}-{depth}', dict(control=control, option=99, shapes=('inside',),
                depths=(0x80000000, 0x7fffffff, depth * 16 + 1))
    for count in (-2147483648, -1, 0, 1, 2, 3, 4, 5, 0x7fffffff):
        for shape in ('left', 'inside'):
            yield f'continue-{shape}-{count}', dict(count=count, shapes=(shape, 'inside', 'inside'))
            yield f'stop-on-21-{shape}-{count}', dict(count=count, shapes=(shape,), terminal=0x8bad0015)
    for fault in ('packet', 'mip', 'next-command', 'object', 'bucket'):
        yield 'perspective-fault-' + fault, dict(fault=fault, option=200)
    for alias in ('vertices', 'polygon', 'material', 'cursor'):
        yield 'perspective-alias-' + alias, dict(alias=alias, option=200, shapes=('inside',))
    for depth in (79, 80, 81, 163, 164, 165, 171, 172, 173, 6079, 6080, 6164, 6172):
        for material in (99, 100, 210):
            yield f'bucket-{depth}-{material}', dict(shapes=('inside',), option=material, depth=depth * 16)


class Machine:
    def __init__(self, oracle, body):
        self.oracle = oracle
        image = oracle.image
        arena = b'\xa5' * SIZE
        table = b'\x39' * 0x400000
        self.vm = harness.ReusableEmulator(BASE, image, [
            (RAM, arena, UC_PROT_ALL), (MIP - len(table) // 2, table, UC_PROT_READ)], candidate_size=8192)
        harness.add_scoped_code_hooks(self.vm.uc, {FTOL: self.convert})
        self.image = self.vm.track_digest(BASE, image)
        self.arena = self.vm.track_digest(RAM, arena)
        self.entry = oracle.entry if body is None else CANDIDATE
        if body is not None:
            assert len(body) <= self.vm.candidate_size
            self.vm.uc.mem_write(CANDIDATE, body)
        self.vm.uc.hook_add(UC_HOOK_MEM_READ, self.access, 'r')
        self.vm.uc.hook_add(UC_HOOK_MEM_WRITE, self.access, 'w')

    def convert(self, *args):
        self.trace.append(('ftol',))

    def access(self, engine, kind, address, width, value, op):
        if address & ~4095 != STACK & ~4095:
            if op == 'r':
                value = int.from_bytes(engine.mem_read(address, width), 'little')
            self.trace.append((op, address, width, value & ((1 << (8 * width)) - 1)))

    def observe(self, *, shapes=('inside', 'left', 'inside'), uvs=None, option=210, depth=7712,
                depths=None, mask=0, count=None, terminal=3, fault=None, index_offset=0,
                texture_bases=(0x12340000, 0x23450000, 0x34560000), alias=None, reset=1, control=0x37f,
                origin=None, equal=False):
        self.vm.reset()
        engine, write = self.vm.uc, self.vm.write
        write(STACK, words(STOP))
        engine.reg_write(harness.UC_X86_REG_FPCW, control)
        mip = GUARD - 16 if fault == 'table' else MIP
        write(mip - 20, words(*texture_bases, 0x45670000, 0, texture_bases[0] if equal else 0xfffffff0))
        vertices = GUARD if fault == 'vertices' else VERTICES
        polygons = GUARD - 44 if fault == 'next-opcode' else POLYGONS
        cursor = GUARD - 8 if fault == 'next-command' else CURSOR
        packet = {'vertices': VERTICES, 'cursor': VARS['SceneCommandCursor'],
                  'material': OBJECT + 30, 'polygon': POLYGONS}.get(alias, GUARD if fault == 'packet' else PACKETS)
        for name, value in {
            'SceneVertices': vertices, 'ScenePolygon': polygons, 'SceneCommandCursor': cursor,
            'SceneActiveObject': GUARD if fault == 'object' else OBJECT,
            'SceneMipBinding': GUARD + 20 if fault == 'mip' else mip,
            'SceneResetState': reset,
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
            opcode = 17 if i else self.oracle.slot
            write(polygons + 44 * i, words(0x8bad0000 | opcode, *(index + j + index_offset for j in range(3)),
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
            assert engine.reg_read(harness.UC_X86_REG_FPCW) == control
            assert engine.reg_read(harness.UC_X86_REG_FPTAG) == 0xffff
            assert not engine.reg_read(harness.UC_X86_REG_FPSW) & 0x3800
        if self.entry == self.oracle.entry:
            if alias == 'cursor':
                assert faults and faults[0][1:] == ((20 if option == 200 else 22) + 8, 4)
            elif fault:
                assert faults and faults[0][1] >= GUARD
            else:
                assert not faults
            if alias == 'material':
                assert read_word(engine, self.oracle.scratch['Material']) == 200
                bias = 80 if self.oracle.slot == 21 else 0
                assert read_word(engine, self.oracle.scratch['Depth']) == (depth >> 4) - 92 - bias
            if origin and not fault:
                u, v = (n >> 14 for n in origin)
                base = read_word(engine, mip + u * 16)
                assert read_word(engine, PACKETS) == (20 if option == 200 else 22)
                field = PACKETS + (4 if option == 200 else 32)
                assert read_word(engine, field) == (base + ((0x34 + (v << 14)) << 2)) & 0xffffffff
                if option == 200:
                    assert engine.mem_read(PACKETS + 44, 24) == words(*((n & 0x3fff) << 2 for n in origin * 3))
            if equal:
                assert read_word(engine, PACKETS) == (20 if option == 200 else 17)
            if terminal == 0x8bad0015:
                assert read_word(engine, VARS['ScenePolygon']) == POLYGONS + 44
        final = dict(faults=faults, image=self.image.hexdigest(engine), arena=self.arena.hexdigest(engine),
                     fp_status=None if faults else engine.reg_read(harness.UC_X86_REG_FPSW) & 0x383f,
                     globals={name: read_word(engine, address) for name, address in (VARS | self.oracle.scratch).items()},
                     packets=bytes(engine.mem_read(PACKETS, 68 * 4)).hex())
        return dict(final=final, accesses=self.trace)


class Oracle:
    def __init__(self, slot):
        self.slot = slot
        self.entry, length, sha, self.store = LEAVES[slot]
        self.scratch = {k: pair[slot == 21] for k, pair in SCRATCH.items()}
        prefix = 'AdaptivePerspective21' if slot == 21 else 'AdaptivePerspective'
        variables = VARS | {prefix + k: va for k, va in self.scratch.items()}
        self.data = {'_g_lisa' + name: va for name, va in variables.items()}
        self.target, raw = load_target(ROOT)
        reference = pefile.PE(data=raw, fast_load=True)
        assert reference.OPTIONAL_HEADER.ImageBase == BASE
        self.image = reference.get_memory_mapped_image().ljust(reference.OPTIONAL_HEADER.SizeOfImage, b'\0')
        assert digest(reference.get_data(self.entry - BASE, length)) == sha
        self.runtime = locked_conversion(ROOT, self.image)
        assert reference.get_data(0x7aea0, 4) == words(0x3b888889)
        assert digest(reference.get_data(ORIGINAL_CALLER, 239)) == ORIGINAL_SHA
        assert digest(reference.get_data(0x4b480, 213)) == SELECTOR_HASH
        assert reference.get_data(self.store, 10) == b'\xc7\x05' + words(0x49c8e0 + slot * 4, self.entry)
        symbols = json.loads((ROOT / 'decomp/matching.json').read_bytes())['global_symbols']
        assert all(symbols[name]['va'] == address for name, address in self.data.items())

    def compare(self, variants):
        original = Machine(self, None)
        machines = {name: Machine(self, body) for name, body in variants.items()}
        results = []
        for name, inputs in cases():
            reference = original.observe(**inputs)
            outcomes = {k: machine.observe(**inputs) for k, machine in machines.items()}
            results.append(dict(row(name, reference, outcomes), inputs=inputs))
        return results


def check_native(oracle, image, map_path, function, caller_obj, caller_symbol, symbol, calls, data, runtime):
    expected_symbol = {
        0x44e1b0: '_Lisa_EmitAdaptivePerspectiveBatch',
        0x44e900: '_Lisa_EmitAdaptiveExtendedPerspectiveBatch',
    }[oracle.entry]
    assert caller_symbol == CALLER and symbol == expected_symbol and calls == {'__ftol': FTOL}
    names = game_map(map_path.read_text())
    linked = pefile.PE(str(image), fast_load=True)
    base, address = linked.OPTIONAL_HEADER.ImageBase, names[symbol]['address']
    assert names[symbol]['owner'].lower() == 'lisa3d.obj'
    member, code = runtime['__ftol']
    conversion = names['__ftol']
    assert conversion['owner'].lower() == 'libc:' + member
    assert linked.get_data(conversion['address'] - base, len(code)) == code
    assert linked.get_data(names['_g_lisaSceneDepthBlendStep']['address'] - base, 4) == words(0x3b888889)
    assert sum(n == '__ftol' for _, n, _ in function[1]) == 3
    body = bind_body(function, address, {'__ftol': conversion['address']}, {n: names[n]['address'] for n in data})
    assert linked.get_data(address - base, len(body)) == body
    _, original = load_target(ROOT)
    reference = pefile.PE(data=original, fast_load=True)
    assert digest(reference.get_data(0x4b480, 213)) == SELECTOR_HASH
    selector = Coff(caller_obj).function(SELECTOR)
    selector_address = names[SELECTOR]['address']
    selector_data = {n: names[n]['address'] for _, n, kind in selector[1] if kind == 6}
    assert symbol in selector_data and '_g_lisaScenePolygonDispatch' in selector_data
    selector_body = bind_body(selector, selector_address, {}, selector_data)
    assert linked.get_data(selector_address - base, len(selector_body)) == selector_body
    result = check(ROOT, reference, linked, names, caller_obj)
    return dict(leaf_rva=address - base, leaf_body_sha256=digest(body),
                selector_rva=selector_address - base, selector_body_sha256=digest(selector_body),
                retail_selector_store_rva=oracle.store, ftol_sha256=digest(code), **result)


def run(slot):
    from functools import partial
    oracle = Oracle(slot)
    mutation = (('use_perspective = depth <= 720', '<= 720', '< 720') if slot == 17 else
                ('depth = LISA_SCENE_SUB(depth, 80)', '80', '81'))
    with patch.object(harness, 'rename_imports', lambda raw: rename_imports(bind_packet_loop(raw))):
        harness.run_contract_v2(
            f'lisa-adaptive-{slot}-v1', OWNER, OWNER, CALLER, Path(__file__).with_name(f'caller{slot}.c'),
            oracle, {'negative': mutation}, emulated_entry=CANDIDATE, targets={'__ftol': FTOL},
            runtime=oracle.runtime, data_targets=oracle.data, check_linked_hook=partial(check_native, oracle))
