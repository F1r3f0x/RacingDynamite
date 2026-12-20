"""Differential contract for Lisa_DrawPerspectiveTrianglePhases (0x51470)."""
from pathlib import Path
import struct
import sys

import pefile

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from unittest.mock import patch
from unicorn import UC_HOOK_CODE, UC_PROT_ALL
from unicorn.x86_const import UC_X86_REG_EFLAGS, UC_X86_REG_ESP, UC_X86_REG_FPTAG
from integer_edges.run import linked_body
from lisa_command_tables import bind_packet_loop
import port_harness_v2 as harness
from port_harness_v2 import ReusableEmulator, execute_reusable
from table_init.contract import BASE, CANDIDATE, PRESERVED, STACK, STOP, VALUES, row, words
from vendor_runtime import rename_imports
from windows_tracking import load_target

ENTRY = 0x451470
ROWS_STUB = 0x760000
ORIG_ROWS = 0x4537dc

DATA = {
    '_g_lisaPerspectiveClipWork': 0x63b578,
    '_g_lisaPerspectiveEdgeSetup': 0x63b558,
    '_g_lisaPerspectiveGradientWork': 0x4b6390,
    '_g_lisaPerspectiveLongEdgeScale': 0x4b6364,
    '_g_lisaPerspectiveLowerGradients': 0x63b5d4,
    '_g_lisaPerspectiveRowProgress': 0x4b634c,
    '_g_lisaPerspectiveShortEdge': 0x4b6374,
    '_g_lisaPerspectiveShortFraction': 0x4b636c,
    '_g_lisaPerspectiveShortY': 0x4b6368,
    '_g_lisaPerspectiveSortWork': 0x63b580,
    '_g_lisaPerspectiveUpperEdgeScale': 0x4b6370,
    '_g_lisaRasterClipBottomBound': 0x49ca38,
    '_g_lisaRasterClipTopBound': 0x49ca30,
}

CASES = [
    ('both-phases-unclipped', dict(
        v0=(20 << 8, 4 << 8, 4096, 100, 200),
        v1=(60 << 8, 12 << 8, 5000, 500, 300),
        v2=(28 << 8, 22 << 8, 6000, 200, 900),
        upper_rows=8, lower_rows=10, clip_top=0, clip_bot=63 << 8)),
    ('top-clipped-into-upper', dict(
        v0=(20 << 8, 2 << 8, 4096, 100, 200),
        v1=(60 << 8, 12 << 8, 5000, 500, 300),
        v2=(28 << 8, 22 << 8, 6000, 200, 900),
        upper_rows=10, lower_rows=10, clip_top=6 << 8, clip_bot=63 << 8)),
    ('top-clipped-skip-upper', dict(
        v0=(20 << 8, 2 << 8, 4096, 100, 200),
        v1=(60 << 8, 8 << 8, 5000, 500, 300),
        v2=(28 << 8, 22 << 8, 6000, 200, 900),
        upper_rows=6, lower_rows=14, clip_top=12 << 8, clip_bot=63 << 8)),
    ('bottom-clipped-into-lower', dict(
        v0=(20 << 8, 4 << 8, 4096, 100, 200),
        v1=(60 << 8, 12 << 8, 5000, 500, 300),
        v2=(28 << 8, 28 << 8, 6000, 200, 900),
        upper_rows=8, lower_rows=16, clip_top=0, clip_bot=18 << 8)),
    ('bottom-clipped-skip-lower', dict(
        v0=(20 << 8, 4 << 8, 4096, 100, 200),
        v1=(60 << 8, 16 << 8, 5000, 500, 300),
        v2=(28 << 8, 28 << 8, 6000, 200, 900),
        upper_rows=12, lower_rows=12, clip_top=0, clip_bot=10 << 8)),
    ('upper-rows-zero', dict(
        v0=(20 << 8, 4 << 8, 4096, 100, 200),
        v1=(60 << 8, 4 << 8, 5000, 500, 300),
        v2=(28 << 8, 18 << 8, 6000, 200, 900),
        upper_rows=0, lower_rows=14, clip_top=0, clip_bot=63 << 8)),
    ('lower-rows-zero', dict(
        v0=(20 << 8, 4 << 8, 4096, 100, 200),
        v1=(60 << 8, 14 << 8, 5000, 500, 300),
        v2=(28 << 8, 14 << 8, 6000, 200, 900),
        upper_rows=10, lower_rows=0, clip_top=0, clip_bot=63 << 8)),
    ('subpixel-fractional-y', dict(
        v0=(20 << 8, (4 << 8) + 0x55, 4096, 100, 200),
        v1=(60 << 8, (12 << 8) + 0x00, 5000, 500, 300),
        v2=(28 << 8, (22 << 8) + 0xaa, 6000, 200, 900),
        upper_rows=8, lower_rows=10, clip_top=0, clip_bot=63 << 8)),
]


class PerspectivePhasesOracle:
    def __init__(self):
        self.target, raw = load_target(ROOT)
        pe = pefile.PE(data=raw)
        assert pe.OPTIONAL_HEADER.ImageBase == BASE
        self.image = pe.get_memory_mapped_image()
        self.data = dict(DATA)
        self.calls = {'_Lisa_DrawPerspectiveRows': ROWS_STUB}

    def engine(self, code):
        regions = [(ROWS_STUB, bytes(0x1000), UC_PROT_ALL)] if code else []
        vm = ReusableEmulator(BASE, self.image, regions, candidate_size=0x4000)
        if code:
            vm.uc.mem_write(CANDIDATE, code)
        return vm

    def observe(self, vm, original, v0, v1, v2, upper_rows, lower_rows, clip_top, clip_bot):
        vm.reset()
        uc = vm.uc
        hook_va = ORIG_ROWS if original else ROWS_STUB
        uc.mem_write(hook_va, b'\xc3')
        phases = []

        def record_phase(uc_, addr, size, user):
            phases.append(dict(
                clip=bytes(uc_.mem_read(0x63b578, 8)).hex(),
                edge=bytes(uc_.mem_read(0x63b558, 32)).hex(),
                progress=bytes(uc_.mem_read(0x4b634c, 24)).hex(),
                short_y=bytes(uc_.mem_read(0x4b6368, 4)).hex(),
                short_frac=bytes(uc_.mem_read(0x4b636c, 4)).hex(),
                short_edge=bytes(uc_.mem_read(0x4b6374, 20)).hex(),
                grad=bytes(uc_.mem_read(0x4b6390, 52)).hex(),
            ))

        h = uc.hook_add(UC_HOOK_CODE, record_phase, begin=hook_va, end=hook_va)
        try:
            uc.mem_write(0x49ca30, struct.pack('<i', clip_top))
            uc.mem_write(0x49ca38, struct.pack('<i', clip_bot))
            uc.mem_write(0x63b580, struct.pack('<15i', *v0, *v1, *v2))
            upper_dy = v1[1] - v0[1]
            lower_dy = v2[1] - v1[1]
            uc.mem_write(0x63b558, struct.pack('<8i', 77, upper_dy, lower_dy, 0, upper_rows, lower_rows, 88, 99))
            uc.mem_write(0x63b5d4, struct.pack('<4f', -3.2, 0.0005, 11.0, 22.0))
            uc.mem_write(0x4b6390, struct.pack('<13I', 0x3e800000, 0x3f000000, 0x3f800000, 0x3dcccccd, 0x3f800000, 0x3e4ccccd, 1, 2, 3, 4, 5, 6, 0))
            uc.mem_write(0x4b6364, struct.pack('<f', 0.00025))
            uc.mem_write(0x4b6370, struct.pack('<f', 0.00075))
            uc.mem_write(0x4b634c, b'\x00' * 24)
            uc.mem_write(0x4b6374, b'\x00' * 20)
            uc.mem_write(0x63b578, b'\x00' * 8)

            sp = STACK
            vm.write(sp, words(STOP))
            uc.reg_write(UC_X86_REG_ESP, sp)
            uc.reg_write(UC_X86_REG_EFLAGS, 0x202)
            uc.reg_write(UC_X86_REG_FPTAG, 0xffff)
            for reg, value in zip(PRESERVED, VALUES):
                uc.reg_write(reg, value)
            execute_reusable(uc, ENTRY if original else CANDIDATE, STOP)
            assert uc.reg_read(UC_X86_REG_ESP) == sp + 4
            assert tuple(uc.reg_read(reg) for reg in PRESERVED) == VALUES
            assert not uc.reg_read(UC_X86_REG_EFLAGS) & 0x400
            assert uc.reg_read(UC_X86_REG_FPTAG) == 0xffff
        finally:
            uc.hook_del(h)

        return dict(
            final=dict(
                phases=phases,
                clip=bytes(uc.mem_read(0x63b578, 8)).hex(),
                edge=bytes(uc.mem_read(0x63b558, 32)).hex(),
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
    oracle = PerspectivePhasesOracle()
    owner = 'decomp/src/lisa3d.c'
    with patch.object(harness, 'rename_imports', lambda raw: rename_imports(bind_packet_loop(raw))):
        harness.run_contract_v2(
            'lisa-perspective-phases-v1', owner, owner, '_Lisa_DrawPerspectiveTrianglePhases',
            Path(__file__).with_name('caller.c'), oracle,
            {'negative': (
                '    edge->lower_delta_y8_8 = lower_length;',
                'lower_length;',
                '(lower_length + 1u);',
            )},
            emulated_entry=CANDIDATE, data_targets=oracle.data,
            targets=oracle.calls, check_linked_hook=linked_body,
        )
