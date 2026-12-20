"""Differential contract for Race_TestSegmentIntersection (line segment intersection accumulator)."""
from pathlib import Path
import struct
import sys

import pefile

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from unicorn import UC_HOOK_MEM_WRITE, UC_PROT_ALL
from unicorn.x86_const import UC_X86_REG_EFLAGS, UC_X86_REG_EIP, UC_X86_REG_ESP, UC_X86_REG_FPTAG
from font_scan.contract import FTOL, locked_conversion
from integer_edges.run import linked_body
from port_harness_v2 import ReusableEmulator, execute_reusable, run_contract_v2
from table_init.contract import BASE, CANDIDATE, PRESERVED, STACK, STOP, VALUES, digest, row, words
from windows_tracking import load_target

ENTRY = 0x4290a0
EXTENT = 466
BODY_HASH = '4cb9748886982eba9d3074bc2455338e8fbf1ecf1d448668a64bf02c032601dd'
ACC = 0x710000
END = 0x711000
DATA = {'_g_raceLineEpsilon': 0x479e38}
CALLS = {'__ftol': FTOL}


class LineIntersectOracle:
    def __init__(self):
        self.target, raw = load_target(ROOT)
        pe = pefile.PE(data=raw)
        assert pe.OPTIONAL_HEADER.ImageBase == BASE
        self.image = pe.get_memory_mapped_image()
        assert digest(pe.get_data(ENTRY - BASE, EXTENT)) == BODY_HASH
        self.runtime = locked_conversion(ROOT, self.image)

    def engine(self, code):
        vm = ReusableEmulator(BASE, self.image, [(ACC, bytes(END - ACC), UC_PROT_ALL)])
        if code:
            vm.uc.mem_write(CANDIDATE, code)
        vm.uc.hook_add(UC_HOOK_MEM_WRITE, self.on_write, None, begin=ACC, end=ACC + 11)
        return vm

    def on_write(self, uc, kind, addr, size, value, data):
        self.writes.append((addr, size, value & ((1 << (8 * size)) - 1)))

    def observe(self, vm, original, coords, init_acc=(0, 0, 0)):
        vm.reset()
        uc = vm.uc
        self.writes = []
        vm.write(ACC, struct.pack('<3i', *init_acc))
        vm.write(STACK, struct.pack('<I8dI', STOP, *coords, ACC))
        faults = execute_reusable(uc, ENTRY if original else CANDIDATE)
        assert not faults
        assert uc.reg_read(UC_X86_REG_EIP) == STOP
        assert uc.reg_read(UC_X86_REG_ESP) == STACK + 4
        assert tuple(uc.reg_read(r) for r in PRESERVED) == VALUES
        assert not uc.reg_read(UC_X86_REG_EFLAGS) & 0x400
        assert uc.reg_read(UC_X86_REG_FPTAG) == 0xffff
        return dict(
            final=dict(acc=digest(uc.mem_read(ACC, 12))),
            accesses=self.writes,
        )

    def compare(self, variants):
        retail = self.engine(None)
        engines = {name: self.engine(code) for name, code in variants.items()}
        cases = []
        for label, coords, init_acc in fixtures():
            orig = self.observe(retail, True, coords, init_acc)
            outcomes = {k: self.observe(vm, False, coords, init_acc) for k, vm in engines.items()}
            cases.append(row(label, orig, outcomes))
        return cases


def fixtures():
    yield 'cross-diag', (0.0, 0.0, 10.0, 10.0, 0.0, 10.0, 10.0, 0.0), (0, 0, 0)
    yield 'cross-reversed', (10.0, 10.0, 0.0, 0.0, 10.0, 0.0, 0.0, 10.0), (2, 10, 20)
    yield 'cross-negative', (-10.0, -3.0, 4.0, 11.0, -10.0, 11.0, 4.0, -3.0), (0, 0, 0)
    yield 'disjoint-y', (0.0, 0.0, 10.0, 2.0, 0.0, 5.0, 10.0, 8.0), (1, 2, 3)
    yield 'parallel', (0.0, 0.0, 10.0, 10.0, 0.0, 1.0, 10.0, 11.0), (1, 2, 3)
    yield 'vertical-cross', (5.0, 0.0, 5.0, 10.0, 0.0, 5.0, 10.0, 5.0), (0, 0, 0)
    yield 'horizontal-miss', (0.0, 5.0, 10.0, 5.0, 0.0, 6.0, 10.0, 6.0), (0, 0, 0)
    yield 'endpoint-touch', (0.0, 0.0, 5.0, 5.0, 5.0, 5.0, 10.0, 0.0), (0, 0, 0)
    yield 'nan-input', (float('nan'), 0.0, 10.0, 10.0, 0.0, 10.0, 10.0, 0.0), (0, 0, 0)
    yield 'asymmetric', (-4.5, 1.25, 12.75, 19.5, -2.0, 18.0, 9.0, 2.0), (5, -1, 4)


if __name__ == '__main__':
    oracle = LineIntersectOracle()
    owner = 'decomp/src/race.c'
    run_contract_v2(
        'line-intersect-v1', owner, owner, '_Race_TestSegmentIntersection',
        Path(__file__).with_name('caller_line.c'), oracle,
        {'negative': ('result->count += 1;', '+= 1', '+= 2')},
        emulated_entry=CANDIDATE, data_targets=DATA, runtime=oracle.runtime,
        targets=CALLS, check_linked_hook=linked_body,
    )
