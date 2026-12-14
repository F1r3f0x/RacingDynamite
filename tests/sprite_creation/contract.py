"""Compare descriptor creation, name allocation and live pixel copies with the Windows game."""

from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_ESP

from table_init.contract import BASE, CANDIDATE, STACK, OriginalImage, digest, execute, read_word, row, words

ALLOC, MALLOC, STRING = 0x45F4A0, 0x469400, 0x460480
CREATE, PIXELS, WRAPPER = 0x461210, 0x4612A0, 0x45C920
DEFAULT, IMAGES = 0x51FB88, 0x520380
DATA = {'_g_nativeSpriteDefault': DEFAULT, '_g_nativeImageControl': IMAGES}
ALLOC_CALL = {'_Gfx_AllocBytes': ALLOC}
CALLS = dict(ALLOC_CALL, _Gfx_CopyAllocatedString=STRING, _Gfx_CopySpriteDescriptorPixels=PIXELS)
PAGE, END = 0x710000, 0x711000
SLOTS, SRC, DST = PAGE + 64, PAGE + 128, PAGE + 256
NAME, INPUT, OUTPUT, BUFFER = PAGE + 384, PAGE + 512, PAGE + 1024, PAGE + 2048
CREATE_HASH = 'd1ca418b53f65abb20e0ec43adeb04905cbd9b247a7c5c188818a512b3620dc9'


def observe(e, entry, args, replies=(), mode='', check_local=False):
    trace, sizes = [], []
    local_reads = []
    redirected = False
    pixel_pointer_reads = 0

    def access(uc, kind, address, size, value, op):
        nonlocal redirected, pixel_pointer_reads
        if check_local and address == STACK - 4 and op == 'read' and len(trace) <= 1:
            local_reads.append((size, read_word(uc, address)))
        if not (PAGE <= address < END or IMAGES <= address < IMAGES + 16 or DEFAULT <= address < DEFAULT + 64):
            return
        if op == 'read':
            if mode == 'late-owner' and address == DST + 16:
                pixel_pointer_reads += 1
                if pixel_pointer_reads == 2:
                    uc.mem_write(address, words(OUTPUT + 17))
            if mode == 'redirect' and address == SLOTS + 8 and not redirected:
                # The first slot is still non-null. The second lookup uses another table.
                uc.mem_write(IMAGES + 12, words(SLOTS + 16))
                redirected = True
            value = int.from_bytes(uc.mem_read(address, size), 'little')
        trace.append((op, address, size, value))

    def allocate(uc, address, size, data):
        argument = read_word(uc, uc.reg_read(UC_X86_REG_ESP) + 4)
        if address == ALLOC:
            trace.append(('allocate', argument))
            return
        answer = replies[len(sizes)]
        sizes.append(argument)
        trace.append(('malloc', argument, answer))
        if mode == 'changed-name':
            uc.mem_write(NAME, b'xyz123')
        if mode == 'changed-width' and len(sizes) == 2:
            uc.mem_write(DST + 4, words(7))
        uc.reg_write(UC_X86_REG_EAX, answer)

    e.mem_write(MALLOC, b'\xc3')
    for address in (ALLOC, MALLOC):
        e.hook_add(UC_HOOK_CODE, allocate, begin=address, end=address)
    e.hook_add(UC_HOOK_MEM_READ, access, 'read')
    e.hook_add(UC_HOOK_MEM_WRITE, access, 'write')
    faults = execute(e, entry, args)
    assert (mode == 'redirect') == redirected
    return dict(final=dict(result=None if faults else e.reg_read(UC_X86_REG_EAX),
                           faults=faults, sizes=sizes, memory=digest(e.mem_read(PAGE, 4096)),
                           local_reads=local_reads), accesses=trace)


class SpriteOracle(OriginalImage):
    def __init__(self, root, entry, size, expected, call):
        super().__init__(root, entry, size, expected, CREATE, call, 143, CREATE_HASH)
        self.entry = entry

    def setup(self, args, code, caller=False):
        e = self.mapped(args, code, caller=caller)
        e.mem_map(PAGE, 4096)
        e.mem_write(PAGE, b'\xa5' * 4096)
        e.mem_write(NAME, b'abcde\0')
        e.mem_write(INPUT, b'ABC--DEF--GHI--')
        return e

    def construct(self, code, mode, wrapper=False):
        image = {'zero': 0, 'missing': 1, 'negative': -1, 'past-end': 4, 'null-table': 0}.get(mode, 2)
        args = DST, image
        e = self.setup(args, code, caller=wrapper or self.entry != CREATE)
        e.mem_write(STACK - 4, words(0x13579BDF))
        e.mem_write(IMAGES + 8, words(4, 0 if mode == 'null-table' else SLOTS))
        e.mem_write(SLOTS, words(SRC, 0, SRC, 0, 0, 0, 0, 0))
        name = 0 if mode == 'null-name' else NAME
        width, height = (0x80000003, 2) if mode == 'wrapped-size' else (3, 2)
        e.mem_write(SRC, words(name, width, height, 17, INPUT, 5, *range(6, 16)))
        e.mem_write(DEFAULT, words(NAME, 2, 1, 29, INPUT + 5, 5, *range(6, 16)))
        replies = (0 if mode == 'name-failure' else BUFFER, 0 if mode == 'pixel-failure' else OUTPUT)
        if not name:
            replies = (OUTPUT,)
        entry = WRAPPER if wrapper else CANDIDATE if self.entry == CREATE and code is not None else CREATE
        result = observe(e, entry, args, replies, mode, check_local=not wrapper and self.entry == CREATE)
        final = result['final']
        if code is None:
            if mode in ('name-failure', 'pixel-failure', 'redirect', 'null-table'):
                assert len(final['faults']) == 1 and final['faults'][0][1] == 0
            else:
                assert not final['faults']
                if wrapper:
                    assert final['result'] == 1
                if mode == 'live':
                    assert final['sizes'] == [6, 6]
                    assert e.mem_read(OUTPUT, 6) == b'ABCDEF' and e.mem_read(BUFFER, 6) == b'abcde\0'
                    assert e.mem_read(DST + 24, 8) == words(BUFFER, OUTPUT)
                if image != 2:
                    assert final['sizes'] == [6, 2] and e.mem_read(OUTPUT, 2) == b'DE'
                if mode == 'late-owner':
                    assert read_word(e, DST + 28) == OUTPUT + 17
                if mode == 'changed-width':
                    assert read_word(e, DST + 20) == 7
                if mode == 'wrapped-size':
                    assert final['sizes'] == [6, 6]
                if mode in ('negative', 'past-end') and not wrapper and self.entry == CREATE:
                    assert final['local_reads'] == [(4, 0x13579BDF)]
        return result

    def caller(self, variants):
        case = row('create-sprite', self.construct(None, 'live'),
                   {role: self.construct(code, 'live') for role, code in variants.items()})
        assert not case['comparisons']['negative']['final_equal']
        return case


class CreateOracle(SpriteOracle):
    def __init__(self, root):
        OriginalImage.__init__(self, root, CREATE, 143, CREATE_HASH, WRAPPER, 0x45C92A, 24,
                               'fd5cdd32124a607730e33cc3717641031757e7524d4bc8252ea6d7a0fe506b0e')
        self.entry = CREATE
        for address, length in ((IMAGES, 16), (DEFAULT, 64)):
            assert self.image[address - BASE:address - BASE + length] == bytes(length)

    def compare(self, variants):
        results = []
        for wrapper in (False, True):
            for mode in ('live', 'zero', 'missing', 'negative', 'past-end', 'null-table', 'null-name',
                         'redirect', 'changed-width', 'late-owner', 'wrapped-size', 'name-failure', 'pixel-failure'):
                case = row(f'{mode}-wrapper={wrapper}', self.construct(None, mode, wrapper),
                           {role: self.construct(code, mode, wrapper) for role, code in variants.items()})
                if mode == 'live':
                    assert not case['comparisons']['negative']['final_equal']
                results.append(case)
        return results


class StringOracle(SpriteOracle):
    def __init__(self, root):
        super().__init__(root, STRING, 72, 'c74c6d2d995e97623501ae2f7f259573637233d61412dbf2db008c793eaa2e5d',
                         0x461261)

    def direct(self, code, mode, incoming):
        source = {'null': 0, 'empty': NAME + 5, 'bad-source': END - 2}.get(mode, NAME)
        destination = {'alias': NAME, 'bad-destination': END}.get(mode, DST)
        reply = {'failure': 0, 'overlap': NAME + 1, 'short-buffer': END - 2}.get(mode, BUFFER)
        args = source, destination
        e = self.setup(args, code)
        e.reg_write(UC_X86_REG_EAX, incoming)
        result = observe(e, CANDIDATE if code is not None else STRING, args, (reply,), mode)
        final = result['final']
        if code is None:
            if mode in ('bad-source', 'bad-destination', 'failure', 'short-buffer'):
                assert len(final['faults']) == 1 and final['faults'][0][1] == (0 if mode == 'failure' else END)
            elif mode == 'null':
                assert final['result'] == incoming and not final['sizes'] and read_word(e, DST) == 0
            else:
                count = 1 if mode == 'empty' else 6
                assert final['result'] == count and final['sizes'] == [count]
                expected = {'overlap': b'aaaaaa', 'changed-name': b'xyz123', 'alias': words(BUFFER) + b'e\0',
                            'empty': b'\0'}.get(mode, b'abcde\0')
                assert e.mem_read(reply, count) == expected
        return result

    def compare(self, variants):
        results = []
        for mode in ('null', 'empty', 'ordinary', 'alias', 'changed-name', 'overlap',
                     'bad-source', 'bad-destination', 'failure', 'short-buffer'):
            for incoming in ((0x11223344, 0xDEADC0DE) if mode == 'null' else (0x44556677,)):
                case = row(f'{mode}-{incoming}', self.direct(None, mode, incoming),
                           {role: self.direct(code, mode, incoming) for role, code in variants.items()})
                results.append(case)
        return results + [self.caller(variants)]


class PixelOracle(SpriteOracle):
    def __init__(self, root):
        super().__init__(root, PIXELS, 61, '32a8a30b19b528630595c3efaab77bc2ff20798c4a133ae569091264cc784e5f',
                         0x461289)

    def direct(self, code, mode, width, height):
        source = {'backward': INPUT + 10, 'read-fault': END - 2}.get(mode, INPUT)
        target = {'forward': INPUT + 1, 'same': INPUT, 'write-fault': END - 2,
                  'width': SRC + 4, 'height': SRC + 8, 'stride': DST + 20, 'address': DST + 16}.get(mode, OUTPUT)
        args = SRC, DST
        e = self.setup(args, code)
        e.mem_write(SRC, words(0, width, height, 0, source, -5 if mode == 'backward' else 5))
        e.mem_write(DST, words(0, 0, 0, 0, target, 4))
        if mode in ('width', 'height', 'stride', 'address'):
            e.mem_write(INPUT, b'\0')
        result = observe(e, CANDIDATE if code is not None else PIXELS, args)
        final = result['final']
        if code is None:
            if mode.endswith('-fault'):
                assert len(final['faults']) == 1 and final['faults'][0][1] == END
            else:
                assert final['result'] == SRC
                if mode == 'forward':
                    assert e.mem_read(INPUT, 6) == b'AAAAAA'
                if mode == 'backward':
                    assert e.mem_read(OUTPUT, 11) == b'GHI\xa5DEF\xa5ABC'
                if mode == 'width':
                    assert read_word(e, SRC + 4) == 0
                if mode == 'height':
                    assert read_word(e, SRC + 8) == 0
                if mode == 'address':
                    assert read_word(e, DST + 20) == ord('D')
        return result

    def compare(self, variants):
        cases = [('plain', w, h) for w, h in ((0, 0), (-1, 2), (0, 3), (2, -1), (3, 3), (257, 1))]
        cases += [('forward', 5, 1), ('same', 3, 3), ('backward', 3, 3), ('read-fault', 3, 1),
                  ('write-fault', 3, 1), ('width', 3, 2), ('height', 1, 2), ('stride', 1, 2), ('address', 1, 2)]
        results = []
        for args in cases:
            results.append(row('-'.join(map(str, args)), self.direct(None, *args),
                               {role: self.direct(code, *args) for role, code in variants.items()}))
        return results + [self.caller(variants)]
