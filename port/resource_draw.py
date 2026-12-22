"""Bind original list dispatch and packet publication to counted native batches."""
from pathlib import Path
import sys

FUNCTIONS = ('Gfx_DrawListDispatch', 'Gfx_SpriteDrawListNative', 'Gfx_SpriteDrawListCallback',
             'Gfx_SubmitDrawListTriangleRequest', 'Gfx_HandleOpDispatch', 'Gfx_ImageOpDispatch',
             'Gfx_CreateDescriptorDispatch', 'Gfx_FreeDescriptorDispatch', 'Gfx_CopyDescriptorDispatch',
             'Gfx_SpriteCreateDescriptorNative', 'Gfx_SpriteFreeDescriptorNative', 'Gfx_SpriteCopyDescriptorNative')


def body(src, name):
    start = src.index('{', src.index('@original Gfx_' + name + ' ('))
    return src[start:src.index('\n}', start)+2]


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


def generate(renderer, dispatch):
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
"""


if __name__ == '__main__':
    Path(sys.argv[3]).write_text(generate(Path(sys.argv[1]).read_text(), Path(sys.argv[2]).read_text()))
