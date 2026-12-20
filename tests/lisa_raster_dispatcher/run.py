"""Differential contract for Lisa_ExecuteRasterCommands (0x4f0e9, lisa3d.c)."""
import hashlib
import json
from pathlib import Path
import struct
import sys

import pefile

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from unicorn import UC_PROT_ALL
from unicorn.x86_const import (
    UC_X86_REG_EAX,
    UC_X86_REG_ECX,
    UC_X86_REG_EDX,
    UC_X86_REG_EFLAGS,
    UC_X86_REG_EIP,
    UC_X86_REG_ESI,
    UC_X86_REG_ESP,
)
from integer_edges.run import linked_body
from matching_core import Coff
from port_harness_v2 import ReusableEmulator, run_contract_v2
from port_leaf_contract import bind_body
from table_init.contract import BASE, CANDIDATE, PRESERVED, STACK, STOP, VALUES, row
from windows_tracking import load_target

ENTRY = 0x44f0e9
EXTENT = 250
BODY_HASH = '578f6ca114d1b14b1bacbbc0acb81292b6eb78033e65ec76d141f3fd56217ac5'

HEAP = 0x760000
CTX_ADDR = 0x760000
LIST_ADDR = 0x760100
CMD_POOL = 0x760400
REC_ADDR = 0x761000
END = 0x764000
STUB_BASE = 0x720000

LOOP_EXIT = 0x44f17d
TABLE_VA = 0x4abe10

STATE_FIELDS = (
    ('_g_lisaRasterActiveContext', 0x49c9e4, 4),
    ('_g_lisaRasterInitialList', 0x49c9e8, 4),
    ('_g_lisaRasterActiveCommand', 0x49c9ec, 4),
    ('_g_lisaRasterCommandFrame', 0x49c9f0, 4),
    ('_g_lisaRasterCommandLookup', 0x49c9f8, 4),
    ('_g_lisaRasterCommandClip', 0x49c9fc, 16),
    ('_g_lisaRasterClipLeftBound', 0x49ca0c, 4),
    ('_g_lisaRasterClipTopRow', 0x49ca10, 4),
    ('_g_lisaRasterClipRightEnd', 0x49ca14, 4),
    ('_g_lisaRasterClipBottomRow', 0x49ca18, 4),
    ('_g_lisaRasterPointClip', 0x49ca1c, 16),
    ('_g_lisaRasterClipLeftFixed', 0x49ca2c, 4),
    ('_g_lisaRasterClipTopBound', 0x49ca30, 4),
    ('_g_lisaRasterClipRightBound', 0x49ca34, 4),
    ('_g_lisaRasterClipBottomBound', 0x49ca38, 4),
)
DATA = {name: va for name, va, _ in STATE_FIELDS}

# Exact handler IDs for all 23 opcodes (0..22).
HANDLER_NAMES = (
    '_Lisa_ClearRasterCommand',             # 0
    '_Lisa_DrawRasterPoint',                # 1
    '_Lisa_DrawRasterLookupPoint',          # 2
    '_Lisa_DrawRasterTransformedQuad',      # 7
    '_Lisa_DrawRasterFlatLine',             # 11
    '_Lisa_DrawRasterShadedLine',           # 12
    '_Lisa_DrawRasterLookupLine',           # 13
    '_Lisa_DrawRasterFlatTriangle',         # 15
    '_Lisa_DrawRasterShadedTriangle',       # 16
    '_Lisa_DrawRasterTexturedTriangle',     # 17
    '_Lisa_DrawRasterCompositedTriangle',   # 18
    '_Lisa_DrawRasterLookupTriangle',       # 19
    '_Lisa_DrawRasterPerspectiveTriangle',  # 20, 21
    '_Lisa_DrawRasterWrappedUvTriangle',    # 22
)

OPCODE_TO_HANDLER = {
    0: '_Lisa_ClearRasterCommand',
    1: '_Lisa_DrawRasterPoint',
    2: '_Lisa_DrawRasterLookupPoint',
    7: '_Lisa_DrawRasterTransformedQuad',
    11: '_Lisa_DrawRasterFlatLine',
    12: '_Lisa_DrawRasterShadedLine',
    13: '_Lisa_DrawRasterLookupLine',
    15: '_Lisa_DrawRasterFlatTriangle',
    16: '_Lisa_DrawRasterShadedTriangle',
    17: '_Lisa_DrawRasterTexturedTriangle',
    18: '_Lisa_DrawRasterCompositedTriangle',
    19: '_Lisa_DrawRasterLookupTriangle',
    20: '_Lisa_DrawRasterPerspectiveTriangle',
    21: '_Lisa_DrawRasterPerspectiveTriangle',
    22: '_Lisa_DrawRasterWrappedUvTriangle',
}

# Original direct threaded entries (exit to LOOP_EXIT).
ORIG_THREADED = {
    '_Lisa_ClearRasterCommand',
    '_Lisa_DrawRasterPoint',
    '_Lisa_DrawRasterLookupPoint',
    '_Lisa_DrawRasterFlatLine',
    '_Lisa_DrawRasterShadedLine',
    '_Lisa_DrawRasterLookupLine',
    '_Lisa_DrawRasterFlatTriangle',
    '_Lisa_DrawRasterShadedTriangle',
}
ORIG_THREADED_VAS = {
    0: 0x454548,
    1: 0x450630,
    2: 0x453790,
    11: 0x451747,
    12: 0x4549a3,
    13: 0x44f1fb,
    15: 0x450693,
    16: 0x452ecb,
}
ORIG_C_VAS = {
    '_Lisa_DrawRasterTransformedQuad': 0x455648,
    '_Lisa_DrawRasterTexturedTriangle': 0x452800,
    '_Lisa_DrawRasterCompositedTriangle': 0x44ff60,
    '_Lisa_DrawRasterLookupTriangle': 0x454604,
    '_Lisa_DrawRasterPerspectiveTriangle': 0x4516f0,
    '_Lisa_DrawRasterWrappedUvTriangle': 0x452050,
}


def make_stub(handler_id, is_threaded, is_orig_quad=False, is_cursor=False):
    """Record (handler_id, command_ptr) into REC_ADDR array."""
    code = bytearray()
    code += b'\x50\x51\x52'  # push eax, ecx, edx
    if is_threaded or is_orig_quad:
        code += b'\x8b\xd6'  # mov edx, esi
    else:
        code += b'\x8b\x54\x24\x10'  # mov edx, [esp+16] (arg0)
        if is_cursor:
            code += b'\x8b\x12'  # mov edx, [edx] (cursor->command)
    code += b'\xa1' + struct.pack('<I', REC_ADDR + 0x400)  # mov eax, [count]
    code += b'\x8d\x48\x01'  # lea ecx, [eax+1]
    code += b'\x89\x0d' + struct.pack('<I', REC_ADDR + 0x400)  # mov [count], ecx
    code += b'\xc1\xe0\x03'  # shl eax, 3
    code += b'\x05' + struct.pack('<I', REC_ADDR)  # add eax, REC_ADDR
    code += b'\xc7\x00' + struct.pack('<I', handler_id)  # mov [eax], handler_id
    code += b'\x89\x50\x04'  # mov [eax+4], edx (cmd ptr)
    code += b'\x5a\x59\x58'  # pop edx, ecx, eax
    if is_threaded:
        # Original threaded handlers jump directly back to LOOP_EXIT.
        code += b'\xb8' + struct.pack('<I', LOOP_EXIT) + b'\xff\xe0'  # mov eax, LOOP_EXIT; jmp eax
    else:
        code += b'\xc3'  # ret
    return bytes(code)


def make_cases():
    cases = [
        dict(name='empty-list', clip=(0, 0, 319, 199), frame=0x10000000, lut=0x20000000, ops=[]),
        dict(name='negative-clip-bounds', clip=(-12, -7, 63, 47), frame=0x11110000, lut=0x22220000, ops=[]),
        dict(name='all-valid-opcodes', clip=(5, 3, 120, 90), frame=0x12340000, lut=0x56780000,
             ops=[0, 1, 2, 7, 11, 12, 13, 15, 16, 17, 18, 19, 20, 21, 22]),
        dict(name='valid-then-invalid-mid', clip=(0, 0, 63, 47), frame=0x10000000, lut=0x20000000,
             ops=[1, 15, 3, 22]),
    ]
    for bad in (3, 4, 5, 6, 8, 9, 10, 14):
        cases.append(dict(
            name=f'invalid-opcode-{bad}', clip=(1, 2, 30, 40),
            frame=0x10000000, lut=0x20000000, ops=[bad, 0],
        ))
    return cases


class Oracle:
    def __init__(self, root, owner_manifest):
        self.root = root
        self.target, raw = load_target(root)
        self.pe = pefile.PE(data=raw)
        self.image = self.pe.get_memory_mapped_image()
        body = self.pe.get_data(ENTRY - BASE, EXTENT)
        assert hashlib.sha256(body).hexdigest() == BODY_HASH
        self.targets = {
            name: STUB_BASE + idx * 0x100
            for idx, name in enumerate(HANDLER_NAMES)
        }
        mf = json.loads(Path(owner_manifest).read_text())
        item = mf['objects']['decomp/src/lisa3d.c']
        coff = Coff((root / item['object']).read_bytes())
        labels = coff.code_labels('_Lisa_ExecuteRasterCommands', CANDIDATE)
        self.data_targets = {**DATA, **labels}

    def _run_one(self, emu, case, is_orig):
        cpu = emu.uc
        cpu.mem_protect(HEAP, END - HEAP, UC_PROT_ALL)
        cpu.mem_write(HEAP, b'\x00' * (END - HEAP))
        for _, va, size in STATE_FIELDS:
            cpu.mem_write(va, b'\xaa' * size)
        cpu.mem_write(CTX_ADDR, struct.pack('<4I4i', LIST_ADDR, case['frame'], 0, case['lut'], *case['clip']))
        ptrs = []
        for idx, op in enumerate(case['ops']):
            cmd_addr = CMD_POOL + idx * 0x40
            cpu.mem_write(cmd_addr, struct.pack('<I', op))
            ptrs.append(cmd_addr)
        ptrs.append(0)
        cpu.mem_write(LIST_ADDR, struct.pack(f'<{len(ptrs)}I', *ptrs))

        sp = emu.stack_addr
        for reg, val in zip(PRESERVED, VALUES):
            cpu.reg_write(reg, val)
        cpu.reg_write(UC_X86_REG_EAX, 0x11111111)
        cpu.reg_write(UC_X86_REG_ECX, 0x22222222)
        cpu.reg_write(UC_X86_REG_EDX, 0x33333333)
        cpu.reg_write(UC_X86_REG_EFLAGS, 0x202)
        cpu.reg_write(UC_X86_REG_ESP, sp)
        if is_orig:
            cpu.mem_write(sp, struct.pack('<I', STOP))
            cpu.reg_write(UC_X86_REG_ESI, CTX_ADDR)
            cpu.emu_start(ENTRY, STOP, count=200000)
            assert cpu.reg_read(UC_X86_REG_EIP) == STOP
            assert cpu.reg_read(UC_X86_REG_ESP) == sp + 4
        else:
            cpu.mem_write(sp, struct.pack('<2I', STOP, CTX_ADDR))
            cpu.emu_start(CANDIDATE, STOP, count=200000)
            assert cpu.reg_read(UC_X86_REG_EIP) == STOP
            assert cpu.reg_read(UC_X86_REG_ESP) == sp + 4
            for reg, val in zip(PRESERVED, VALUES):
                assert cpu.reg_read(reg) == val

        ret = cpu.reg_read(UC_X86_REG_EAX)
        count = struct.unpack('<I', cpu.mem_read(REC_ADDR + 0x400, 4))[0]
        rec = bytes(cpu.mem_read(REC_ADDR, count * 8))
        calls = list(struct.unpack(f'<{count * 2}I', rec)) if count else []
        state = {name: bytes(cpu.mem_read(va, size)).hex() for name, va, size in STATE_FIELDS}
        return dict(
            final=dict(ret=ret, count=count, calls=calls, state=state),
            accesses=dict(count=count, sha256=hashlib.sha256(rec).hexdigest()),
        )

    def compare(self, bodies):
        orig_emu = ReusableEmulator(
            BASE, self.image,
            ((HEAP, b'\x00' * (END - HEAP), UC_PROT_ALL),
             (STUB_BASE, b'\x00' * 0x4000, UC_PROT_ALL)),
        )
        # Patch original dispatch table & cdecl targets to stubs.
        for idx, name in enumerate(HANDLER_NAMES):
            stub_addr = STUB_BASE + idx * 0x100
            if name in ORIG_THREADED:
                orig_emu.uc.mem_write(stub_addr, make_stub(idx, True))
            elif name in ('_Lisa_DrawRasterTransformedQuad', '_Lisa_DrawRasterLookupTriangle'):
                orig_emu.uc.mem_write(stub_addr, make_stub(idx, False, is_orig_quad=True))
                orig_va = ORIG_C_VAS[name]
                orig_emu.uc.mem_write(orig_va, b'\xe9' + struct.pack('<i', stub_addr - (orig_va + 5)))
            else:
                orig_emu.uc.mem_write(stub_addr, make_stub(idx, False))
                orig_va = ORIG_C_VAS[name]
                orig_emu.uc.mem_write(orig_va, b'\xe9' + struct.pack('<i', stub_addr - (orig_va + 5)))
        for op, va in ORIG_THREADED_VAS.items():
            stub_addr = self.targets[OPCODE_TO_HANDLER[op]]
            orig_emu.uc.mem_write(va, b'\xe9' + struct.pack('<i', stub_addr - (va + 5)))

        cand_emus = {}
        for name, body in bodies.items():
            emu = ReusableEmulator(
                BASE, self.image,
                ((HEAP, b'\x00' * (END - HEAP), UC_PROT_ALL),
                 (STUB_BASE, b'\x00' * 0x4000, UC_PROT_ALL)),
            )
            for idx, hname in enumerate(HANDLER_NAMES):
                emu.uc.mem_write(STUB_BASE + idx * 0x100, make_stub(idx, False, is_cursor=(idx == 0)))
            emu.uc.mem_write(CANDIDATE, body)
            cand_emus[name] = emu

        rows = []
        for case in make_cases():
            orig = self._run_one(orig_emu, case, True)
            variants = {n: self._run_one(emu, case, False) for n, emu in cand_emus.items()}
            rows.append(row(case['name'], orig, variants))
        return rows


if __name__ == '__main__':
    owner = 'decomp/src/lisa3d.c'
    manifest = sys.argv[sys.argv.index('--owner-manifest') + 1]
    oracle = Oracle(ROOT, manifest)
    run_contract_v2(
        'lisa-raster-dispatcher-v1', owner, owner, '_Lisa_ExecuteRasterCommands',
        Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('return -1;', '-1', '-2')},
        emulated_entry=CANDIDATE, targets=oracle.targets, data_targets=oracle.data_targets,
        check_linked_hook=linked_body,
    )
