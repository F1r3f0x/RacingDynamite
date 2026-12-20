"""Differential contract for Lisa_DrawRasterTransformedQuad (0x55648, lisa3d.c)."""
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
    UC_X86_REG_EBX,
    UC_X86_REG_ECX,
    UC_X86_REG_EDX,
    UC_X86_REG_EBP,
    UC_X86_REG_EDI,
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

ENTRY = 0x455648
EXTENT = 631
BODY_HASH = '82f92a8c9647b0eeb392f77b9b6ecdda0df77a88d61e040632987d9af91beae8'

COMP_TRI_ORIG = 0x44ff60
COMP_TRI_STUB = 0x700000
HELPER_BASE = 0x702000

QUAD_WORK_VA = 0x4ba430
QUAD_TEMP_VA = 0x4ba468
QUAD_WORK_SIZE = 56
QUAD_TEMP_SIZE = 64

HEAP = 0x760000
CMD_ADDR = 0x760000
SRC_ADDR = 0x760100
MAT_ADDR = 0x760200
REC_ADDR = 0x760300
END = 0x762000

TEX_PTR = 0x11220000
LUT_PTR = 0x33440000

# Stub records each call to Lisa_DrawRasterCompositedTriangle:
#   reads command ptr from [esp+4], copies 64 bytes from [command] into
#   REC_ADDR + count*64, increments count at REC_ADDR+0x100.
#   preserves ebx/esi/edi/ebp per cdecl.
STUB_CODE = (
    b'\x56\x57\x50\x51'          # push esi, edi, eax, ecx
    b'\x8b\x74\x24\x14'          # mov esi, [esp+20] (arg0)
    + b'\xa1' + struct.pack('<I', REC_ADDR + 0x100)  # mov eax, [count]
    + b'\x8d\x78\x01'              # lea edi, [eax+1]
    + b'\x89\x3d' + struct.pack('<I', REC_ADDR + 0x100)  # mov [count], edi
    + b'\xc1\xe0\x06'              # shl eax, 6
    + b'\x05' + struct.pack('<I', REC_ADDR)  # add eax, REC_ADDR
    + b'\x8b\xf8'                  # mov edi, eax
    + b'\xb9\x0a\x00\x00\x00'      # mov ecx, 10 (40 bytes of command)
    + b'\xfc\xf3\xa5'              # cld; rep movsd
    + b'\x8b\x74\x24\x14'          # mov esi, [esp+20]
    + b'\x8b\x76\x1c'              # mov esi, [esi+0x1c] (uv ptr)
    + b'\xb9\x06\x00\x00\x00'      # mov ecx, 6 (24 bytes of 3 UVs)
    + b'\xf3\xa5'                  # rep movsd
    + b'\x59\x58\x5f\x5e'          # pop ecx, eax, edi, esi
    + b'\xc3'                      # ret
)


def make_cases():
    return [
        dict(name='identity-origin-zero', ox=0, oy=0, ul=0, vt=0, ur=16, vb=8,
             ux=0x10000, uy=0, vx=0, vy=0x10000, tx=0x200, ty=0x300),
        dict(name='identity-centered-origin', ox=8, oy=4, ul=0, vt=0, ur=16, vb=8,
             ux=0x10000, uy=0, vx=0, vy=0x10000, tx=0x1000, ty=0x2000),
        dict(name='rotate-90-scale-2', ox=10, oy=20, ul=2, vt=4, ur=34, vb=20,
             ux=0, uy=0x20000, vx=-0x20000, vy=0, tx=-0x500, ty=0x700),
        dict(name='rotate-arbitrary-frac', ox=17, oy=-9, ul=5, vt=7, ur=41, vb=29,
             ux=0x0b505, uy=0x0b505, vx=-0x0b505, vy=0x0b505, tx=0x321, ty=-0x654),
        dict(name='negative-axes-and-uv-span', ox=3, oy=5, ul=32, vt=24, ur=8, vb=4,
             ux=-0x18000, uy=0x04000, vx=0x03000, vy=-0x14000, tx=0, ty=0),
        dict(name='large-positive-overflow', ox=0x12345, oy=0x23456, ul=0x100, vt=0x200,
             ur=0x50100, vb=0x40200, ux=0x34567, uy=0x19999, vx=-0x23333, vy=0x45678,
             tx=0x10000, ty=-0x20000),
        dict(name='signed-boundary-extremes', ox=0x40000000, oy=-0x40000000,
             ul=-0x10000, vt=0x7fff0000, ur=0x10000, vb=0x7fff0100,
             ux=0x7fffffff, uy=-0x80000000, vx=-0x7fffffff, vy=0x40000001,
             tx=0x7fffffff, ty=-0x80000000),
        dict(name='zero-size-quad', ox=12, oy=34, ul=10, vt=10, ur=10, vb=10,
             ux=0x10000, uy=0x08000, vx=-0x08000, vy=0x10000, tx=0x400, ty=0x500),
    ]


class Oracle:
    def __init__(self, root, owner_manifest):
        self.root = root
        self.target, raw = load_target(root)
        self.pe = pefile.PE(data=raw)
        self.image = self.pe.get_memory_mapped_image()
        body = self.pe.get_data(ENTRY - BASE, EXTENT)
        assert hashlib.sha256(body).hexdigest() == BODY_HASH
        mf = json.loads(Path(owner_manifest).read_text())
        item = mf['objects']['decomp/src/lisa3d.c']
        coff = Coff((root / item['object']).read_bytes())
        self.helpers = {}
        self.helper_addrs = {}
        self.targets = {'_Lisa_DrawRasterCompositedTriangle': COMP_TRI_STUB}
        self.data_targets = {'_g_lisaRasterQuadWork': QUAD_WORK_VA}
        addr = HELPER_BASE
        for name in ('_Lisa_Mul16_16', '_Lisa_SubmitQuadTriangle'):
            self.helper_addrs[name] = addr
            addr += 0x1000
        self.call_targets = {**self.targets, **self.helper_addrs}
        for name, a in self.helper_addrs.items():
            code, refs = coff.function(name)
            calls = {n: self.call_targets[n] for _, n, k in refs if k == 20}
            data = {
                n: {'_g_lisaRasterQuadWork': QUAD_WORK_VA, '_g_lisaRasterQuadTemporary': QUAD_TEMP_VA}[n]
                for _, n, k in refs if k == 6
            }
            self.helpers[name] = (a, bind_body((code, refs), a, calls, data))

    def _run_one(self, emu, case, is_orig):
        cpu = emu.uc
        cpu.mem_protect(HEAP, END - HEAP, UC_PROT_ALL)
        cpu.mem_write(HEAP, b'\x00' * (END - HEAP))
        cpu.mem_write(QUAD_WORK_VA, b'\xaa' * QUAD_WORK_SIZE)
        cpu.mem_write(QUAD_TEMP_VA, b'\xbb' * QUAD_TEMP_SIZE)
        cpu.mem_write(CMD_ADDR, struct.pack('<5I', 7, SRC_ADDR, MAT_ADDR,
                                            case['tx'] & 0xffffffff, case['ty'] & 0xffffffff))
        cpu.mem_write(SRC_ADDR, struct.pack('<8I',
                                            case['ox'] & 0xffffffff, case['oy'] & 0xffffffff,
                                            case['ul'] & 0xffffffff, case['vt'] & 0xffffffff,
                                            case['ur'] & 0xffffffff, case['vb'] & 0xffffffff,
                                            TEX_PTR, LUT_PTR))
        cpu.mem_write(MAT_ADDR, struct.pack('<4I',
                                            case['ux'] & 0xffffffff, case['uy'] & 0xffffffff,
                                            case['vx'] & 0xffffffff, case['vy'] & 0xffffffff))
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
            cpu.reg_write(UC_X86_REG_ESI, CMD_ADDR)
            cpu.emu_start(ENTRY, STOP, count=200000)
            assert cpu.reg_read(UC_X86_REG_EIP) == STOP
            assert cpu.reg_read(UC_X86_REG_ESP) == sp + 4
            assert cpu.reg_read(UC_X86_REG_EDI) == VALUES[2]
        else:
            cpu.mem_write(sp, struct.pack('<2I', STOP, CMD_ADDR))
            cpu.emu_start(CANDIDATE, STOP, count=200000)
            assert cpu.reg_read(UC_X86_REG_EIP) == STOP
            assert cpu.reg_read(UC_X86_REG_ESP) == sp + 4
            for reg, val in zip(PRESERVED, VALUES):
                assert cpu.reg_read(reg) == val
        count = struct.unpack('<I', cpu.mem_read(REC_ADDR + 0x100, 4))[0]
        tris = bytes(cpu.mem_read(REC_ADDR, 128))
        # Mask out the dynamic uv pointer field (offset 0x1c in each 64B record) since
        # we compare the exact 24B UV payload copied right after offset 40.
        tri_norm = []
        for idx in range(2):
            off = idx * 64
            rec = tris[off:off + 64]
            uv_ptr = struct.unpack_from('<I', rec, 0x1c)[0]
            assert uv_ptr == QUAD_TEMP_VA + 40, hex(uv_ptr)
            tri_norm.append(dict(
                verts=list(struct.unpack_from('<6I', rec, 4)),
                tex=struct.unpack_from('<I', rec, 0x20)[0],
                lut=struct.unpack_from('<I', rec, 0x24)[0],
                uv=list(struct.unpack_from('<6I', rec, 40)),
            ))
        work = bytes(cpu.mem_read(QUAD_WORK_VA, QUAD_WORK_SIZE))
        return dict(
            final=dict(
                count=count,
                tris=tri_norm,
                work=work.hex(),
            ),
            accesses=dict(count=count, sha256=hashlib.sha256(work + tris).hexdigest()),
        )

    def compare(self, bodies):
        orig_emu = ReusableEmulator(
            BASE, self.image,
            ((HEAP, b'\x00' * (END - HEAP), UC_PROT_ALL),
             (COMP_TRI_STUB, b'\x00' * 0x1000, UC_PROT_ALL)),
        )
        orig_emu.uc.mem_write(COMP_TRI_STUB, STUB_CODE)
        orig_emu.uc.mem_write(COMP_TRI_ORIG, b'\xe9' + struct.pack('<i', COMP_TRI_STUB - (COMP_TRI_ORIG + 5)))
        cand_emus = {}
        for name, body in bodies.items():
            emu = ReusableEmulator(
                BASE, self.image,
                ((HEAP, b'\x00' * (END - HEAP), UC_PROT_ALL),
                 (COMP_TRI_STUB, b'\x00' * 0x1000, UC_PROT_ALL),
                 (HELPER_BASE, b'\x00' * 0x4000, UC_PROT_ALL)),
            )
            emu.uc.mem_write(COMP_TRI_STUB, STUB_CODE)
            for _, (addr, code) in self.helpers.items():
                emu.uc.mem_write(addr, code)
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
        'lisa-raster-quad-v1',
        owner,
        owner,
        '_Lisa_DrawRasterTransformedQuad',
        Path(__file__).with_name('caller.c'),
        oracle,
        {
            'negative': (
                'g_lisaRasterQuadWork.vertices[0].x8_8 = (uint32_t)x0 + command->translate_x8_8;',
                '+ command->translate_x8_8',
                '+ command->translate_x8_8 + 1u',
            )
        },
        emulated_entry=CANDIDATE,
        targets=oracle.helper_addrs,
        data_targets=oracle.data_targets,
        check_linked_hook=linked_body,
    )
