"""Compare 3DS reader setup, temporary link release and cdecl aggregate return."""
import struct

from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP

from table_init.contract import BASE, CANDIDATE, OriginalImage, digest, execute, read_word, row, words

READ, FORMAT, PARSE = 0x462440, 0x461ba0, 0x462540
READ_SHA = '6856d80002ce61f89055848dc7f7af20f5404bc88e9ef4080555e2ff55a627cf'
FORMAT_SHA = 'b259d73e975a4599d92e6416373a57ea1c0f548dfece856c744468bd0b87904c'
COPY, CLEAR, FREE = 0x45fe30, 0x460000, 0x4693b0
LISTS, COUNTS, CURSOR, PREFIX = 0x51ab48, 0x51fc30, 0x51fcd4, 0x51fe2c
OBJECT, MATERIAL, PRIMITIVE = 0x520394, 0x520398, 0x51fe50
OBJECT_TAIL, MATERIAL_TAIL = 0x51fb7c, 0x51fb84
INPUT, PATH, OUTPUT, END = 0x710000, 0x710100, 0x710200, 0x711000


class MeshOracle(OriginalImage):
    def __init__(self, root):
        super().__init__(root, READ, 247, READ_SHA, FORMAT, 0x461cad, 448, FORMAT_SHA)
        self.targets = dict(_Gfx_CopyPrimitiveDescriptor=COPY, _Gfx_FreePrimitiveOwnedFields=CLEAR,
                            _Gfx_MeshReadChunk=PARSE, _free=FREE)
        self.bindings = dict(_g_gfxMeshLists=LISTS, _g_gfxMeshCounts=COUNTS,
                             _g_gfxMeshReadCursor=CURSOR, _g_gfxMeshPrefix=PREFIX,
                             _g_gfxMeshObjectHead=OBJECT, _g_gfxMeshMaterialHead=MATERIAL,
                             _g_gfxMeshObjectAppend=OBJECT_TAIL, _g_gfxMeshMaterialAppend=MATERIAL_TAIL,
                             _g_gfxMeshPrimitive=PRIMITIVE)
        for va in self.bindings.values():
            assert self.image[va - BASE:va + 4 - BASE] == words(0)

    def observe(self, code, mode, objects=0, materials=0):
        caller = mode.startswith('format')
        real = mode.endswith('name')
        output = {'overlap': LISTS + 4, 'self': LISTS, 'unaligned': OUTPUT + 1,
                  'fault': END - 4 * objects}.get(mode, OUTPUT)
        args = (output, 4, INPUT, 0, 0, PATH) if caller else (output, INPUT, PATH, 0x1234, 0x5678)
        e = self.mapped(args, code, caller)
        e.mem_map(INPUT, END - INPUT)
        e.mem_write(INPUT, struct.pack('<HI', 0xa000, 8) + b'A\0' + bytes(32))
        e.mem_write(PATH, b'data\\\0')
        regions = ((LISTS, 24), (COUNTS, 20), (CURSOR, 4), (PREFIX, 4), (OBJECT, 8),
                   (OBJECT_TAIL, 12), (PRIMITIVE, 60), (0x51fd28, 8))
        for address, length in regions:
            e.mem_write(address, b'\xa5' * length)

        def chain(start, count, offset):
            sequence = []
            for i in range(count):
                node = start + i * 64
                name = 0 if mode == 'null-name-pointer' else node + 52
                e.mem_write(node, words(name))
                e.mem_write(node + offset, words(node + 64 if i + 1 < count else 0))
                sequence.extend((name, node))
            return sequence

        ob, mat = INPUT + 0x400, INPUT + 0x800
        expected = chain(ob, objects, 44) + chain(mat, materials, 16)
        published = words(111, 222, 333, 444, 555)
        trace, freed = [], []

        def service(uc, pc, size, data):
            sp = uc.reg_read(UC_X86_REG_ESP)
            a, b = struct.unpack('<II', uc.mem_read(sp + 4, 8))
            if pc == COPY:
                trace.append(('copy', a, b))
            elif pc == PARSE:
                trace.append(('parse', read_word(uc, CURSOR), read_word(uc, PREFIX)))
                if real:
                    return
                uc.mem_write(OBJECT, words(ob if objects else 0, mat if materials else 0))
                uc.mem_write(LISTS, published)
                if mode == 'broken':
                    uc.mem_write(ob + 44, words(END))
            elif pc == CLEAR:
                trace.append(('release', a))
            else:
                freed.append(a)
                trace.append(('free', a))
                if mode == 'skip' and a == ob + 52:
                    uc.mem_write(ob + 44, words(ob + 128))
                if mode == 'late' and a == ob:
                    # Current next already loaded. Material head and return value are still live.
                    uc.mem_write(ob + 44, words(0))
                    uc.mem_write(MATERIAL, words(0))
                    uc.mem_write(LISTS + 16, words(999))
            uc.reg_write(UC_X86_REG_EAX, 0xdeadbeef)
            uc.reg_write(UC_X86_REG_EIP, read_word(uc, sp))
            uc.reg_write(UC_X86_REG_ESP, sp + 4)

        def access(uc, kind, address, size, value, op):
            if op == 'read':
                value = int.from_bytes(uc.mem_read(address, size), 'little')
            trace.append((op, address, size, value & 0xffffffff))

        for base, length in (*regions, (INPUT, END - INPUT)):
            e.hook_add(UC_HOOK_MEM_READ, access, 'read', begin=base, end=base + length - 1)
            e.hook_add(UC_HOOK_MEM_WRITE, access, 'write', begin=base, end=base + length - 1)
        for address in self.targets.values():
            e.hook_add(UC_HOOK_CODE, service, begin=address, end=address)
        entry = FORMAT if caller else READ if code is None else CANDIDATE
        faults = execute(e, entry, args)
        result = None if faults else e.reg_read(UC_X86_REG_EAX)
        if code is None:
            assert ('copy', PRIMITIVE, 7) in trace and ('parse', INPUT, PATH) in trace
            assert ('release', PRIMITIVE) in trace
            assert read_word(e, OBJECT_TAIL) == OBJECT and read_word(e, MATERIAL_TAIL) == MATERIAL
            if mode == 'late':
                expected = expected[:4]
                published = words(111, 222, 333, 444, 999)
            if mode == 'skip':
                del expected[2:4]
            assert freed == expected
            if mode in ('fault', 'broken'):
                assert faults and faults[0][1] == END
            else:
                assert result == output
                if mode == 'overlap':
                    published = words(*([111] * 5))
                if real:
                    assert read_word(e, CURSOR) == INPUT + 8 and e.mem_read(0x51fd28, 2) == b'A\0'
                    published = bytes(20)
                assert e.mem_read(output, 20) == published
        return dict(final=dict(result=result, faults=faults, releases=freed,
                               state=[digest(e.mem_read(a, n)) for a, n in regions],
                               arena=digest(e.mem_read(INPUT, END - INPUT))), accesses=trace)

    def compare(self, variants):
        cases = [('links', i, j) for i in (0, 1, 2, 6) for j in (0, 1, 2, 5)]
        cases += [('format', 1, 2), ('format-name',), ('name',), ('null-name-pointer', 2, 2),
                  ('skip', 3, 1), ('late', 2, 1), ('overlap',), ('self',), ('unaligned',), ('broken', 1)]
        cases += [('fault', n, 1) for n in range(5)]
        return [row('-'.join(map(str, args)), self.observe(None, *args),
                    {key: self.observe(code, *args) for key, code in variants.items()})
                for args in cases]
