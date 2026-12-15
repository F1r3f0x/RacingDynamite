"""Compare endpoint clamping, ordered gradient reads, and first faults."""
from itertools import product
from random import Random
import struct
import json

from build_directplay_imports import archive_records
from matching_build import toolchain
from matching_core import Coff

import pefile
from unicorn import (Uc, UcError, UC_ARCH_X86, UC_MODE_32, UC_HOOK_MEM_INVALID,
                     UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE, UC_PROT_READ, UC_HOOK_INTR)
from unicorn.x86_const import UC_X86_REG_ESI, UC_X86_REG_ESP, UC_X86_REG_EIP, UC_X86_REG_EFLAGS
from table_init.contract import BASE, STACK, CANDIDATE, STOP, PRESERVED, VALUES, digest, row, words
from windows_tracking import load_target

HELPER = 0x750000
ENTRY = 0x64f270
SHA = '6c18e8828be874b0f51f9f8e808820be102209247fa3746bbccfae3fed7361c3'
VIEWPORT, GRADIENTS = 0x63f2b0, 0x4bada4
SPLIT = 0x4baec8
AREA, EDGE, END = 0x760000, 0x760100, 0x761000
DATA = {'_g_triangleViewportState': VIEWPORT, '_g_triangleTextureGradients': GRADIENTS, '_g_triangleEdgeSplit': SPLIT}


class Oracle:
    targets = {'__allmul': HELPER}
    data_targets = DATA

    def __init__(self, root):
        from raster_gradients.original_pixels import verify
        verify(root)
        relative = 'lib/LIBC.LIB'
        archive = (toolchain(root)/relative).read_bytes()
        assert digest(archive) == json.loads((root/'decomp/toolchain.lock.json').read_bytes())['files'][relative]
        records = {offset: (name, member) for offset, name, member in archive_records(archive)}
        name, member = records[359162]
        assert digest(member) == 'e7d326d75a30de41279408e5781707ea6af792b720bd33bceef874bed32edc2c'
        obj = Coff(member)
        defined = [(s['name'], s['value'], s['section']) for s in obj.symbols.values()
                   if s['storage'] == 2 and s['section'] > 0]
        text, empty = obj.sections
        self.helper = text['data']
        assert defined == [('__allmul', 0, 1)] and not empty['size'] and not text['relocations']
        assert len(self.helper) == 52 and digest(self.helper) == '3d0898d998acc8af3ea17032ff56fd1b963c685b072f669c52d4b8267f9d0a78'
        self.runtime = {'__allmul': ('llmul.obj', self.helper)}
        self.target, raw = load_target(root)
        pe = pefile.PE(data=raw)
        assert digest(pe.get_data(ENTRY-BASE, 537)) == SHA
        sites = []
        for section in pe.sections:
            code = section.get_data()
            for i in range(len(code)-4):
                if code[i] in (0xe8, 0xe9):
                    address = BASE + section.VirtualAddress + i
                    if address+5+struct.unpack_from('<i', code, i+1)[0] == ENTRY:
                        sites.append(address)
        assert sites == [0x64efdd, 0x64f0fd]
        assert all(struct.unpack('<I', pe.get_data(reloc.rva, 4))[0] != ENTRY
                   for block in pe.DIRECTORY_ENTRY_BASERELOC for reloc in block.entries if reloc.type == 3)
        self.image = pe.get_memory_mapped_image()
        self.image_size = pe.OPTIONAL_HEADER.SizeOfImage

    def capture(self, body, case):
        e = Uc(UC_ARCH_X86, UC_MODE_32)
        e.mem_map(BASE, self.image_size)
        e.mem_write(BASE, self.image)
        e.mem_map(AREA, END-AREA)
        e.mem_write(AREA, b'\xc5'*(END-AREA))
        e.mem_write(VIEWPORT, words(case.get('top', 0), 64, 0, 64, 0, case.get('bottom', 16384), 64, 0, case.get('right', 16384)))
        e.mem_write(GRADIENTS, words(*case.get('gradients', (65536, -32768))))
        e.mem_write(SPLIT, b'\x8e'*40)
        ptr = case.get('edge', EDGE)
        if AREA <= ptr <= END-32 or ptr in (VIEWPORT, GRADIENTS-8, SPLIT, SPLIT+8):
            values = case.get('values', (512, 100, 1000, 2000, 128, 256, 100000, 200000))
            e.mem_write(ptr, words(*values))
        e.mem_map(STACK & ~4095, 4096)
        e.mem_write(STACK, words(STOP, ptr))
        e.reg_write(UC_X86_REG_ESP, STACK)
        e.reg_write(UC_X86_REG_EFLAGS, 0x202)
        for reg, value in zip(PRESERVED, VALUES):
            e.reg_write(reg, value)
        if body is None:
            e.reg_write(UC_X86_REG_ESI, ptr)
        else:
            e.mem_map(CANDIDATE, 4096)
            e.mem_write(CANDIDATE, body)
            e.mem_map(HELPER, 4096)
            e.mem_write(HELPER, self.helper)
        if case.get('readonly'):
            e.mem_protect(AREA, END-AREA, UC_PROT_READ)
        accesses, faults, interrupts = [], [], []

        def access(uc, _kind, address, size, value, op):
            if op == 'read':
                value = int.from_bytes(uc.mem_read(address, size), 'little')
            accesses.append((op, address, size, value & ((1 << (size*8))-1)))

        def fault(_uc, kind, address, size, _value, _data):
            faults.append((kind, address, size))
            return False

        regions = ((AREA, END-AREA), (VIEWPORT, 36), (GRADIENTS-8, 40), (SPLIT, 40))
        for start, size in regions:
            e.hook_add(UC_HOOK_MEM_READ, access, 'read', begin=start, end=start+size-1)
            e.hook_add(UC_HOOK_MEM_WRITE, access, 'write', begin=start, end=start+size-1)
        def interrupt(uc, number, _data):
            interrupts.append(number)
            uc.emu_stop()

        e.hook_add(UC_HOOK_INTR, interrupt)
        e.hook_add(UC_HOOK_MEM_INVALID, fault)
        try:
            e.emu_start(ENTRY if body is None else CANDIDATE, STOP, count=100000)
        except UcError:
            if not faults:
                raise
        returned = e.reg_read(UC_X86_REG_EIP) == STOP
        if returned:
            assert e.reg_read(UC_X86_REG_ESP) == STACK+4
            for reg, value in zip(PRESERVED, VALUES):
                if body is None and reg == UC_X86_REG_ESI:
                    value = ptr
                assert e.reg_read(reg) == value
        else:
            assert faults or interrupts
        return dict(final=dict(returned=returned, faults=faults, interrupts=interrupts,
                    contents=[digest(e.mem_read(start, size)) for start, size in regions]), accesses=accesses)

    def compare(self, bodies):
        cases = [{}, {'edge': 0}, {'edge': END-28}, {'readonly': True},
                 {'edge': VIEWPORT}, {'edge': GRADIENTS-8}, {'edge': SPLIT}, {'edge': SPLIT+8}]
        for x0, x1, heights in product((-16384, 0, 8192, 16384, 20480),
                                      (-16384, 0, 8192, 16384, 20480),
                                      ((100, 2000), (-256, 17000), (100, 100))):
            cases.append(dict(values=(x0, heights[0], x1, heights[1], 128, 256, 100000, 200000)))
        rng = Random(ENTRY)
        cases.extend(dict(top=rng.getrandbits(32), bottom=rng.getrandbits(32), right=rng.getrandbits(32),
                          gradients=tuple(rng.getrandbits(32) for _ in range(2)),
                          values=tuple(rng.getrandbits(32) for _ in range(8))) for _ in range(256))
        return [row(str(case), self.capture(None, case),
                    {name: self.capture(body, case) for name, body in bodies.items()}) for case in cases]
