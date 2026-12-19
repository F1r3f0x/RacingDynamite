"""Differential contract for Lisa_DrawRasterFlatTriangle (0x50693)."""
from pathlib import Path
import struct
import sys

import pefile

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from unicorn import UC_PROT_ALL
from unicorn.x86_const import UC_X86_REG_EFLAGS, UC_X86_REG_EIP, UC_X86_REG_ESI, UC_X86_REG_ESP
from integer_edges.run import linked_body
from port_harness_v2 import ReusableEmulator, execute_reusable, run_contract_v2
from table_init.contract import BASE, CANDIDATE, PRESERVED, STACK, STOP, VALUES, digest, row, words
from windows_tracking import load_target

ENTRY = 0x450693
EXTENT = 2286
BODY_HASH = '5a5eabdbc9f0e01bd96270ffe239314e377120631b9632d494826e47e1b499d5'

FRAME = 0x710000
FRAME_SIZE = 64 * 64
LOOKUP = 0x712000
LOOKUP_SIZE = 4096
RECIP = 0x714000
RECIP_COUNT = 256
CMD = 0x716000
END = 0x717000

DATA = {
    '_g_lisaFlatTriangleWork': 4914580,
    '_g_lisaRasterCommandClip': 4835836,
    '_g_lisaRasterCommandFrame': 4835824,
    '_g_lisaRasterCommandLookup': 4835832,
    '_g_lisaRasterizerWidth': 4835900,
    '_g_lisaReciprocalTableAddressA': 4914668,
    '_g_lisaRowOffsets': 4835908,
}


def make_lookup():
    return bytes((((i & 0x7f) + 1)) for i in range(LOOKUP_SIZE))


def make_recip():
    vals = [0] + [65536 // i for i in range(1, RECIP_COUNT)]
    return struct.pack(f'<{RECIP_COUNT}I', *vals)


def pack_cmd(v0, v1, v2, color=0x15, shade=0x02):
    return struct.pack(
        '<I3I3I3III',
        0,
        v0[0] << 8, v0[1] << 8, 0,
        v1[0] << 8, v1[1] << 8, 0,
        v2[0] << 8, v2[1] << 8, 0,
        color, shade,
    )


class FlatTriangleOracle:
    def __init__(self):
        self.target, raw = load_target(ROOT)
        pe = pefile.PE(data=raw)
        assert pe.OPTIONAL_HEADER.ImageBase == BASE
        self.image = pe.get_memory_mapped_image()
        assert digest(pe.get_data(ENTRY - BASE, EXTENT)) == BODY_HASH

    def engine(self, code):
        vm = ReusableEmulator(BASE, self.image, [(FRAME, bytes(END - FRAME), UC_PROT_ALL)])
        if code:
            vm.uc.mem_write(CANDIDATE, code)
        return vm

    def observe(self, vm, original, *, v0=(20, 10), v1=(30, 20), v2=(12, 28),
                color=0x15, shade=0x02, clip=(0, 0, 63, 63)):
        vm.reset()
        uc = vm.uc
        vm.write(FRAME, bytes(FRAME_SIZE))
        vm.write(LOOKUP, make_lookup())
        vm.write(RECIP, make_recip())
        vm.write(DATA['_g_lisaRowOffsets'], struct.pack('<64I', *(i * 64 for i in range(64))))
        vm.write(DATA['_g_lisaRasterizerWidth'], words(64))
        vm.write(DATA['_g_lisaRasterCommandFrame'], words(FRAME))
        vm.write(DATA['_g_lisaRasterCommandLookup'], words(LOOKUP))
        vm.write(DATA['_g_lisaReciprocalTableAddressA'], words(RECIP >> 2))
        vm.write(DATA['_g_lisaRasterCommandClip'], struct.pack('<4I', *clip))
        vm.write(CMD, pack_cmd(v0, v1, v2, color, shade))
        if original:
            uc.reg_write(UC_X86_REG_ESI, CMD)
            vm.write(STACK, words(STOP))
            uc.emu_start(ENTRY, 0x44f17d, count=500000)
            assert uc.reg_read(UC_X86_REG_EIP) == 0x44f17d
            assert uc.reg_read(UC_X86_REG_ESP) == STACK
        else:
            vm.write(STACK, words(STOP, CMD))
            faults = execute_reusable(uc, CANDIDATE)
            assert not faults, f'original={original} faults={faults} eip={hex(uc.reg_read(UC_X86_REG_EIP))}'
            assert uc.reg_read(UC_X86_REG_EIP) == STOP
            assert uc.reg_read(UC_X86_REG_ESP) == STACK + 4
            assert tuple(uc.reg_read(r) for r in PRESERVED) == VALUES
        assert not uc.reg_read(UC_X86_REG_EFLAGS) & 0x400
        return dict(
            final=dict(frame=digest(uc.mem_read(FRAME, FRAME_SIZE))),
            accesses=[],
        )

    def compare(self, variants):
        retail = self.engine(None)
        engines = {name: self.engine(code) for name, code in variants.items()}
        cases = []
        for label, args in fixtures():
            orig = self.observe(retail, True, **args)
            outcomes = {k: self.observe(vm, False, **args) for k, vm in engines.items()}
            cases.append(row(label, orig, outcomes))
        return cases


def fixtures():
    yield 'general-long-left', dict(v0=(20, 10), v1=(30, 20), v2=(12, 28), color=0x01, shade=0x0200)
    yield 'general-long-right', dict(v0=(20, 10), v1=(10, 20), v2=(28, 28), color=0x02, shade=0x0300)
    yield 'flat-top', dict(v0=(10, 12), v1=(35, 12), v2=(22, 30), color=0x03, shade=0x0400)
    yield 'flat-bottom', dict(v0=(22, 8), v1=(12, 24), v2=(34, 24), color=0x04, shade=0x0500)
    yield 'all-flat', dict(v0=(10, 15), v1=(20, 15), v2=(30, 15), color=0x05, shade=0x0100)
    yield 'clipped-box', dict(v0=(5, 5), v1=(55, 25), v2=(10, 50), color=0x01, shade=0x0600, clip=(15, 12, 40, 35))
    yield 'outside-clip', dict(v0=(2, 2), v1=(8, 4), v2=(4, 10), color=0x01, shade=0x0700, clip=(20, 20, 40, 40))
    yield 'tall-skip', dict(v0=(10, 0), v1=(20, 100), v2=(30, 16000), color=0x01, shade=0x0200)


if __name__ == '__main__':
    oracle = FlatTriangleOracle()
    owner = 'decomp/src/lisa3d.c'
    run_contract_v2(
        'lisa-flat-triangle-v1', owner, owner, '_Lisa_DrawRasterFlatTriangle',
        Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('if ((int32_t)value > 15000) return;', '15000', '10')},
        emulated_entry=CANDIDATE, data_targets=DATA,
        targets={}, check_linked_hook=linked_body,
    )
