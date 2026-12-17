"""Observe text parsing including live pointer reloads, EOF and result publication."""
from itertools import product
import json
import struct

from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_INVALID, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE, UcError
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_ECX, UC_X86_REG_EDX,
                              UC_X86_REG_EIP, UC_X86_REG_ESP, UC_X86_REG_EFLAGS,
                              UC_X86_REG_FPCW, UC_X86_REG_FPSW, UC_X86_REG_FPTAG)
from table_init.contract import (BASE, STACK, CANDIDATE, STOP, PRESERVED, VALUES, OriginalImage,
                                 digest, words, read_word, row)
from memory_digest import memory_digest

TEXT, FORMAT, INIT, NEXT = 0x461ea0, 0x461ba0, 0x463630, 0x4620d0
SCAN, COPY, OP, ADD, FREE = 0x46a800, 0x45fe30, 0x460150, 0x4636b0, 0x460000
NUMBER, FMT, SCALE = 0x493c78, 0x4bad10, 0x47af6c
INPUT, END, OUTPUT = 0x710000, 0x730000, 0x710800
PARAM, VERTICES, FACES, IDS = 0x711000, 0x712000, 0x718000, 0x720000
CALLS = {'_Gfx_InitResourceLists': INIT, '_Gfx_TextMeshNextLine': NEXT, '_sscanf': SCAN,
         '_Gfx_CopyPrimitiveDescriptor': COPY, '_Gfx_PrimitiveResourceOpNative': OP,
         '_Gfx_AppendResourceId': ADD, '_Gfx_FreePrimitiveOwnedFields': FREE}
DATA = {'_g_gfxTextMeshCoordinateScale': SCALE, '_g_gfxTextMeshFormats': FMT,
        '_g_hudPositionFormat': NUMBER}


def cases():
    for count, lines in product((-2147483648, -1, 0, 1, 2, 3, 4, 99, 100, 101, 9999,
                                 10000, 10001, 99999, 100000, 100001, 2147483647), (0, 1, 4)):
        yield dict(count=count, lines=lines)
    for precision, rounding in product((0x7f, 0x27f, 0x37f), range(0, 0x1000, 0x400)):
        yield dict(cw=precision | rounding, special=True)
    for k in range(3):
        yield dict(vertex=k)
    for k in range(4):
        yield dict(face=k)
    for field, span in (('out', 5), ('params', 4), ('verts', 6), ('faces', 8)):
        for n in range(span):
            yield dict(cut=field, limit=n)
    for ident in (0, 1, 11, 0xffffffff):
        yield dict(ident=ident)
    for effect in ('unaligned', 'scale', 'move', 'alias', 'list', 'counts', 'suffix',
                   'bare', 'zero', 'ignored', 'skip', 'empty', 'no-count', 'buried'):
        yield dict(effect=effect)


class Text(OriginalImage):
    def __init__(self, root):
        super().__init__(root, TEXT, 548, 'bb345f23b5e4205cbdf03460ed132e84dc95e76f7fde541472c866a041cebd77',
                         FORMAT, 0x461bf7, 448, 'b259d73e975a4599d92e6416373a57ea1c0f548dfece856c744468bd0b87904c')
        assert digest(self.image[INIT-BASE:INIT-BASE+39]) == (
            '5a625c07a872057c2255d53d2841f4bef546e89a86eff1a15524277dae7fada7')
        assert digest(self.image[NEXT-BASE:NEXT-BASE+56]) == (
            'c96e36845fe7322cf617f4ae3cf6649f3997982a512cdadc1368d19f891db6ee')
        assert self.image[NUMBER-BASE:NUMBER-BASE+3] == b'%d\0'
        assert self.image[FMT-BASE:FMT-BASE+24] == b'%d %d %d %d\0%f %f %f\0\0\0\0'
        assert self.image[SCALE-BASE:SCALE-BASE+4] == struct.pack('<f', 1000.0)

    def observe(self, code, c, verbose=False):
        effect = c.get('effect')
        shift = int(effect == 'unaligned')

        def limit(key, addr):
            if c.get('cut') == key:
                return END - c['limit'] * 4
            return addr + shift

        out = limit('out', OUTPUT)
        params = limit('params', PARAM)
        verts = limit('verts', VERTICES)
        faces = limit('faces', FACES)
        count, lines = c.get('count', 2), c.get('lines', 5)
        line = b'row' + (b'\r\r\n' if effect == 'skip' else b'\n')
        text = (b'junk\0' if effect == 'buried' else b'')+line*(lines+2)+b'\0'
        source = INPUT
        if effect in ('suffix', 'bare', 'empty', 'no-count'):
            text = {'suffix': b'row\n3\nrow\0', 'bare': b'abc\0', 'empty': b'\0',
                    'no-count': b'row\n\0'}[effect]
            source = END-len(text)
        e = self.mapped((out, source, 0xbabecafe, 0xace0aced), code)
        e.mem_map(INPUT, END-INPUT)
        e.mem_write(INPUT, b'\x8d'*(END-INPUT))
        e.mem_write(source, text)
        e.mem_write(STACK-0x700, b'\xc1'*0x700)
        e.reg_write(UC_X86_REG_FPCW, c.get('cw', 0x37f))
        e.reg_write(UC_X86_REG_FPTAG, 0xffff)
        e.reg_write(UC_X86_REG_FPSW, 0)
        if effect == 'zero':
            e.mem_write(SCALE, words(0))
        if effect == 'alias':
            verts, faces = PARAM+4, PARAM+16
        if c.get('cut') != 'params':
            e.mem_write(params, words(9, verts, 0, 12, faces, 13, 14, 15, 16))
        events, calls, faults = [], [], []
        pointers = {}
        scans = {FMT: 0, FMT+12: 0, NUMBER: 0}
        ids = []

        def boundary(uc, addr, length, name):
            sp = uc.reg_read(UC_X86_REG_ESP)

            def at(n):
                return read_word(uc, sp+n*4)

            result = 0x55ff55ff
            if addr == INIT:
                pointers['list'], pointers['counts'] = at(1), at(2)
                event = (name,)
            elif addr == NEXT:
                event = (name, at(1))
            elif addr == SCAN:
                fmt = at(2)
                n = scans[fmt]
                scans[fmt] += 1
                if fmt == NUMBER:
                    values = [count]
                elif fmt == FMT+12:
                    values = [0x3f000001+n, 0xbfc00000+n, 0x1234567+n]
                    if c.get('special'):
                        values = ([0x7f7fffff, 0xff800000, 1] if not n else [0x80000000, 0x7fa12345, 0])
                    if n:
                        values = values[:c.get('vertex', 3)]
                    if effect == 'scale':
                        uc.mem_write(SCALE, struct.pack('<f', -2.25+n))
                    if effect == 'move':
                        uc.mem_write(params+4, words(verts+64*n))
                else:
                    values = [65535-n, 0x7fffffff-n, -1-n, 0x80000000+n]
                    if n:
                        values = values[:c.get('face', 4)]
                    if effect == 'move':
                        uc.mem_write(params+16, words(faces+128*n))
                for i, value in enumerate(values):
                    assert STACK-0x200 < at(i+3) < STACK
                    uc.mem_write(at(i+3), words(value))
                result = -1 if effect == 'ignored' else len(values)
                event = (name, at(1), fmt, values, result)
            elif addr == COPY:
                pointers['desc'] = at(1)
                assert STACK-0x200 < at(1) <= STACK-60
                uc.mem_write(at(1), bytes(56)+words(params))
                event = (name, at(2))
            elif addr == OP:
                assert at(1) == pointers['desc'] and at(2) == 0
                result = c.get('ident', 8)
                event = (name, result, memory_digest(uc, INPUT, END-INPUT))
            elif addr == ADD:
                assert at(1) == pointers['list']+12 and at(2) == pointers['counts']+12
                event = (name, at(3), read_word(uc, at(1)), read_word(uc, at(2)))
                ids.append(at(3))
                uc.mem_write(at(1), words(IDS))
                uc.mem_write(at(2), words(len(ids)))
                uc.mem_write(IDS, words(*ids))
            else:
                assert addr == FREE and at(1) == pointers['desc']
                event = (name, bytes(uc.mem_read(at(1), 60)).hex())
                if effect == 'list':
                    uc.mem_write(pointers['list'], words(13, 14, 15, 16, 17))
                if effect == 'counts':
                    uc.mem_write(pointers['counts'], words(31, 30, 29, 28, 27))
            calls.append(event)
            events.append(event)
            if addr not in (INIT, NEXT):
                uc.reg_write(UC_X86_REG_EAX, result & 0xffffffff)
                uc.reg_write(UC_X86_REG_ECX, 0x87654321)
                uc.reg_write(UC_X86_REG_EDX, 0x01234567)
                uc.reg_write(UC_X86_REG_ESP, sp+4)
                uc.reg_write(UC_X86_REG_EIP, at(0))

        def access(uc, kind, a, size, value, op):
            if BASE <= a < BASE+self.size or INPUT <= a < END:
                if op == 'r':
                    value = int.from_bytes(uc.mem_read(a, size), 'little')
                events.append((op, a, size, value & ((1 << (8*size))-1)))

        def fault(uc, kind, a, size, value, arg):
            faults.append((kind, a, size))
            return False

        for name, va in CALLS.items():
            e.hook_add(UC_HOOK_CODE, boundary, name, begin=va, end=va)
        e.hook_add(UC_HOOK_MEM_READ, access, 'r')
        e.hook_add(UC_HOOK_MEM_WRITE, access, 'w')
        e.hook_add(UC_HOOK_MEM_INVALID, fault)
        try:
            e.emu_start(TEXT if code is None else CANDIDATE, STOP, count=20000)
        except UcError:
            if not faults:
                raise
        final = dict(faults=faults, image=memory_digest(e, BASE, self.size),
                     heap=memory_digest(e, INPUT, END-INPUT), args=bytes(e.mem_read(STACK, 20)).hex(),
                     calls=calls, ids=ids)
        if not faults:
            assert e.reg_read(UC_X86_REG_EIP) == STOP and e.reg_read(UC_X86_REG_ESP) == STACK+4
            assert tuple(e.reg_read(r) for r in PRESERVED) == VALUES
            assert not e.reg_read(UC_X86_REG_EFLAGS) & 0x400
            assert e.reg_read(UC_X86_REG_EAX) == out
            final['fp'] = [e.reg_read(r) for r in (UC_X86_REG_FPCW, UC_X86_REG_FPSW, UC_X86_REG_FPTAG)]
            final['lists'] = bytes(e.mem_read(out, 20)).hex()
        if not verbose:
            events = dict(count=len(events), first=events[:4], last=events[-4:],
                          sha256=digest(json.dumps(events, separators=(',', ':')).encode()))
        return dict(final=final, accesses=events)

    def compare(self, bodies):
        rows = []
        for c in cases():
            ref = self.observe(None, c)
            assert self.observe(None, c) == ref
            seen = {n: self.observe(b, c) for n, b in bodies.items()}
            rows.append(row(json.dumps(c, sort_keys=True), ref, seen))
        assert len(rows) == len({r['case'] for r in rows}) == 111
        assert sum(bool(r['original']['final']['faults']) for r in rows) == 28
        return rows
