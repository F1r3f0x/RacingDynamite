"""Observe original lightmap resource selection, geometry and publication."""
from itertools import product
import struct

from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_WRITE
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_ECX, UC_X86_REG_EDX,
                               UC_X86_REG_ESP, UC_X86_REG_FPCW, UC_X86_REG_FPSW, UC_X86_REG_FPTAG)

from font_scan.contract import FTOL, locked_conversion
from table_init.contract import CANDIDATE, OriginalImage, digest, execute, read_word, row, words

BAKE, SCENE, CALL = 0x463cd0, 0x45e760, 0x45e7dd
BAKE_SHA = '0d5b17fe02d31906e961826f3cc6bfb5c415a645255fefb95edbc975aef9da87'
SCENE_SHA = '67588d85be8188f743cf2441b0edc4539534cc51f37af14f48c30ec61542f2f0'
CONTROL, LIGHTS, TRIANGLE, QUAD, SCRATCH = 0x4bacf0, 0x51fcd8, 0x51feb0, 0x51fef8, 0x51fb70
PALETTE, CUBE = 0x51ab34, 0x51fe48
PRIMITIVE, CREATE_IMAGE, ADD_IMAGE, NEXT, COPY_SECONDARY, FREE_PRIMITIVE, SETUP = (
    0x45fe30, 0x461210, 0x461360, 0x45f6f0, 0x45f690, 0x460000, 0x4650b0)
NORMAL, NORMALIZE, DISTANCE, POWER, LENGTH, DOT = (
    0x465980, 0x465ac0, 0x465a40, 0x46a9a2, 0x465aa0, 0x465960)
COPY_NAMED, CLEAR, APPLY, EXPAND, MODULATE, QUANTIZE, FREE_IMAGE, ADD_NAMED, FREE_NAMED, ADD_PRIMITIVE, UPDATE = (
    0x460cf0, 0x464ff0, 0x4655f0, 0x465030, 0x464c00, 0x464b80, 0x4614b0, 0x460de0, 0x4611b0, 0x460150, 0x45f7b0)

TARGETS = dict(
    _Gfx_CopyPrimitiveDescriptor=PRIMITIVE, _Gfx_CreateSpriteDescriptor=CREATE_IMAGE,
    _Gfx_SpriteImageOpNative=ADD_IMAGE, _Gfx_NextSecondaryResourceId=NEXT,
    _Gfx_CopySecondaryResourceDescriptor=COPY_SECONDARY, _Gfx_FreePrimitiveOwnedFields=FREE_PRIMITIVE,
    _Math3d_SetupTriangleLightmapQuad=SETUP, _Vec3d_ComputeNormal=NORMAL, _Vec3d_Normalize=NORMALIZE,
    _Vec3d_Distance=DISTANCE, __ftol=FTOL, __CIpow=POWER, _Vec3d_Length=LENGTH, _Vec3d_DotProduct=DOT,
    _Gfx_CopyNamedPrimitiveDescriptor=COPY_NAMED, _Math3d_ClearRGB=CLEAR, _Math3d_ApplyLight=APPLY,
    _Math3d_ExpandPaletteToRGB=EXPAND, _Math3d_ModulateTextureLightmap=MODULATE,
    _Math3d_QuantizeRGBToPalette=QUANTIZE, _Gfx_FreeSpriteDescriptor=FREE_IMAGE,
    _Gfx_NamedPrimitiveOpNative=ADD_NAMED, _Gfx_FreeNamedPrimitiveDescriptor=FREE_NAMED,
    _Gfx_PrimitiveResourceOpNative=ADD_PRIMITIVE, _Gfx_SecondaryResourceOpNative=UPDATE,
)
DATA = dict(
    _g_resourceBakeControl=CONTROL, _g_resourceBakeLights=LIGHTS, _g_lightmapTriangleVertices=TRIANGLE,
    _g_lightmapQuadVertices=QUAD, _g_resourceLightmapConstants=0x47af88, _g_math3dUnitAndZero=0x47af10,
    _g_primitiveProjectionTwoF32=0x47af24, _g_primitiveProjectionTwoF64=0x47af38, _g_resourceUvScale=0x47af04,
    _g_resourceBakeScratch=SCRATCH, _g_resourceBakePalette=PALETTE, _g_resourceBakeColorCube=CUBE,
    _g_resourceBakeZero=0x47af08,
)
AREA, END = 0x760000, 0x764000
CAMERA, MESH, LENS, UVS, IDS, LIGHT, PARAMETERS, PIXELS, PALETTE_DATA, CUBE_DATA = (
    0x760000, 0x760100, 0x760200, 0x760300, 0x760400, 0x760500, 0x760600, 0x760700, 0x761000, 0x762000)
POSITION = (1.5, -1.5, 128.25)


def pack_doubles(*values):
    return struct.pack('<' + 'd' * len(values), *values)


class Oracle(OriginalImage):
    targets = TARGETS
    data_targets = DATA

    def __init__(self, root):
        super().__init__(root, BAKE, 3760, BAKE_SHA, SCENE, CALL, 284, SCENE_SHA)
        self.runtime = locked_conversion(root, self.image)

    def capture(self, code, case):
        args = (case.get('camera', CAMERA),)
        e = self.mapped(args, code)
        e.mem_map(AREA, END - AREA)
        e.mem_write(AREA, b'\xc5' * (END - AREA))
        e.mem_write(CONTROL, words(1, case.get('bake', 1)))
        e.mem_write(PALETTE, words(PALETTE_DATA))
        e.mem_write(CUBE, words(CUBE_DATA))
        e.mem_write(CAMERA, pack_doubles(*case.get('eye', POSITION)) + words(0, 0, 0, 1, 0))
        e.mem_write(LENS, bytes(44) + struct.pack('<f', case.get('scale', 90000.0)) + bytes(12))
        e.mem_write(MESH, words(3, 0, 0, case.get('triangle_count', 1), 0, UVS, 0, IDS, 0))
        e.mem_write(IDS, words(31, 32, 33))
        e.mem_write(UVS, bytes(6*4*3))
        e.mem_write(PARAMETERS, words(12, case.get('style', 1), 14, 0))
        e.mem_write(PIXELS, bytes((13, 24, 36, 57)))
        e.mem_write(PALETTE_DATA, bytes(range(256)) * 3)
        entries = case.get('entries', (1, 2))
        camera_kind = case.get('kind', 2)
        trace = []
        images = []
        registered = []
        control = case.get('cw', 0x37f)
        e.reg_write(UC_X86_REG_FPCW, control)
        e.reg_write(UC_X86_REG_FPTAG, 0xffff)

        def service(uc, pc, _width, _data):
            nonlocal images
            sp = uc.reg_read(UC_X86_REG_ESP)
            arg = lambda n: read_word(uc, sp + 4 * (1 + n))
            ptr, second = arg(0), arg(1)
            ret = 0x975311ce
            if pc == PRIMITIVE:
                kind = {0: 1, 1: camera_kind, 11: 3, 12: 1, 13: 5}[second]
                parameters = {0: MESH, 1: LENS, 11: LIGHT, 12: MESH, 13: 0}[second]
                uc.mem_write(ptr, words(*([0] * 13), kind, parameters))
                event = ('primitive', second)
            elif pc == NEXT:
                ret = next((i for i in entries if i > ptr), 0xffffffff)
                event = ('next', ptr, ret)
            elif pc == COPY_SECONDARY:
                position = (0., 0., float(second))
                primitive = case.get('secondary', {}).get(second, 10+second)
                uc.mem_write(ptr, pack_doubles(*position) + words(0, 0, 0, primitive, 0))
                event = ('secondary', second)
            elif pc == FREE_PRIMITIVE:
                event = ('free-primitive', read_word(uc, ptr+52), read_word(uc, ptr+56))
            elif pc == CREATE_IMAGE:
                uc.mem_write(ptr, words(0, 2, 2, 0, PIXELS, 2, *([0]*10)))
                event = ('create-image', second)
            elif pc == ADD_IMAGE:
                width, height, _, pixels, pitch = [read_word(uc, ptr + 4*i) for i in range(1, 6)]
                event = ('add-image', second, width, height, pitch, uc.mem_read(pixels, 1).hex())
                images.append(event)
                ret = 72 + len(images)
            elif pc == FREE_IMAGE:
                event = ('free-image', *[read_word(uc, ptr + 4*i) for i in (1, 2, 4, 5, 6, 7)])
            elif pc == SETUP:
                sx, sy = case.get('side', (30., 60.))
                offset = case.get('offset', 0.) + arg(2)*12.
                verts = ((offset, 0., 0., 0., 0.), (sx+offset, 0., 0., 1., 0.),
                         (offset, sy, 0., 0., 1.))
                quad = (verts[0], verts[1], (sx+offset, sy, 0., 1., 1.), verts[2])
                uc.mem_write(TRIANGLE, b''.join(struct.pack('<5f', *v) for v in verts))
                uc.mem_write(QUAD, b''.join(struct.pack('<5f', *v) for v in quad))
                event = ('setup', uc.mem_read(ptr, 24).hex(), second, arg(2))
            elif pc == COPY_NAMED:
                uc.mem_write(ptr, bytes(33) + words(case.get('params', PARAMETERS)) + bytes(40))
                event = ('copy-named', second)
            elif pc == CLEAR:
                event = ('clear', *[arg(n) for n in range(4)])
            elif pc == APPLY:
                event = ('apply-light', *[arg(n) for n in range(3)],
                         *[uc.mem_read(arg(n),24).hex() for n in range(3,9)], arg(9),
                         uc.mem_read(arg(10),37).hex())
            elif pc == EXPAND:
                event = ('expand', *[arg(n) for n in range(7)])
            elif pc == MODULATE:
                event = ('modulate', *[arg(n) for n in range(16)], uc.mem_read(arg(16),80).hex(),
                         uc.mem_read(arg(17),32).hex())
            elif pc == QUANTIZE:
                event = ('quantize', *[arg(n) for n in range(7)])
                uc.mem_write(arg(4), b'\x54')
            elif pc == ADD_NAMED:
                event = ('add-named', second, uc.mem_read(read_word(uc, ptr+33), 16).hex())
                ret = 82
            elif pc == FREE_NAMED:
                event = ('free-named', uc.mem_read(ptr+37, 8).hex())
            elif pc == ADD_PRIMITIVE:
                event = ('add-primitive', second, read_word(uc, ptr+52), read_word(uc, ptr+56))
                ret = 92
            else:
                assert pc == UPDATE
                event = ('update', second, uc.mem_read(ptr, 44).hex())
                registered.append(event)
                ret = second
            trace.append(event)
            uc.reg_write(UC_X86_REG_EAX, ret)
            uc.reg_write(UC_X86_REG_ECX, 0x5e19c222)
            uc.reg_write(UC_X86_REG_EDX, 0x90bada41)

        def write(_uc, _kind, address, width, value, _data):
            trace.append(('write', address, width, value & ((1 << (width * 8)) - 1)))

        for addr in set(TARGETS.values()) - {NORMAL, NORMALIZE, DISTANCE, POWER, FTOL, LENGTH, DOT}:
            e.mem_write(addr, b'\xc3')
            e.hook_add(UC_HOOK_CODE, service, begin=addr, end=addr)
        regions = ((SCRATCH, 0x800), (AREA, END - AREA), (CONTROL, 8))
        for start, extent in regions:
            e.hook_add(UC_HOOK_MEM_WRITE, write, begin=start, end=start + extent - 1)
        faults = execute(e, BAKE if code is None else CANDIDATE, args)
        return dict(final=dict(faults=faults, images=images, registered=registered, snapshots=[digest(e.mem_read(start, extent)) for start, extent in regions],
                               control=e.reg_read(UC_X86_REG_FPCW), depth=e.reg_read(UC_X86_REG_FPSW) & 0x3800),
                    accesses=trace)

    def compare(self, bodies):
        cases = [{}, {'bake': 0}, {'bake': 2}, {'camera': 0}, {'camera': 0, 'bake': 0}, {'kind': 1}, {'kind': 3}, {'entries': ()},
                 {'entries': (1,)}, {'entries': (2,)}, {'triangle_count': 0}, {'triangle_count': 2},
                 {'entries': (3,)}, {'secondary': {1: 0}, 'entries': (1,)}, {'params': 0}, {'style':0},
                 {'side': (500.0, 492.0)}, {'side': (3200.0, 5000.0)}, {'side': (.5, 1.5)},
                 {'offset': -11.0}, {'eye': (-480.0, 23.0, -80.0)}, {'scale': 24512.0}]
        cases += [dict(side=side, cw=0x7f | precision | rounding)
                  for side, precision, rounding in product(
                      ((29.99, 31.17), (500.0, 492.0), (3800.25, 4997.375)),
                      (0, 0x200, 0x300), (0, 0x400, 0x800, 0xc00))]
        return [row(str(case), self.capture(None, case), {name: self.capture(body, case) for name, body in bodies.items()})
                for case in cases]
