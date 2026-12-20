"""Check default slot 21, including ordered shared accesses and depth conversions."""
import json
from pathlib import Path
import struct
import sys
from unittest.mock import patch

import pefile
from unicorn import UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE, UC_PROT_ALL
from unicorn.x86_const import UC_X86_REG_EFLAGS, UC_X86_REG_EIP, UC_X86_REG_ESP

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

import port_harness_v2 as harness
from font_scan.contract import FTOL, locked_conversion
from lisa_command_tables import bind_packet_loop
from lisa_mip_batch import oracle as expanded
from lisa_mip_batch.oracle import (BUCKETS, CURSOR, GUARD, MIP, OBJECT, PACKETS, POLYGONS, RAM,
                                   SELECTOR_HASH, SHAPES, SIZE, UVS, VERTICES)
from lisa_visible_submeshes.dispatch import CALLER, ORIGINAL_CALLER, ORIGINAL_SHA, check
from matching_core import Coff
from port_leaf_contract import bind_body
from table_init.contract import BASE, CANDIDATE, STACK, STOP, digest, read_word, row, words
from vendor_runtime import game_map, rename_imports
from windows_tracking import load_target

OWNER = 'decomp/src/lisa3d.c'
SYMBOL = '_Lisa_EmitDefaultExtendedTexturedBatch'
SELECTOR = '_Lisa_SelectScenePolygonHandlers'
ENTRY = 0x44d550
BODY_HASH = 'fd2cc4443cf1c00896347877fc43624c47155024c3ec17a167adf300cd5312c1'
VARS = {k: v for k, v in expanded.VARS.items() if not k.startswith('MipBatch')}
VARS.update(Camera=0x63c5f0, SceneResetState=0x49c9ac, SceneDepthBlendStep=0x47aea0,
            Op21BatchCachedVertices=0x4cdc3c, Op21BatchSecondVertexWord=0x50dd9c,
            Op21BatchThirdVertexWord=0x4cdc88, Op21BatchBoundScratch=0x4cdc4c,
            Op21BatchFirstVertexWord=0x4cdd10, Op21BatchBoundOrArea=0x50ddcc,
            Op21BatchDepth=0x4cdc44, Op21BatchScreenArea=0x50dd84,
            Op21BatchUvOrSelectedMip=0x50ddac, Op21BatchMaterial=0x4cdc98,
            Op21BatchActivePacket=0x50ddf0, Op21BatchMeanDepth=0x50dd64,
            Op21BatchDepthBlend=0x50dde8, Op21BatchThirdDepth=0x50dd20)
DATA = {'_g_lisa' + name: address for name, address in VARS.items()}
CAMERA = RAM + 0x1000


def cases():
    yield from expanded.cases()
    for reset in (-1, 0, 1, 2):
        for camera in (0, 1):
            yield f'modes-{reset}-{camera}', dict(reset=reset, camera=camera, option=200,
                                                  shapes=('inside',) * 3)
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
    for count in (-1, 0, 1, 2, 3, 4, 5, 0x7fffffff):
        for shape in ('left', 'inside'):
            yield f'continue-{shape}-{count}', dict(count=count, shapes=(shape, 'inside', 'inside'))
    for fault in ('packet', 'mip', 'next-command', 'camera', 'bucket', 'late-object'):
        yield 'perspective-fault-' + fault, dict(fault=fault, option=200, camera=fault != 'late-object')
    for alias in ('vertices', 'polygon', 'material', 'cursor'):
        yield 'perspective-alias-' + alias, dict(alias=alias, option=200, shapes=('inside',))
    for depth in (79, 80, 81, 163, 164, 165, 171, 172, 173, 6079, 6080, 6164, 6172):
        for material in (99, 100, 210):
            yield f'bucket-{depth}-{material}', dict(shapes=('inside',), option=material, depth=depth * 16)


class Machine:
    def __init__(self, image, body):
        arena = b'\xa5' * SIZE
        self.vm = harness.ReusableEmulator(BASE, image, [(RAM, arena, UC_PROT_ALL)])
        harness.add_scoped_code_hooks(self.vm.uc, {FTOL: self.convert})
        self.image = self.vm.track_digest(BASE, image)
        self.arena = self.vm.track_digest(RAM, arena)
        self.entry = ENTRY if body is None else CANDIDATE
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
                texture_bases=(0x12340000, 0x23450000, 0x34560000), alias=None, reset=1, camera=1, control=0x37f):
        self.vm.reset()
        engine, write = self.vm.uc, self.vm.write
        write(STACK, words(STOP))
        engine.reg_write(harness.UC_X86_REG_FPCW, control)
        write(MIP - 20, words(*texture_bases))
        write(CAMERA + 0x58, words(camera))
        vertices = GUARD if fault == 'vertices' else VERTICES
        polygons = GUARD - 44 if fault == 'next-opcode' else POLYGONS
        cursor = GUARD - 8 if fault == 'next-command' else CURSOR
        packet = {'vertices': VERTICES, 'cursor': VARS['SceneCommandCursor'],
                  'material': OBJECT + 30, 'polygon': POLYGONS}.get(alias, GUARD if fault == 'packet' else PACKETS)
        for name, value in {
            'SceneVertices': vertices, 'ScenePolygon': polygons, 'SceneCommandCursor': cursor,
            'SceneActiveObject': GUARD if fault in ('object', 'late-object') else OBJECT,
            'SceneMipBinding': GUARD + 20 if fault == 'mip' else MIP,
            'SceneResetState': reset, 'Camera': GUARD if fault == 'camera' else CAMERA,
            'ScenePolygonsRemaining': len(shapes) + 1 if count is None else count,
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
            uv = UVS[uv_name]
            write(polygons + 44 * i, words(0x8bad0015, *(index + j + index_offset for j in range(3)),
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
        if self.entry == ENTRY:
            if alias == 'cursor':
                assert faults and faults[0][1:] == ((20 if option == 200 else 17) + 8, 4)
            elif fault:
                assert faults and faults[0][1] >= GUARD
            else:
                assert not faults
            if alias == 'material':
                # The packet opcode replaces material 200 before the bucket reread.
                assert read_word(engine, VARS['Op21BatchMaterial']) == 200
                assert read_word(engine, VARS['Op21BatchDepth']) == (depth >> 4) - 80
        final = dict(faults=faults, image=self.image.hexdigest(engine), arena=self.arena.hexdigest(engine),
                     fp_status=None if faults else engine.reg_read(harness.UC_X86_REG_FPSW) & 0x383f,
                     globals={name: read_word(engine, address) for name, address in VARS.items()},
                     packets=bytes(engine.mem_read(PACKETS, 68 * 4)).hex())
        return dict(final=final, accesses=self.trace)


class Oracle:
    def __init__(self):
        self.target, raw = load_target(ROOT)
        reference = pefile.PE(data=raw, fast_load=True)
        assert reference.OPTIONAL_HEADER.ImageBase == BASE
        self.image = reference.get_memory_mapped_image().ljust(reference.OPTIONAL_HEADER.SizeOfImage, b'\0')
        assert digest(reference.get_data(ENTRY - BASE, 1617)) == BODY_HASH
        self.runtime = locked_conversion(ROOT, self.image)
        assert reference.get_data(0x7aea0, 4) == words(0x3b888889)
        assert digest(reference.get_data(ORIGINAL_CALLER, 239)) == ORIGINAL_SHA
        assert digest(reference.get_data(0x4b480, 213)) == SELECTOR_HASH
        assert reference.get_data(0x4b4ed, 10) == bytes.fromhex('c70534c9490050d54400')
        assert reference.get_data(0x4b542, 10) == bytes.fromhex('c70534c9490050d54400')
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
    assert caller_symbol == CALLER and symbol == SYMBOL and calls == {'__ftol': FTOL}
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
    assert reference.get_data(0x4b4ed, 10) == bytes.fromhex('c70534c9490050d54400')
    selector = Coff(caller_obj).function(SELECTOR)
    selector_address = names[SELECTOR]['address']
    selector_data = {n: names[n]['address'] for _, n, kind in selector[1] if kind == 6}
    assert symbol in selector_data and '_g_lisaScenePolygonDispatch' in selector_data
    selector_body = bind_body(selector, selector_address, {}, selector_data)
    assert linked.get_data(selector_address - base, len(selector_body)) == selector_body
    result = check(ROOT, reference, linked, names, caller_obj)
    assert result['retail_slots'][21] == ENTRY and result['linked_slots'][21] == address
    return dict(leaf_rva=address - base, leaf_body_sha256=digest(body),
                selector_rva=selector_address - base, selector_body_sha256=digest(selector_body),
                retail_selector_store_rva=0x4b4ed, ftol_sha256=digest(code), **result)


if __name__ == '__main__':
    # Publish the packet-loop symbol in the native owner exactly as the production linker does.
    with patch.object(harness, 'rename_imports', lambda raw: rename_imports(bind_packet_loop(raw))):
        oracle = Oracle()
        harness.run_contract_v2(
            'lisa-op21-batch-v1', OWNER, OWNER, CALLER, Path(__file__).with_name('caller.c'), oracle,
            {'negative': ('use_perspective = depth <= 720', '<= 720', '< 720')},
            emulated_entry=CANDIDATE, targets={'__ftol': FTOL}, runtime=oracle.runtime,
            data_targets=DATA, check_linked_hook=check_native)
