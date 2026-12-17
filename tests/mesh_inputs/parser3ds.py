"""Differential observations at each complete 3DS graph and scalar-reader boundary."""
from itertools import product
import json
import struct

from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_INVALID, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE, UcError
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_ECX, UC_X86_REG_EDX,
                              UC_X86_REG_EIP, UC_X86_REG_ESP, UC_X86_REG_EFLAGS,
                              UC_X86_REG_FPCW, UC_X86_REG_FPSW, UC_X86_REG_FPTAG)
from table_init.contract import (BASE, STACK, CANDIDATE, STOP, PRESERVED, VALUES, OriginalImage,
                                 digest, words, read_word, row)
from font_scan.contract import locked_conversion
from memory_digest import memory_digest

PARSE, READ = 0x462540, 0x462440
SYMBOL = '_Gfx_MeshReadChunk'
INPUT, END = 0x700000, 0x730000
PREFIX, PARAM, VERTICES, FACES = 0x705000, 0x706000, 0x707000, 0x708000
UV, COLORS, SOURCE, NODES, HEAP = 0x709000, 0x70a000, 0x70b000, 0x70c000, 0x710000
CURSOR, INDEX, NAME, OBJECT = 0x51fcd4, 0x51aad8, 0x51fd28, 0x520394
MATERIAL, ANGLE, SECONDARY = 0x520398, 0x51fcf4, 0x51aaa8
PRIMITIVE, ACTIVE, UV_BASE = 0x51fe50, 0x51fcf0, 0x51fd10
LISTS, COUNTS, CURRENT, ID = 0x51ab48, 0x51fc30, 0x52035c, 0x51fb78
CALLS = {
    '_Gfx_MeshReadU16': 0x463220,
    '_Gfx_MeshReadU32': 0x463230,
    '_Gfx_MeshReadU8': 0x463210,
    '_Gfx_MeshReadChunk': CANDIDATE,
    '_Gfx_PrimitiveResourceOpNative': 0x460150,
    '_Gfx_AppendResourceId': 0x4636b0,
    '_calloc': 0x4692c0,
    '_Gfx_MeshReadF32': 0x463240,
    '_Gfx_LoadTgaImageResource': 0x4633a0,
    '_Gfx_CopySecondaryResourceDescriptor': 0x45f690,
    '__ftol': 0x46950c,
    '_Gfx_SecondaryResourceOpNative': 0x45f7b0,
}
DATA = {
    '_g_gfxMeshReadCursor': 0x51fcd4,
    '_g_gfxMeshIndex': 0x51aad8,
    '_g_gfxMeshName': 0x51fd28,
    '_g_gfxMeshValue': 0x51fbf8,
    '_g_gfxMeshPrimitive': 0x51fe50,
    '_g_gfxMeshParameters': 0x51fcf0,
    '_g_gfxMeshBasis0': 0x51fe4c,
    '_g_gfxMeshBasis1': 0x51ff48,
    '_g_gfxMeshBasis2': 0x51fbf4,
    '_g_gfxMeshBasis3': 0x51fd14,
    '_g_gfxMeshBasis4': 0x51fea8,
    '_g_gfxMeshBasis5': 0x5203b0,
    '_g_gfxMeshBasis6': 0x51fb68,
    '_g_gfxMeshBasis7': 0x51ab3c,
    '_g_gfxMeshBasis8': 0x51fe94,
    '_g_gfxMeshUv': 0x51fd10,
    '_g_gfxMeshCurrentId': 0x51fb78,
    '_g_gfxMeshCounts': 0x51fc30,
    '_g_gfxMeshLists': 0x51ab48,
    '_g_gfxMeshObjectAppend': 0x51fb7c,
    '_g_gfxMeshFaceMaterial': 0x51ff4c,
    '_g_gfxMeshFaceIndex': 0x51ff54,
    '_g_gfxMeshMaterialHead': 0x520398,
    '_g_gfxMeshMaterialCurrent': 0x52039c,
    '_g_gfxMeshMaterialAngle': 0x51fcf4,
    '_g_gfxMeshPrefix': 0x51fe2c,
    '_g_gfxMeshAngleScale': 0x47af80,
    '_g_gfxMeshMaterialAppend': 0x51fb84,
    '_g_gfxMeshObjectHead': 0x520394,
    '_g_gfxMeshObjectCurrent': 0x52035c,
    '_g_gfxMeshPivotX': 0x51ff50,
    '_g_gfxMeshPivotY': 0x51fb80,
    '_g_gfxMeshPivotZ': 0x51aaa0,
    '_g_gfxMeshSecondary': 0x51aaa8,
    '_g_gfxMeshSecondaryId': 0x51ab40,
}
SCALARS = {
    0x463210: (14, 'a0e53fd535cc719f51a8fa018f91ef62bfd7d6a9e3bcea1bcf99f8524893054c'),
    0x463220: (16, '5d544ebdd20d358f7d489da15f8b72135f278cbbf7339e417627b2c8bc4826ef'),
    0x463230: (15, 'a60ea4de3e5969d876d6e1a30a48d91695c8cd7c8d394dc3fc8a840bfe01c366'),
    0x463240: (15, 'c9cfd2868c7666c5de081bcabbf0ca1beca9a0fde206083e576b5f03f27ed370'),
}
SIZES = {'_calloc': 2, '_Gfx_AppendResourceId': 3, '_Gfx_CopySecondaryResourceDescriptor': 2,
         '_Gfx_LoadTgaImageResource': 4, '_Gfx_PrimitiveResourceOpNative': 2,
         '_Gfx_SecondaryResourceOpNative': 2}


def chunk(tag, data=b'', length=None):
    return struct.pack('<HI', tag, len(data)+6 if length is None else length)+data


def shorts(*values):
    return struct.pack('<'+'H'*len(values), *values)


def floats(*values):
    return struct.pack('<'+'f'*len(values), *values)


def cases():
    point = chunk(0x4110, shorts(3)+floats(1, -2, 3.5, 5, 6, 9, 12, -24.25, -0.25))
    texture = chunk(0x4140, shorts(3)+floats(0, 0, 1, 0, 1, 1))
    face = chunk(0x4120, shorts(2, 1, 2, 0, 3, 0, 1, 2, 4))
    name = chunk(0xa000, b'MAT\0')
    model = chunk(0x4100, point+texture+face)
    obj = chunk(0x4000, b'CAR\0'+model)
    ext = chunk(0xa300, b'material.jpg\0')
    angle = chunk(0xa35c, floats(-45.125))
    material = chunk(0xafff, name+ext+angle)
    link = chunk(0xb010, b'CAR\0')
    pivot = chunk(0xb013, floats(2.25, -4.75, 6.875))
    basis = chunk(0x4160, floats(.25, 1.25, -2, 3, -3.125, 6.25, 0, -1.5, .75))
    setup = chunk(0xb002, link+pivot)
    joined = chunk(0x4d4d, material+obj+setup)
    for tag in (0x3d3d, 0x4700, 0x4d4d, 0xa200, 0xb000, 0xb002):
        for j, body in enumerate((b'', name, chunk(0x3d3d, name+point)+face)):
            yield f'container {tag:x} {j}', chunk(tag, body), {}
    for tag in (0, 1, 0x3d3c, 0x4101, 0x4111, 0x4d4e, 0x9fff, 0xa001, 0xaffd,
                *range(0xb000, 0xb014), 0xb014, 0xffff):
        if tag not in (0xb000, 0xb002, 0xb010, 0xb013):
            yield f'ignored {tag:x}', chunk(tag, name), {}
    for length in (0, 1, 2, 3, 5, 7, 11, 65536, 0xffffffff):
        yield f'length {length}', chunk(0xa100, shorts(0xffff), length), {}
        yield f'overshoot {length}', chunk(0x4d4d, chunk(0x0033, b'', 0x01000000), length), {}
    for i, val in enumerate((b'', b'CAR', b'CAR2', b'\x80\xfe', b'B'*79)):
        for tag in (0x4000, 0xa000, 0xb010):
            yield f'name {tag:x} {i}', chunk(tag, val+b'\0'), {}
        yield f'material {i}', chunk(0x4130, val+b'\0'+shorts(3, 2, 0, 2)), {}
    for i, body in enumerate((model, obj, chunk(0x4100), chunk(0x4100, point),
                              chunk(0x4100, face), chunk(0x4100, point+face), material,
                              chunk(0xafff, name), chunk(0xafff, ext), setup, link, point, face,
                              texture, name, basis, pivot, angle, ext, joined,
                              chunk(0x4d4d, obj+obj+material+material+setup),
                              chunk(0x4d4d, point+texture+face), chunk(0x4110, shorts(0)),
                              chunk(0x4120, shorts(0)), chunk(0x4140, shorts(0)),
                              chunk(0x4d4d, texture+face), chunk(0x4d4d, link+pivot),
                              chunk(0x4d4d, material+chunk(0x4130, b'MAT\0'+shorts(2, 0, 1))),
                              chunk(0x4d4d, basis+obj+setup), chunk(0x4d4d, ext+angle))):
        yield f'normal {i}', body, {}
    for j, path in enumerate((b'x.ext', b'dir.x.y.sfx', b'a.bcdmore', b'a.\0abc', b'name', b'.only')):
        yield f'path {j}', chunk(0xa300, path+b'\0'), {}
    for effect in ('no-material', 'no-primitive', 'no-secondary', 'no-uv', 'unaligned', 'empty',
                   'id0', 'no-params', 'bad-vertex', 'bad-face', 'bad-uv', 'bad-color', 'bad-link',
                   'replace-object', 'replace-material', 'changed', 'head'):
        region = {'no-uv': face, 'id0': pivot, 'bad-color': chunk(0x4130, b'CAR\0'+shorts(1, 1))}
        yield effect, region.get(effect, joined), dict(effect=effect)
    for region in ('uv-source', 'uv-face', 'uv-index', 'uv-ptr'):
        yield region, face, dict(effect=region)
    yield 'material sNaN', material, dict(effect='update')
    yield 'object sNaN', obj, dict(effect='update')
    yield 'changed links', joined, dict(effect='rebind')
    yield 'material raw match', chunk(0x4130, b'CAR\0'+shorts(2, 1, 0)), dict(effect='match')
    yield 'invalid name link', link, dict(effect='name-null')
    yield 'missing material link', chunk(0x4130, b'CAR\0'+shorts(2, 1, 0)), dict(effect='name-null')
    yield 'empty lookup list', link, dict(effect='empty')
    yield 'invalid basis', pivot, dict(effect='missing-object')
    yield 'partial texture suffix', chunk(0xa300, b'X.\0'), dict(guard=True)
    yield 'no terminator 4130', chunk(0x4130, b'C'), dict(guard=True)
    yield 'material empty', chunk(0x4130, b'CAR\0'+shorts(0)), {}
    yield 'angles and links', chunk(0x4d4d, material+obj+setup), dict(effect='tail')
    for n in range(4):
        yield f'calloc {n}', joined, dict(null=n)
    for k, region in enumerate((point, face, angle, pivot, name, link, basis, ext)):
        for size in (0, 1, 3, 5, 6, 7, len(region)-1):
            yield f'guard {k} {size}', region[:size], dict(guard=True)
    for precision, rounding in product((0x7f, 0x27f, 0x37f), range(0, 0x1000, 0x400)):
        varying = chunk(0x4000, b'CAR\0'+chunk(0x4100, point+texture+face+basis))
        yield f'x87 {precision} {rounding}', chunk(0x4d4d, material+varying+setup), dict(cw=precision | rounding)
        precise = floats(1.11345, -1.9999998, 14.3125, -2.123, -3.987, 0.72345, 6.92, -.013, 1.024)
        scale = chunk(0x4160, precise)
        fractional = chunk(0x4100, point+face+scale)
        shift = chunk(0xb013, floats(1/3, -1.03, 2/7))
        yield f'fractional {precision} {rounding}', chunk(0x4d4d, fractional+chunk(0xb010, b'READY\0')+shift), dict(cw=precision | rounding)
    for k, bits in enumerate((0, 1, 0x7fc00000, 0x7f800000, 0x7f7fffff, 0x4f800001, 0xcf000001)):
        yield f'angle {k}', chunk(0xa35c, words(bits)), {}
        yield f'pivot {k}', chunk(0xb013, words(bits, 0x3f000000, 1)), {}


class Parser(OriginalImage):
    def __init__(self, root):
        super().__init__(root, PARSE, 3280, '11b639e845aeec4f431c88f23d8de63efa0e3793b0af89ca6ec934d06decb199',
                         READ, 0x4624c2, 247, '6856d80002ce61f89055848dc7f7af20f5404bc88e9ef4080555e2ff55a627cf')
        self.runtime = locked_conversion(root, self.image)
        for address, (length, sha) in SCALARS.items():
            assert digest(self.image[address-BASE:address-BASE+length]) == sha
        declared = json.loads((root/'decomp/matching.json').read_bytes())['global_symbols']
        assert {name: declared[name]['va'] for name in DATA} == DATA
        assert self.image[0x7af80:0x7af88] == struct.pack('<d', .017453292500000002)

    def observe(self, code, case, verbose=False):
        _, payload, c = case
        effect = c.get('effect')
        e = self.mapped((), None)
        if code is not None:
            e.mem_map(CANDIDATE, (len(code)+4095) & ~4095)
            e.mem_write(CANDIDATE, code)
        e.mem_map(INPUT, END-INPUT)
        e.mem_write(INPUT, b'\xa5'*(END-INPUT))
        source = END-len(payload) if c.get('guard') else INPUT+int(effect == 'unaligned')
        if payload:
            e.mem_write(source, payload)
        e.mem_write(PREFIX, b'folder\\\0')
        e.mem_write(0x51fe2c, words(PREFIX))
        e.mem_write(PRIMITIVE, b'\x5a'*56+words(0 if effect == 'no-params' else PARAM))
        e.mem_write(ACTIVE, words(PARAM))
        e.mem_write(CURSOR, words(source))
        e.mem_write(PARAM, words(2, 0 if effect == 'bad-vertex' else VERTICES, 0,
                                 3, 0 if effect == 'bad-face' else FACES,
                                 0 if effect == 'bad-uv' else UV, 0, 0 if effect == 'bad-color' else COLORS, 0))
        aliases = {'uv-source': SOURCE, 'uv-face': FACES+4, 'uv-index': INDEX, 'uv-ptr': UV_BASE}
        if effect in aliases:
            e.mem_write(PARAM+20, words(aliases[effect]))
        e.mem_write(SOURCE, floats(.25, .5, .75, .125, .0625, .875))
        e.mem_write(UV_BASE, words(0 if effect == 'no-uv' else SOURCE))
        e.mem_write(ID, words(0 if effect == 'id0' else 17))
        e.mem_write(ANGLE, words(0x3f800000))
        e.mem_write(0x51ff4c, words(29))
        e.mem_write(LISTS, bytes(20))
        e.mem_write(COUNTS, bytes(20))
        e.mem_write(NAME, b'READY\0')
        # Two different names, with a prefix collision before the exact match.
        for i in range(2):
            node = NODES+128*i
            e.mem_write(node+64, b'CAR2\0' if not i else b'CAR\0')
            e.mem_write(node, words(node+64, 71+i)+floats(1, 2, 3, -4, 5, -6, 7, 8, -9)
                        +words(0 if i else node+128))
            node += 256
            e.mem_write(node+64, b'CAR2\0' if not i else b'CAR\0')
            e.mem_write(node, words(node+64, 81+i, 63, 0x3e800000, 0 if i else node+128))
        if effect == 'match':
            e.mem_write(NODES+384+12, words(0x7f800004))
        if effect == 'name-null':
            e.mem_write(NODES, words(0))
            e.mem_write(NODES+256, words(0))
        e.mem_write(CURRENT, words(0 if effect == 'missing-object' else NODES))
        e.mem_write(OBJECT, words(NODES if effect != 'empty' else 0))
        e.mem_write(MATERIAL, words(NODES+256 if effect != 'empty' else 0))
        e.mem_write(0x51fb7c, words(0 if effect == 'bad-link' else OBJECT))
        e.mem_write(0x51fb84, words(MATERIAL))
        if effect == 'head':
            e.mem_write(0x51fb7c, words(NODES+128+44))
            e.mem_write(0x51fb84, words(NODES+384+16))
        e.mem_write(STACK-0x700, b'\xcf'*0x700)
        e.reg_write(UC_X86_REG_FPCW, c.get('cw', 0x37f))
        e.reg_write(UC_X86_REG_FPTAG, 0xffff)
        e.reg_write(UC_X86_REG_FPSW, 0)
        events, calls, faults, allocated = [], [], [], []
        entry = PARSE if code is None else CANDIDATE

        def boundary(uc, addr, length, name):
            if addr == entry or addr in SCALARS or name == '__ftol':
                event = (name, read_word(uc, CURSOR))
                events.append(event)
                calls.append(event)
                return
            sp = uc.reg_read(UC_X86_REG_ESP)
            pc, *args = struct.unpack('<'+'I'*(1+SIZES[name]), uc.mem_read(sp, 4*(1+SIZES[name])))
            result = 0xa0a0a0a0
            if name == '_calloc':
                i = len(allocated)
                result = 0 if i == c.get('null') else HEAP+i*256
                size = args[0]*args[1]
                assert size < 256 and i < 32
                if result:
                    uc.mem_write(result, bytes(size))
                if effect == 'update':
                    uc.mem_write(ANGLE, words(0x7f800001))
                    uc.mem_write(0x51fe4c, words(0x7f800002))
                if effect == 'rebind':
                    uc.mem_write(ID, words(54+i))
                    uc.mem_write(NAME, b'BUMP\0')
                if effect == 'tail' and i == 1:
                    uc.mem_write(0x51fb84, words(NODES+256+16))
                allocated.append((result, size))
            elif name == '_Gfx_LoadTgaImageResource':
                assert args[1:] == [PREFIX, LISTS, COUNTS]
                result = 0 if effect == 'no-material' else 7
                if effect == 'replace-material':
                    uc.mem_write(0x51fb84, words(NODES+384+16))
            elif name == '_Gfx_PrimitiveResourceOpNative':
                assert args == [PRIMITIVE, 0]
                result = 0 if effect == 'no-primitive' else 8
                if effect == 'replace-object':
                    uc.mem_write(0x51fb7c, words(NODES+128+44))
            elif name == '_Gfx_AppendResourceId':
                assert (args[0]-LISTS, args[1]-COUNTS) in ((8, 8), (12, 12))
                n = read_word(uc, args[1])
                base = HEAP+0x4000+128*(args[0]-LISTS)
                uc.mem_write(args[0], words(base))
                uc.mem_write(base+n*4, words(args[2]))
                uc.mem_write(args[1], words(n+1))
            elif name == '_Gfx_CopySecondaryResourceDescriptor':
                assert args == [SECONDARY, 0]
                uc.mem_write(SECONDARY, b'\x55'*44)
                if effect == 'changed':
                    uc.mem_write(CURRENT, words(NODES+128))
                    uc.mem_write(0x51ff50, words(0x40a00000))
            else:
                assert name == '_Gfx_SecondaryResourceOpNative' and args == [SECONDARY, 0]
                result = 0 if effect == 'no-secondary' else 9
            event = (name, args, result)
            events.append(event)
            calls.append(event)
            uc.reg_write(UC_X86_REG_EAX, result)
            uc.reg_write(UC_X86_REG_ECX, 0xc3c3c3c3)
            uc.reg_write(UC_X86_REG_EDX, 0xedededed)
            uc.reg_write(UC_X86_REG_ESP, sp+4)
            uc.reg_write(UC_X86_REG_EIP, pc)

        def access(uc, kind, a, size, value, op):
            # The two compilers' private switch tables are not game data.
            if op == 'r' and 0x4631e8 <= a < 0x463210:
                return
            if BASE <= a < BASE+self.size or INPUT <= a < END:
                if op == 'r':
                    value = int.from_bytes(uc.mem_read(a, size), 'little')
                events.append((op, a, size, value & ((1 << (8*size))-1)))

        def fault(uc, kind, a, size, value, arg):
            faults.append((kind, a, size))
            return False

        for name, va in CALLS.items():
            if name == SYMBOL:
                va = entry
            e.hook_add(UC_HOOK_CODE, boundary, name, begin=va, end=va)
        e.hook_add(UC_HOOK_MEM_READ, access, 'r')
        e.hook_add(UC_HOOK_MEM_WRITE, access, 'w')
        e.hook_add(UC_HOOK_MEM_INVALID, fault)
        try:
            e.emu_start(entry, STOP, count=60000)
        except UcError:
            if not faults:
                raise
        final = dict(faults=faults, image=memory_digest(e, BASE, self.size),
                     heap=memory_digest(e, INPUT, END-INPUT), stack=read_word(e, STACK),
                     calls=calls, allocated=allocated, cursor=read_word(e, CURSOR))
        if not faults:
            assert e.reg_read(UC_X86_REG_EIP) == STOP and e.reg_read(UC_X86_REG_ESP) == STACK+4
            assert tuple(e.reg_read(r) for r in PRESERVED) == VALUES
            assert not e.reg_read(UC_X86_REG_EFLAGS) & 0x400
            final['fp'] = [e.reg_read(r) for r in (UC_X86_REG_FPCW, UC_X86_REG_FPSW, UC_X86_REG_FPTAG)]
            if code is None:
                assert final['cursor'] == (source+struct.unpack_from('<I', payload, 2)[0]) & 0xffffffff
        if not verbose:
            events = dict(count=len(events), first=events[:3], last=events[-3:],
                          sha256=digest(json.dumps(events, separators=(',', ':')).encode()))
        return dict(final=final, accesses=events)

    def compare(self, bodies):
        results = []
        for case in cases():
            ref = self.observe(None, case)
            assert self.observe(None, case) == ref
            seen = {k: self.observe(b, case) for k, b in bodies.items()}
            results.append(row(case[0], ref, seen))
        assert len(results) == len({r['case'] for r in results}) == 250
        assert sum(bool(r['original']['final']['faults']) for r in results) == 76
        return results
