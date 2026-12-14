"""Compare the restore-settings callback with the real Windows defaults child."""

import struct

from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE, UC_PROT_NONE
from unicorn.x86_const import UC_X86_REG_EAX

from table_init.contract import BASE, CANDIDATE, OriginalImage, digest, execute, read_word, row, words

ENTRY, DEFAULTS, ROUTE, SLOT = 0x404740, 0x40C810, 0x411640, 0x47DF7C
SETTINGS, SIZE = 0x4BF580, 1431
STATE, CONTROL = 0x4C4FC8, 0x4C50E0
COUNT, MODE, DIFFICULTY = (SETTINGS + offset for offset in (0x587, 0x58B, 0x593))
PAGE, ITEMS, ROUTES, MARK = 0x710000, 0x710100, 0x710200, 0x710300
GUARD = 0x711000
TARGETS = {'_Menu_InitDefaultSettings': DEFAULTS}
DATA = {'_g_menuPersistentSettings': SETTINGS, '_g_menuPageRuntime': STATE}
MARKS = {
    'normal': MARK, 'count-alias': COUNT - 1, 'mode-alias': MODE + 1,
    'difficulty-alias': DIFFICULTY + 2, 'pointer-alias': CONTROL,
    'default-alias': SETTINGS - 1, 'unmapped': GUARD, 'null': 0, 'redirect': MARK,
    'control-fault': MARK,
}


class RestoreOracle(OriginalImage):
    def __init__(self, root):
        super().__init__(
            root, DEFAULTS, 578, '2cedbb3de92ad520d36636878f14512804b9699f583e21205146a6c41a9c6f64',
            ENTRY, 0x40475D, 65, 'c26e3226208bd1c576b32745044eac7653781f8734419c859223970292f60efe')
        assert digest(self.image[ROUTE - BASE:ROUTE - BASE + 792]) == (
            '8c8a0961dcda67d691f9880bb39fb5076931fa254b330033cbc5ce97c4cf86be')
        assert self.image[SLOT - BASE:SLOT - BASE + 4] == words(ENTRY)

    def observe(self, code, event, seed, scenario, route):
        args = (1,) if route else (GUARD, event)
        engine = self.mapped(args, code)
        entry = ENTRY if code is None else CANDIDATE
        engine.mem_map(PAGE, 4096)
        engine.mem_write(MARK, b'\xb3\x7d\xd2\xab' * 2)
        engine.mem_write(SETTINGS - 4, bytes((seed + 13 * i) & 0xff for i in range(SIZE + 8)))
        engine.mem_write(CONTROL, words(MARKS[scenario]))
        engine.mem_write(SLOT, words(entry))
        if route:
            engine.mem_write(PAGE + 16, words(ITEMS, 1))
            engine.mem_write(ITEMS + 26, struct.pack('<H', 1))
            engine.mem_write(ROUTES, struct.pack('<hh', 1, -4))
            engine.mem_write(STATE + 0x114, words(SLOT - 12))
            engine.mem_write(STATE + 0x124, words(ROUTES, 1))
            engine.mem_write(STATE + 0x2D0, words(PAGE, 0))
        before = [read_word(engine, address) for address in (COUNT, MODE, DIFFICULTY)]
        accesses = []

        def defaults(uc, address, size, data):
            accesses.append(('defaults',))
            if scenario == 'redirect':
                uc.mem_write(CONTROL, words(MARK + 4))
            if scenario == 'control-fault':
                uc.mem_protect(CONTROL & ~4095, 4096, UC_PROT_NONE)

        def access(uc, kind, address, size, value, direction):
            if direction == 'read':
                value = int.from_bytes(uc.mem_read(address, size), 'little')
            accesses.append((direction, address, size, value & ((1 << (8 * size)) - 1)))

        engine.hook_add(UC_HOOK_CODE, defaults, begin=DEFAULTS, end=DEFAULTS)
        for operation, tag in ((UC_HOOK_MEM_READ, 'read'), (UC_HOOK_MEM_WRITE, 'write')):
            for start, end in ((SETTINGS - 4, SETTINGS + SIZE + 3), (CONTROL, CONTROL + 3), (MARK, MARK + 7)):
                engine.hook_add(operation, access, tag, begin=start, end=end)
        faults = execute(engine, ROUTE if route else read_word(engine, SLOT), args)
        result = engine.reg_read(UC_X86_REG_EAX) if route else None
        if code is None:
            if route:
                assert result == 0
            if event & 0xff == 6:
                pointer = MARK + 4 if scenario == 'redirect' else MARKS[scenario]
                fields = list(zip((COUNT, MODE, DIFFICULTY), before))
                assert accesses[:4] == [('read', a, 4, v) for a, v in fields] + [('defaults',)]
                tail = [('read', CONTROL, 4, pointer)] + [('write', a, 4, v) for a, v in fields]
                if scenario == 'control-fault':
                    assert len(faults) == 1 and faults[0][1:] == (CONTROL, 4)
                    assert [read_word(engine, a) for a, _ in fields] == [0, 0, 0]
                    tail = []
                elif scenario in ('unmapped', 'null'):
                    assert len(faults) == 1 and faults[0][1:] == (pointer + 1, 1)
                else:
                    assert not faults
                    tail.append(('write', pointer + 1, 1, 1))
                    assert engine.mem_read(pointer + 1, 1) == b'\x01'
                if tail:
                    assert accesses[-len(tail):] == tail
                assert read_word(engine, SETTINGS + 0x103) == 3
            else:
                assert not faults and not accesses
        return dict(final=dict(result=result, faults=faults, control=read_word(engine, CONTROL),
                               settings=digest(engine.mem_read(SETTINGS - 4, SIZE + 8)),
                               mark=digest(engine.mem_read(MARK, 8))),
                    accesses=accesses)

    def compare(self, bodies):
        cases = [(event | high, event ^ 0xa7, 'normal', False)
                 for event in range(256) for high in (0, 0xA541E000)]
        cases += [(0x80000006, seed, scenario, False)
                  for scenario in MARKS for seed in (0x37, 0xC2)]
        cases += [(6, 0xe9, scenario, True)
                  for scenario in ('normal', 'difficulty-alias', 'redirect')]
        return [row(':'.join(map(str, args)), self.observe(None, *args),
                    {name: self.observe(body, *args) for name, body in bodies.items()})
                for args in cases]
