"""Exercise primitive publication, template choice and ownership through the mesh reader."""
import struct

from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP

from table_init.contract import BASE, CANDIDATE, OriginalImage, digest, execute, read_word, row, words

PUBLISH, COPY, MESH = 0x460150, 0x45fe30, 0x462110
PUBLISH_SHA = '1818a9307d8d0f964619a2442a3c7b903673c8bb7ead3cb8775459e36f09e493'
COPY_SHA = '74d44ea963399ebd982226034a2a189aed81db2f1edeeb5229f40aa53ccf56e6'
MESH_SHA = 'e672a4b7d3e882f11e04d667894068a917337a656f47a9a158ecf719916ebc49'
GROW, FREE, ALLOC, CLEAR = 0x45f560, 0x45f8b0, 0x45f4a0, 0x460060
CONTROL, APPEND, RELEASE = 0x51fe30, 0x4636b0, 0x460000
ARENA, SLOTS, OTHER, OLD, NEW, END = 0x710000, 0x710100, 0x710200, 0x710300, 0x710400, 0x711000
TEXT, PARAMS, INPUT, OUTPUT, BUFFER = (ARENA + x for x in (0x500, 0x520, 0x600, 0x700, 0x800))
CLONE = dict(_Gfx_CopyAllocatedString=0x460480, _Gfx_CopyPrimitiveKind1Parameters=0x4604d0,
             _Gfx_CopyPrimitiveKind2Parameters=0x460300, _Gfx_CopyPrimitiveKind3Parameters=0x4603e0,
             _Gfx_CopyPrimitiveKind4Parameters=0x460430)
INIT = dict(_Gfx_InitPrimitiveKind1=0x45fa60, _Gfx_InitPrimitiveKind2=0x45faf0,
            _Gfx_InitPrimitiveKind3=0x45fbe0, _Gfx_InitPrimitiveKind4=0x45fc50,
            _Gfx_InitPrimitiveKind5=0x45fcb0, _Gfx_InitPrimitiveKind1Capacity=0x45fd00)

def watch(e, trace):
    def access(uc, kind, address, size, value, op):
        if op == 'read':
            value = int.from_bytes(uc.mem_read(address, size), 'little')
        trace.append((op, address, size, value & ((1 << (8 * size)) - 1)))

    for base, length in ((CONTROL, 16), (ARENA, END - ARENA)):
        e.hook_add(UC_HOOK_MEM_READ, access, 'read', begin=base, end=base + length - 1)
        e.hook_add(UC_HOOK_MEM_WRITE, access, 'write', begin=base, end=base + length - 1)


def finish(uc, sp, result):
    uc.reg_write(UC_X86_REG_EAX, result)
    uc.reg_write(UC_X86_REG_EIP, read_word(uc, sp))
    uc.reg_write(UC_X86_REG_ESP, sp + 4)


def compare_cases(oracle, variants, cases):
    return [row('-'.join(map(str, args)), oracle.observe(None, *args),
                {key: oracle.observe(code, *args) for key, code in variants.items()})
            for args in cases]


class PrimitiveOracle(OriginalImage):
    def observe(self, code, mode, slot=8, kind=1):
        caller = mode == 'mesh'
        publish = self.entry == PUBLISH
        source = ARENA if publish else OLD
        output = OLD if publish else NEW
        if mode == 'self':
            source = output
        if mode == 'overlap':
            source = output - 4
        if mode == 'short':
            source = END - 24
        if mode == 'short-output':
            output = END - 36
        if mode.startswith('remove'):
            source = 0
        args = (OUTPUT, INPUT, 0, 0, 0) if caller else (source if publish else output, slot)
        e = self.mapped(args, code, caller)
        e.mem_map(ARENA, 4096)
        cursor = 12 if mode == 'grow' else 10 if mode.startswith('remove') else 8
        e.mem_write(CONTROL, words(cursor, 777, 12, SLOTS))
        record = output if publish else source
        if mode in ('empty', 'mesh', 'failed', 'redirect', 'grow'):
            record = 0
        e.mem_write(SLOTS, words(*([0] * 8), record, OLD, OLD, 0))
        e.mem_write(OTHER + 32, words(NEW if record else OLD))
        e.mem_write(INPUT, words(1, 0, 0))
        e.mem_write(PARAMS, words(*range(9)))
        if source:
            e.mem_write(source, words(TEXT, *range(1, 13), kind, INPUT)[:END - source])
        trace, appended, copies, grows = [], [], [], []
        templates = list(INIT.values())
        copiers = list(CLONE.values())

        def service(uc, pc, size, data):
            sp = uc.reg_read(UC_X86_REG_ESP)
            a, b, c = struct.unpack('<III', uc.mem_read(sp + 4, 12))
            result = 0xdeadbeef
            if pc == GROW:
                grows.append(a)
                assert len(grows) <= 2
                trace.append(('grow', a))
                if len(grows) == 2:
                    uc.mem_write(a, words(8, 777, 16, OTHER))
            elif pc == CLEAR:
                trace.append(('clear', a))
                if mode in ('remove-redirect', 'replace-redirect'):
                    uc.mem_write(CONTROL + 12, words(OTHER))
            elif pc == FREE:
                trace.append(('free', a))
                if mode == 'remove-redirect':
                    uc.mem_write(CONTROL + 12, words(SLOTS))
            elif pc == ALLOC:
                trace.append(('alloc', a))
                result = BUFFER if not a else 0 if mode == 'failed' else NEW
                if mode == 'redirect':
                    uc.mem_write(CONTROL + 12, words(OTHER))
            elif pc in copiers:
                index = copiers.index(pc)
                copies.append(index)
                trace.append(('clone', index, a, b))
                uc.mem_write(b, words(PARAMS if index else TEXT + 4))
                if mode == 'cascade' and 1 <= index < 4:
                    uc.mem_write((output if publish else source) + 52, words(index + 1))
                    uc.mem_write(source + 56, words(INPUT + index * 4))
                if mode == 'bad-parameters' and index == 1:
                    uc.mem_write(b, words(0))
            elif pc in templates or pc == COPY:
                index = templates.index(pc) + 1 if pc != COPY else 0
                capacity = b if index in (0, 6) else 0
                trace.append(('template', index, a, capacity))
                uc.mem_write(a, words(TEXT, *range(1, 13), 1 if index in (0, 6) else index, PARAMS))
                uc.mem_write(PARAMS, words(capacity))
            elif pc == APPEND:
                appended.append(c)
                trace.append(('append', a, b, c))
            elif pc == RELEASE:
                trace.append(('release', a))
            else:
                assert pc == PUBLISH
                trace.append(('publish', a, b, uc.mem_read(a, 60).hex()))
                result = 8
            finish(uc, sp, result)

        watch(e, trace)
        helpers = set(self.targets.values()) | {APPEND, RELEASE, ALLOC, FREE, COPY if publish else PUBLISH}
        for address in helpers:
            e.hook_add(UC_HOOK_CODE, service, begin=address, end=address)
        entry = MESH if caller else self.entry if code is None else CANDIDATE
        faults = execute(e, entry, args)
        result = e.reg_read(UC_X86_REG_EAX) if (caller or publish) and not faults else None
        if code is None:
            fault_expected = mode in ('short', 'short-output', 'failed', 'bad-parameters')
            assert bool(faults) == (fault_expected or (not publish and mode == 'empty'))
            if caller:
                assert result == OUTPUT and appended == [8, 0, 0, 0]
            elif mode == 'cascade':
                assert copies == [0, 1, 2, 3, 4]
            elif publish and not faults:
                expected = 0 if not source or slot < 0 or slot >= 12 else slot or 8
                assert result == expected
                if mode == 'remove-redirect':
                    assert ('clear', OLD) in trace and ('free', NEW) in trace
                    assert read_word(e, SLOTS + 32) == 0 and read_word(e, OTHER + 32) == NEW
                if mode == 'redirect':
                    assert read_word(e, SLOTS + 32) == NEW and read_word(e, OLD) == TEXT + 4
                if mode == 'grow':
                    assert grows == [CONTROL, CONTROL]
                if mode == 'set' and slot == 8:
                    assert read_word(e, OLD + 16) == 4
                    assert read_word(e, OLD + 56) == (PARAMS if 1 <= kind <= 4 else INPUT)
            elif mode == 'copy' and slot == 8:
                if kind == 3:
                    assert read_word(e, OLD + 56) == PARAMS
                    assert read_word(e, NEW + 56) == read_word(e, NEW + 16) == INPUT
                if kind == 1:
                    assert read_word(e, NEW + 16) == PARAMS
                    assert e.mem_read(NEW + 20, 24) == words(1, 2, 4, 5, 6, 7)
            elif mode == 'template':
                index = slot if 0 <= slot <= 7 else 0
                assert ('template', min(index + 1, 6), NEW, {5: 100, 6: 10000, 7: 100000}.get(index, 0)) in trace
        return dict(final=dict(result=result, faults=faults, appended=appended, copies=copies,
                               table=e.mem_read(CONTROL, 16).hex(), arena=digest(e.mem_read(ARENA, 4096))),
                    accesses=trace)


class PublishOracle(PrimitiveOracle):
    entry = PUBLISH

    def __init__(self, root):
        super().__init__(root, PUBLISH, 419, PUBLISH_SHA, MESH, 0x462382, 810, MESH_SHA)
        self.targets = dict(CLONE, _Gfx_GrowPointerTable=GROW, _Gfx_FreeBytes=FREE,
                            _Gfx_AllocBytes=ALLOC, _Gfx_FreePrimitiveCurrentFields=CLEAR)
        self.bindings = dict(_g_nativeLineControl=CONTROL)
        assert self.image[CONTROL - BASE:CONTROL - BASE + 16] == bytes(16)

    def compare(self, variants):
        cases = [(mode, slot) for mode in ('set', 'remove')
                 for slot in (-2147483648, -1, 0, 1, 7, 8, 9, 11, 12, 2147483647)]
        cases += [('set', slot, kind) for slot in (0, 8, 11) for kind in (0, 2, 3, 4, 5, 99)]
        cases += [(mode,) for mode in ('remove-redirect', 'replace-redirect', 'cascade', 'failed',
                                       'empty', 'redirect', 'mesh', 'self', 'overlap', 'short', 'short-output')]
        return compare_cases(self, variants, cases + [('grow', 0)])


class CopyOracle(PrimitiveOracle):
    entry = COPY

    def __init__(self, root):
        super().__init__(root, COPY, 464, COPY_SHA, MESH, 0x46218e, 810, MESH_SHA)
        self.targets = dict(CLONE, **INIT)
        self.bindings = dict(_g_nativeLineControl=CONTROL)

    def compare(self, variants):
        cases = [('template', slot) for slot in (-2147483648, -1, *range(8), 12, 2147483647)]
        cases += [(mode, 8, kind) for mode in ('copy', 'self', 'overlap') for kind in (0, 1, 2, 3, 4, 5, 99)]
        cases += [(mode,) for mode in ('empty', 'bad-parameters', 'cascade', 'mesh', 'short', 'short-output')]
        return compare_cases(self, variants, cases)
