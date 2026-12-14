"""Run the perspective initializer inside the original indirect callback loop."""
import json
import struct

import pefile
from unicorn import UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_FPCW, UC_X86_REG_FPTAG,
                               UC_X86_REG_FPSW, UC_X86_REG_FP7)

from build_directplay_imports import archive_records
from lisa_command_tables import CALLBACKS
from matching_build import toolchain
from matching_core import Coff
from port_leaf_contract import bind_body
from table_init.contract import BASE, CANDIDATE, OriginalImage, digest, execute, row, words
from vendor_runtime import game_map

CW, PC, TEMP, SCALE = 0x4b6334, 0x4b6336, 0x4b6328, 0x4b6318
UNIT, STEPS, RATIOS = 0x47aec0, 0x4b6498, 0x4b6448
BRIDGE, LOOP, LIST, PERSPECTIVE = 0x43e6a0, 0x44f070, 0x4abe6c, 0x453c33
CONTROL = 0x471310
BINDINGS = dict(_g_lisaPerspectiveScale=SCALE, _g_lisaPerspectiveScratch=TEMP,
                _g_lisaPerspectiveSteps=STEPS, _g_lisaPerspectiveReciprocals=RATIOS,
                _g_lisaSavedControlWord=CW, _g_lisaPrecisionControlWord=PC,
                _g_lisaPerspectiveUnitScale=UNIT)


def locked_control(root):
    archive = (toolchain(root) / 'lib/LIBC.LIB').read_bytes()
    lock = json.loads((root / 'decomp/toolchain.lock.json').read_bytes())
    assert digest(archive) == lock['files']['lib/LIBC.LIB']
    member, = [b for off, _, b in archive_records(archive) if off == 851106]
    assert digest(member) == 'b9ef6bf73ecd8912f92990b273435042fa1867105e2bddd807542df70a92b861'
    return Coff(member)


class Perspective(OriginalImage):
    def __init__(self, root):
        super().__init__(root, LOOP, 121, 'c7271e8c8013c7f263c67bfbfa4962bcceb32942cf41a1a7d3d5c66065963941',
                         BRIDGE, 0x43e6ae, 27, 'd8f59ea6172881449acd8aec910aeb5eaee078c7f9640b569ba3197ce3cbe952')
        self.crt = locked_control(root)
        assert self.image[LIST-BASE+32:LIST-BASE+40] == words(PERSPECTIVE, 0)
        assert self.image[UNIT-BASE:UNIT-BASE+4] == struct.pack('<f', 1.0)
        self.check_control(self.image, CONTROL)

    def check_control(self, mapped, start):
        code, refs = self.crt.function('__control87')
        targets = {}
        for offset, name, kind in refs:
            assert kind == 20 and name in ('__abstract_cw', '__hw_cw')
            loc = start - BASE + offset
            target = start + offset + 4 + struct.unpack_from('<i', mapped, loc)[0]
            helper = bind_body(self.crt.function(name), target, {}, {})
            assert mapped[target-BASE:target-BASE+len(helper)] == helper
            targets[name] = target
        expected = bind_body((code, refs), start, targets, {})
        assert mapped[start-BASE:start-BASE+len(expected)] == expected

    def linked_body(self, raw):
        return bind_body(Coff(raw).function(CALLBACKS[8]), CANDIDATE, {'__control87': CONTROL}, BINDINGS)

    def verify_link(self, exe, map_file, obj):
        symbols = game_map(map_file.read_text())
        pe = pefile.PE(str(exe), fast_load=True)
        assert pe.OPTIONAL_HEADER.ImageBase == BASE
        mapped = pe.get_memory_mapped_image()
        start = symbols[CALLBACKS[8]]['address']
        table = symbols['_g_lisaRasterizerCallbacks']['address']
        assert mapped[table-BASE+32:table-BASE+40] == words(start, 0)
        assert symbols['__control87']['owner'].lower() == 'libc:ieee87.obj'
        control = symbols['__control87']['address']
        self.check_control(mapped, control)
        data = {name: symbols[name]['address'] for name in BINDINGS}
        unit = data['_g_lisaPerspectiveUnitScale']
        assert mapped[unit-BASE:unit-BASE+4] == struct.pack('<f', 1.0)
        expected = bind_body(obj.function(CALLBACKS[8]), start, {'__control87': control}, data)
        assert mapped[start-BASE:start-BASE+len(expected)] == expected
        return dict(callback=start, control=control)

    def observe(self, code, control, depth, redirect):
        args = (640, 480, 8)
        e = self.mapped(args, code)
        e.mem_write(LIST, words(PERSPECTIVE if code is None else CANDIDATE, 0))
        e.mem_write(SCALE, b'Z' * (STEPS+72-SCALE))
        e.reg_write(UC_X86_REG_FPCW, control)
        for i in range(depth):
            e.reg_write(UC_X86_REG_FP7-i, (0xc000000000000000, 0x3fff+i))
        top, tags = (8 - depth) % 8, 0xffff >> (2*depth)
        e.reg_write(UC_X86_REG_FPTAG, tags)
        e.reg_write(UC_X86_REG_FPSW, top << 11)
        trace = []

        def access(uc, kind, addr, size, value, op):
            if op == 'r':
                if addr == CW and len(trace) > 10 and redirect:
                    uc.mem_write(CW, struct.pack('<H', control & ~0x300 | redirect))
                value = int.from_bytes(uc.mem_read(addr, size), 'little')
            # Bit 6 is fixed high on native x87. Unicorn can retain zero
            # after the CRT loads its synthesized word. Compare every live bit.
            trace.append((op, addr, size, value & ((1 << (8*size))-1), uc.reg_read(UC_X86_REG_FPCW) | 0x40))

        for hook, op in ((UC_HOOK_MEM_READ, 'r'), (UC_HOOK_MEM_WRITE, 'w')):
            e.hook_add(hook, access, op, begin=SCALE, end=STEPS+71)
        assert not execute(e, BRIDGE, args)
        assert e.reg_read(UC_X86_REG_EAX) == 1
        assert e.reg_read(UC_X86_REG_FPTAG) == tags and (e.reg_read(UC_X86_REG_FPSW) >> 11 & 7) == top
        for i in range(depth):
            assert e.reg_read(UC_X86_REG_FP7-i) == (0xc000000000000000, 0x3fff+i)
        final = dict(state=e.mem_read(SCALE, STEPS+72-SCALE).hex(), control=e.reg_read(UC_X86_REG_FPCW) | 0x40)
        if code is None:
            assert final['control'] == (control if not redirect else control & ~0x300 | redirect)
            assert e.mem_read(STEPS, 68) == words(0, *(15*(16-i) for i in range(1, 17)))
            assert e.mem_read(PC, 2) == struct.pack('<H', control & ~0x300)
            assert e.mem_read(TEMP, 4) == words(4096)
            assert e.mem_read(SCALE, 4) == struct.pack('<f', 4096)
            assert all(t[-1] == control & ~0x300 for t in trace if t[1] == TEMP)
        return dict(final=final, accesses=trace)

    def compare(self, variants):
        cases = [(pc | rc | ic, 0, 0) for pc in (0x7f, 0x27f, 0x37f)
                 for rc in (0, 0x400, 0x800, 0xc00) for ic in (0, 0x1000)]
        cases.extend((0x37f, depth, 0) for depth in (1, 3, 6, 7))
        cases.extend((0x7f, 0, pc) for pc in (0x200, 0x300))
        return [row('-'.join(map(str, args)), self.observe(None, *args),
                    {k: self.observe(body, *args) for k, body in variants.items()}) for args in cases]
