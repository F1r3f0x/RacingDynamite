"""Compare menu code polling, sound requests and live option limits."""
import struct

from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP

from table_init.contract import BASE, CANDIDATE, OriginalImage, digest, execute, read_word, row, words

POLL, KEY, MATCH, SOUND = 0x409ef0, 0x409610, 0x456120, 0x403d40
POLL_SHA = 'e43e782b9ac45e967bca25cef05bca1412fa1c47206e9370f299afc27a02ca88'
KEY_SHA = 'd2d56667a955489bcc07b6228f61c2a86a0ef9c8aa749c205c381516c969f6a2'
CODES, FLAGS, REDRAW, TIMER = 0x47df88, 0x54f920, 0x4be58c, 0x4be598
CARS, EXTRA, ITEMS, COUNT, HEAP = 0x4be6e0, 0x4be728, 0x4be768, 0x4be858, 0x710000


class CheatOracle(OriginalImage):
    def __init__(self, root):
        super().__init__(root, POLL, 185, POLL_SHA, KEY, 0x40962f, 2272, KEY_SHA)
        self.bindings = dict(_g_menuCheatStrings=CODES, _g_gameStateArray=FLAGS,
                             _g_menuPageRedrawRequired=REDRAW, _g_menuTrackPreviewDirty=EXTRA,
                             _g_menuCarNetworkState=CARS, _g_menuAvailableCarCount=COUNT,
                             _g_menuItemPointers=ITEMS)
        self.targets = dict(_Input_MatchCheatCode=MATCH, _Menu_PlaySound=SOUND)
        self.pointers = struct.unpack_from('<7I', self.image, CODES - BASE)
        names = [self.image[va - BASE:va - BASE + 12].split(b'\0')[0] for va in self.pointers]
        assert names == [b'BANARNE', b'SURMULE', b'SLASKTRATT', b'FILMJOLK', b'SKUNK', b'SVINPOLE', b'STRINGS']

    def observe(self, code, matches, initial=0, mode='poll'):
        caller = mode == 'key'
        args = (0, 0) if caller else ()
        e = self.mapped(args, code, caller)
        e.mem_map(HEAP, 4096)
        e.mem_write(HEAP, b'\xcd' * 4096)
        e.mem_write(TIMER, struct.pack('<d', 1080.0))
        e.mem_write(CARS, b'\x5a' * 64)
        e.mem_write(COUNT, words(5))
        e.mem_write(FLAGS, words(*([initial] * 10)))
        for i, index in enumerate((4, 5, 15)):
            item = HEAP + 64 * i
            limits = COUNT - 8 if i == 0 and mode == 'alias' else item + 32
            e.mem_write(ITEMS + 4 * index, words(item))
            e.mem_write(item + 16, words(limits))
        if mode == 'fault':
            e.mem_write(ITEMS + 16, words(0))
        trace, polls, sounds = [], [], []

        def call(uc, pc, size, data):
            sp = uc.reg_read(UC_X86_REG_ESP)
            if pc == MATCH:
                index = len(polls)
                address = read_word(uc, sp + 4)
                polls.append(address)
                result = 0x50de19 if matches & (1 << index) else 0
                trace.append(('match', address, result))
            else:
                request = struct.unpack('<4I', uc.mem_read(sp + 4, 16))
                sounds.append(request)
                trace.append(('sound', *request))
                if mode == 'sound':
                    uc.mem_write(FLAGS + 8, words(1))
                    uc.mem_write(CODES + 24, words(self.pointers[0]))
                result = 0xffffffff
            uc.reg_write(UC_X86_REG_EAX, result)
            uc.reg_write(UC_X86_REG_EIP, read_word(uc, sp))
            uc.reg_write(UC_X86_REG_ESP, sp + 4)

        def access(uc, kind, address, size, value, op):
            if mode == 'redirect' and op == 'write' and address == COUNT:
                # Replace the first item just as the count is published.
                uc.mem_write(ITEMS + 16, words(HEAP + 128))
            if op == 'read':
                value = int.from_bytes(uc.mem_read(address, size), 'little')
            trace.append((op, address, size, value & 0xffffffff))

        for start, end in ((CODES, CODES + 27), (FLAGS, FLAGS + 39), (REDRAW, COUNT + 3), (HEAP, HEAP + 4095)):
            e.hook_add(UC_HOOK_MEM_READ, access, 'read', begin=start, end=end)
            e.hook_add(UC_HOOK_MEM_WRITE, access, 'write', begin=start, end=end)
        for pc in (MATCH, SOUND):
            e.hook_add(UC_HOOK_CODE, call, begin=pc, end=pc)
        faults = execute(e, KEY if caller else POLL if code is None else CANDIDATE, args)
        result = e.reg_read(UC_X86_REG_EAX) if caller else None
        if code is None:
            assert tuple(polls) == self.pointers[:6] + (self.pointers[0 if mode == 'sound' else 6],)
            assert sounds == [(0, 0, 0xfde8, 0x55f0)] * matches.bit_count()
            assert not caller or result == 0x441
            if mode == 'fault':
                assert len(faults) == 1 and faults[0][1:] == (16, 4)
                assert read_word(e, COUNT) == 11
            else:
                assert not faults
            if mode == 'redirect':
                assert read_word(e, HEAP + 40) == 10 and read_word(e, HEAP + 168) == 0xcdcdcdcd
            if mode == 'alias':
                assert read_word(e, COUNT) == 10 and read_word(e, HEAP + 104) == 9
            if mode == 'poll':
                for i in range(7):
                    assert read_word(e, FLAGS + 4 * i) == initial ^ ((matches >> i) & 1)
                if read_word(e, FLAGS + 8):
                    assert e.mem_read(CARS, 44) == words(*range(11))
                    assert read_word(e, COUNT) == 11
        return dict(final=dict(result=result, faults=faults, polls=polls, sounds=sounds,
                               flags=digest(e.mem_read(FLAGS, 40)), limits=digest(e.mem_read(HEAP, 4096)),
                               state=digest(e.mem_read(REDRAW, COUNT + 4 - REDRAW))), accesses=trace)

    def compare(self, variants):
        # Independent match masks probe the polling loop. The native matcher
        # consumes the character queue on its first hit.
        cases = [(mask, 0, 'poll') for mask in range(128)]
        cases += [(mask, initial, 'poll') for initial in (1, 0x80000000, 0xffffffff) for mask in (0, 2, 4, 6, 127)]
        cases += [(4, 0, 'redirect'), (4, 0, 'alias'), (4, 0, 'fault'), (1, 0, 'sound'), (6, 0, 'key')]
        return [row(f'{mode}-{mask}-{initial}', self.observe(None, mask, initial, mode),
                    {k: self.observe(body, mask, initial, mode) for k, body in variants.items()})
                for mask, initial, mode in cases]
