"""Observe sprite descriptor copies and hashed name lookups through their game callers."""

from unicorn import UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX

from table_init.contract import BASE, CANDIDATE, OriginalImage, digest, execute, read_word, row, words

COPY, WRAPPER = 0x4612E0, 0x45C960
DEFAULT, IMAGES = 0x51FB88, 0x520380
DATA = {'_g_nativeSpriteDefault': DEFAULT, '_g_nativeImageControl': IMAGES}
FIND, NAMED, CONTROL = 0x4637E0, 0x460C80, 0x520370
PAGE, END = 0x710000, 0x711000
RECORDS, SOURCE, OUTPUT = PAGE + 0x80, PAGE + 0x100, PAGE + 0x200


def watch(e, regions):
    trace = []

    def access(uc, kind, address, size, value, op):
        if any(start <= address < start + length for start, length in regions):
            payload = int.from_bytes(uc.mem_read(address, size), 'little') if op == 'read' else value
            trace.append((op, address, size, payload))

    e.hook_add(UC_HOOK_MEM_READ, access, 'read')
    e.hook_add(UC_HOOK_MEM_WRITE, access, 'write')
    return trace


def entry(code, original, caller):
    if caller:
        return caller
    return CANDIDATE if code is not None else original


class DescriptorOracle(OriginalImage):
    def __init__(self, root):
        super().__init__(root, COPY, 114, '75f04bc300b71fce757262cbb88c22e365cd785b8fc1a87578179dba1c442858',
                         WRAPPER, 0x45C96A, 24, '7f21b8803e5134922b22aefa7896ec5d43d3aa997dddb3ad20939b8639a7cfc4')
        for address, length in ((IMAGES, 16), (DEFAULT, 64)):
            assert self.image[address - BASE:address - BASE + length] == bytes(length)

    def observe(self, code, image_id, capacity, mode, caller):
        destination = {'forward': SOURCE + 4, 'backward': SOURCE - 4, 'self': SOURCE,
                       'default-alias': DEFAULT + 4, 'write-fault': END - 48}.get(mode, OUTPUT)
        args = destination, image_id
        e = self.mapped(args, code, caller=caller)
        e.mem_map(PAGE, 4096)
        e.mem_write(PAGE, b'\xcc' * 4096)
        e.mem_write(DEFAULT, words(*range(200, 216)))
        e.mem_write(SOURCE, words(*range(100, 116)))
        e.mem_write(IMAGES + 8, words(capacity, END if mode == 'slot-fault' else RECORDS))
        e.mem_write(RECORDS, words(0, 0, END - 36 if mode == 'read-fault' else SOURCE, 0))
        trace = watch(e, ((PAGE, 4096), (DEFAULT, 68), (IMAGES, 16)))
        faults = execute(e, entry(code, COPY, WRAPPER if caller else None), args)
        result = None if faults else e.reg_read(UC_X86_REG_EAX)
        if code is None:
            if mode.endswith('-fault'):
                assert len(faults) == 1 and faults[0][1] == (END + 8 if mode == 'slot-fault' else END)
            else:
                live = image_id == 2 and capacity > 2
                assert not faults and result == (1 if caller else 0 if live else image_id & 0xFFFFFFFF)
                writes = [item[1] for item in trace if item[0] == 'write']
                expected = list(range(destination, destination + 64, 4))
                if live:
                    expected.extend((destination + 24, destination + 28))
                assert writes == expected
                if mode == 'forward':
                    assert read_word(e, destination + 60) == 100
        return dict(final=dict(returned=result, faults=faults, page=digest(e.mem_read(PAGE, 4096)),
                               default=digest(e.mem_read(DEFAULT, 68))), accesses=trace)

    def compare(self, variants):
        cases = [(i, 4, 'plain') for i in (-2147483648, -1, 0, 1, 2, 3, 4, 2147483647)]
        cases += [(2, cap, 'plain') for cap in (-1, 0, 2, 3)]
        cases += [(2, 4, mode) for mode in ('forward', 'backward', 'self', 'slot-fault', 'read-fault', 'write-fault')]
        cases.append((0, 0, 'default-alias'))
        results = []
        for caller in (False, True):
            for image, capacity, mode in cases:
                args = image, capacity, mode, caller
                case = row(f'{mode}-{image}-{capacity}-wrapper={caller}', self.observe(None, *args),
                           {role: self.observe(code, *args) for role, code in variants.items()})
                if image == 2 and capacity == 4 and mode == 'plain':
                    assert not case['comparisons']['negative']['final_equal']
                    reversed_stores = case['comparisons']['reversed']
                    assert reversed_stores['final_equal'] and not reversed_stores['ordered_writes_equal']
                results.append(case)
        return results


class PairOracle(OriginalImage):
    def __init__(self, root):
        super().__init__(root, FIND, 119, 'ec96dabc1fbb5655a880b404d6a649c802e0bc82683fef23b097761bb91bd697',
                         NAMED, 0x460C9B, 36, '78ba2c5e01139b722446899a541b8b09235f04175f426fcc6b75a30eb4bbac49')
        assert self.image[CONTROL - BASE:CONTROL - BASE + 16] == bytes(16)

    def observe(self, code, mode, key, mask, capacity, hit):
        caller = mode.startswith('name-')
        storage = END - 16 if mode == 'unbounded-fault' else RECORDS
        output = {'alias-id': storage + hit * 8 + 4, 'alias-storage': CONTROL + 12,
                  'bad-output': END}.get(mode, OUTPUT)
        args = (SOURCE,) if caller else (key, CONTROL, output)
        e = self.mapped(args, code, caller=caller)
        e.mem_map(PAGE, 4096)
        e.mem_write(SOURCE, b'\xff\0' if key == 0xFFFFFFFF else b'C\0')
        e.mem_write(OUTPUT, words(0xAABBCCDD))
        e.mem_write(CONTROL, words(capacity, 0x12345678, mask, storage))
        for index in range(-1, 2 if mode == 'unbounded-fault' else 7):
            stored_key = key if index == hit else 0x100 + index
            resource = 0xAB000000 + index
            if (index == hit and mode == 'zero-hit') or (index == 3 and mode in ('miss', 'name-miss')):
                resource = 0
            e.mem_write(storage + index * 8, words(stored_key, resource))
        trace = watch(e, ((PAGE, 4096), (CONTROL, 16)))
        faults = execute(e, entry(code, FIND, NAMED if caller else None), args)
        returned = None if faults else e.reg_read(UC_X86_REG_EAX)
        published = read_word(e, output) if output != END else None
        if code is None:
            if mode in ('alias-storage', 'bad-output', 'unbounded-fault'):
                assert len(faults) == 1 and faults[0][1] == (hit * 9 + 4 if mode == 'alias-storage' else END)
            elif mode in ('miss', 'name-miss'):
                assert returned == 0 and published == 0xAABBCCDD
            else:
                expected = {'alias-id': hit, 'zero-hit': 0}.get(mode, 0xAB000000 + hit)
                assert returned == expected and (caller or published == hit & 0xFFFFFFFF)
        return dict(final=dict(returned=returned, published=published, faults=faults,
                               page=digest(e.mem_read(PAGE, 4096)), storage=read_word(e, CONTROL + 12)),
                    accesses=trace)

    def compare(self, variants):
        cases = [
            ('first', 2, 3, 4, 2), ('collision', 2, 3, 4, 3), ('wrap', 3, 3, 4, 1),
            ('zero-hit', 2, 3, 4, 2), ('zero-hit', 3, 3, 4, 1), ('miss', 2, 3, 4, 4),
            ('past-capacity', 3, 3, 4, 5), ('negative-capacity', 3, 3, -1, 1),
            ('negative-index', 0xFFFFFFFF, 0xFFFFFFFF, 4, -1),
            ('alias-id', 2, 3, 4, 2), ('alias-id', 3, 3, 4, 1), ('alias-storage', 2, 3, 4, 2),
            ('bad-output', 3, 3, 4, 1), ('unbounded-fault', 1, 1, 2, 9),
            ('name-direct', 67, 3, 4, 3), ('name-wrap', 0xFFFFFFFF, 3, 4, 1),
            ('name-miss', 67, 3, 4, 4),
        ]
        results = []
        for args in cases:
            case = row('-'.join(map(str, args)), self.observe(None, *args),
                       {role: self.observe(code, *args) for role, code in variants.items()})
            if args[0] == 'name-wrap':
                assert not case['comparisons']['negative']['final_equal']
            if args[0] == 'alias-id':
                assert not case['comparisons']['early']['final_equal']
            results.append(case)
        return results
