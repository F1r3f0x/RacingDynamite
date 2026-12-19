"""Differential contract for Gfx_BuildClippedIntegerTriangleEdge (0x24EDA0)."""
from pathlib import Path
import struct
import sys

import pefile

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from unicorn import UC_HOOK_MEM_WRITE, UC_PROT_ALL
from unicorn.x86_const import (UC_X86_REG_EBP, UC_X86_REG_EBX, UC_X86_REG_EFLAGS,
                               UC_X86_REG_EIP, UC_X86_REG_ESI, UC_X86_REG_ESP)
from port_harness_v2 import ReusableEmulator, execute_reusable, run_contract_v2
from table_init.contract import (BASE, CANDIDATE, PRESERVED, STACK, STOP, VALUES,
                                 digest, row, words)
from windows_tracking import load_target
from integer_edges.run import linked_body, pack_edge

ENTRY = 0x64eda0
EXTENT = 501
BODY_HASH = '77cfaa4e484b373a788bef6ac921ba60ba530d55620d55a488d798ee76e99f53'
STATE = 0x4bae80
STATE_SIZE = 28
VIEWPORT = 0x63f2b0
VIEWPORT_SIZE = 24
EDGE = 0x710000
OUT = 0x711000
OUT_SIZE = 8 + 12 * 32
END = 0x712000
DATA = {
    '_g_triangleClippedIntegerEdge': STATE,
    '_g_triangleViewportState': VIEWPORT,
}


def pack_viewport(top_int, bottom_int):
    return struct.pack('<6i', top_int << 8, bottom_int, top_int, 320 << 8, 0, bottom_int << 8)


class ClippedIntegerEdgeOracle:
    def __init__(self):
        self.target, raw = load_target(ROOT)
        pe = pefile.PE(data=raw)
        assert pe.OPTIONAL_HEADER.ImageBase == BASE
        self.image = pe.get_memory_mapped_image()
        assert digest(pe.get_data(ENTRY - BASE, EXTENT)) == BODY_HASH

    def engine(self, code):
        vm = ReusableEmulator(BASE, self.image, [(EDGE, bytes(END - EDGE), UC_PROT_ALL)])
        if code:
            vm.uc.mem_write(CANDIDATE, code)
        vm.uc.hook_add(UC_HOOK_MEM_WRITE, self.on_write, None, begin=STATE, end=STATE + STATE_SIZE - 1)
        vm.uc.hook_add(UC_HOOK_MEM_WRITE, self.on_write, None, begin=EDGE, end=END - 1)
        return vm

    def on_write(self, uc, kind, addr, size, value, data):
        self.writes.append((addr, size, value & ((1 << (8 * size)) - 1)))

    def observe(self, vm, original, viewport, packet):
        vm.reset()
        uc = vm.uc
        self.writes = []
        vm.write(VIEWPORT, viewport)
        vm.write(STATE, b'\xaa' * STATE_SIZE)
        vm.write(EDGE, packet)
        vm.write(OUT, b'\x5a' * OUT_SIZE)
        if original:
            vm.write(STACK, words(STOP, 0xbadf00d))
            uc.reg_write(UC_X86_REG_ESI, EDGE)
            uc.reg_write(UC_X86_REG_EBX, OUT)
            uc.reg_write(UC_X86_REG_EBP, 0xddeeff00)
            entry = ENTRY
        else:
            vm.write(STACK, words(STOP, EDGE, OUT))
            entry = CANDIDATE
        faults = execute_reusable(uc, entry)
        if not faults:
            assert uc.reg_read(UC_X86_REG_EIP) == STOP
            assert uc.reg_read(UC_X86_REG_ESP) == STACK + 4
            assert not uc.reg_read(UC_X86_REG_EFLAGS) & 0x400
            if original:
                assert uc.reg_read(UC_X86_REG_EBP) == 0xddeeff00
            else:
                assert tuple(uc.reg_read(r) for r in PRESERVED) == VALUES
        return dict(
            final=dict(
                faults=faults,
                state=digest(uc.mem_read(STATE, STATE_SIZE)),
                edge=digest(uc.mem_read(EDGE, 32)),
                out=digest(uc.mem_read(OUT, OUT_SIZE)),
            ),
            accesses=self.writes,
        )

    def compare(self, variants):
        retail = self.engine(None)
        engines = {name: self.engine(code) for name, code in variants.items()}
        cases = []
        for label, viewport, packet in fixtures():
            orig = self.observe(retail, True, viewport, packet)
            outcomes = {k: self.observe(vm, False, viewport, packet) for k, vm in engines.items()}
            cases.append(row(label, orig, outcomes))
        return cases


def fixtures():
    vp = pack_viewport(2, 6)
    yield 'reject-above-top-eq', vp, pack_edge(0, 0, 10 << 8, 2 << 8, 0, 0, 10 << 8, 10 << 8)
    yield 'reject-above-top-lt', vp, pack_edge(0, -10 << 8, 10 << 8, 1 << 8, 0, 0, 10 << 8, 10 << 8)
    yield 'reject-below-bottom-eq', vp, pack_edge(0, 6 << 8, 10 << 8, 8 << 8, 0, 0, 10 << 8, 10 << 8)
    yield 'reject-below-bottom-gt', vp, pack_edge(0, 7 << 8, 10 << 8, 12 << 8, 0, 0, 10 << 8, 10 << 8)
    yield 'clip-top-only', vp, pack_edge(0, 0, 40 << 8, 4 << 8, 0, 0, 40 << 8, 80 << 8)
    yield 'clip-bottom-only', vp, pack_edge(0, 4 << 8, 40 << 8, 8 << 8, 0, 0, 40 << 8, 80 << 8)
    yield 'clip-both', vp, pack_edge(0, 0, 80 << 8, 8 << 8, 0, 0, 80 << 8, 160 << 8)
    yield 'clip-both-negative-dx', vp, pack_edge(100 << 8, -2 << 8, 20 << 8, 10 << 8,
                                                 64 << 8, 128 << 8, 16 << 8, 32 << 8)
    yield 'inside-unclipped', vp, pack_edge(10 << 8, (2 << 8) + 64, 20 << 8, (5 << 8) + 192,
                                            1 << 8, 2 << 8, 9 << 8, 14 << 8)
    yield 'inside-exact-bounds', vp, pack_edge(5 << 8, 2 << 8, 25 << 8, 6 << 8,
                                               0, 0, 20 << 8, 40 << 8)
    yield 'clip-top-zero-rows', vp, pack_edge(0, 0, 10 << 8, (2 << 8) + 5, 0, 0, 10 << 8, 10 << 8)
    yield 'clip-bottom-dy-le-8', vp, pack_edge(0, (5 << 8) + 252, 10 << 8, 8 << 8, 0, 0, 10 << 8, 10 << 8)
    yield 'negative-viewport', pack_viewport(-5, 3), pack_edge(-10 << 8, -10 << 8, 30 << 8, 10 << 8,
                                                               -40 << 8, 80 << 8, 40 << 8, -80 << 8)
    yield 'wide-viewport-20', pack_viewport(0, 20), pack_edge(-100 << 8, -5 << 8, 200 << 8, 25 << 8,
                                                              100 << 8, 200 << 8, -100 << 8, -200 << 8)
    yield 'fault-div-overflow', vp, pack_edge(0, 2 << 8, 0x70000000, (2 << 8) + 16, 0, 0, 0, 0)


if __name__ == '__main__':
    oracle = ClippedIntegerEdgeOracle()
    owner = 'decomp/src/renderer.c'
    run_contract_v2(
        'integer-edge-clipped-v1', owner, owner, '_Gfx_BuildClippedIntegerTriangleEdge',
        Path(__file__).with_name('caller_clipped.c'), oracle,
        {'negative': ('edge->y0 = g_triangleViewportState.clip_top_fixed;',
                      'clip_top_fixed;', 'clip_top_fixed + 1;')},
        emulated_entry=CANDIDATE, data_targets=DATA, check_linked_hook=linked_body,
    )
