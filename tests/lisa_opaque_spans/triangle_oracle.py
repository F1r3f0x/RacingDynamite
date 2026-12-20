"""Shared differential oracle for wrapped-UV (0x52050) and textured (0x52800) triangles."""
import hashlib
import json
from pathlib import Path
import struct
import sys

import pefile

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from unicorn import UC_PROT_ALL
from unicorn.x86_const import UC_X86_REG_EFLAGS, UC_X86_REG_ESP, UC_X86_REG_FPTAG
from lisa_gradient.runtime import authenticate
from matching_core import Coff
from port_harness_v2 import ReusableEmulator, execute_reusable
from port_leaf_contract import bind_body
from table_init.contract import BASE, CANDIDATE, PRESERVED, STACK, STOP, VALUES, row, words
from windows_tracking import load_target

LABELS = (0x455a89, 0x455a6c, 0x455a7e, 0x455a72, 0, 0, 0, 0, 0x455a36, 0x455a02, 0x455a1e, 0x455a11)
CHILDREN = {
    '_Lisa_InitRasterGradients': 0x64e000,
    '_Lisa_BuildRasterPackets': 0x64e200,
    '_Lisa_BuildRasterLeftEdges': 0x64e240,
    '_Lisa_BuildClippedRasterPackets': 0x64e270,
    '_Lisa_BuildClippedRasterLeftEdges': 0x64e380,
    '_Lisa_DrawOpaqueSpanRows': 0x4559a8,
}

HEAP = 0x1000000
RAM_SIZE = 0x100000
FB_OFF = 0x10000
PKT_OFF = 0x1000
UV_OFF = 0x3000
TEX_OFF = 0x80000
WSA_OFF = 0x60000
WSB_OFF = 0x64000

CHILD_CODE_BASE = 0x760000

DATA = {
    '_g_lisaOpaqueTexturePage': 0x4ba5bc,
    '_g_lisaRasterClipBottomBound': 0x49ca38,
    '_g_lisaRasterClipLeftFixed': 0x49ca2c,
    '_g_lisaRasterClipRightBound': 0x49ca34,
    '_g_lisaRasterClipTopBound': 0x49ca30,
    '_g_lisaRasterCommandFrame': 0x49c9f0,
    '_g_lisaRasterGradientState': 0x4ba5c0,
    '_g_lisaRasterParentEdge': 0x63b4f0,
    '_g_lisaRasterParentFrameRow': 0x63b510,
    '_g_lisaRasterParentLastIndex': 0x63b514,
    '_g_lisaRasterParentMaximumX': 0x63b554,
    '_g_lisaRasterParentMiddleIndex': 0x63b550,
    '_g_lisaRasterParentMinimumX': 0x63b4e0,
    '_g_lisaRasterTriangle': 0x4ba584,
    '_g_lisaRasterizerDispatch': 0x63b520,
    '_g_lisaRasterizerWidth': 0x49ca3c,
    '_g_lisaRasterizerWorkspaceA': 0x63b51c,
    '_g_lisaRasterizerWorkspaceB': 0x63b518,
}

CASES = [
    ('general-unclipped', dict(verts=[(512, 512), (7680, 2048), (2048, 6912)], uv=[(0, 0), (16000, 2000), (3000, 16000)])),
    ('flat-top', dict(verts=[(512, 512), (7680, 512), (2048, 6912)], uv=[(100, 200), (16000, 200), (3000, 16000)])),
    ('flat-bottom', dict(verts=[(512, 512), (7680, 6912), (2048, 6912)], uv=[(0, 0), (16000, 16000), (3000, 16000)])),
    ('permuted-verts', dict(verts=[(2048, 6912), (512, 512), (7680, 2048)], uv=[(3000, 16000), (0, 0), (16000, 2000)])),
    ('clipped-all-edges', dict(verts=[(-2560, -2304), (18944, 5632), (2048, 20224)], uv=[(0, 0), (16000, 2000), (3000, 16000)])),
    ('clipped-subrect', dict(verts=[(-2560, -2304), (18944, 5632), (2048, 20224)], uv=[(0, 0), (16000, 2000), (3000, 16000)], clip=(5, 3, 55, 57))),
    ('uv-wrap-negative', dict(verts=[(512, 512), (7680, 2048), (2048, 6912)], uv=[(-1, -1), (-20000, 3000), (4000, -16000)])),
    ('offscreen-left', dict(verts=[(-10 * 256, 2 * 256), (-2 * 256, 8 * 256), (-3 * 256, 27 * 256)], uv=[(0, 0), (16000, 2000), (3000, 16000)])),
]


class TexturedTriangleOracle:
    def __init__(self, symbol, entry, extent, opcode, prod_link_path=None):
        self.symbol = symbol
        self.entry = entry
        self.extent = extent
        self.opcode = opcode
        self.target, raw = load_target(ROOT)
        pe = pefile.PE(data=raw)
        assert pe.OPTIONAL_HEADER.ImageBase == BASE
        self.image = pe.get_memory_mapped_image()
        self.seed = bytes(((i * 37) ^ (i >> 5) ^ 0xa7) & 0xff for i in range(RAM_SIZE))
        self.data = dict(DATA)
        self.runtime = authenticate(ROOT)

        # Load compiled C child routines from the linked production build's lisa3d.obj.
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
        self.calls = {}
        pending = list(CHILDREN.keys())
        next_addr = CHILD_CODE_BASE
        addr_map = {}
        for name in pending:
            addr_map[name] = next_addr
            next_addr += 0x4000
        while pending:
            name = pending.pop()
            code, refs = owner.function(name)
            self.functions[name] = (code, refs)
            for _, target, kind in refs:
                if kind == 20 and target not in addr_map:
                    addr_map[target] = next_addr
                    next_addr += 0x4000
                    if target not in self.runtime:
                        pending.append(target)
        self.addr_map = addr_map
        self.child_end = next_addr
        self.calls = {name: addr_map[name] for name in CHILDREN}
        config = json.loads((ROOT / 'decomp/matching.json').read_bytes())['global_symbols']
        self.globals = {}
        for _, refs in self.functions.values():
            for _, target, kind in refs:
                if kind == 6:
                    self.globals[target] = config[target]['va']

    def engine(self, code):
        regions = [(HEAP, bytes(RAM_SIZE), UC_PROT_ALL)]
        if code:
            regions.append((CHILD_CODE_BASE, bytes(self.child_end - CHILD_CODE_BASE), UC_PROT_ALL))
        vm = ReusableEmulator(BASE, self.image, regions, candidate_size=0x4000)
        if code:
            for name, (fcode, frefs) in self.functions.items():
                c_map = {t: self.addr_map[t] for _, t, k in frefs if k == 20}
                d_map = {t: self.globals[t] for _, t, k in frefs if k == 6}
                vm.uc.mem_write(self.addr_map[name], bind_body((fcode, frefs), self.addr_map[name], c_map, d_map))
            for name, (_, rcode) in self.runtime.items():
                if name in self.addr_map:
                    vm.uc.mem_write(self.addr_map[name], rcode)
            vm.uc.mem_write(CANDIDATE, code)
        return vm

    def observe(self, vm, original, verts, uv, clip=(0, 0, 63, 63), pitch=64):
        vm.reset()
        uc = vm.uc
        data = bytearray(self.seed)
        pkt = [self.opcode, verts[0][0], verts[0][1], verts[1][0], verts[1][1],
               verts[2][0], verts[2][1], HEAP + UV_OFF, HEAP + TEX_OFF, 0]
        struct.pack_into('<10I', data, PKT_OFF, *(v & 0xffffffff for v in pkt))
        uv_flat = [c for pair in uv for c in pair]
        struct.pack_into('<6i', data, UV_OFF, *uv_flat)
        vm.write(HEAP, bytes(data))

        left, top, right, bottom = clip
        vm.write(0x4ba5bc, struct.pack('<I', HEAP + TEX_OFF))
        vm.write(0x49c9f0, struct.pack('<I', HEAP + FB_OFF))
        vm.write(0x49ca3c, struct.pack('<I', pitch))
        vm.write(0x49ca0c, struct.pack('<I', left))
        vm.write(0x49ca10, struct.pack('<I', top))
        vm.write(0x49ca18, struct.pack('<I', bottom + 1))
        vm.write(0x49ca2c, struct.pack('<I', left << 8))
        vm.write(0x49ca30, struct.pack('<I', top << 8))
        vm.write(0x49ca34, struct.pack('<I', (right + 1) << 8))
        vm.write(0x49ca38, struct.pack('<I', (bottom + 1) << 8))
        vm.write(0x63b51c, struct.pack('<I', HEAP + WSA_OFF))
        vm.write(0x63b518, struct.pack('<I', HEAP + WSB_OFF))
        vm.write(0x63b520, struct.pack('<12I', *LABELS))

        sp = STACK
        vm.write(sp, words(STOP, HEAP + PKT_OFF))
        uc.reg_write(UC_X86_REG_ESP, sp)
        uc.reg_write(UC_X86_REG_EFLAGS, 0x202)
        uc.reg_write(UC_X86_REG_FPTAG, 0xffff)
        for reg, value in zip(PRESERVED, VALUES):
            uc.reg_write(reg, value)
        execute_reusable(uc, self.entry if original else CANDIDATE, STOP)
        assert uc.reg_read(UC_X86_REG_ESP) == sp + 4
        assert tuple(uc.reg_read(reg) for reg in PRESERVED) == VALUES
        assert not uc.reg_read(UC_X86_REG_EFLAGS) & 0x400
        assert uc.reg_read(UC_X86_REG_FPTAG) == 0xffff

        return dict(
            final=dict(
                fb=hashlib.sha256(bytes(uc.mem_read(HEAP + FB_OFF, 64 * 64))).hexdigest(),
                tri=bytes(uc.mem_read(0x4ba584, 48)).hex(),
                grad=bytes(uc.mem_read(0x4ba5c0, 20)).hex(),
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
