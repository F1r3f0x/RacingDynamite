"""Compare the two texture-span workspaces and their native call boundaries."""
from itertools import product
import struct

import pefile
from unicorn import (Uc, UcError, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE,
                     UC_HOOK_MEM_INVALID, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE, UC_PROT_READ)
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_EBX, UC_X86_REG_ECX, UC_X86_REG_EDX,
                               UC_X86_REG_EDI, UC_X86_REG_ESI, UC_X86_REG_EFLAGS, UC_X86_REG_EIP, UC_X86_REG_ESP)

from table_init.contract import BASE, CANDIDATE, PRESERVED, STACK, STOP, VALUES, digest, read_word, row, words
from windows_tracking import load_target

TARGET = 0x741000
TEXTURE, LOOKUP, PIXELS, LEFT = 0x760000, 0x770000, 0x780000, 0x780200
TEXELS = bytes((i ^ (i >> 8) ^ (i >> 4)) & 0xff for i in range(65536))
LOOKUPS = bytes((i >> 8) * 3 + (i & 0xff) & 0xff for i in range(65536))
SPECS = {
    'Gfx_SetTriangleSpanState': (0x45c990, 24, 'bc5e0b937897780cefd8d87d3b95fff67e75ef98d1a91d60e0d2ceb368f0b9b8',
                                 'Gfx_SetTriangleSpanCore'),
    'Gfx_SetTriangleSpanCore': (0x467f1c, 38, 'd7b77c5b6446f23ae6be7ab2cb3e5034585cfe71362cf792222dd3003f3ed05c', None),
    'Gfx_DrawTriangleSpan': (0x45c9b0, 32, 'e3dbc55544ab3db0f77135a83fac72ff4ba1293984655e31b72723eb1be5bf0d',
                             'Gfx_DrawTriangleSpanCore'),
    'Gfx_DrawTriangleSpanCore': (0x467f42, 85, '2d40bc4ff2b77b85bdba551897c8fc3ad8cf7437670fa2bff0afaa59aa827309', None),
    'Gfx_DrawClippedTriangleSpan': (0x45c9d0, 28, 'fa88078708ae1fc6bd627bf2fd66459e95f5595bcc828ec82e108d4d7b2bf31e',
                                    'Gfx_DrawClippedTriangleSpanCore'),
    'Gfx_DrawClippedTriangleSpanCore': (0x467f97, 53, 'b5ca9a8fa2762fafec0f0b81c28c95a7136d797e931800496e82aa6d7607fbab', None),
    'Gfx_SetWorkspaceATriangleSpanState': (0x45d7e0, 20, 'b44a68c97f162d2529a4c675b0b063d311c240ea0f7fee2b016b3b3edc667cd2',
                                           'Gfx_SetWorkspaceATriangleSpanCore'),
    'Gfx_SetWorkspaceATriangleSpanCore': (0x468030, 32, '7e0f2a9e97ff168747a5b4303cb0903be73a4b4658b9cdb95b40b0ec17dfd2d0', None),
    'Gfx_DrawWorkspaceATriangleSpan': (0x45d800, 32, '9417fc7bfab5bfc310affbac2cb9e0f47ec3e6ebd52cb9a218d3873467d746a6',
                                       'Gfx_DrawWorkspaceATriangleSpanCore'),
    'Gfx_DrawWorkspaceATriangleSpanCore': (0x468050, 118, '83ce90f853837fb3ba06d863c4a0411ffd61618d479fea50d8b4b788376cc632', None),
    'Gfx_DrawWorkspaceAClippedTriangleSpan': (0x45d820, 28, '2b8f4fe6957fecf632ed99781d89d42316878a56a1fe65fed6c8cf20b81c1613',
                                              'Gfx_DrawWorkspaceAClippedTriangleSpanCore'),
    'Gfx_DrawWorkspaceAClippedTriangleSpanCore': (0x4680c6, 92, '4a669ae06b40d9562996cbc52da881c4d85877b5194eee5836628ad447b75826', None),
}


ORIGINAL_CALLS = {
    'Gfx_SetTriangleSpanCore': 0x45c9a1,
    'Gfx_DrawTriangleSpanCore': 0x45c9c7,
    'Gfx_DrawClippedTriangleSpanCore': 0x45c9e3,
    'Gfx_SetWorkspaceATriangleSpanCore': 0x45d7ed,
    'Gfx_DrawWorkspaceATriangleSpanCore': 0x45d817,
    'Gfx_DrawWorkspaceAClippedTriangleSpanCore': 0x45d833,
}


def scan_direct_references(pe, target):
    sites = []
    for section in pe.sections:
        if not section.Characteristics & 0x20000000:
            continue
        data = section.get_data()
        for offset, opcode in enumerate(data[:-4]):
            if opcode in (0xe8, 0xe9):
                address = BASE + section.VirtualAddress + offset
                displacement, = struct.unpack_from('<i', data, offset + 1)
                if address + 5 + displacement == target:
                    sites.append(address)
    return sites


class Oracle:
    def __init__(self, root, function):
        self.function = function
        self.entry, length, expected, child = SPECS[function]
        self.setup = function.startswith('Gfx_Set')
        self.workspace = 'WorkspaceA' in function
        self.clipped = 'Clipped' in function
        self.original_register_args = ((UC_X86_REG_EAX, UC_X86_REG_EBX, UC_X86_REG_ECX)
                                       if self.workspace else (UC_X86_REG_EAX, UC_X86_REG_EBX, UC_X86_REG_ECX, UC_X86_REG_EDX)) if self.setup else (
                                           (UC_X86_REG_EDI, UC_X86_REG_ESI, UC_X86_REG_ECX, UC_X86_REG_EBX)
                                           + (() if self.clipped else (UC_X86_REG_EAX,)))
        self.child = SPECS[child][0] if child else None
        self.targets = {'_' + child: TARGET} if child else {}
        self.state = 0x4baefc if self.workspace else 0x4bad60
        self.left_sample = self.state + 16
        if self.workspace:
            data = dict(_g_triangleSpanWorkspaceAByteStep=self.state,
                        _g_triangleSpanWorkspaceAPackedStep=self.state+4,
                        _g_triangleSpanWorkspaceATextureWord=self.state+8)
            sample_label = '_g_triangleSpanWorkspaceALeftSample'
        else:
            data = dict(_g_triangleSpanByteStepStorage=self.state, _g_triangleSpanPackedStep=self.state+4,
                        _g_triangleSpanTextureWord=self.state+8, _g_triangleSpanLookupWord=self.state+12)
            sample_label = '_g_triangleSpanLeftSampleStorage'
        if not self.setup and not self.clipped:
            data[sample_label] = self.left_sample
        self.data_targets = {} if child else data

        self.target, raw = load_target(root)
        pe = pefile.PE(data=raw)
        assert pe.OPTIONAL_HEADER.ImageBase == BASE
        assert digest(pe.get_data(self.entry - BASE, length)) == expected
        self.image = pe.get_memory_mapped_image()
        self.image_size = pe.OPTIONAL_HEADER.SizeOfImage
        if child:
            rva, size, sha, _ = SPECS[child]
            assert digest(pe.get_data(rva - BASE, size)) == sha
            site = ORIGINAL_CALLS[child]
            opcode, offset = struct.unpack_from('<Bi', self.image, site - BASE)
            assert opcode == 0xe8 and site + 5 + offset == self.child
        else:
            assert scan_direct_references(pe, self.entry) == [ORIGINAL_CALLS[function]]
            assert all(struct.unpack('<I', pe.get_data(entry.rva, 4))[0] != self.entry
                       for block in pe.DIRECTORY_ENTRY_BASERELOC for entry in block.entries
                       if entry.type == 3)

    def args(self, case):
        if self.setup:
            v, u = case.get('gradients', (0x12345678, 0x11223344))
            return (v, u, case.get('texture', TEXTURE + 0x1234)) + (() if self.workspace else (LOOKUP + 0x5566,))
        return (case.get('destination', PIXELS + 0x100), case.get('count', 9), case.get('packed', 0x12345678),
                case.get('integer', 0x4321)) + (() if self.clipped else (case.get('left', LEFT),))

    def capture(self, code, case, linked_core=None):
        e = Uc(UC_ARCH_X86, UC_MODE_32)
        e.mem_map(BASE, self.image_size)
        e.mem_write(BASE, self.image)
        e.mem_map(TEXTURE, 0x10000)
        e.mem_write(TEXTURE, TEXELS)
        e.mem_map(LOOKUP, 0x10000)
        e.mem_write(LOOKUP, LOOKUPS)
        e.mem_map(PIXELS, 0x2000)
        e.mem_write(PIXELS, bytes(range(256)) * 32)
        e.mem_write(LEFT, words(case.get('left_v', 0x9087), case.get('left_u', 0x4567), 0))
        e.mem_write(self.state, words(case.get('step', 0x98abcdef), case.get('packed_step', 0xff008900),
                                     case.get('texture', TEXTURE+0x1234), case.get('lookup', LOOKUP+0x5566),
                                     0x123abc45))
        e.mem_map(STACK & ~4095, 4096)
        e.reg_write(UC_X86_REG_ESP, STACK)
        e.reg_write(UC_X86_REG_EFLAGS, 0x202)
        for reg, value in zip(PRESERVED, VALUES):
            e.reg_write(reg, value)
        args = self.args(case)
        e.mem_write(STACK, words(STOP, *args))
        if code is not None:
            e.mem_map(CANDIDATE, 4096)
            e.mem_write(CANDIDATE, code)
        elif self.child is None:
            for reg, value in zip(self.original_register_args, args):
                e.reg_write(reg, value & 0xffffffff)
        if case.get('readonly'):
            e.mem_protect(PIXELS, 0x2000, UC_PROT_READ)

        trace, faults, forwards = [], [], []
        def access(uc, _kind, address, width, value, op):
            if op == 'read':
                value = int.from_bytes(uc.mem_read(address, width), 'little')
            trace.append((op, address, width, value & ((1 << (width*8)) - 1)))

        def fault(_engine, kind, address, width, _value, _data):
            faults.append((kind, address, width))
            return False

        def forward(engine, _pc, _width, _data):
            if code is None:
                values = tuple(engine.reg_read(reg) for reg in self.original_register_args)
            else:
                sp = engine.reg_read(UC_X86_REG_ESP)
                values = tuple(read_word(engine, sp + 4*i) for i in range(1, len(args)+1))
            trace.append(('forward', *values))
            forwards.append(values)

        regions = ((self.state, 20), (TEXTURE, 0x10000), (LOOKUP, 0x10000), (PIXELS, 0x2000))
        if self.child:
            if code is not None:
                e.mem_map(TARGET, 4096)
                e.mem_write(TARGET, linked_core or b'\xc3')
            elif linked_core is None:
                e.mem_write(self.child, b'\xc3')
            address = TARGET if code is not None else self.child
            if linked_core is None:
                e.hook_add(UC_HOOK_CODE, forward, begin=address, end=address)
        for start, length in regions:
            e.hook_add(UC_HOOK_MEM_READ, access, 'read', begin=start, end=start+length-1)
            e.hook_add(UC_HOOK_MEM_WRITE, access, 'write', begin=start, end=start+length-1)
        e.hook_add(UC_HOOK_MEM_INVALID, fault)
        try:
            e.emu_start(self.entry if code is None else CANDIDATE, STOP, count=50000)
        except UcError:
            if not faults:
                raise
        returned = e.reg_read(UC_X86_REG_EIP) == STOP
        if returned:
            assert e.reg_read(UC_X86_REG_ESP) == STACK+4
            if self.child or code is not None:
                assert tuple(e.reg_read(reg) for reg in PRESERVED) == VALUES
            if self.child:
                assert e.mem_read(STACK+4,len(args)*4) == words(*args)
        elif not faults:
            raise ValueError('Missing span return or fault')
        return dict(final=dict(returned=returned, faults=faults, forwards=forwards,
                               state=e.mem_read(self.state,20).hex(),
                               contents=[digest(e.mem_read(start,length)) for start,length in regions[1:]]),
                    accesses=trace)

    def cases(self):
        if self.setup:
            return [dict(gradients=(v,u)) for v,u in product(
                (0, 1, 0x7fffffff, 0x80000000, 0xffffffff, 0x08123456),
                (0, 1, 0x7fffffff, 0x80000000, 0xffffffff, 0x10123456))]
        cases = [dict(count=n, packed_step=step, integer=value, packed=uv)
                 for n, (step, value, uv) in product(
                    (-2147483648, -18, -1, 0, 1, 2, 3, 4, 5, 8, 9, 15, 26, 64),
                    ((0, 0x1218, 0x7422f000), (0x82123456, 0xffff, 0x12345678),
                     (0xffffffff, 0x20, 0xffffff01), (0x80ffffff, 0x3322, 0x7fffffff)))]
        if self.child is None:
            cases.extend(({}, {'destination': PIXELS+0x1ffe}, {'readonly': True}, {'destination': 1},
                          {'left': 1}, {'left': PIXELS+0x1ffc}, {'texture': 0x7a0000}, {'lookup': 0x7a0000},
                          {'destination': LOOKUP+0x4321}, {'destination': TEXTURE+0x4321},
                          {'destination': self.left_sample+1}, {'destination': self.state+5},
                          {'left': self.state}, {'left': PIXELS+0x100}, {'texture': LOOKUP, 'lookup': TEXTURE+8}))
        return cases

    def compare(self, bodies):
        return [row(str(case), self.capture(None, case), {name: self.capture(body, case) for name, body in bodies.items()})
                for case in self.cases()]
