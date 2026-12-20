"""Differential contract for Lisa_DrawOpaqueSpanRows (0x559a8)."""
import hashlib
from pathlib import Path
import struct
import sys

import pefile

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from unicorn import UC_PROT_ALL
from unicorn.x86_const import (
    UC_X86_REG_EAX, UC_X86_REG_EBX, UC_X86_REG_ECX, UC_X86_REG_EDX,
    UC_X86_REG_EFLAGS, UC_X86_REG_ESI, UC_X86_REG_ESP, UC_X86_REG_EDI, UC_X86_REG_FPTAG,
)
from unittest.mock import patch
from integer_edges.run import linked_body
from lisa_command_tables import bind_packet_loop
import port_harness_v2 as harness
from port_harness_v2 import ReusableEmulator, execute_reusable
from table_init.contract import BASE, CANDIDATE, PRESERVED, STACK, STOP, VALUES, row, words
from vendor_runtime import rename_imports
from windows_tracking import load_target

ENTRY = 0x4559a8
EXTENT = 258
LABELS = (0x455a89, 0x455a6c, 0x455a7e, 0x455a72, 0, 0, 0, 0, 0x455a36, 0x455a02, 0x455a1e, 0x455a11)

HEAP = 0x760000
TEX = 0x760000
FB = 0x770000
LEFT = 0x771000
PKTS = 0x771100
CURSOR = 0x771400
END = 0x772000

DATA = {
    '_g_lisaOpaqueColumnStep': 0x4ba5b4,
    '_g_lisaOpaqueFractionStep': 0x4ba5b8,
    '_g_lisaOpaqueTexturePage': 0x4ba5bc,
    '_g_lisaRasterizerWidth': 0x49ca3c,
}

CASES = [
    ('zero-rows', dict(rows=0, spans=[(0, 5, 0, 0, 0x0102)])),
    ('empty-and-negative-spans', dict(rows=3, spans=[(5, 4, 0, 0, 0), (5, 5, 0x10, 0x20, 0x0304), (0, 1, 0x30, 0x40, 0x0506)])),
    ('tails-1-2-3-4', dict(rows=4, spans=[(0, 1, 0x10, 0x20, 0x0102), (1, 3, 0x30, 0x40, 0x0304), (2, 5, 0x50, 0x60, 0x0506), (3, 7, 0x70, 0x80, 0x0708)])),
    ('align-0-1-2-3-long', dict(rows=4, spans=[(0, 16, 0x11, 0x22, 0x1234), (1, 18, 0x33, 0x44, 0x5678), (2, 20, 0x55, 0x66, 0x9abc), (3, 22, 0x77, 0x88, 0xdef0)])),
    ('medium-lengths-5-to-12', dict(rows=4, spans=[(0, 5, 0x01, 0x02, 0x0010), (0, 8, 0x03, 0x04, 0x0020), (0, 11, 0x05, 0x06, 0x0030), (0, 12, 0x07, 0x08, 0x0040)])),
    ('carry-and-v-wrap', dict(rows=2, col_step=253, frac_step=0xc0000100, spans=[(0, 19, 0xf0, 0xfe, 0xfffe), (1, 17, 0xe0, 0xff, 0xfff0)])),
    ('pitch-64-offset-start', dict(rows=2, pitch=64, spans=[(5, 25, 0x80, 0x7f, 0x3040), (3, 19, 0x10, 0xef, 0x8090)])),
]


class OpaqueSpansOracle:
    def __init__(self):
        self.target, raw = load_target(ROOT)
        pe = pefile.PE(data=raw)
        assert pe.OPTIONAL_HEADER.ImageBase == BASE
        self.image = pe.get_memory_mapped_image()
        self.data = dict(DATA)
        self.calls = {}
        self.tex_seed = bytes(((i * 37) ^ (i >> 5) ^ 0xa7) & 0xff for i in range(65536))

    def engine(self, code):
        vm = ReusableEmulator(BASE, self.image, [(HEAP, bytes(END - HEAP), UC_PROT_ALL)],
                              candidate_size=0x4000)
        if code:
            vm.uc.mem_write(CANDIDATE, code)
        return vm

    def observe(self, vm, original, rows=1, col_step=3, frac_step=0x40010080, pitch=32, spans=()):
        vm.reset()
        uc = vm.uc
        vm.write(HEAP, b'\x00' * (END - HEAP))
        vm.write(TEX, self.tex_seed)
        vm.write(FB, b'\xaa' * 1024)

        # Write exact 12-byte LisaOpaqueSpanPacket: byte0, byte1=frac_low, byte2=frac_high, byte3, u16/u32 sampling@4, i32 right@8
        for i, (lx, rx, fl, fh, samp) in enumerate(spans):
            vm.write(LEFT + i * 4, struct.pack('<i', lx))
            vm.write(PKTS + i * 12, struct.pack('<BBBBHH i', 0, fl, fh, 0, samp & 0xffff, (samp >> 16) & 0xffff, rx))

        vm.write(0x4ba5b4, struct.pack('<B', col_step & 0xff))
        vm.write(0x4ba5b8, struct.pack('<I', frac_step & 0xffffffff))
        vm.write(0x4ba5bc, struct.pack('<I', TEX))
        vm.write(0x49ca3c, struct.pack('<I', pitch))
        vm.write(0x63b520, struct.pack('<12I', *LABELS))

        sp = STACK
        uc.reg_write(UC_X86_REG_EFLAGS, 0x202)
        uc.reg_write(UC_X86_REG_FPTAG, 0xffff)
        for reg, value in zip(PRESERVED, VALUES):
            uc.reg_write(reg, value)

        if original:
            vm.write(sp, words(STOP))
            uc.reg_write(UC_X86_REG_ESP, sp)
            uc.reg_write(UC_X86_REG_EAX, LEFT)
            uc.reg_write(UC_X86_REG_ESI, PKTS)
            uc.reg_write(UC_X86_REG_EDI, FB)
            uc.reg_write(UC_X86_REG_EDX, rows)
            uc.reg_write(UC_X86_REG_EBX, 0)
            uc.reg_write(UC_X86_REG_ECX, 0)
            execute_reusable(uc, ENTRY, STOP)
            cur_out = (
                uc.reg_read(UC_X86_REG_EAX),
                uc.reg_read(UC_X86_REG_ESI),
                uc.reg_read(UC_X86_REG_EDI),
                uc.reg_read(UC_X86_REG_EDX),
                uc.reg_read(UC_X86_REG_EBX),
                uc.reg_read(UC_X86_REG_ECX),
            )
        else:
            vm.write(CURSOR, struct.pack('<6I', LEFT, PKTS, FB, rows, 0, 0))
            vm.write(sp, words(STOP, CURSOR))
            uc.reg_write(UC_X86_REG_ESP, sp)
            execute_reusable(uc, CANDIDATE, STOP)
            cur_out = struct.unpack('<6I', bytes(uc.mem_read(CURSOR, 24)))

        assert uc.reg_read(UC_X86_REG_ESP) == sp + 4
        if not original:
            assert tuple(uc.reg_read(reg) for reg in PRESERVED) == VALUES
        assert not uc.reg_read(UC_X86_REG_EFLAGS) & 0x400
        assert uc.reg_read(UC_X86_REG_FPTAG) == 0xffff

        return dict(
            final=dict(
                fb=hashlib.sha256(bytes(uc.mem_read(FB, 1024))).hexdigest(),
                left=cur_out[0],
                pkts=cur_out[1],
                dst=cur_out[2],
                row_counter=cur_out[3],
                tex=cur_out[4] & 0xffff,
                frac=cur_out[5],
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
    oracle = OpaqueSpansOracle()
    owner = 'decomp/src/lisa3d.c'
    with patch.object(harness, 'rename_imports', lambda raw: rename_imports(bind_packet_loop(raw))):
        harness.run_contract_v2(
            'lisa-opaque-spans-v1', owner, owner, '_Lisa_DrawOpaqueSpanRows',
            Path(__file__).with_name('caller.c'), oracle,
            {'negative': (
                '        count = packet->right_x - left_x;',
                'packet->right_x - left_x;',
                'packet->right_x - left_x - 1;',
            )},
            emulated_entry=CANDIDATE, data_targets=oracle.data,
            targets=oracle.calls, check_linked_hook=linked_body,
        )
