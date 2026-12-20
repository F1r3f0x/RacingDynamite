"""Differential contract for Lisa_DrawPerspectiveRows (0x537dc)."""
import hashlib
import json
from pathlib import Path
import struct
import sys

import pefile

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from unittest.mock import patch
from unicorn import UC_HOOK_CODE, UC_PROT_ALL
from unicorn.x86_const import (
    UC_X86_REG_EAX, UC_X86_REG_EFLAGS, UC_X86_REG_ESP, UC_X86_REG_FPCW, UC_X86_REG_FPTAG,
)
from integer_edges.run import linked_body
from lisa_command_tables import bind_packet_loop
from matching_core import Coff
import port_harness_v2 as harness
from port_harness_v2 import ReusableEmulator, execute_reusable
from port_leaf_contract import bind_body
from table_init.contract import BASE, CANDIDATE, PRESERVED, STACK, STOP, VALUES, row, words
from vendor_runtime import rename_imports
from windows_tracking import load_target

ENTRY = 0x4537dc
SAMPLING_VA = 0x453cc8

HEAP = 0x1000000
RAM_SIZE = 0x40000
FB_OFF = 0x10000
TEX_OFF = 0x20000
LOOKUP_OFF = 0x30000
FB_W = 128
FB_H = 32

CHILD_CODE_BASE = 0x760000
CONTROL87_STUB = 0x790000

DATA = {
    '_g_lisaPerspectiveBaseUv': 0x4b6388,
    '_g_lisaPerspectiveCurrentVertex': 0x4b63d0,
    '_g_lisaPerspectiveGradientWork': 0x4b6390,
    '_g_lisaPerspectiveLongEdgeScale': 0x4b6364,
    '_g_lisaPerspectiveRowProgress': 0x4b634c,
    '_g_lisaPerspectiveRowWork': 0x4b63e4,
    '_g_lisaPerspectiveShortEdge': 0x4b6374,
    '_g_lisaPerspectiveShortFraction': 0x4b636c,
    '_g_lisaPerspectiveShortY': 0x4b6368,
    '_g_lisaPerspectiveStartUv': 0x4b6320,
    '_g_lisaPerspectiveTextureContext': 0x4b63c4,
    '_g_lisaPerspectiveUnitScale': 0x47aec0,
    '_g_lisaPerspectiveUpperEdgeScale': 0x4b6370,
    '_g_lisaPrecisionControlWord': 0x4b6336,
    '_g_lisaRasterClipLeftFixed': 0x49ca2c,
    '_g_lisaRasterClipRightBound': 0x49ca34,
    '_g_lisaRasterCommandFrame': 0x49c9f0,
    '_g_lisaRasterizerWidth': 0x49ca3c,
    '_g_lisaSavedControlWord': 0x4b6334,
}

CHILD_DATA = dict(DATA)
CHILD_DATA.update({
    '_g_lisaPerspectiveBlockRemainder': 0x4b6310,
    '_g_lisaPerspectiveBlocks': 0x4b6314,
    '_g_lisaPerspectiveNextPackedUv': 0x4b631c,
    '_g_lisaPerspectiveReciprocals': 0x4b6448,
    '_g_lisaPerspectiveRoundingBias': 0x4b6330,
    '_g_lisaPerspectiveScale': 0x4b6318,
})

CASES = [
    ('opaque-short-span', dict(
        comp=0, upper_left=0, cur_x=20, short_x=30, long_slope=0.1, short_slope=0.5, rows=4)),
    ('opaque-exact-16', dict(
        comp=0, upper_left=0, cur_x=10, short_x=26, long_slope=0.0, short_slope=0.0, rows=2)),
    ('opaque-17-block-plus-tail', dict(
        comp=0, upper_left=0, cur_x=10, short_x=27, long_slope=0.0, short_slope=0.0, rows=2)),
    ('opaque-long-multi-block', dict(
        comp=0, upper_left=0, cur_x=8, short_x=62, long_slope=0.2, short_slope=-0.8, rows=5,
        long_dd=0.35, upper_dd=0.15, long_z=800, upper_z=400)),
    ('opaque-upper-on-left', dict(
        comp=0, upper_left=1, cur_x=55, short_x=12, long_slope=-0.3, short_slope=0.6, rows=4)),
    ('opaque-clipped-left-right', dict(
        comp=0, upper_left=0, cur_x=-8, short_x=135, long_slope=0.1, short_slope=-0.1, rows=3,
        clip_left=10, clip_right=70)),
    ('opaque-empty-early-exit', dict(
        comp=0, upper_left=0, cur_x=10, short_x=20, long_slope=0.0, short_slope=0.0, rows=0)),
    ('composited-short-span', dict(
        comp=1, upper_left=0, cur_x=18, short_x=29, long_slope=0.2, short_slope=0.6, rows=4)),
    ('composited-17-block-plus-tail', dict(
        comp=1, upper_left=0, cur_x=10, short_x=27, long_slope=0.0, short_slope=0.0, rows=2)),
    ('composited-long-multi-block', dict(
        comp=1, upper_left=0, cur_x=6, short_x=60, long_slope=0.25, short_slope=-0.5, rows=5,
        long_dd=0.3, upper_dd=0.1, long_z=600, upper_z=300)),
    ('composited-upper-on-left-clipped', dict(
        comp=1, upper_left=1, cur_x=80, short_x=4, long_slope=-0.5, short_slope=0.8, rows=4,
        clip_left=12, clip_right=68)),
]


def _fpcw_to_crt(cw):
    flags = 0
    if cw & 0x0001: flags |= 0x00000010  # EM_INVALID
    if cw & 0x0002: flags |= 0x00080000  # EM_DENORMAL
    if cw & 0x0004: flags |= 0x00000008  # EM_ZERODIVIDE
    if cw & 0x0008: flags |= 0x00000004  # EM_OVERFLOW
    if cw & 0x0010: flags |= 0x00000002  # EM_UNDERFLOW
    if cw & 0x0020: flags |= 0x00000001  # EM_INEXACT
    if cw & 0x1000: flags |= 0x00040000  # IC_AFFINE
    flags |= ((cw >> 10) & 3) << 8       # RC
    pc = (cw >> 8) & 3
    if pc == 0: flags |= 0x00020000      # PC_24
    elif pc == 2: flags |= 0x00010000    # PC_53
    return flags


def _crt_to_fpcw(cw, val, mask):
    if mask & 0x00030000:  # MCW_PC
        pc = val & 0x00030000
        cw &= ~0x0300
        if pc == 0x00020000: cw |= 0x0000
        elif pc == 0x00010000: cw |= 0x0200
        else: cw |= 0x0300
    return cw


def _install_control87_stub(uc):
    uc.mem_write(CONTROL87_STUB, b'\xc3')

    def hook(uc_, addr, size, user):
        sp = uc_.reg_read(UC_X86_REG_ESP)
        val, mask = struct.unpack('<II', bytes(uc_.mem_read(sp + 4, 8)))
        cw = uc_.reg_read(UC_X86_REG_FPCW)
        old = _fpcw_to_crt(cw)
        if mask:
            new_cw = _crt_to_fpcw(cw, val, mask)
            uc_.reg_write(UC_X86_REG_FPCW, new_cw)
            old = _fpcw_to_crt(new_cw)
        uc_.reg_write(UC_X86_REG_EAX, old)

    uc.hook_add(UC_HOOK_CODE, hook, begin=CONTROL87_STUB, end=CONTROL87_STUB)


class PerspectiveRowsOracle:
    def __init__(self, prod_link_path=None):
        self.target, raw = load_target(ROOT)
        pe = pefile.PE(data=raw)
        assert pe.OPTIONAL_HEADER.ImageBase == BASE
        self.image = pe.get_memory_mapped_image()
        self.data = dict(DATA)
        self.tex_seed = bytes(((i * 37) ^ (i >> 5) ^ 0x93) & 0xff for i in range(65536))
        self.lookup_seed = bytes(((i * 19) ^ (i >> 7) ^ 0x5c) & 0xff for i in range(65536))
        # Exact single-precision reciprocals table matches Lisa_InitRasterizerPerspectiveTables.
        recips = [0.0] + [struct.unpack('<f', struct.pack('<f', 1.0 / i))[0] for i in range(1, 17)]
        self.recip_bytes = struct.pack('<17f', *recips)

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

        self.functions = {}
        self.addr_map = {'__control87': CONTROL87_STUB}
        next_addr = CHILD_CODE_BASE
        pending = ['_Lisa_DrawPerspectiveRowsSampling', '_Lisa_PerspectiveRoundEven', '_Lisa_PerspectiveMagicBits']
        for name in pending:
            self.addr_map[name] = next_addr
            next_addr += 0x4000
        while pending:
            name = pending.pop()
            code, refs = owner.function(name)
            self.functions[name] = (code, refs)
            for _, t, k in refs:
                if k == 20 and t not in self.addr_map:
                    self.addr_map[t] = next_addr
                    next_addr += 0x4000
                    pending.append(t)
        self.child_end = next_addr
        self.calls = {
            '_Lisa_DrawPerspectiveRowsSampling': self.addr_map['_Lisa_DrawPerspectiveRowsSampling'],
            '_Lisa_PerspectiveRoundEven': self.addr_map['_Lisa_PerspectiveRoundEven'],
            '__control87': CONTROL87_STUB,
        }

    def engine(self, code):
        regions = [(HEAP, bytes(RAM_SIZE), UC_PROT_ALL)]
        if code:
            regions.append((CHILD_CODE_BASE, bytes(self.child_end - CHILD_CODE_BASE), UC_PROT_ALL))
            regions.append((CONTROL87_STUB, bytes(0x1000), UC_PROT_ALL))
        vm = ReusableEmulator(BASE, self.image, regions, candidate_size=0x4000)
        if code:
            for name, (fcode, frefs) in self.functions.items():
                c_map = {t: self.addr_map[t] for _, t, k in frefs if k == 20}
                d_map = {t: CHILD_DATA[t] for _, t, k in frefs if k == 6}
                vm.uc.mem_write(self.addr_map[name], bind_body((fcode, frefs), self.addr_map[name], c_map, d_map))
            _install_control87_stub(vm.uc)
            vm.uc.mem_write(CANDIDATE, code)
        return vm

    def observe(self, vm, original, comp, upper_left, cur_x, short_x, long_slope, short_slope,
                rows, long_dd=0.1, upper_dd=0.15, long_z=200, upper_z=300, clip_left=0, clip_right=127):
        vm.reset()
        uc = vm.uc
        vm.write(HEAP, b'\x00' * RAM_SIZE)
        vm.write(HEAP + FB_OFF, b'\xaa' * (FB_W * FB_H))
        vm.write(HEAP + TEX_OFF, self.tex_seed)
        vm.write(HEAP + LOOKUP_OFF, self.lookup_seed)

        vm.write(0x4b6330, struct.pack('<i', 12582912))
        vm.write(0x4b6318, struct.pack('<f', 4096.0))
        vm.write(0x4b6448, self.recip_bytes)
        vm.write(0x47aec0, struct.pack('<f', 1.0))

        vm.write(0x49c9f0, struct.pack('<I', HEAP + FB_OFF))
        vm.write(0x49ca3c, struct.pack('<I', FB_W))
        vm.write(0x49ca2c, struct.pack('<i', clip_left << 8))
        vm.write(0x49ca34, struct.pack('<i', clip_right << 8))

        # Gradient work @ 0x4b6390 (52 bytes).
        grad = struct.pack(
            '<ffffffiiiiiii',
            long_slope, short_slope,
            1.0, long_dd,
            1.0, upper_dd,
            1400, 900, 1800, 1100,
            long_z, upper_z,
            upper_left,
        )
        vm.write(0x4b6390, grad)
        vm.write(0x4b63d0, struct.pack('<5i', cur_x << 8, 4 << 8, 4096, 512, 768))
        vm.write(0x4b6374, struct.pack('<5i', short_x << 8, 4 << 8, 4096, 8192, 4096))

        last_y = (rows << 8) if rows > 0 else -256
        vm.write(0x4b634c, struct.pack('<5if', 0, 0, 0, last_y, 256, 0.08))
        vm.write(0x4b6364, struct.pack('<f', 1.0 / 2560.0))
        vm.write(0x4b6368, struct.pack('<i', 256))
        vm.write(0x4b636c, struct.pack('<f', 0.08))
        vm.write(0x4b6370, struct.pack('<f', 1.0 / 2560.0))
        vm.write(0x4b63c4, struct.pack('<3I', HEAP + TEX_OFF, HEAP + LOOKUP_OFF, comp))
        vm.write(0x4b63e4, b'\x00' * 92)

        sp = STACK
        vm.write(sp, words(STOP))
        uc.reg_write(UC_X86_REG_ESP, sp)
        uc.reg_write(UC_X86_REG_EFLAGS, 0x202)
        uc.reg_write(UC_X86_REG_FPCW, 0x037f)
        uc.reg_write(UC_X86_REG_FPTAG, 0xffff)
        for reg, value in zip(PRESERVED, VALUES):
            uc.reg_write(reg, value)
        execute_reusable(uc, ENTRY if original else CANDIDATE, STOP)
        assert uc.reg_read(UC_X86_REG_ESP) == sp + 4
        if not original:
            assert tuple(uc.reg_read(reg) for reg in PRESERVED) == VALUES
        assert not uc.reg_read(UC_X86_REG_EFLAGS) & 0x400

        return dict(
            final=dict(
                fb=hashlib.sha256(bytes(uc.mem_read(HEAP + FB_OFF, FB_W * FB_H))).hexdigest(),
                short_y=bytes(uc.mem_read(0x4b6368, 4)).hex(),
                fpcw=uc.reg_read(UC_X86_REG_FPCW),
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
    oracle = PerspectiveRowsOracle()
    owner = 'decomp/src/lisa3d.c'
    with patch.object(harness, 'rename_imports', lambda raw: rename_imports(bind_packet_loop(raw))):
        harness.run_contract_v2(
            'lisa-perspective-rows-v1', owner, owner, '_Lisa_DrawPerspectiveRows',
            Path(__file__).with_name('caller.c'), oracle,
            {'negative': (
                '        row->pixels = (uint32_t)pixels;',
                '(uint32_t)pixels;',
                '(uint32_t)(pixels - 1);',
            )},
            emulated_entry=CANDIDATE, data_targets=oracle.data,
            targets=oracle.calls, check_linked_hook=linked_body,
        )
