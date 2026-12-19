"""Differential contract for Gfx_BuildIntegerTriangleEdge (0x24EC80)."""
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

ENTRY = 0x64ec80
EXTENT = 286
BODY_HASH = '8eeb1646ad00aebd5b417ec79d49ba6a8042e3710964b327b3614e7deb008aea'
STATE = 0x4bae5c
STATE_SIZE = 28
EDGE = 0x710000
OUT = 0x711000
OUT_SIZE = 8 + 12 * 32
END = 0x712000
DATA = {'_g_triangleIntegerEdge': STATE}


def pack_edge(x0, y0, x1, y1, u0, v0, u1, v1):
    return struct.pack('<8i', x0, y0, x1, y1, u0, v0, u1, v1)


def linked_body(smoke, map_path, body, caller_bytes, caller_symbol, symbol,
                targets, data_targets, runtime):
    raw_map = map_path.read_text(encoding='cp1252', errors='replace')
    va = None
    for line in raw_map.splitlines():
        parts = line.split()
        if len(parts) >= 3 and parts[1] == symbol:
            va = int(parts[2], 16)
            break
    if va is None:
        raise ValueError(f'Symbol {symbol} missing from {map_path}')
    pe = pefile.PE(str(smoke))
    base = pe.OPTIONAL_HEADER.ImageBase
    actual = pe.get_data(va - base, len(body[0]))
    if len(actual) != len(body[0]):
        raise ValueError(f'Short linked body for {symbol}')
    return dict(linked_symbol_va=va, linked_body_sha256=digest(actual),
                linked_size=len(body[0]))


class IntegerEdgeOracle:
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

    def observe(self, vm, original, packet):
        vm.reset()
        uc = vm.uc
        self.writes = []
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
        for label, packet in fixtures():
            orig = self.observe(retail, True, packet)
            outcomes = {k: self.observe(vm, False, packet) for k, vm in engines.items()}
            cases.append(row(label, orig, outcomes))
        return cases


def fixtures():
    yield 'zero-rows-same-y', pack_edge(10 << 8, 5 << 8, 20 << 8, (5 << 8) + 200, 0, 0, 10 << 8, 10 << 8)
    yield 'three-rows-half', pack_edge(10 << 8, (1 << 8) + 128, 16 << 8, (4 << 8) + 128,
                                       2 << 8, 5 << 8, 8 << 8, 14 << 8)
    yield 'dy-eq-8', pack_edge(10 << 8, (2 << 8) + 252, 20 << 8, (3 << 8) + 4,
                               3 << 8, 4 << 8, 15 << 8, 19 << 8)
    yield 'dy-eq-9', pack_edge(10 << 8, (2 << 8) + 252, 20 << 8, (3 << 8) + 5,
                               3 << 8, 4 << 8, 15 << 8, 19 << 8)
    yield 'dy-eq-1-zero-rows', pack_edge(0, 100, 500, 101, 10, 20, 30, 40)
    yield 'negative-deltas', pack_edge(100 << 8, 3 << 8, 40 << 8, 12 << 8,
                                       64 << 8, 128 << 8, 16 << 8, 32 << 8)
    yield 'negative-y', pack_edge(-5 << 8, (-4 << 8) + 64, 5 << 8, (2 << 8) + 192,
                                  -10 << 8, -20 << 8, 10 << 8, 20 << 8)
    yield 'aligned-rows', pack_edge(0, 1 << 8, 100 << 8, 11 << 8, 0, 0, 50 << 8, 25 << 8)
    yield 'single-row-subpixel', pack_edge(7 << 8, (4 << 8) + 1, 9 << 8, (5 << 8) + 255,
                                           1 << 8, 2 << 8, 5 << 8, 8 << 8)
    yield 'large-span-20', pack_edge(-100 << 8, (0 << 8) + 33, 300 << 8, (20 << 8) + 99,
                                     100 << 8, 200 << 8, -100 << 8, -200 << 8)
    yield 'negative-count-one-row', pack_edge(10 << 8, 5 << 8, 12 << 8, 4 << 8,
                                              1 << 8, 2 << 8, 3 << 8, 4 << 8)
    yield 'fault-div-overflow', pack_edge(0, 0, 0x70000000, 16, 0, 0, 0, 0)


if __name__ == '__main__':
    oracle = IntegerEdgeOracle()
    owner = 'decomp/src/renderer.c'
    run_contract_v2(
        'integer-edge-v1', owner, owner, '_Gfx_BuildIntegerTriangleEdge',
        Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('if (dy <= 8u) {', 'dy <= 8u', 'dy <= 7u')},
        emulated_entry=CANDIDATE, data_targets=DATA, check_linked_hook=linked_body,
    )
