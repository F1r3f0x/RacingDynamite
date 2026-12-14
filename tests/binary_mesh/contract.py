"""Compare legacy binary meshes, caller-visible lists and fixed-point texture data."""
import struct

from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP, UC_X86_REG_FPCW, UC_X86_REG_FPSW

from font_scan.contract import FTOL, locked_conversion
from table_init.contract import BASE, CANDIDATE, OriginalImage, digest, execute, read_word, row, words

MESH, FORMAT = 0x462110, 0x461ba0
MESH_SHA = 'e672a4b7d3e882f11e04d667894068a917337a656f47a9a158ecf719916ebc49'
FORMAT_SHA = 'b259d73e975a4599d92e6416373a57ea1c0f548dfece856c744468bd0b87904c'
UNIT, ENCODE, DECODE = 0x47af10, 0x47af70, 0x47af74
INIT, COPY, ALLOC, FREE = 0x463630, 0x45fe30, 0x45f4a0, 0x45f8b0
FIND, LOAD, PUBLISH, APPEND, CLEAR = 0x460c80, 0x463250, 0x460150, 0x4636b0, 0x460000
INPUT, END, OUTPUT, PATH = 0x710000, 0x712000, 0x710400, 0x710440
PARAMS, VERTICES, FACES, COORDS, IDS, UV = [0x710500 + i * 256 for i in range(6)]


class BinaryOracle(OriginalImage):
    def __init__(self, root):
        super().__init__(root, MESH, 810, MESH_SHA, FORMAT, 0x461c52, 448, FORMAT_SHA)
        assert self.image[UNIT - BASE:UNIT - BASE + 8] == struct.pack('<2f', 1, 0)
        assert self.image[ENCODE - BASE:DECODE - BASE + 4] == struct.pack('<2f', 65535, 1/65536)
        self.targets = dict(_Gfx_InitResourceLists=INIT, _Gfx_CopyPrimitiveDescriptor=COPY,
                            _Gfx_AllocBytes=ALLOC, _Gfx_FreeBytes=FREE, _Gfx_FindNamedResource=FIND,
                            _Gfx_LoadLegacyImageResource=LOAD, _Gfx_PrimitiveResourceOpNative=PUBLISH,
                            _Gfx_AppendResourceId=APPEND, _Gfx_FreePrimitiveOwnedFields=CLEAR, __ftol=FTOL)
        self.runtime = locked_conversion(root, self.image)
        self.bindings = dict(_g_binaryMeshEncodeUv=ENCODE, _g_binaryMeshDecodeUv=DECODE,
                             _g_math3dUnitAndZero=UNIT)

    def observe(self, code, mode, n=1, control=0x37f):
        caller = mode == 'format'
        output = END - n * 4 if mode == 'short-output' else OUTPUT
        source = INPUT + (mode == 'unaligned')
        vertices = (struct.pack('<iii2f', -2147483648, 23, 16777217, 0.1, 1.25)
                    + struct.pack('<iii2f', 4, -5, 6, 1, 0.5)
                    + struct.pack('<iii2f', 7, 8, -9, -0.125, 0.0))
        if mode == 'special':
            vertices = words(3, 4, 5, 0x7fc12345, 0x7f800000) + vertices[20:]
        name = b'X' * (n if mode in ('format', 'load', 'unaligned', 'multiple') else 1) + b'\0'
        face = words(0, 1, 2) + name
        mesh = words(3, 2) + vertices + face + words(2, 0, 1) + b'Y\0'
        data = words(1) + mesh
        if mode == 'count':
            data = words(n)
        elif mode == 'partial':
            data = words(2) + mesh + words(50000, 0)
        elif mode == 'multiple':
            data = words(2) + mesh + mesh
        elif mode == 'boundary':
            data = words(1, n, -1)
            source = END - 12
        elif mode == 'short-input':
            data = data[:n]
            source = END - n
        args = (output, 3, source, 0, 0, PATH) if caller else (output, source, 777, 888, PATH)
        e = self.mapped(args, code, caller)
        e.reg_write(UC_X86_REG_FPCW, control)
        e.mem_map(INPUT, END - INPUT)
        if data:
            e.mem_write(source, data)
        e.mem_write(PATH, b'DATA\\\0')
        e.mem_write(PARAMS, words(0, VERTICES, 0, 0, FACES, COORDS, 0, IDS, 0))
        trace, appended, templates = [], [], []
        lists = counts = descriptor = None

        def service(uc, pc, size, opaque):
            nonlocal lists, counts, descriptor
            sp = uc.reg_read(UC_X86_REG_ESP)
            a, b, c, d = struct.unpack('<4I', uc.mem_read(sp + 4, 16))
            result = 0xdeadbeef
            if pc == INIT:
                lists, counts = a, b
                trace.append(('init',))
                return  # Use the actual zeroing helper.
            if pc == FTOL:
                trace.append(('convert', uc.reg_read(UC_X86_REG_FPCW)))
                return
            if pc == COPY:
                descriptor = a
                templates.append(b)
                trace.append(('template', b))
                uc.mem_write(a, words(*range(13), 1, PARAMS))
            elif pc == ALLOC:
                trace.append(('alloc', a))
                result = 0 if mode == 'failed' else UV
            elif pc == FREE:
                trace.append(('free', a))
                if mode == 'redirect':
                    uc.mem_write(descriptor + 56, words(OUTPUT + 40))
            elif pc == FIND:
                trace.append(('find', a))
                result = 0 if mode in ('load', 'redirect') else 19
            elif pc == LOAD:
                trace.append(('load', a, b, c == lists, d == counts))
                result = 22
                if mode == 'redirect':
                    uc.mem_write(PARAMS + 28, words(IDS + 32))
                uc.mem_write(c + 16, words(IDS + 80))
                uc.mem_write(d + 16, words(1))
            elif pc == PUBLISH:
                trace.append(('publish', a == descriptor, b, uc.mem_read(a, 60).hex()))
                result = 0 if mode == 'zero' else 7 + len(templates)
            elif pc == APPEND:
                offset = a - lists
                index = read_word(uc, b)
                trace.append(('append', offset, b - counts, index, c))
                assert offset in (4, 12, 16) and offset == b - counts
                appended.append((offset, c))
                array = read_word(uc, a) or INPUT + 0xc00 + 16 * offset
                uc.mem_write(a, words(array))
                uc.mem_write(array + 4 * index, words(c))
                uc.mem_write(b, words(index + 1))
            else:
                assert pc == CLEAR
                trace.append(('release', a == descriptor))
            uc.reg_write(UC_X86_REG_EAX, result)
            uc.reg_write(UC_X86_REG_EIP, read_word(uc, sp))
            uc.reg_write(UC_X86_REG_ESP, sp + 4)

        def access(uc, kind, address, size, value, op):
            if op == 'read':
                value = int.from_bytes(uc.mem_read(address, size), 'little')
            trace.append((op, address, size, value & 0xffffffff))
            if op == 'write' and mode == 'live':
                for field, buffer in ((4, VERTICES), (16, FACES), (20, COORDS)):
                    if address == buffer:
                        uc.mem_write(PARAMS + field, words(buffer + 96))

        for address in self.targets.values():
            e.hook_add(UC_HOOK_CODE, service, begin=address, end=address)
        e.hook_add(UC_HOOK_MEM_READ, access, 'read', begin=INPUT, end=END - 1)
        e.hook_add(UC_HOOK_MEM_READ, access, 'read', begin=UNIT, end=UNIT + 3)
        e.hook_add(UC_HOOK_MEM_READ, access, 'read', begin=ENCODE, end=DECODE + 3)
        e.hook_add(UC_HOOK_MEM_WRITE, access, 'write', begin=INPUT, end=END - 1)
        entry = FORMAT if caller else MESH if code is None else CANDIDATE
        faults = execute(e, entry, args)
        result = None if faults else e.reg_read(UC_X86_REG_EAX)
        if code is None:
            if mode == 'boundary':
                assert templates == ([] if n >= 50000 else [5 if n < 50 else 6 if n < 5000 else 7])
                assert bool(faults) == (0 < n < 50000)
                if n < 50000:
                    assert ('alloc', (8 * n) & 0xffffffff) in trace
                else:
                    assert not appended
            elif mode in ('short-input', 'short-output', 'failed'):
                assert faults
            else:
                assert not faults
                ids = [(12, 8 + i) for i in range(len(templates)) if mode != 'zero']
                assert appended == ids + ([] if mode == 'partial' else [(4, 0), (16, 0), (12, 0)])
                if mode == 'format':
                    assert e.mem_read(FACES, 16) == words(3, 0, 1, 2)
                    assert e.mem_read(UV + 8, 8) == words(65535, 32767)
                    assert e.mem_read(COORDS + 8, 8) == struct.pack('<2f', 65535/65536, 32767/65536)
                if mode == 'live':
                    assert e.mem_read(VERTICES + 100, 4) == struct.pack('<f', 23)
                    assert read_word(e, FACES + 104) == 1
                    assert e.mem_read(COORDS + 104, 4) == struct.pack('<f', 65535/65536)
                if mode == 'redirect':
                    assert read_word(e, IDS + 32) == 22 and read_word(e, PARAMS + 12) == 2
            if not faults:
                assert result == output
        return dict(final=dict(result=result, faults=faults, appended=appended, templates=templates,
                               arena=digest(e.mem_read(INPUT, END - INPUT)),
                               control=e.reg_read(UC_X86_REG_FPCW), top=e.reg_read(UC_X86_REG_FPSW) & 0x3800),
                    accesses=trace)

    def compare(self, variants):
        cases = [(mode, n) for mode in ('format', 'load', 'unaligned', 'multiple') for n in range(5)]
        cases += [(mode, 1, cw) for mode in ('precision', 'special') for cw in (0x37f, 0x27f, 0x7f, 0xb7f)]
        cases += [('count', 0), ('count', -1), ('partial',), ('live',), ('failed',), ('zero',), ('redirect',)]
        cases += [('boundary', n) for n in (-2147483648, -1, 0, 49, 50, 4999, 5000, 49999, 50000, 2147483647)]
        cases += [('short-output', n) for n in range(5)]
        cases += [('short-input', n) for n in (0, 4, 8, 12, 16, 20, 24, 28, 52, 72, 76, 80, 84, 85)]
        return [row('-'.join(map(str, args)), self.observe(None, *args),
                    {key: self.observe(code, *args) for key, code in variants.items()})
                for args in cases]
