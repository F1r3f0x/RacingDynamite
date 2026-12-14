"""Initial placement and removal of renderer objects by a point particle."""
from unicorn import UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX

from matching_core import Coff
from port_leaf_contract import bind_body
from table_init.contract import CANDIDATE, OriginalImage, digest, execute, read_word, row, words

PLACE, HIDE, PARTICLE = 0x446eb0, 0x447150, 0x42e860
PLACE_SHA = 'b52a90f35aa97515145331756bbc35b9c8c68c137e53dd4c77f078b94ff08649'
HIDE_SHA = '14d67fc9d73ef8c4289f7959cd0bc8e21f7a07ec0196f693022dfce6a2d147a4'
PARTICLE_SHA = '1bb5f85369c742eb5491b7dcfb970d6111adb9d5861121eda491b59467980407'
COLUMNS, CELLS = 0x63c5b8, 0x63b5ec
DESC, OBJECT, FIRST, SECOND, LAST = 0x710000, 0x710100, 0x710200, 0x710300, 0x710400
HEADS, END = 0x710800, 0x711000


class VisibilityOracle(OriginalImage):
    def __init__(self, root, hide):
        self.hide = hide
        self.entry = HIDE if hide else PLACE
        super().__init__(root, self.entry, 112 if hide else 125, HIDE_SHA if hide else PLACE_SHA,
                         PARTICLE, 0x42ea38 if hide else 0x42e9bd, 497, PARTICLE_SHA)
        self.bindings = dict(_g_lisaGridColumns=COLUMNS, _g_lisaGridCells=CELLS)

    def linked_body(self, raw):
        body = Coff(raw).function('_Lisa_MoveDynamicObject')
        return bind_body(body, CANDIDATE, {}, self.bindings)

    def observe(self, code, mode, x=267, z=-258, state=None, columns=4):
        hide = self.hide
        if state is None:
            state = int(hide)
        obj = {'invalid': END, 'skip': END, 'bad-link': END - 38, 'alias': DESC + 4}.get(mode, OBJECT)
        offset = 4 * (int(z / 256) * columns + int(x / 256))
        cell = END if mode == 'bad-cell' else HEADS
        args = (DESC,)
        e = self.mapped(args, code)
        e.mem_map(DESC, END - DESC)
        e.mem_write(DESC, b'\x9f' * 4096)
        e.mem_write(COLUMNS, words(0 if mode == 'resize' else columns))
        e.mem_write(CELLS, words(cell - offset))
        e.mem_write(DESC, words(obj, x, -123, z, 0x12345678, -19, 0xabcde, state))
        if obj < END and mode != 'alias':
            e.mem_write(obj + 12, words(x, 18, z) if hide else words(44, 55, 66))
        if obj + 42 <= END:
            e.mem_write(obj + 38, words(LAST))
        e.mem_write(FIRST + 38, words(SECOND))
        e.mem_write(SECOND + 38, words(0 if mode == 'missing' else obj))
        head = {'head': obj, 'empty': 0, 'second': SECOND, 'bad-link': obj}.get(mode, FIRST)
        e.mem_write(HEADS, words(head))
        trace = []

        def access(uc, kind, address, size, value, op):
            if op == 'r':
                value = int.from_bytes(uc.mem_read(address, size), 'little')
            trace.append((op, address, size, value & 0xffffffff))
            if mode == 'replace' and op == 'w' and address == DESC + 28:
                uc.mem_write(HEADS, words(SECOND))
                uc.mem_write(CELLS, words(END))
            if mode == 'late-z' and op == 'w' and address == OBJECT + 16:
                uc.mem_write(DESC + 12, words(z - 1))
            if mode == 'resize' and op == 'r' and address == OBJECT + 12:
                uc.mem_write(COLUMNS, words(columns))
            if mode == 'redirect' and op == 'r' and address == FIRST + 38:
                uc.mem_write(FIRST + 38, words(0))

        for start, end in ((CELLS, CELLS + 3), (COLUMNS, COLUMNS + 3), (DESC, END - 1)):
            e.hook_add(UC_HOOK_MEM_READ, access, 'r', begin=start, end=end)
            e.hook_add(UC_HOOK_MEM_WRITE, access, 'w', begin=start, end=end)
        faults = execute(e, self.entry if code is None else CANDIDATE, args)
        result = None if faults else e.reg_read(UC_X86_REG_EAX)
        if code is None:
            active = state == 1
            if active != hide:
                assert not faults and result == 0 and trace == [('r', DESC + 28, 4, state & 0xffffffff)]
            elif mode in ('invalid', 'bad-link', 'bad-cell', 'missing', 'redirect') or (hide and mode == 'empty'):
                assert len(faults) == 1
                assert read_word(e, DESC + 28) == (state if mode == 'invalid' else 1)
            elif hide:
                assert not faults and result == 0 and read_word(e, DESC + 28) == 0
                assert read_word(e, HEADS if head == obj else SECOND + 38) == LAST
                assert read_word(e, obj + 38) == LAST
            else:
                assert not faults and result == 0 and read_word(e, DESC + 28) == 1
                assert read_word(e, HEADS) == obj
                assert read_word(e, obj + 38) == (SECOND if mode == 'replace' else head)
                if mode != 'alias':
                    assert e.mem_read(obj + 12, 12) == words(x, -123, z - (mode == 'late-z'))
                    assert e.mem_read(obj + 24, 6) == b'\x78\x56\xed\xff\xde\xbc'
        return dict(final=dict(memory=digest(e.mem_read(DESC, END - DESC)), result=result, faults=faults),
                    accesses=trace)

    def compare(self, variants):
        cases = [(mode, x, z, state) for mode in ('head', 'second', 'third')
                 for x, z in ((-257, -256), (-255, -1), (0, 0), (255, 255), (256, 0), (0, 256),
                              (767, 511), (-2**31, 2**31 - 1)) for state in (-1, 0, 1, 2)]
        cases += [(mode,) for mode in ('invalid', 'bad-link', 'bad-cell', 'empty')]
        cases += [('skip', 0, 0, int(not self.hide)), ('third', 512, -256, None, 0),
                  ('third', 0, 512, None, 0x80000001)]
        cases += [('missing',), ('redirect',), ('resize',)] if self.hide else [('replace',), ('late-z',), ('alias',)]
        return [row('-'.join(map(str, args)), self.observe(None, *args),
                    {k: self.observe(body, *args) for k, body in variants.items()}) for args in cases]
