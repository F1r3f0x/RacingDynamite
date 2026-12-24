"""Bind original list dispatch and packet publication to counted native batches."""
from pathlib import Path
import re
import sys

FUNCTIONS = ('Gfx_DrawDispatch', 'Gfx_DrawSpriteNative', 'Gfx_SubmitSpriteRequest',
             'Gfx_PrepareTransformedSprite', 'Gfx_RasterizeSpritePacket', 'Gfx_SpriteConfigureNative', 'Gfx_SpriteSetClipNative', 'Gfx_SpriteGetStateNative',
             'Gfx_SpriteSetStateNative', 'Gfx_ConfigureDispatch', 'Gfx_SetClipDispatch',
             'Gfx_GetStateDispatch', 'Gfx_SetStateDispatch', 'Gfx_SpriteCloseNative', 'Gfx_SpriteOptionNative',
             'Gfx_CloseDispatch', 'Gfx_OptionDispatch', 'Gfx_ReservedDispatch', 'Gfx_SpriteReservedNative',
             'Gfx_SpriteReservedForwardNative', 'Gfx_DrawListDispatch', 'Gfx_SpriteDrawListNative', 'Gfx_SpriteDrawListCallback',
             'Gfx_SubmitDrawListTriangleRequest', 'Gfx_HandleOpDispatch', 'Gfx_ImageOpDispatch',
             'Gfx_CreateDescriptorDispatch', 'Gfx_FreeDescriptorDispatch', 'Gfx_CopyDescriptorDispatch',
             'Gfx_SpriteCreateDescriptorNative', 'Gfx_SpriteFreeDescriptorNative', 'Gfx_SpriteCopyDescriptorNative')


def body(src, name):
    start = src.index('{', src.index('@original Gfx_' + name + ' ('))
    return src[start:src.index('\n}', start)+2]


def viewport(renderer, dispatch):
    # The two Windows clip records share a lifetime, but each receives
    # its own stores. Keep both so restores preserve the reload order.
    def native(name):
        code = body(renderer, 'Sprite' + name + 'Native').replace('GfxSpriteState', 'RdSpriteState')
        code = code.replace('g_triangleViewportState.', 'target->')
        code = code.replace('g_triangleViewportFramebuffer', 'target->framebuffer')
        code = code.replace('g_triangleViewportHeight', 'target->height')
        for side in ('Left', 'Right', 'Top', 'Bottom'):
            code = code.replace('g_spriteClip' + side + 'Fixed', 'target->' + side.lower() + '_fixed')
            code = code.replace('g_spriteClip' + side, 'target->sprite.clip_' + side.lower())
        for field in ('Pixels', 'Stride', 'Width', 'Height', 'ConfigOption'):
            code = code.replace('g_sprite' + field, 'target->sprite.' + field.removeprefix('Config').lower())
        return code

    def pair(name, output, args):
        params = ('const ' if name == 'GetState' else '') + 'RdSpriteTarget *target, ' + args
        fn = 'sprite_' + output
        call = body(dispatch, name + 'Dispatch').replace('g_sprite' + name + '(', fn + '(target, ')
        src = native(name).replace('Gfx_SpriteConfigureNative(', 'sprite_configure(target, ')
        src = src.replace('Gfx_SpriteSetClipNative(', 'sprite_set_clip(target, ')
        return f'static int {fn}({params})\n{src}\nint rd_{output}({params})\n{call}'

    return f"""
{pair('Configure', 'configure', 'unsigned char *pixels, int stride, int width, int height, unsigned option')}
{pair('SetClip', 'set_clip', 'int left, int top, int right, int bottom')}
{pair('GetState', 'get_state', 'RdSpriteState *state')}
{pair('SetState', 'set_state', 'const RdSpriteState *state')}
static int g_spriteClose(void)
{native('Close')}
static int g_spriteOption(unsigned option)
{native('Option')}
static int Gfx_SpriteReservedNative(unsigned option)
{body(dispatch, 'SpriteReservedNative')}
#define g_spriteReserved Gfx_SpriteReservedNative
int rd_close_dispatch(void)
{body(dispatch, 'CloseDispatch')}
int rd_option_dispatch(unsigned option)
{body(dispatch, 'OptionDispatch')}
int rd_reserved_dispatch(unsigned option)
{body(dispatch, 'ReservedDispatch')}
int rd_reserved_forward(unsigned option)
{body(dispatch, 'SpriteReservedForwardNative')}
"""


def descriptor_dispatch(dispatch):
    # Bind the installed Windows callbacks to one engine's sprite store.
    # The native wrappers acknowledge success even on a missing copy ID.
    create = body(dispatch, 'SpriteCreateDescriptorNative').replace(
        'Gfx_CreateSpriteDescriptor(descriptor, image_id);',
        'if (!rd_sprite_create(store, descriptor, image_id)) return 0;')
    return f"""
#include <rd/core/gfx/resource_c.h>
#define Gfx_CopySpriteDescriptor(d, id) rd_sprite_copy(store, d, id)
#define Gfx_FreeSpriteDescriptor rd_sprite_free
static int sprite_create(const RdSpriteStore *store, RdSpriteWords *descriptor, int image_id)
{create}
static int sprite_copy(const RdSpriteStore *store, RdSpriteWords *descriptor, int image_id)
{body(dispatch, 'SpriteCopyDescriptorNative')}
static int sprite_free(RdSpriteWords *descriptor)
{body(dispatch, 'SpriteFreeDescriptorNative')}

#define g_spriteCreateDescriptor(d, id) sprite_create(store, d, id)
#define g_spriteCopyDescriptor(d, id) sprite_copy(store, d, id)
#define g_spriteFreeDescriptor sprite_free
#define g_spriteImageOp(d, id) rd_sprite_image_native(store, d, id)
#define g_spriteHandleOp(d, h) rd_sprite_handle_op(&store->pool, d, h, rd_sprite_image_native, store)
int rd_create_dispatch(const RdSpriteStore *store, RdSpriteWords *descriptor, int image_id)
{body(dispatch, 'CreateDescriptorDispatch')}
int rd_copy_dispatch(const RdSpriteStore *store, RdSpriteWords *descriptor, int image_id)
{body(dispatch, 'CopyDescriptorDispatch')}
int rd_free_dispatch(RdSpriteWords *descriptor)
{body(dispatch, 'FreeDescriptorDispatch')}
int rd_image_dispatch(RdSpriteStore *store, const RdSpriteWords *descriptor, int image_id)
{body(dispatch, 'ImageOpDispatch')}
uint32_t rd_handle_dispatch(RdSpriteStore *store, const RdSpriteWords *descriptor, uint32_t handle)
{body(dispatch, 'HandleOpDispatch')}
"""


def sprites(renderer, dispatch, sprite):
    # The original uses eight packed words. Separate the page and lookup
    # addresses from the six 32-bit coordinates so high pointer bits survive.
    transform = body(renderer, 'PrepareTransformedSprite')
    transform = transform.replace('GfxTransformedSpriteInput', 'SpritePacket')
    transform = transform.replace('GfxTexturedTrianglePacket', 'RdSpriteTriangle')
    transform = transform.replace('g_transformedSpriteScratch.', 'scratch.')
    transform = re.sub(r'scratch.corner([0-3])_([xy])',
                       lambda m: f'corners[{2*int(m[1]) + int(m[2]=="y")}]', transform)
    transform = transform.replace('volatile uint32_t *corners = (volatile uint32_t *)&g_transformedSpriteScratch;',
        'uint32_t corners[8];\n    struct { uint32_t param_u0, param_u1, param_v0, param_v1;\n'
        '        const uint8_t *lookup, *texture; RdSpriteTriangle packet; } scratch;')
    transform = transform.replace('live->position_y', 'live->position->y').replace('live->position_x', 'live->position->x')
    transform = transform.replace('(unsigned char *)(uintptr_t)prepared[7]', 'live->lookup')
    transform = transform.replace('(unsigned char *)(uintptr_t)prepared[6]', 'live->texture')
    transform = transform.replace('union { __int64 value; uint32_t words[2]; } product;', 'unsigned long long product;')
    transform = transform.replace('product.value = (__int64)', 'product = (long long)')
    transform = transform.replace('(product.words[0] >> 16) | (product.words[1] << 16)', '(uint32_t)(product >> 16)')
    transform = transform.replace('Gfx_RasterizeTexturedTriangle(', 'draw->triangle(draw->context, ')

    raster = body(renderer, 'RasterizeSpritePacket')
    raster = raster.replace('GfxSpriteRasterPacket', 'SpritePacket').replace('GfxPoint2D', 'RdSpritePoint')
    raster = raster.replace('uint32_t source, destination, rows, remaining, old_remaining, lookup;',
        'const uint8_t *source, *lookup = live->lookup;\n    uint8_t *destination;\n'
        '    uint32_t rows, remaining, old_remaining, g_spriteBlitSource, g_spriteBlitWidth, g_spriteBlitHeight;')
    raster = raster[:raster.index('#define GFX_SPRITE_BYTE')] + """
#define GFX_SPRITE_BYTE(base, offset) ((base)[(uint32_t)(offset)])
#define GFX_SPRITE_LOOKUP(texel, old_pixel) (lookup ? lookup[((texel) << 8) | (old_pixel)] : (texel))
    if (live->coefficients) {
        transform_sprite(draw, packet);
        return;
    }
    if (!draw->target->framebuffer) return;
""" + raster[raster.index('    prepared = live->prepared;'):]
    raster = raster.replace('*(const volatile uint8_t *)((uintptr_t)prepared + 9u)', '(prepared[2] >> 8) & 255u')
    raster = raster.replace('    value += prepared[6];', '')
    raster = raster.replace('g_triangleViewportState.', 'draw->target->')
    raster = raster[:raster.index('    value = (uint32_t)draw->target->row_stride;')] + """
    destination = draw->target->framebuffer + (ptrdiff_t)draw->target->row_stride * screen_y + screen_x;
""" + raster[raster.index('    rows = (uint32_t)g_spriteBlitHeight;'):]
    raster = raster.replace('source = g_spriteBlitSource;', 'source = live->texture + g_spriteBlitSource;')
    # Preserve the right-to-left prefetch schedule without an unaligned store.
    raster = raster.replace('*(volatile uint32_t *)(uintptr_t)(destination + remaining + 2u) = packed;',
        'for (unsigned byte = 0; byte < 4; ++byte) destination[remaining + 2u + byte] = (uint8_t)(packed >> (8 * byte));')
    raster = raster.replace('    source += 256u;', '    if (rows == 1) return;\n    source += 256u;')
    raster = raster.replace('destination += value;', 'destination += (int32_t)value;')

    submit = body(renderer, 'SubmitSpriteRequest')
    submit = submit.replace('GfxSpriteDescriptor', 'RdSpriteWords').replace('GfxSpriteHandle', 'RdSpriteHandle')
    submit = submit.replace('GfxPoint2D', 'RdSpritePoint').replace('GfxSpriteRequest', 'SpriteRequest')
    submit = submit.replace('uint32_t word4, value, origin_y;', 'uintptr_t word4; uint32_t value, origin_y;\n    SpritePacket packet;')
    submit = submit.replace('g_spriteRasterPacket.', 'packet.').replace('g_spritePreparedStorage', 'packet.prepared')
    submit = submit.replace('(const int *)request->coefficients', '(const int32_t *)request->coefficients')
    submit = submit.replace('Gfx_CopySpriteDescriptor(&descriptor, handle->image_id);', """rd_sprite_copy(draw->store, &descriptor, handle->image_id);
    if ((int32_t)descriptor.words[1] <= 0 || (int32_t)descriptor.words[2] <= 0) return;
    if (descriptor.words[1] > 256 || descriptor.words[2] > 256) { draw->standalone = 1; return; }""")
    submit = submit.replace('packet.prepared[6] = word4 & 0xffff0000u;', 'packet.texture = (const uint8_t *)(word4 & ~(uintptr_t)65535);')
    submit = submit.replace('packet.prepared[7] = (uint32_t)(uintptr_t)g_spriteRenderLookup;', 'packet.lookup = draw->lookup;')
    submit = submit.replace('Gfx_RasterizeSpritePacket((const GfxSpriteRasterPacket *)&g_spriteRasterPacket);',
                            'raster_sprite(draw, &packet);')

    native = body(sprite, 'DrawSpriteNative').replace('GfxSpriteTransform', 'RdSpriteTransform')
    native = native.replace('    volatile int32_t scale;', '''    SpriteRequest g_nativeSpriteRequest;
    const SpriteRequest *g_activeSpriteRequest;
    int32_t coefficients[4];
    volatile int32_t scale;''')
    native = re.sub(r'g_nativeSpriteCoefficients\.\w+_([0-3])', r'coefficients[\1]', native)
    native = native.replace('(const GfxSpriteCoefficients *)&g_nativeSpriteCoefficients', 'coefficients')
    native = native.replace('Gfx_SubmitSpriteRequest();', 'submit_sprite(draw, g_activeSpriteRequest);')
    native = native.replace('(int32_t)(__int64)(', 'sprite_integer(')
    call = body(dispatch, 'DrawDispatch').replace('g_spriteDraw(', 'draw_sprite(draw, ')
    scale = next(line for line in sprite.splitlines() if line.startswith('const float g_nativeSpriteFixedScale'))
    shift = next(line for line in renderer.splitlines() if line.startswith('#define GFX_EDGE_SAR('))
    return f"""
#include <math.h>
static {scale}
{shift}
static int32_t sprite_integer(double value) {{
    if (!(value >= -0x1p63 && value < 0x1p63)) return 0;
    return (int32_t)(uint32_t)(long long)value;
}}
typedef struct {{
    const RdSpritePoint *position;
    const RdSpriteHandle *handle;
    const int32_t *coefficients;
}} SpriteRequest;
typedef struct {{
    const RdSpritePoint *position;
    const int32_t *coefficients;
    uint32_t prepared[6];
    const uint8_t *texture, *lookup;
}} SpritePacket;
static void transform_sprite(RdSpriteDraw *draw, const SpritePacket *input)
{transform}
static void raster_sprite(RdSpriteDraw *draw, const SpritePacket *packet)
{raster}
static void submit_sprite(RdSpriteDraw *draw, const SpriteRequest *g_activeSpriteRequest)
{submit}
static int draw_sprite(RdSpriteDraw *draw, const RdSpriteHandle *handle,
                       const RdSpritePoint *position, const RdSpriteTransform *transform)
{native}
int rd_draw_dispatch(RdSpriteDraw *draw, const RdSpriteHandle *handle,
                     const RdSpritePoint *position, const RdSpriteTransform *transform)
{call}
"""


def generate(renderer, dispatch, sprite):
    submit = body(renderer, 'SubmitDrawListTriangleRequest')
    stores = submit[submit.index('    packet[1]'):submit.index('    Gfx_RasterizeWorkspaceATriangle')]
    stores = stores.replace('    request = (const volatile unsigned int *volatile *)g_activeSpriteRequest;', '')
    for i in range(3):
        for j, axis in enumerate('xy'):
            stores = stores.replace(f'request[{i}][{j}]', f'triangle->point[{i}].{axis}')
    stores = stores.replace('request[3][2 + i]', 'triangle->uv[i]')
    stores = stores.replace('packet[13] = request[3][0];', '')
    # Pointers are kept out of the 32-bit packet. The original stream has
    # four pointers per request. Linux advances one owned triangle instead.
    native = body(renderer, 'SpriteDrawListNative')
    # Replace the three nested sentinel walks with counted ranges. Keep the
    # original callback, submit and return sequence.
    walk = native[:native.index('    const volatile')] + """
    for (size_t group = 0; group < count; ++group) {
        Gfx_SpriteDrawListCallback(list[group].header);
        for (size_t i = 0; i < list[group].count; ++i) {
            const RdDrawBatch *batch = list[group].batches + i;
            for (size_t j = 0; j < batch->count; ++j)
                submit(batch->triangles + j, raster, context);
        }
    }
""" + native[native.index('    return 1;'):]
    call = body(dispatch, 'DrawListDispatch').replace('g_spriteDrawList(list)', 'draw_list(list, count, raster, context)')
    return f"""#include <rd/core/gfx/resource_queue.h>

static void Gfx_SpriteDrawListCallback(unsigned int header)
{body(renderer, 'SpriteDrawListCallback')}

static void submit(const RdTriangle *triangle, RdRasterCallback raster, void *context) {{
    uint32_t packet[13] = {{18}};
    int i;
{stores}
    raster(context, packet, triangle->page);
}}

static int draw_list(const RdDrawGroup *list, size_t count, RdRasterCallback raster, void *context)
{walk}

int rd_draw_list(const RdDrawGroup *list, size_t count, RdRasterCallback raster, void *context)
{call}
{descriptor_dispatch(dispatch)}
{viewport(renderer, dispatch)}
{sprites(renderer, dispatch, sprite)}
"""


if __name__ == '__main__':
    Path(sys.argv[3]).write_text(generate(Path(sys.argv[1]).read_text(), Path(sys.argv[2]).read_text(),
                                         Path(sys.argv[1]).with_name("graphics_sprite.c").read_text()))
