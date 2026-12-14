"""Compare the chunk-tail predicate and its resource parser caller."""

from itertools import product
import struct

from capstone import Cs, CS_ARCH_X86, CS_MODE_32
from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_ESP

from table_init.contract import CANDIDATE, OriginalImage, execute, read_word, row, words

ENTRY, PARSER, FIRST_CALL = 0x468C00, 0x468300, 0x46831A
PARSER_SIZE = 2125
HEAD, CURSOR = 0x525BEC, 0x52560C
TEXTURES, APPEND = 0x4BAF14, 0x4BAF18
FILE, SEED, NAME = 0x711000, 0x711200, 0x711250
HEAP = 0x712000
CALLOC, FREE = 0x4692C0, 0x4693B0
NODE_PAGE, UNMAPPED = 0x710000, 0x720000
NODES = (0x710100, 0x710200, 0x710300)
REPLACEMENT = 0x710400
DATA = {'_g_chunkInputHead': HEAD, '_g_chunkInputCursor': CURSOR}
CHUNKS = b''.join((
    struct.pack('<HI', 0x1000, 36),
    struct.pack('<HI', 0x3000, 30),
    struct.pack('<HI', 0x3100, 24),
    struct.pack('<HII', 0x3110, 10, 0x12345678),
    struct.pack('<HI', 0x8001, 8) + b'x\0',
))


class ChunkOracle(OriginalImage):
    def __init__(self, root):
        super().__init__(root, ENTRY, 62, '1369cbd5761e1bf5ddbcc5504ffe8259d16c1bad01d8637876883957d4a05463',
                         PARSER, FIRST_CALL, PARSER_SIZE,
                         'ef8e5205a8ed9f781d5a3a8f15f2146aae732f2ec6733829a1339c5f5b3b4865')

    def direct(self, code, nodes, start, length, cursor, mode):
        engine = self.mapped((), code)
        engine.mem_map(NODE_PAGE, 4096)
        engine.mem_write(CURSOR, words(cursor))
        for index in range(nodes):
            if index + 1 == nodes:
                payload = words(start, length, 0)
            else:
                payload = words(0x146000, 0x800, NODES[index + 1])
            engine.mem_write(NODES[index], payload)
        engine.mem_write(REPLACEMENT, words(0x670000, 5, 0))
        engine.mem_write(HEAD, words(NODES[0] if nodes else 0))
        if mode == 'invalid-next':
            engine.mem_write(NODES[0] + 8, words(UNMAPPED))
        events = []
        reads = {}
        redirects = {'redirect-head': (HEAD, 3, REPLACEMENT),
                     'redirect-link': (NODES[0] + 8, 3, REPLACEMENT),
                     'redirect-unmapped': (NODES[0] + 8, 3, UNMAPPED)}

        def observe(uc, kind, address, width, value, user_data):
            if address not in (HEAD, CURSOR) and not NODE_PAGE <= address < NODE_PAGE + 4096:
                return
            count = reads.get(address, 0) + 1
            reads[address] = count
            if mode in redirects:
                target, when, new_value = redirects[mode]
                if address == target and count == when:
                    uc.mem_write(address, words(new_value))
            events.append(('read', address, width, read_word(uc, address)))

        engine.hook_add(UC_HOOK_MEM_READ, observe)
        faults = execute(engine, CANDIDATE if code is not None else ENTRY)
        result = engine.reg_read(UC_X86_REG_EAX) if not faults else None
        if code is None:
            if mode == 'ordinary':
                assert result == int(bool(nodes) and ((start + length) & 0xFFFFFFFF) > cursor)
            elif mode == 'invalid-next':
                assert len(faults) == 1 and faults[0][1:] == (UNMAPPED + 8, 4)
            elif mode == 'redirect-unmapped':
                assert len(faults) == 1 and faults[0][1:] == (UNMAPPED + 4, 4)
            else:
                assert events[-3:] == [('read', REPLACEMENT + 4, 4, 5), ('read', REPLACEMENT, 4, 0x670000),
                                       ('read', CURSOR, 4, cursor)]
                assert result == 0
        return dict(final=dict(returned=result, faults=faults), accesses=events)

    def parser(self, code):
        engine = self.mapped((), code)
        if code is not None:
            decoder = Cs(CS_ARCH_X86, CS_MODE_32)
            call_sites = []
            for instruction in decoder.disasm(engine.mem_read(PARSER, PARSER_SIZE), PARSER):
                if instruction.bytes[0] == 0xE8 and instruction.size == 5:
                    target = instruction.address + 5 + struct.unpack_from('<i', instruction.bytes, 1)[0]
                    if target == ENTRY:
                        call_sites.append(instruction.address)
            if len(call_sites) != 16 or call_sites[0] != FIRST_CALL:
                raise ValueError('Expected all original resource parser calls to the chunk predicate')
            for site in call_sites:
                engine.mem_write(site + 1, words(CANDIDATE - site - 5))

        engine.mem_map(FILE, 4096)
        engine.mem_map(HEAP, 4096)
        engine.mem_write(FILE, CHUNKS)
        engine.mem_write(SEED, words(NAME, 7, 403, 0, 0, 0, 0, 0, 0))
        engine.mem_write(NAME, b'x\0')
        engine.mem_write(CURSOR, words(FILE))
        engine.mem_write(HEAD, words(0))
        engine.mem_write(TEXTURES, words(SEED, SEED + 32))
        engine.mem_write(CALLOC, b'\xc3')
        engine.mem_write(FREE, b'\xc3')
        events, live = [], {}
        used = 0

        def allocation(uc, address, width, user_data):
            nonlocal used
            stack = uc.reg_read(UC_X86_REG_ESP)
            argument = read_word(uc, stack + 4)
            if address == CALLOC:
                size = argument * read_word(uc, stack + 8)
                assert used + size < 4096
                location = HEAP + used
                used += (size + 3) & ~3
                live[location] = size
                events.append(('calloc', size, location))
                uc.reg_write(UC_X86_REG_EAX, location)
            elif argument:
                events.append(('free', argument, live.pop(argument)))

        def write(uc, kind, address, width, value, user_data):
            if address in (HEAD, CURSOR, TEXTURES, APPEND) or FILE <= address < HEAP + 4096:
                events.append(('store', address, width, value & 0xFFFFFFFF))

        for address in (CALLOC, FREE):
            engine.hook_add(UC_HOOK_CODE, allocation, begin=address, end=address)
        engine.hook_add(UC_HOOK_MEM_WRITE, write)
        assert not execute(engine, PARSER) and not live
        final = dict(identifier=read_word(engine, SEED + 4), resource=read_word(engine, SEED + 8),
                     cursor=read_word(engine, CURSOR), head=read_word(engine, HEAD),
                     texture_head=read_word(engine, TEXTURES), texture_next=read_word(engine, SEED + 32),
                     append=read_word(engine, APPEND))
        if code is None:
            assert final == dict(identifier=0x12345678, resource=403, cursor=FILE + len(CHUNKS), head=0,
                                 texture_head=SEED, texture_next=0, append=SEED + 32)
        return dict(final=final, accesses=events)

    def compare(self, bodies):
        ends = ((0x1000, 0x20, 0x1000), (0x1000, 0x20, 0x1020), (0x1000, 0x20, 0x1021),
                (0xFFFFFFF0, 0x20, 0x05), (0xFFFFFFF0, 0x20, 0xFFFFFFF5), (0x80000000, 0, 0x7FFFFFFF))
        cases = [(nodes, *values, 'ordinary') for nodes, values in product((0, 1, 2, 3), ends)]
        cases.extend((count, 0x800000, 0x46, 0x700000, mode) for count, mode in
                     ((1, 'redirect-head'), (2, 'redirect-link'), (2, 'redirect-unmapped'), (2, 'invalid-next')))
        results = []
        for nodes, start, length, cursor, mode in cases:
            args = nodes, start, length, cursor, mode
            label = f'{mode}:nodes={nodes}:start={start:#x}:length={length:#x}:cursor={cursor:#x}'
            result = row(label, self.direct(None, *args),
                         {role: self.direct(code, *args) for role, code in bodies.items()})
            if mode == 'ordinary' and nodes and ((start + length) & 0xFFFFFFFF) == cursor:
                assert not result['comparisons']['inclusive']['final_equal']
            results.append(result)
        parser = row('nested-texture', self.parser(None),
                     {role: self.parser(bodies[role]) for role in ('candidate', 'negative')})
        assert not parser['comparisons']['negative']['final_equal']
        results.append(parser)
        return results
