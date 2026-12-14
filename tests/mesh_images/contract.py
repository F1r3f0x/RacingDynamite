"""Compare the two Windows image loaders at their descriptor and resource boundaries."""
import struct

from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP

from table_init.contract import CANDIDATE, OriginalImage, digest, execute, read_word, row, words

LEGACY, BINARY = 0x463250, 0x462110
LEGACY_SHA = '60b894ab3acf12de9bfcd5a50e8af9d329572418c158e2705288024705d9d50d'
BINARY_SHA = 'e672a4b7d3e882f11e04d667894068a917337a656f47a9a158ecf719916ebc49'
ENTRY, MESH = 0x4633a0, 0x462540
ENTRY_SHA = '139af78f83e4364a4f93da911102b7bf0badae7bf6b9c3d02f95e5d942edea9a'
MESH_SHA = '11b639e845aeec4f431c88f23d8de63efa0e3793b0af89ca6ec934d06decb199'
CHUNK, PREFIX, FILE, ALT, PACKET, END = 0x710000, 0x710080, 0x711000, 0x712000, 0x713000, 0x714000
LISTS, COUNTS, CURSOR, CURRENT, PATH = 0x51ab48, 0x51fc30, 0x51fcd4, 0x51fb78, 0x51fe2c
LOAD, NAMED, SPRITE, IMAGE, FREE_SPRITE = 0x463580, 0x460cf0, 0x461210, 0x461360, 0x4614b0
FREE, ALLOC, REGISTER, FREE_NAMED, APPEND = 0x45f8b0, 0x45f4a0, 0x460de0, 0x4611b0, 0x4636b0


class ImageOracle(OriginalImage):
    def __init__(self, root, key):
        self.legacy = key == 'legacy'
        if self.legacy:
            super().__init__(root, LEGACY, 332, LEGACY_SHA, BINARY, 0x462334, 810, BINARY_SHA)
        else:
            super().__init__(root, ENTRY, 479, ENTRY_SHA, MESH, 0x462e3c, 3280, MESH_SHA)
        self.targets = dict(_Gfx_LoadFileBuffer=LOAD, _Gfx_CopyNamedPrimitiveDescriptor=NAMED,
                            _Gfx_CreateSpriteDescriptor=SPRITE, _Gfx_SpriteImageOpNative=IMAGE,
                            _Gfx_FreeSpriteDescriptor=FREE_SPRITE, _Gfx_FreeBytes=FREE, _Gfx_AllocBytes=ALLOC,
                            _Gfx_NamedPrimitiveOpNative=REGISTER, _Gfx_FreeNamedPrimitiveDescriptor=FREE_NAMED,
                            _Gfx_AppendResourceId=APPEND)
        self.bindings = {}

    def observe(self, code, mode, bits=24, length=2, skip=2, width=3, height=2):
        caller = mode.startswith('mesh')
        lists = 0 if mode == 'no-lists' else LISTS
        counts = 0 if mode == 'no-counts' else COUNTS
        args = () if caller else (CHUNK + 6, PREFIX, lists, counts)
        e = self.mapped(args, code, caller)
        e.mem_map(CHUNK, END - CHUNK)
        e.mem_write(CURSOR, words(CHUNK))
        e.mem_write(PATH, words(PREFIX))
        e.mem_write(CURRENT, words(0xffffffff))
        e.mem_write(CHUNK, struct.pack('<HI', 0xa300, 12) + (b'X.bmp' if caller else b'X.TGA') + bytes(1))
        e.mem_write(LISTS, words(0, CHUNK + 256, 0, 0, CHUNK + 512))
        e.mem_write(COUNTS, words(0, 1, 0, 0, 2))
        data = bytearray(18)
        data[0:3] = bytes([skip, 0 if mode == 'bad-map' else 1, 99])
        data[5:8] = struct.pack('<HB', length, bits)
        data[12:17] = struct.pack('<HHB', width, height, 16 if mode.endswith('bad-depth') else 8)
        if self.legacy:
            data[6:10] = struct.pack('<HH', width, height)
        file = END - skip if mode == 'short' else FILE
        if mode != 'short':
            e.mem_write(FILE, bytes(data))
        elif skip:
            e.mem_write(file, bytes(data[:skip]))
        e.mem_write(ALT, bytes(range(18)))
        trace, releases, images, named, appends = [], [], [], [], []
        file_slot = sprite = primitive = None
        image_id, named_id = (0, 0) if mode == 'zero-ids' else (0xdeadbeef, 42)

        def service(uc, pc, size, user):
            nonlocal file_slot, sprite, primitive
            sp = uc.reg_read(UC_X86_REG_ESP)
            a, b, c = struct.unpack('<III', uc.mem_read(sp + 4, 12))
            result = 0
            if pc == LOAD:
                file_slot = c
                trace.append(('load', a, b, bytes(uc.mem_read(a, 6)).hex()))
                if mode != 'missing':
                    uc.mem_write(c, words(file))
                    result = 0 if mode == 'ignore-status' else 1
            elif pc == NAMED:
                primitive = a
                uc.mem_write(a, bytes(77))
                trace.append(('create-named', b))
            elif pc == SPRITE:
                sprite = a
                uc.mem_write(a, bytes(64))
                trace.append(('create-image', b))
                if mode == 'change':
                    uc.mem_write(file_slot, words(ALT))
                if mode == 'edit':
                    uc.mem_write(FILE, bytes(range(18)))
            elif pc == IMAGE:
                assert a == sprite
                images.append(struct.unpack('<6I', uc.mem_read(a, 24)))
                trace.append(('image', b, images[-1]))
                result = image_id
            elif pc == FREE_SPRITE:
                assert a == sprite
                trace.append(('free-sprite',))
                if mode == 'replace-file':
                    uc.mem_write(file_slot, words(ALT))
            elif pc == FREE:
                trace.append(('free', a))
                releases.append(a)
            elif pc == ALLOC:
                assert a == 16
                trace.append(('allocate', a))
                result = 0 if mode == 'no-packet' else PACKET
            elif pc == REGISTER:
                assert a == primitive
                ptr = read_word(uc, a + 33)
                named.append((read_word(uc, a), ptr, struct.unpack('<4I', uc.mem_read(ptr, 16))))
                trace.append(('named', b, named[-1]))
                result = named_id
            elif pc == FREE_NAMED:
                assert a == primitive
                trace.append(('free-named',))
                if mode == 'replace-packet':
                    uc.mem_write(primitive + 33, words(PACKET + 64))
            elif pc == APPEND:
                appends.append((a, b, c))
                trace.append(('append', a, b, c))
                return  # Execute the original append using the preallocated arrays.
            else:
                raise AssertionError(hex(pc))
            uc.reg_write(UC_X86_REG_EAX, result)
            uc.reg_write(UC_X86_REG_EIP, read_word(uc, sp))
            uc.reg_write(UC_X86_REG_ESP, sp + 4)

        def access(uc, kind, address, size, value, op):
            if op == 'read':
                value = int.from_bytes(uc.mem_read(address, size), 'little')
            trace.append((op, address, size, value & 0xffffffff))
            if op == 'write' and address == PACKET and mode == 'redirect':
                uc.mem_write(primitive + 33, words(PACKET + 64))

        def descriptor(uc, kind, address, size, value, user):
            # Record fields relative to the helper's pointer, independent of frame placement.
            for label, base, length in (('image', sprite, 64), ('named', primitive, 77)):
                if base and base <= address < base + length:
                    trace.append((label, address - base, size, value & 0xffffffff))

        for lo, hi in ((CHUNK, END - 1), (LISTS, LISTS + 19), (COUNTS, COUNTS + 19),
                       (CURRENT, CURRENT + 3), (CURSOR, CURSOR + 3)):
            e.hook_add(UC_HOOK_MEM_READ, access, 'read', begin=lo, end=hi)
            e.hook_add(UC_HOOK_MEM_WRITE, access, 'write', begin=lo, end=hi)
        e.hook_add(UC_HOOK_MEM_WRITE, descriptor, begin=0x900000, end=0x900fff)
        for address in self.targets.values():
            e.hook_add(UC_HOOK_CODE, service, begin=address, end=address)
        entry = LEGACY if self.legacy else ENTRY
        start = MESH if caller else entry if code is None else CANDIDATE
        faults = execute(e, start, args)
        result = None if faults else read_word(e, CURRENT) if caller else e.reg_read(UC_X86_REG_EAX)
        if code is None:
            if caller:
                assert e.mem_read(CHUNK + 6, 6) == b'X.TGA\0' and read_word(e, CURSOR) == CHUNK + 12
            if self.legacy and mode in ('missing', 'short', 'no-lists'):
                if mode == 'missing':
                    # Emulated stack starts zero. No file pointer was written.
                    assert faults and faults[0][1] == 7 and not images
                elif mode == 'short':
                    assert faults and faults[0][1] == file + (7 if skip <= 7 else 9)
                else:
                    assert faults and faults[0][1] == 4
            elif mode in ('missing', 'bad-map', 'bad-depth', 'mesh-bad-depth'):
                assert result == 0 and not images and not appends
                assert releases == ([] if mode == 'missing' else [FILE])
            elif mode in ('short', 'no-packet', 'no-counts'):
                assert faults and faults[0][1] == {'no-packet': 0, 'no-counts': 4}.get(mode, file + (1 if skip < 2 else 16))
            else:
                assert result == named_id
                source = ALT if mode == 'change' else FILE
                if self.legacy:
                    lo, hi, low_y, high_y = struct.unpack('<bbbb', e.mem_read(source + 6, 4))
                    width = (hi * 256 + lo) & 0xffffffff
                    height = (high_y * 256 + low_y) & 0xffffffff
                    pixels = source + 0x34e
                else:
                    if mode in ('change', 'edit'):
                        width, height = 0x0d0c, 0x0f0e
                    pixels = source + 18 + skip + (bits * length // 8)
                assert images == [(CHUNK + 6, width, height, 0, pixels, width)]
                packet = PACKET + 64 if mode == 'redirect' else PACKET
                assert named == [(CHUNK + 6, packet, (0 if mode == 'redirect' else 12, 1, image_id, 0))]
                assert releases == [ALT if mode == 'replace-file' else source,
                                    PACKET + 64 if mode == 'replace-packet' else packet]
                if lists:
                    assert appends == [(LISTS + 4, COUNTS + 4, named_id), (LISTS + 16, COUNTS + 16, image_id)]
                    assert read_word(e, CHUNK + 260) == named_id and read_word(e, CHUNK + 520) == image_id
                else:
                    assert not appends
        return dict(final=dict(result=result, faults=faults, images=images, named=named,
                               releases=releases, appends=appends, arena=digest(e.mem_read(CHUNK, END - CHUNK)),
                               counts=digest(e.mem_read(COUNTS, 20)), cursor=read_word(e, CURSOR)), accesses=trace)

    def compare(self, variants):
        if self.legacy:
            cases = [(mode,) for mode in ('missing', 'ignore-status', 'no-packet', 'zero-ids', 'no-lists',
                                          'no-counts', 'redirect', 'change', 'edit', 'replace-packet', 'replace-file')]
            cases += [('short', 0, 0, n) for n in (0, 6, 7, 8, 9)]
            cases += [('signed', 0, 0, 0, w, h) for w in (0, 3, 127, 128, 255, 256, 0x8000, 0xffff)
                      for h in (1, 128, 255, 0x8100, 0xffff)]
        else:
            cases = [(mode,) for mode in ('mesh', 'mesh-bad-depth', 'missing', 'bad-map', 'bad-depth',
                                          'no-packet', 'zero-ids', 'no-lists', 'no-counts', 'redirect',
                                          'change', 'edit', 'replace-packet', 'replace-file')]
            cases += [('short', 24, 2, n) for n in (0, 1, 2, 8, 16)]
            cases += [('format', bits, length, skip, w, h)
                      for bits, length, skip in ((0, 0, 0), (1, 7, 1), (15, 321, 12), (24, 256, 0), (255, 65535, 255))
                      for w, h in ((0, 0), (3, 2), (128, 255), (65535, 0x8000))]
        return [row('-'.join(map(str, args)), self.observe(None, *args),
                    {key: self.observe(code, *args) for key, code in variants.items()})
                for args in cases]
