"""Compare cyclic keyframe preparation and the game dispatcher's animation tick."""
import hashlib
import struct

from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_ECX, UC_X86_REG_EDX, UC_X86_REG_ESP

from table_init.contract import BASE, CANDIDATE, OriginalImage, digest, execute, read_word, row, words

PREPARE, PLAY, GRID, LOG = 0x4356d0, 0x4357a0, 0x446f30, 0x45b5c0
PLC, POS, DESC, MESSAGE = 0x54f9cc, 0x553064, 0x54f908, 0x4994ac
COUNT, DATA, SLOTS, END = 0x700000, 0x701000, 0x725000, 0x730000
HEADER, OTHER = DATA + 64, DATA + 1024


class Animation(OriginalImage):
    def __init__(self, root, entry):
        self.entry = entry
        self.bindings = dict(_g_pActivePLC=PLC, _g_raceTrackPositions553064=POS)
        self.targets = {}
        if entry == PREPARE:
            super().__init__(root, PREPARE, 193, '3e9842be0efc9a7022322e86ba7e2dfe22e4cded633cbf948605a95614c283a3',
                             0x418c40, 0x418c44, 386, '62bda8d486aa464ff4e2fe36eaf1f21036acfe9c9fd3298d56d5aea6ed7e9320')
        else:
            assert entry == PLAY
            super().__init__(root, PLAY, 317, 'e793ad7dc5f4ef64bc1ad294ad6179df156425ca1dc6bf6fb99747daffb23823',
                             0x4172b0, 0x417980, 2664, 'cede02b6a866b89a80c5459fdda69148eaa8ee5a1fcfc73e5493cd5a614987f2')
            self.bindings.update(_g_posAnimatedDescriptors=DESC, _g_posAnimateMoveError=MESSAGE)
            self.targets.update(_Lisa_UpdateObjectSpatialGrid=GRID, _Log_Printf=LOG)
            assert self.image[MESSAGE-BASE:MESSAGE-BASE+32] == b'FEL VID LI_MOVEOBJECT ANIM OBJ\n\0'

    def observe(self, code, mode, count, frames, cursor, blob=None):
        e = self.mapped((), code)
        e.mem_map(COUNT, END-COUNT)
        e.mem_write(COUNT, b'\x9a'*(END-COUNT))
        for addr, value in ((PLC, COUNT), (POS, DATA), (DESC, SLOTS), (COUNT, count)):
            e.mem_write(addr, words(value))
        e.mem_write(DATA, words(16, -1, 254))
        for i in range(max(count, 1)):
            e.mem_write(SLOTS + 32*i, words(0x1234, 31, -200, 0x80000011, 1, 2, 3, 1))
        for track in (HEADER, OTHER):
            e.mem_write(track, words(frames if track == HEADER else 3, cursor))
            for i in range(8):
                e.mem_write(track+8+24*i, words(0xfffffff8+i*11, 0x7fffffff-i*123456789, 0x80000000+i,
                                               3599+i, -900+i, 7201+i))
        if blob is not None:
            assert len(blob) <= SLOTS-DATA and count*32 <= END-SLOTS
            e.mem_write(DATA, blob)
        if mode == 'null-count':
            e.mem_write(PLC, words(0))
        if mode == 'null-table':
            e.mem_write(POS, words(0))
        if mode == 'static':
            e.mem_write(DATA, words(-1, -1, -1))
            e.mem_write(DESC, words(0))
        if mode == 'partial':
            e.mem_write(DATA, words((END-DATA-16)//4))
            e.mem_write(END-16, words(frames, cursor, 2, 3))
        if mode == 'partial-next':
            e.mem_write(DATA, words((END-DATA-40)//4))
            e.mem_write(END-40, words(frames, cursor, 4, 5, 6, 0, 0, 0, 2, 3))
        if mode == 'overflow':
            e.mem_write(DATA, words(0x40000010))
        if mode == 'outside':
            e.mem_write(DATA, words(0x123456))
        if mode == 'share':
            e.mem_write(DATA+8, words(14))
        if mode == 'dead':
            e.mem_write(SLOTS+28, words(cursor))
        if mode == 'alias':
            e.mem_write(DESC, words(HEADER+4))
            e.mem_write(HEADER+32, words(1))
        if mode == 'partial-slot':
            e.mem_write(DESC, words(COUNT-12))
            e.mem_write(COUNT+16, words(1))
        if mode == 'no-slot':
            e.mem_write(DESC, words(0))
        if mode == 'shorten':
            e.mem_write(PLC, words(HEADER+8))
            e.mem_write(HEADER+8, words(3))
        calls, events = [], []
        large = blob is not None
        trace = hashlib.sha256()
        changes = accesses = 0

        def access(uc, kind, addr, size, value, op):
            nonlocal changes, accesses
            assert size == 4
            if op == 'r':
                if mode == 'shrink' and addr == HEADER and changes:
                    uc.mem_write(HEADER, words(1))
                if mode == 'redirect' and addr == POS and changes == 1:
                    uc.mem_write(POS, words(OTHER-64))
                if addr == POS and mode == 'redirect':
                    changes += 1
                value = read_word(uc, addr)
            else:
                if mode == 'shrink':
                    changes += 1
                value &= 0xffffffff
            accesses += 1
            if large:
                trace.update(struct.pack('<cII', op.encode(), addr, value))
            else:
                events.append((op, addr, value))

        def external(uc, pc, size, data):
            arg = read_word(uc, uc.reg_read(UC_X86_REG_ESP)+4)
            result = 0
            if pc == GRID:
                if mode in ('reject', 'logger'):
                    result = cursor or 1
                if mode == 'replace':
                    uc.mem_write(DESC, words(SLOTS+4096))
                    uc.mem_write(SLOTS+4096+64+28, words(1))
                if mode == 'stop':
                    uc.mem_write(COUNT, words(0))
                if mode == 'advance':
                    uc.mem_write(HEADER+4, words(0xffffffff))
            elif mode == 'logger':
                uc.mem_write(HEADER+4, words(73))
                uc.mem_write(POS, words(0))
            calls.append((pc, arg, result))
            events.append(('call', pc, arg, result, accesses))
            uc.reg_write(UC_X86_REG_EAX, result)
            uc.reg_write(UC_X86_REG_ECX, 0xcccccccc)
            uc.reg_write(UC_X86_REG_EDX, 0xdddddddd)

        for pc in self.targets.values():
            e.mem_write(pc, b'\xc3')
            e.hook_add(UC_HOOK_CODE, external, begin=pc, end=pc)
        for hook, op in ((UC_HOOK_MEM_READ, 'r'), (UC_HOOK_MEM_WRITE, 'w')):
            e.hook_add(hook, access, op, begin=BASE, end=END-1)
        faults = execute(e, self.entry if code is None else CANDIDATE)
        if code is None:
            invalid = mode in ('null-count', 'null-table', 'outside', 'partial', 'partial-slot', 'no-slot', 'partial-next')
            assert len(faults) == int(invalid), (mode, faults)
            if self.entry == PREPARE and mode == 'normal' and count > 0:
                assert read_word(e, HEADER+8) == (0xfffffff5 if frames > 1 else 0)
                assert read_word(e, HEADER+20) == 3599
            if self.entry == PLAY:
                if mode == 'normal' and count > 0:
                    index = 0 if frames == cursor else cursor
                    assert read_word(e, HEADER+4) == (index+1) & 0xffffffff
                if mode == 'logger':
                    assert read_word(e, HEADER+4) == 74 and calls[-1][0:2] == (LOG, MESSAGE)
                if mode == 'advance':
                    assert read_word(e, HEADER+4) == 0
                if mode == 'static':
                    assert not calls
        return dict(final=dict(faults=faults, calls=calls, storage=digest(e.mem_read(COUNT, END-COUNT)),
                               pos=digest(e.mem_read(DATA, len(blob))) if large else None),
                    accesses=[accesses, trace.hexdigest(), events])

    def compare(self, variants):
        cases = [(m, 1, 3, 0) for m in ('null-count', 'null-table', 'outside', 'partial', 'static', 'overflow',
                                         'redirect')]
        cases.extend([('normal', -1, 2, 0), ('normal', 0, 2, 0), ('share', 3, 3, 0)])
        if self.entry == PREPARE:
            cases.extend(('normal', n, k, 1) for n in (1, 2, 3) for k in (-1, 0, 1, 2, 5, 8))
            cases.extend([('partial-next', 1, 2, 0), ('partial-next', 1, -2147483648, 0),
                          ('shrink', 1, 3, 0), ('shorten', 3, 3, 0)])
        else:
            cases.extend(('normal', n, 3, c) for n in (1, 3) for c in (-1, 0, 1, 2, 3, 4, 0x40000000))
            cases.extend(('dead', 1, 2, flag) for flag in (0, 2, -1))
            cases.extend((m, 1, 2, 0) for m in ('alias', 'no-slot', 'partial-slot', 'advance', 'logger'))
            cases.extend([('stop', 3, 1, 0), ('replace', 3, 2, 0), ('reject', 1, 3, -1),
                          ('normal', 1, 0, 0), ('normal', 1, -2, 1)])
        return [row('-'.join(map(str, args)), self.observe(None, *args),
                    {k: self.observe(body, *args) for k, body in variants.items()}) for args in cases]
