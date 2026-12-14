"""Object pose updates and list transfers during checkpoint motion."""
from unicorn import UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX

from matching_core import Coff
from port_leaf_contract import bind_body
from table_init.contract import CANDIDATE, OriginalImage, digest, execute, read_word, row, words

UPDATE, CHECKPOINT = 0x446f30, 0x429a40
UPDATE_SHA = 'ca9764a0a066c10aaa403b4121628ad492b58fa9e7d5ce3fc04a9f79b442191f'
CHECKPOINT_SHA = '4f771d8f3ee828e2dc2b6db70c9a755179b08fb1e0dd7d9fede27d0ec8eccd90'
WIDTH, HEIGHT, COLUMNS, CELLS = 0x63c608, 0x63c60c, 0x63c5b8, 0x63b5ec
DESC, OBJECT, FIRST, SECOND, LAST = 0x710000, 0x710100, 0x710200, 0x710300, 0x710400
OTHER, HEADS, END = 0x710500, 0x710800, 0x711000


class UpdateOracle(OriginalImage):
    def __init__(self, root):
        super().__init__(root, UPDATE, 318, UPDATE_SHA, CHECKPOINT, 0x42a6e2, 3718, CHECKPOINT_SHA)
        self.bindings = dict(_g_lisaWorldWidth=WIDTH, _g_lisaWorldHeight=HEIGHT,
                             _g_lisaGridColumns=COLUMNS, _g_lisaGridCells=CELLS)

    def linked_body(self, raw):
        body = Coff(raw).function('_Lisa_UpdateObjectSpatialGrid')
        return bind_body(body, CANDIDATE, {}, self.bindings)

    def observe(self, code, mode, x=300, z=400, state=1, old_x=-255, old_z=1):
        desc = END - 20 if mode == 'bad-parameter' else DESC
        obj = END - 20 if mode == 'bad-old-z' else OBJECT
        columns = 0 if mode == 'shared' else 4
        old = HEADS + 4 * (int(old_z / 256) * columns + int(old_x / 256))
        new = HEADS + 4 * (int(z / 256) * columns + int(x / 256))
        e = self.mapped((desc,), code)
        e.mem_map(DESC, END - DESC)
        e.mem_write(DESC, b'\x9f' * 4096)
        e.mem_write(WIDTH, words(767, 511))
        e.mem_write(COLUMNS, words(columns))
        e.mem_write(CELLS, words(HEADS))
        e.mem_write(desc, words(obj, x, -123, z, 0x12345678, -19, 0xabcde, state)[:END - desc])
        e.mem_write(OBJECT + 12, words(old_x, 31, old_z))
        e.mem_write(OBJECT + 38, words(LAST))
        e.mem_write(FIRST + 38, words(SECOND))
        e.mem_write(SECOND + 38, words(OBJECT))
        if mode == 'missing':
            e.mem_write(SECOND + 38, words(0))
        e.mem_write(new, words(OTHER))
        head = {'head': OBJECT, 'empty': 0, 'second': SECOND}.get(mode, FIRST)
        e.mem_write(old, words(head))
        trace = []

        def access(uc, kind, address, size, value, op):
            if op == 'r':
                value = int.from_bytes(uc.mem_read(address, size), 'little')
            trace.append((op, address, size, value & 0xffffffff))
            if mode == 'disable' and op == 'w' and address == OBJECT + 28:
                uc.mem_write(DESC + 28, words(0))
            if mode == 'relink' and op == 'w' and address == SECOND + 38:
                uc.mem_write(new, words(0))

        for start, end in ((CELLS, CELLS + 3), (COLUMNS, COLUMNS + 3), (WIDTH, HEIGHT + 3), (DESC, END - 1)):
            e.hook_add(UC_HOOK_MEM_READ, access, 'r', begin=start, end=end)
            e.hook_add(UC_HOOK_MEM_WRITE, access, 'w', begin=start, end=end)
        faults = execute(e, UPDATE if code is None else CANDIDATE, (desc,))
        result = None if faults else e.reg_read(UC_X86_REG_EAX)
        if code is None:
            valid = 0 <= x <= 767 and 0 <= z <= 511
            if mode in ('missing', 'empty', 'bad-old-z', 'bad-parameter'):
                assert len(faults) == 1
                if mode != 'bad-old-z':
                    assert e.mem_read(OBJECT + 12, 12) == words(x, -123, z)
            elif not valid:
                assert result == 0xffffffff and e.mem_read(OBJECT + 12, 12) == words(old_x, 31, old_z)
            else:
                assert result == 0 and e.mem_read(OBJECT + 12, 12) == words(x, -123, z)
                assert e.mem_read(OBJECT + 24, 6) == b'\x78\x56\xed\xff\xde\xbc'
                if state == 1 and mode != 'disable' and (old != new or mode == 'shared'):
                    assert read_word(e, new) == OBJECT
                    assert read_word(e, OBJECT + 38) == (0 if mode == 'relink' else head if old == new else OTHER)
                    assert read_word(e, old if head == OBJECT else SECOND + 38) == LAST
                else:
                    assert read_word(e, old) == head and read_word(e, OBJECT + 38) == LAST
        return dict(final=dict(memory=digest(e.mem_read(DESC, END - DESC)), result=result, faults=faults),
                    accesses=trace)

    def compare(self, variants):
        cases = [(mode, x, z, state) for mode in ('head', 'second', 'third')
                 for x, z in ((-1, 0), (0, -1), (0, 0), (255, 255), (256, 0), (0, 256),
                              (767, 511), (768, 0), (0, 512)) for state in (-1, 0, 1, 2)]
        cases += [(mode,) for mode in ('missing', 'empty', 'bad-parameter', 'disable', 'relink')]
        cases += [('bad-old-z', -1, 0), ('shared', 0, 256), ('third', 0, 1, 1, -256, -257),
                  ('third', 767, 511, 1, 512, 0), ('head', 255, 0, 1, 750, 500)]
        return [row('-'.join(map(str, args)), self.observe(None, *args),
                    {k: self.observe(body, *args) for k, body in variants.items()}) for args in cases]
