"""Differential contract for Lisa_DrawShadedTriangleRows (0x535ab)."""
import hashlib
from pathlib import Path
import struct
import sys

import pefile

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from unittest.mock import patch
from unicorn import UC_PROT_ALL
from unicorn.x86_const import UC_X86_REG_EFLAGS, UC_X86_REG_ESI, UC_X86_REG_ESP, UC_X86_REG_FPTAG
from integer_edges.run import linked_body
from lisa_command_tables import bind_packet_loop
import port_harness_v2 as harness
from port_harness_v2 import ReusableEmulator, execute_reusable
from table_init.contract import BASE, CANDIDATE, PRESERVED, STACK, STOP, VALUES, row, words
from vendor_runtime import rename_imports
from windows_tracking import load_target

ENTRY = 0x4535ab
EXTENT = 485

PACKET_VA = 0x4b3ce8
WORK_VA = 0x4b3d20
ROWS_VA = 0x4b3d8c
FRAME_VA = 0x49c9f0
LOOKUP_VA = 0x49c9f8
CLIP_VA = 0x49c9fc
WIDTH_VA = 0x49ca3c

HEAP = 0x1000000
RAM_SIZE = 0x40000
FB_OFF = 0x10000
LOOKUP_OFF = 0x20000
END = HEAP + RAM_SIZE

DATA = {
    '_g_lisaRasterCommandClip': CLIP_VA,
    '_g_lisaRasterCommandFrame': FRAME_VA,
    '_g_lisaRasterCommandLookup': LOOKUP_VA,
    '_g_lisaRasterizerWidth': WIDTH_VA,
    '_g_lisaShadedTriangleRows': ROWS_VA,
    '_g_lisaShadedTriangleWork': WORK_VA,
}

CASES = [
    ('unclipped-multi-row', dict(
        top_y=2, rows=5, left=4, right=12, lstep=0x00010000, rstep=0x00020000,
        lshade=0x1000, rshade=0x9000, lshstep=0x0300, rshstep=0x0400, color=3)),
    ('top-clip-partial', dict(
        top_y=-2, rows=6, left=2, right=10, lstep=0x00018000, rstep=0x00028000,
        lshade=0x2000, rshade=0x8000, lshstep=0x0500, rshstep=-0x0200, color=5,
        clip=(0, 1, 31, 15))),
    ('top-clip-all', dict(
        top_y=-5, rows=3, left=2, right=10, lstep=0x10000, rstep=0x10000,
        lshade=0x1000, rshade=0x2000, lshstep=0x100, rshstep=0x100, color=1,
        clip=(0, 0, 31, 15))),
    ('bottom-clip-partial', dict(
        top_y=12, rows=6, left=5, right=14, lstep=-0x00008000, rstep=0x00010000,
        lshade=0x1000, rshade=0xa000, lshstep=0x0100, rshstep=-0x0400, color=7,
        clip=(0, 0, 31, 15))),
    ('bottom-clip-all', dict(
        top_y=20, rows=4, left=5, right=14, lstep=0, rstep=0,
        lshade=0x1000, rshade=0x2000, lshstep=0, rshstep=0, color=2,
        clip=(0, 0, 31, 15))),
    ('left-clip-partial-and-skip', dict(
        top_y=2, rows=5, left=-4, right=3, lstep=0x00020000, rstep=0x00008000,
        lshade=0x0500, rshade=0x7500, lshstep=0x0200, rshstep=0x0300, color=11,
        clip=(2, 0, 20, 15))),
    ('right-clip-partial-and-skip', dict(
        top_y=2, rows=5, left=14, right=22, lstep=-0x00020000, rstep=-0x00010000,
        lshade=0x0800, rshade=0x9800, lshstep=0x0400, rshstep=-0x0100, color=19,
        clip=(0, 0, 16, 15))),
    ('zero-width-stale-step', dict(
        top_y=3, rows=3, left=8, right=12, lstep=0x00040000, rstep=0,
        lshade=0x1000, rshade=0x5000, lshstep=0x0800, rshstep=-0x0400, color=9,
        stale_step=0x00000777)),
    ('negative-delta-pitch-64', dict(
        top_y=1, rows=4, left=20, right=26, lstep=-0x00030000, rstep=-0x00020000,
        lshade=0x3000, rshade=0xc000, lshstep=0x0600, rshstep=0x0200, color=25,
        pitch=64, clip=(0, 0, 63, 15))),
    ('unaligned-lookup-and-carry', dict(
        top_y=1, rows=4, left=3, right=19, lstep=0x00008000, rstep=0x00014000,
        lshade=0xf000ffff, rshade=0x12345678, lshstep=0x00112233, rshstep=0xffeebb99,
        color=0x82, lookup_bias=0x37, clip=(0, 0, 31, 15))),
]


class ShadedRowsOracle:
    def __init__(self):
        self.target, raw = load_target(ROOT)
        pe = pefile.PE(data=raw)
        assert pe.OPTIONAL_HEADER.ImageBase == BASE
        self.image = pe.get_memory_mapped_image()
        self.data = dict(DATA)
        self.calls = {}
        self.lookup_seed = bytes(((i * 37) ^ (i >> 5) ^ 0xa7) & 0xff for i in range(65536 + 256))

    def engine(self, code):
        vm = ReusableEmulator(BASE, self.image, [(HEAP, bytes(RAM_SIZE), UC_PROT_ALL)],
                              candidate_size=0x4000)
        if code:
            vm.uc.mem_write(CANDIDATE, code)
        return vm

    def observe(self, vm, original, top_y, rows, left, right, lstep, rstep,
                lshade, rshade, lshstep, rshstep, color,
                pitch=32, clip=(0, 0, 31, 15), lookup_bias=0, stale_step=0x12345678):
        vm.reset()
        uc = vm.uc
        vm.write(HEAP, b'\x00' * RAM_SIZE)
        vm.write(HEAP + FB_OFF, b'\xaa' * (64 * 32))
        vm.write(HEAP + LOOKUP_OFF, self.lookup_seed)

        # Seed rows with deterministic nonzero sentinel to detect stale shade_step preservation.
        row_seed = struct.pack('<4I', 0xdead0001, 0xdead0002, 0xdead0003, stale_step & 0xffffffff) * 64
        vm.write(ROWS_VA, row_seed)

        # Packet @ 0x4b3ce8: 56 bytes, color_index_word at +52.
        pkt = bytearray(56)
        struct.pack_into('<I', pkt, 52, color & 0xffffffff)
        vm.write(PACKET_VA, bytes(pkt))

        # LisaRasterShadedTriangleWork @ 0x4b3d20 (108 bytes).
        work = bytearray(108)
        struct.pack_into('<I', work, 0x38, lstep & 0xffffffff)     # left_step
        struct.pack_into('<I', work, 0x3c, rstep & 0xffffffff)     # right_step
        struct.pack_into('<I', work, 0x40, lshstep & 0xffffffff)   # left_shade_step
        struct.pack_into('<I', work, 0x44, rshstep & 0xffffffff)   # right_shade_step
        struct.pack_into('<I', work, 0x4c, rows & 0xffffffff)      # rows_remaining
        struct.pack_into('<HI', work, 0x50, 0, left & 0xffffffff)  # left (fraction=0, int=left, ext=0xbeef pre-seed)
        struct.pack_into('<HI', work, 0x56, 0, right & 0xffffffff) # right
        struct.pack_into('<I', work, 0x5c, lshade & 0xffffffff)    # left_shade
        struct.pack_into('<I', work, 0x60, rshade & 0xffffffff)    # right_shade
        struct.pack_into('<I', work, 0x64, top_y & 0xffffffff)     # top_y
        # Dirty extension bytes to verify the function clears them.
        struct.pack_into('<H', work, 0x54, 0xbeef)
        struct.pack_into('<H', work, 0x5a, 0xcafe)
        vm.write(WORK_VA, bytes(work))

        vm.write(FRAME_VA, struct.pack('<I', HEAP + FB_OFF))
        vm.write(LOOKUP_VA, struct.pack('<I', HEAP + LOOKUP_OFF + lookup_bias))
        vm.write(WIDTH_VA, struct.pack('<I', pitch))
        vm.write(CLIP_VA, struct.pack('<4i', *clip))

        sp = STACK
        uc.reg_write(UC_X86_REG_EFLAGS, 0x202)
        uc.reg_write(UC_X86_REG_FPTAG, 0xffff)
        for reg, value in zip(PRESERVED, VALUES):
            uc.reg_write(reg, value)
        if original:
            vm.write(sp, words(STOP))
            uc.reg_write(UC_X86_REG_ESP, sp)
            uc.reg_write(UC_X86_REG_ESI, PACKET_VA)
            execute_reusable(uc, ENTRY, STOP)
            assert uc.reg_read(UC_X86_REG_ESP) == sp + 4
        else:
            vm.write(sp, words(STOP, PACKET_VA))
            uc.reg_write(UC_X86_REG_ESP, sp)
            execute_reusable(uc, CANDIDATE, STOP)
            assert uc.reg_read(UC_X86_REG_ESP) == sp + 4
            assert tuple(uc.reg_read(reg) for reg in PRESERVED) == VALUES
        assert not uc.reg_read(UC_X86_REG_EFLAGS) & 0x400
        assert uc.reg_read(UC_X86_REG_FPTAG) == 0xffff

        return dict(
            final=dict(
                fb=hashlib.sha256(bytes(uc.mem_read(HEAP + FB_OFF, 64 * 32))).hexdigest(),
                work=bytes(uc.mem_read(WORK_VA, 108)).hex(),
                rows=hashlib.sha256(bytes(uc.mem_read(ROWS_VA, 64 * 16))).hexdigest(),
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
    oracle = ShadedRowsOracle()
    owner = 'decomp/src/lisa3d.c'
    with patch.object(harness, 'rename_imports', lambda raw: rename_imports(bind_packet_loop(raw))):
        harness.run_contract_v2(
            'lisa-shaded-rows-v1', owner, owner, '_Lisa_DrawShadedTriangleRows',
            Path(__file__).with_name('caller.c'), oracle,
            {'negative': (
                '        row->right_shade = live_eax;',
                'live_eax;',
                '(live_eax + 256u);',
            )},
            emulated_entry=CANDIDATE, data_targets=oracle.data,
            targets=oracle.calls, check_linked_hook=linked_body,
        )
