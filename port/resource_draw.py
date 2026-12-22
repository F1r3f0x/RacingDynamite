"""Bind original list dispatch and packet publication to counted native batches."""
from pathlib import Path
import sys

FUNCTIONS = ('Gfx_DrawListDispatch', 'Gfx_SpriteDrawListNative', 'Gfx_SpriteDrawListCallback',
             'Gfx_SubmitDrawListTriangleRequest')


def body(src, name):
    start = src.index('{', src.index('@original Gfx_' + name + ' ('))
    return src[start:src.index('\n}', start)+2]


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
"""


if __name__ == '__main__':
    Path(sys.argv[3]).write_text(generate(Path(sys.argv[1]).read_text(), Path(sys.argv[2]).read_text()))
