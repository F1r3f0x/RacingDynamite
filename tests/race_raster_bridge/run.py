"""Differential contract for Race_ExecuteRasterCommands (0x38030, race.c)."""
import hashlib
from pathlib import Path
import struct
import sys

import pefile

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from unicorn import UC_PROT_ALL
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EFLAGS, UC_X86_REG_EIP, UC_X86_REG_ESP
from integer_edges.run import linked_body
from port_harness_v2 import ReusableEmulator, run_contract_v2
from table_init.contract import BASE, CANDIDATE, PRESERVED, STACK, STOP, VALUES, row
from windows_tracking import load_target

ENTRY = 0x438030
EXTENT = 32
BODY_HASH = 'db7a1f97ae4459a820c59c5597621044162e769bd3e5d2e87ab9ef78b6d8f91e'

LISA_ORIG = 0x44f0e9
LISA_STUB = 0x700000
REC_ADDR = 0x760000

# Original stub: context in ESI; stores ESI to REC_ADDR, returns [REC_ADDR+4].
ORIG_STUB = (
    b'\x89\x35' + struct.pack('<I', REC_ADDR)
    + b'\xa1' + struct.pack('<I', REC_ADDR + 4)
    + b'\xc3'
)
# Candidate stub: context at [esp+4]; stores arg0 to REC_ADDR, returns [REC_ADDR+4].
CAND_STUB = (
    b'\x8b\x44\x24\x04'
    + b'\xa3' + struct.pack('<I', REC_ADDR)
    + b'\xa1' + struct.pack('<I', REC_ADDR + 4)
    + b'\xc3'
)


class Oracle:
    def __init__(self, root):
        self.target, raw = load_target(root)
        self.pe = pefile.PE(data=raw)
        self.image = self.pe.get_memory_mapped_image()
        assert hashlib.sha256(self.pe.get_data(ENTRY - BASE, EXTENT)).hexdigest() == BODY_HASH
        self.targets = {'_Lisa_ExecuteRasterCommands': LISA_STUB}
        self.data_targets = {}

    def _run_one(self, emu, ctx_ptr, ret_val):
        cpu = emu.uc
        cpu.mem_protect(REC_ADDR, 0x1000, UC_PROT_ALL)
        cpu.mem_write(REC_ADDR, struct.pack('<2I', 0xdeadbeef, ret_val & 0xffffffff))
        sp = emu.stack_addr
        cpu.mem_write(sp, struct.pack('<2I', STOP, ctx_ptr))
        for reg, val in zip(PRESERVED, VALUES):
            cpu.reg_write(reg, val)
        cpu.reg_write(UC_X86_REG_EFLAGS, 0x202)
        cpu.reg_write(UC_X86_REG_ESP, sp)
        entry = ENTRY if emu.is_orig else CANDIDATE
        cpu.emu_start(entry, STOP, count=10000)
        assert cpu.reg_read(UC_X86_REG_EIP) == STOP
        assert cpu.reg_read(UC_X86_REG_ESP) == sp + 4
        for reg, val in zip(PRESERVED, VALUES):
            assert cpu.reg_read(reg) == val
        seen, = struct.unpack('<I', cpu.mem_read(REC_ADDR, 4))
        got = cpu.reg_read(UC_X86_REG_EAX)
        return dict(
            final=dict(seen=seen, ret=got),
            accesses=dict(count=1, sha256=hashlib.sha256(struct.pack('<2I', seen, got)).hexdigest()),
        )

    def compare(self, bodies):
        orig_emu = ReusableEmulator(
            BASE, self.image,
            ((REC_ADDR, b'\x00' * 0x1000, UC_PROT_ALL),
             (LISA_STUB, b'\x00' * 0x1000, UC_PROT_ALL)),
        )
        orig_emu.is_orig = True
        orig_emu.uc.mem_write(LISA_STUB, ORIG_STUB)
        orig_emu.uc.mem_write(LISA_ORIG, b'\xe9' + struct.pack('<i', LISA_STUB - (LISA_ORIG + 5)))
        cand_emus = {}
        for name, body in bodies.items():
            emu = ReusableEmulator(
                BASE, self.image,
                ((REC_ADDR, b'\x00' * 0x1000, UC_PROT_ALL),
                 (LISA_STUB, b'\x00' * 0x1000, UC_PROT_ALL)),
            )
            emu.is_orig = False
            emu.uc.mem_write(LISA_STUB, CAND_STUB)
            emu.uc.mem_write(CANDIDATE, body)
            cand_emus[name] = emu
        cases = [
            ('status-zero', 0x00123450, 0),
            ('status-neg1', 0x0055aa00, -1),
            ('status-pos', 0x00778899, 0x12345678),
            ('null-context', 0, -999),
        ]
        return [
            row(name, self._run_one(orig_emu, ctx, ret),
                {n: self._run_one(emu, ctx, ret) for n, emu in cand_emus.items()})
            for name, ctx, ret in cases
        ]


if __name__ == '__main__':
    owner = 'decomp/src/race.c'
    oracle = Oracle(ROOT)
    run_contract_v2(
        'race-execute-raster-v1', owner, owner, '_Race_ExecuteRasterCommands',
        Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('return Lisa_ExecuteRasterCommands(context);',
                      'Lisa_ExecuteRasterCommands(context)',
                      'Lisa_ExecuteRasterCommands(context) + 1')},
        emulated_entry=CANDIDATE, targets=oracle.targets, data_targets=oracle.data_targets,
        check_linked_hook=linked_body,
    )
