"""Differential contract for Lisa_DrawRasterShadedTriangle (0x52ecb)."""
import hashlib
import json
from pathlib import Path
import struct
import sys

import pefile

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from unittest.mock import patch
from unicorn import UC_PROT_ALL
from unicorn.x86_const import UC_X86_REG_EDI, UC_X86_REG_EFLAGS, UC_X86_REG_ESI, UC_X86_REG_ESP, UC_X86_REG_FPTAG
from integer_edges.run import linked_body
from lisa_command_tables import bind_packet_loop
from matching_core import Coff
import port_harness_v2 as harness
from port_harness_v2 import ReusableEmulator, execute_reusable
from port_leaf_contract import bind_body
from table_init.contract import BASE, CANDIDATE, PRESERVED, STACK, STOP, VALUES, row, words
from vendor_runtime import rename_imports
from windows_tracking import load_target

ENTRY = 0x452ecb
EXTENT = 1760

PACKET_VA = 0x4b3ce8
WORK_VA = 0x4b3d20
ROWS_VA = 0x4b3d8c
FRAME_VA = 0x49c9f0
LOOKUP_VA = 0x49c9f8
CLIP_VA = 0x49c9fc
WIDTH_VA = 0x49ca3c
RECIP_VA = 0x49d3a8
RECIP_ADDR_B_VA = 0x4b630c

HEAP = 0x1000000
RAM_SIZE = 0x40000
PKT_OFF = 0x1000
FB_OFF = 0x10000
LOOKUP_OFF = 0x20000
CHILD_CODE_BASE = 0x760000

DATA = {
    '_g_lisaReciprocalTableAddressB': RECIP_ADDR_B_VA,
    '_g_lisaShadedTrianglePacket': PACKET_VA,
    '_g_lisaShadedTriangleWork': WORK_VA,
}

CASES = [
    ('long-left-general', dict(
        verts=[(10, 4, 0x1000), (28, 12, 0x7000), (16, 26, 0xd000)], color=3)),
    ('long-right-general', dict(
        verts=[(20, 4, 0x2000), (6, 14, 0x9000), (24, 28, 0x4000)], color=7)),
    ('permuted-vertices-a', dict(
        verts=[(16, 26, 0xd000), (10, 4, 0x1000), (28, 12, 0x7000)], color=5)),
    ('permuted-vertices-b', dict(
        verts=[(28, 12, 0x7000), (16, 26, 0xd000), (10, 4, 0x1000)], color=11)),
    ('flat-top', dict(
        verts=[(6, 5, 0x1000), (26, 5, 0x9000), (18, 22, 0xe000)], color=9)),
    ('flat-bottom', dict(
        verts=[(15, 5, 0x2000), (5, 22, 0x6000), (25, 22, 0xc000)], color=13)),
    ('all-flat', dict(
        verts=[(24, 10, 0xc000), (6, 10, 0x2000), (14, 10, 0x7000)], color=15)),
    ('height-over-15000', dict(
        verts=[(10, -8000, 0x1000), (20, 0, 0x2000), (15, 8000, 0x3000)], color=1)),
    ('clipped-all-edges', dict(
        verts=[(-6, -4, 0x1000), (42, 12, 0x8000), (14, 38, 0xf000)], color=21,
        clip=(4, 3, 28, 22))),
    ('coord-clamp-extreme', dict(
        verts=[(-20000, -20000, 0x1000), (20000, -19990, 0x5000), (0, -19980, 0x9000)], color=4)),
]


class ShadedTriangleOracle:
    def __init__(self, prod_link_path=None):
        self.target, raw = load_target(ROOT)
        pe = pefile.PE(data=raw)
        assert pe.OPTIONAL_HEADER.ImageBase == BASE
        self.image = pe.get_memory_mapped_image()
        self.data = dict(DATA)
        self.lookup_seed = bytes(((i * 37) ^ (i >> 5) ^ 0xa7) & 0xff for i in range(65536))
        self.recip_seed = struct.pack('<1024I', 0, *((0x10000 // i) for i in range(1, 1024)))

        link_path = prod_link_path
        if link_path is None:
            for i, a in enumerate(sys.argv):
                if a == '--production-link' and i + 1 < len(sys.argv):
                    link_path = Path(sys.argv[i + 1])
        assert link_path is not None, 'Pass --production-link'
        link = json.loads(Path(link_path).read_bytes())
        obj_path = Path(link_path).parent / 'lisa3d.obj'
        if not obj_path.exists() and 'manifest' in link:
            mf = json.loads(Path(link['manifest']).read_bytes())
            obj_path = ROOT / mf['objects']['decomp/src/lisa3d.c']['object']
        assert obj_path.exists(), f'Could not locate lisa3d.obj from {link_path}'
        owner = Coff(obj_path.read_bytes())

        code, refs = owner.function('_Lisa_DrawShadedTriangleRows')
        self.child = (code, refs)
        self.calls = {'_Lisa_DrawShadedTriangleRows': CHILD_CODE_BASE}
        self.child_globals = {
            '_g_lisaRasterCommandClip': CLIP_VA,
            '_g_lisaRasterCommandFrame': FRAME_VA,
            '_g_lisaRasterCommandLookup': LOOKUP_VA,
            '_g_lisaRasterizerWidth': WIDTH_VA,
            '_g_lisaShadedTriangleRows': ROWS_VA,
            '_g_lisaShadedTriangleWork': WORK_VA,
        }

    def engine(self, code):
        regions = [(HEAP, bytes(RAM_SIZE), UC_PROT_ALL)]
        if code:
            regions.append((CHILD_CODE_BASE, bytes(0x4000), UC_PROT_ALL))
        vm = ReusableEmulator(BASE, self.image, regions, candidate_size=0x4000)
        if code:
            vm.uc.mem_write(
                CHILD_CODE_BASE,
                bind_body(self.child, CHILD_CODE_BASE, {}, self.child_globals),
            )
            vm.uc.mem_write(CANDIDATE, code)
        return vm

    def observe(self, vm, original, verts, color, pitch=64, clip=(0, 0, 63, 31)):
        vm.reset()
        uc = vm.uc
        vm.write(HEAP, b'\x00' * RAM_SIZE)
        vm.write(HEAP + FB_OFF, b'\xaa' * (64 * 32))
        vm.write(HEAP + LOOKUP_OFF, self.lookup_seed)
        vm.write(RECIP_VA, self.recip_seed)
        vm.write(RECIP_ADDR_B_VA, struct.pack('<I', RECIP_VA >> 2))
        vm.write(FRAME_VA, struct.pack('<I', HEAP + FB_OFF))
        vm.write(LOOKUP_VA, struct.pack('<I', HEAP + LOOKUP_OFF))
        vm.write(WIDTH_VA, struct.pack('<I', pitch))
        vm.write(CLIP_VA, struct.pack('<4i', *clip))
        vm.write(PACKET_VA, b'\x00' * 56)
        vm.write(WORK_VA, b'\x00' * 108)
        vm.write(ROWS_VA, b'\x00' * (64 * 16))

        pkt = bytearray(56)
        struct.pack_into('<I', pkt, 0, 16)
        for i, (x, y, s) in enumerate(verts):
            off = 4 + i * 16
            struct.pack_into('<4i', pkt, off, x << 8, y << 8, 0, s)
        struct.pack_into('<I', pkt, 52, color & 0xffffffff)
        vm.write(HEAP + PKT_OFF, bytes(pkt))

        sp = STACK
        uc.reg_write(UC_X86_REG_EFLAGS, 0x202)
        uc.reg_write(UC_X86_REG_FPTAG, 0xffff)
        for reg, value in zip(PRESERVED, VALUES):
            uc.reg_write(reg, value)
        if original:
            uc.reg_write(UC_X86_REG_ESP, sp)
            uc.reg_write(UC_X86_REG_ESI, HEAP + PKT_OFF)
            uc.reg_write(UC_X86_REG_EDI, 0x12345678)
            execute_reusable(uc, ENTRY, 0x44f17d)
            assert uc.reg_read(UC_X86_REG_ESP) == sp
            assert uc.reg_read(UC_X86_REG_EDI) == 0x12345678
        else:
            vm.write(sp, words(STOP, HEAP + PKT_OFF))
            uc.reg_write(UC_X86_REG_ESP, sp)
            execute_reusable(uc, CANDIDATE, STOP)
            assert uc.reg_read(UC_X86_REG_ESP) == sp + 4
            assert tuple(uc.reg_read(reg) for reg in PRESERVED) == VALUES
        assert not uc.reg_read(UC_X86_REG_EFLAGS) & 0x400
        assert uc.reg_read(UC_X86_REG_FPTAG) == 0xffff

        return dict(
            final=dict(
                fb=hashlib.sha256(bytes(uc.mem_read(HEAP + FB_OFF, 64 * 32))).hexdigest(),
                packet=bytes(uc.mem_read(PACKET_VA, 56)).hex(),
                work=bytes(uc.mem_read(WORK_VA, 108)).hex(),
            ),
            accesses=[],
        )

    def compare(self, variants):
        retail = self.engine(None)
        engines = {name: self.engine(code) for name, code in variants.items()}
        cases = []
        for label, args in CASES:
            orig = self.observe(retail, True, **args)
            outcomes = {k: self.observe(vm, False, **args) for k, vm in engines.items()}
            cases.append(row(label, orig, outcomes))
        return cases


if __name__ == '__main__':
    oracle = ShadedTriangleOracle()
    owner = 'decomp/src/lisa3d.c'
    with patch.object(harness, 'rename_imports', lambda raw: rename_imports(bind_packet_loop(raw))):
        harness.run_contract_v2(
            'lisa-shaded-triangle-v1', owner, owner, '_Lisa_DrawRasterShadedTriangle',
            Path(__file__).with_name('caller.c'), oracle,
            {'negative': (
                '    copy->color_index_word = packet->color_index_word;',
                'packet->color_index_word;',
                '(packet->color_index_word ^ 1u);',
            )},
            emulated_entry=CANDIDATE, data_targets=oracle.data,
            targets=oracle.calls, check_linked_hook=linked_body,
        )
