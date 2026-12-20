"""Shared differential oracle for flat, shaded, and lookup raster line handlers."""
import hashlib
import json
from pathlib import Path
import struct

import pefile
from unicorn import UC_PROT_ALL
from unicorn.x86_const import (
    UC_X86_REG_EAX,
    UC_X86_REG_ECX,
    UC_X86_REG_EDX,
    UC_X86_REG_EDI,
    UC_X86_REG_EFLAGS,
    UC_X86_REG_EIP,
    UC_X86_REG_ESI,
    UC_X86_REG_ESP,
)
from matching_core import Coff
from port_harness_v2 import ReusableEmulator
from port_leaf_contract import bind_body
from table_init.contract import BASE, CANDIDATE, PRESERVED, STACK, STOP, VALUES, row
from windows_tracking import load_target

LOOP_EXIT = 0x44f17d

CLIP_VA = 0x49c9fc
FRAME_VA = 0x49c9f0
LOOKUP_VA = 0x49c9f8
WIDTH_VA = 0x49ca3c
ROWS_VA = 0x49ca44

HEAP = 0x760000
CMD_ADDR = 0x760000
FB_ADDR = 0x761000
FB_SIZE = 0x1000
LUT_ADDR = 0x770000
LUT_SIZE = 0x10200
HELPER_BASE = 0x790000
END = 0x796000

FB_SEED = bytes(((i * 73) ^ (i >> 4) ^ 0x3c) & 0xff for i in range(FB_SIZE))
LUT_SEED = bytes(((i * 131) ^ (i >> 3) ^ 0x5a) & 0xff for i in range(LUT_SIZE))


def line_cases():
    return [
        # Single pixel & exact horizontal / vertical
        dict(name='single-pixel', w=64, clip=(0, 0, 63, 47), x0=10, y0=12, x1=10, y1=12,
             color=5, shade0=0x0300, shade1=0x0300, lut_off=0x000),
        dict(name='horizontal-right', w=64, clip=(0, 0, 63, 47), x0=4, y0=7, x1=20, y1=7,
             color=9, shade0=0x0100, shade1=0x1f00, lut_off=0x000),
        dict(name='horizontal-reversed', w=64, clip=(0, 0, 63, 47), x0=20, y0=7, x1=4, y1=7,
             color=9, shade0=0x1f00, shade1=0x0100, lut_off=0x000),
        dict(name='vertical-down', w=64, clip=(0, 0, 63, 47), x0=15, y0=3, y1=18, x1=15,
             color=11, shade0=0x0200, shade1=0x1400, lut_off=0x000),
        dict(name='vertical-up', w=64, clip=(0, 0, 63, 47), x0=15, y0=18, x1=15, y1=3,
             color=11, shade0=0x1400, shade1=0x0200, lut_off=0x000),
        # down_steep: quotients 1, 2, 3, 4, 5, 10
        dict(name='down-steep-q1', w=64, clip=(0, 0, 63, 47), x0=2, y0=2, x1=12, y1=12,
             color=3, shade0=0x0040, shade1=0x0f80, lut_off=0x000),
        dict(name='down-steep-q1-frac', w=64, clip=(0, 0, 63, 47), x0=2, y0=2, x1=10, y1=16,
             color=4, shade0=0x00c0, shade1=0x1e20, lut_off=0x000),
        dict(name='down-steep-q2', w=64, clip=(0, 0, 63, 47), x0=4, y0=1, x1=9, y1=14,
             color=6, shade0=0x0500, shade1=0x2300, lut_off=0x000),
        dict(name='down-steep-q3', w=64, clip=(0, 0, 63, 47), x0=8, y0=1, x1=11, y1=14,
             color=7, shade0=0x1800, shade1=0x0200, lut_off=0x000),
        dict(name='down-steep-q4', w=64, clip=(0, 0, 63, 47), x0=12, y0=1, x1=15, y1=19,
             color=8, shade0=0x0100, shade1=0x2f00, lut_off=0x000),
        dict(name='down-steep-general-q6', w=64, clip=(0, 0, 63, 47), x0=20, y0=1, x1=23, y1=28,
             color=12, shade0=0x0000, shade1=0x3c00, lut_off=0x000),
        # down_shallow: quotients 1, 2, 3, 4, 6
        dict(name='down-shallow-q1-frac', w=64, clip=(0, 0, 63, 47), x0=2, y0=3, x1=18, y1=12,
             color=2, shade0=0x0200, shade1=0x1700, lut_off=0x000),
        dict(name='down-shallow-q2', w=64, clip=(0, 0, 63, 47), x0=1, y0=4, x1=14, y1=9,
             color=5, shade0=0x0380, shade1=0x2410, lut_off=0x000),
        dict(name='down-shallow-q3', w=64, clip=(0, 0, 63, 47), x0=1, y0=10, x1=18, y1=14,
             color=10, shade0=0x2500, shade1=0x0100, lut_off=0x000),
        dict(name='down-shallow-q4', w=64, clip=(0, 0, 63, 47), x0=1, y0=20, x1=23, y1=24,
             color=13, shade0=0x0100, shade1=0x3100, lut_off=0x000),
        dict(name='down-shallow-general-q7', w=64, clip=(0, 0, 63, 47), x0=1, y0=30, x1=35, y1=34,
             color=14, shade0=0x00f0, shade1=0x20f0, lut_off=0x000),
        # up_steep: quotients 1, 2, 3, 4, 6
        dict(name='up-steep-q1-frac', w=64, clip=(0, 0, 63, 47), x0=3, y0=20, x1=12, y1=4,
             color=1, shade0=0x0200, shade1=0x2200, lut_off=0x000),
        dict(name='up-steep-q2', w=64, clip=(0, 0, 63, 47), x0=6, y0=22, x1=11, y1=7,
             color=4, shade0=0x1f00, shade1=0x0400, lut_off=0x000),
        dict(name='up-steep-q3', w=64, clip=(0, 0, 63, 47), x0=10, y0=25, x1=13, y1=10,
             color=7, shade0=0x0150, shade1=0x1f50, lut_off=0x000),
        dict(name='up-steep-q4', w=64, clip=(0, 0, 63, 47), x0=14, y0=30, x1=17, y1=10,
             color=8, shade0=0x0000, shade1=0x2a00, lut_off=0x000),
        dict(name='up-steep-general-q6', w=64, clip=(0, 0, 63, 47), x0=22, y0=35, x1=25, y1=6,
             color=15, shade0=0x3000, shade1=0x0200, lut_off=0x000),
        # up_shallow: quotients 1, 2, 3, 4, 7
        dict(name='up-shallow-q1-frac', w=64, clip=(0, 0, 63, 47), x0=2, y0=18, x1=19, y1=8,
             color=2, shade0=0x0400, shade1=0x2600, lut_off=0x000),
        dict(name='up-shallow-q2', w=64, clip=(0, 0, 63, 47), x0=3, y0=24, x1=18, y1=17,
             color=6, shade0=0x1900, shade1=0x0300, lut_off=0x000),
        dict(name='up-shallow-q3', w=64, clip=(0, 0, 63, 47), x0=2, y0=30, x1=22, y1=25,
             color=9, shade0=0x0080, shade1=0x2080, lut_off=0x000),
        dict(name='up-shallow-q4', w=64, clip=(0, 0, 63, 47), x0=2, y0=36, x1=26, y1=31,
             color=11, shade0=0x0100, shade1=0x1b00, lut_off=0x000),
        dict(name='up-shallow-general-q7', w=64, clip=(0, 0, 63, 47), x0=1, y0=42, x1=42, y1=37,
             color=12, shade0=0x0500, shade1=0x3500, lut_off=0x000),
        # Reversed x0 > x1 with shade swap and non-aligned lookup base (tests carry into bh!)
        dict(name='reversed-shade-carry', w=64, clip=(0, 0, 63, 47), x0=40, y0=5, x1=10, y1=20,
             color=13, shade0=0x01e0, shade1=0x24d0, lut_off=0x055),
        dict(name='shade-16bit-wrap', w=64, clip=(0, 0, 63, 47), x0=5, y0=5, x1=35, y1=15,
             color=7, shade0=0xfe00, shade1=0x10500, lut_off=0x000),
        # Subpixel negative endpoints and alternate pitch
        dict(name='width-48-subpixel', w=48, clip=(2, 2, 45, 35), x0=-3, y0=-2, x1=30, y1=28,
             color=10, shade0=0x0100, shade1=0x1d00, lut_off=0x000, sub_x0=0x7f, sub_y0=0xff),
        # All 6 clip branches + multi-edge clips
        dict(name='clip-left', w=64, clip=(10, 5, 50, 40), x0=-8, y0=12, x1=30, y1=28,
             color=5, shade0=0x0200, shade1=0x2200, lut_off=0x000),
        dict(name='clip-right', w=64, clip=(10, 5, 40, 40), x0=15, y0=10, x1=65, y1=32,
             color=6, shade0=0x0300, shade1=0x1d00, lut_off=0x000),
        dict(name='clip-down-bottom', w=64, clip=(5, 5, 55, 25), x0=10, y0=10, x1=42, y1=55,
             color=7, shade0=0x0100, shade1=0x2500, lut_off=0x000),
        dict(name='clip-down-top', w=64, clip=(5, 15, 55, 40), x0=10, y0=-5, x1=40, y1=35,
             color=8, shade0=0x0400, shade1=0x2000, lut_off=0x000),
        dict(name='clip-up-bottom', w=64, clip=(5, 5, 55, 28), x0=10, y0=50, x1=45, y1=10,
             color=9, shade0=0x0200, shade1=0x1e00, lut_off=0x000),
        dict(name='clip-up-top', w=64, clip=(5, 15, 55, 42), x0=10, y0=38, x1=45, y1=-6,
             color=10, shade0=0x0600, shade1=0x2600, lut_off=0x000),
        dict(name='clip-all-four-down', w=64, clip=(10, 10, 40, 30), x0=-10, y0=-8, x1=70, y1=52,
             color=12, shade0=0x0000, shade1=0x3000, lut_off=0x000),
        dict(name='clip-all-four-up', w=64, clip=(10, 10, 40, 30), x0=-12, y0=48, x1=68, y1=-10,
             color=14, shade0=0x3000, shade1=0x0000, lut_off=0x000),
        # All 4 cull cases
        dict(name='cull-left', w=64, clip=(10, 5, 50, 40), x0=-20, y0=10, x1=5, y1=25,
             color=3, shade0=0x0100, shade1=0x0900, lut_off=0x000),
        dict(name='cull-right', w=64, clip=(10, 5, 40, 40), x0=45, y0=10, x1=60, y1=25,
             color=3, shade0=0x0100, shade1=0x0900, lut_off=0x000),
        dict(name='cull-above', w=64, clip=(10, 15, 50, 40), x0=15, y0=2, x1=35, y1=12,
             color=3, shade0=0x0100, shade1=0x0900, lut_off=0x000),
        dict(name='cull-below', w=64, clip=(10, 5, 50, 25), x0=15, y0=30, x1=35, y1=42,
             color=3, shade0=0x0100, shade1=0x0900, lut_off=0x000),
    ]


class LineOracle:
    def __init__(self, root, owner_manifest, *, kind, entry, extent, body_hash,
                 work_va, work_size, steps_va, steps_size, width_steps_va,
                 helper_names, data_map):
        self.kind = kind
        self.entry = entry
        self.work_va = work_va
        self.work_size = work_size
        self.steps_va = steps_va
        self.steps_size = steps_size
        self.width_steps_va = width_steps_va
        self.root = root
        self.target, raw = load_target(root)
        self.pe = pefile.PE(data=raw)
        self.image = self.pe.get_memory_mapped_image()
        body = self.pe.get_data(entry - BASE, extent)
        assert hashlib.sha256(body).hexdigest() == body_hash
        mf = json.loads(Path(owner_manifest).read_text())
        item = mf['objects']['decomp/src/lisa3d.c']
        coff = Coff((root / item['object']).read_bytes())
        self.helper_addrs = {}
        self.targets = {}
        addr = HELPER_BASE
        for name in helper_names:
            self.helper_addrs[name] = addr
            self.targets[name] = addr
            addr += 0x1000
        self.helpers = {}
        self.data_targets = dict(data_map)
        all_data = {
            '_g_lisaRasterCommandClip': CLIP_VA,
            '_g_lisaRasterCommandFrame': FRAME_VA,
            '_g_lisaRasterCommandLookup': LOOKUP_VA,
            '_g_lisaRasterizerWidth': WIDTH_VA,
            '_g_lisaRowOffsets': ROWS_VA,
            **data_map,
        }
        for name, a in self.helper_addrs.items():
            code, refs = coff.function(name)
            calls = {n: self.targets[n] for _, n, k in refs if k == 20}
            data = {n: all_data[n] for _, n, k in refs if k == 6}
            self.helpers[name] = (a, bind_body((code, refs), a, calls, data))

    def _pack_cmd(self, case):
        x0 = ((case['x0'] << 8) + case.get('sub_x0', 0)) & 0xffffffff
        y0 = ((case['y0'] << 8) + case.get('sub_y0', 0)) & 0xffffffff
        x1 = (case['x1'] << 8) & 0xffffffff
        y1 = (case['y1'] << 8) & 0xffffffff
        if self.kind == 'flat':
            return struct.pack('<9I', 11, x0, y0, 0, x1, y1, 0,
                               case['color'] & 0xff, (case['shade0'] & 0xff) << 8)
        if self.kind == 'shaded':
            return struct.pack('<10I', 12, x0, y0, 0, x1, y1, 0,
                               case['color'] & 0xff,
                               case['shade0'] & 0xffffffff, case['shade1'] & 0xffffffff)
        assert self.kind == 'lookup'
        # Align lookup_base to 64KB boundary for deterministic page addressing.
        base = LUT_ADDR + (case['color'] << 8)
        return struct.pack('<10I', 13, x0, y0, 0, x1, y1, 0,
                           base & 0xffffffff,
                           case['shade0'] & 0xffffffff, case['shade1'] & 0xffffffff)

    def _run_one(self, emu, case, is_orig):
        cpu = emu.uc
        cpu.mem_protect(HEAP, END - HEAP, UC_PROT_ALL)
        cpu.mem_write(FB_ADDR, FB_SEED)
        cpu.mem_write(LUT_ADDR, LUT_SEED)
        cpu.mem_write(CMD_ADDR, self._pack_cmd(case))
        w = case['w']
        cpu.mem_write(CLIP_VA, struct.pack('<4i', *case['clip']))
        cpu.mem_write(FRAME_VA, struct.pack('<I', FB_ADDR))
        cpu.mem_write(LOOKUP_VA, struct.pack('<I', LUT_ADDR + case['lut_off']))
        cpu.mem_write(WIDTH_VA, struct.pack('<i', w))
        cpu.mem_write(ROWS_VA, struct.pack('<64I', *[y * w for y in range(64)]))
        cpu.mem_write(self.width_steps_va, struct.pack('<2i', w + 1, 1 - w))
        cpu.mem_write(self.work_va, b'\xcc' * self.work_size)
        cpu.mem_write(self.steps_va, b'\xdd' * self.steps_size)
        if self.kind == 'flat':
            cpu.mem_write(0x4afe04, b'\xee')

        sp = emu.stack_addr
        for reg, val in zip(PRESERVED, VALUES):
            cpu.reg_write(reg, val)
        cpu.reg_write(UC_X86_REG_EAX, 0x11111111)
        cpu.reg_write(UC_X86_REG_ECX, 0x22222222)
        cpu.reg_write(UC_X86_REG_EDX, 0x33333333)
        cpu.reg_write(UC_X86_REG_EFLAGS, 0x202)
        cpu.reg_write(UC_X86_REG_ESP, sp)
        if is_orig:
            cpu.reg_write(UC_X86_REG_ESI, CMD_ADDR)
            cpu.emu_start(self.entry, LOOP_EXIT, count=500000)
            assert cpu.reg_read(UC_X86_REG_EIP) == LOOP_EXIT
            assert cpu.reg_read(UC_X86_REG_ESP) == sp
            assert cpu.reg_read(UC_X86_REG_EDI) == VALUES[2]
        else:
            cpu.mem_write(sp, struct.pack('<2I', STOP, CMD_ADDR))
            cpu.emu_start(CANDIDATE, STOP, count=500000)
            assert cpu.reg_read(UC_X86_REG_EIP) == STOP
            assert cpu.reg_read(UC_X86_REG_ESP) == sp + 4
            for reg, val in zip(PRESERVED, VALUES):
                assert cpu.reg_read(reg) == val

        fb = bytes(cpu.mem_read(FB_ADDR, FB_SIZE))
        work = bytes(cpu.mem_read(self.work_va, self.work_size))
        steps = bytes(cpu.mem_read(self.steps_va, self.steps_size))
        # Mask out minor_remaining in steps? No, both original and C end at 0!
        extra = bytes(cpu.mem_read(0x4afe04, 1)).hex() if self.kind == 'flat' else ''
        return dict(
            final=dict(
                fb=hashlib.sha256(fb).hexdigest(),
                work=work.hex(),
                steps=steps.hex(),
                extra=extra,
            ),
            accesses=dict(count=1, sha256=hashlib.sha256(fb + work + steps).hexdigest()),
        )

    def compare(self, bodies):
        orig_emu = ReusableEmulator(BASE, self.image, ((HEAP, b'\x00' * (END - HEAP), UC_PROT_ALL),))
        cand_emus = {}
        for name, body in bodies.items():
            emu = ReusableEmulator(BASE, self.image, ((HEAP, b'\x00' * (END - HEAP), UC_PROT_ALL),))
            for _, (addr, code) in self.helpers.items():
                emu.uc.mem_write(addr, code)
            emu.uc.mem_write(CANDIDATE, body)
            cand_emus[name] = emu
        rows = []
        for case in line_cases():
            orig = self._run_one(orig_emu, case, True)
            variants = {n: self._run_one(emu, case, False) for n, emu in cand_emus.items()}
            rows.append(row(case['name'], orig, variants))
        return rows
