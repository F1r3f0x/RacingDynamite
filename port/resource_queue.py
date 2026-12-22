"""Adapt resource queue arithmetic and traversal to native texture and link storage."""

FUNCTIONS = ('Gfx_ResourceDrawNoop', 'Gfx_ResetResourceDrawQueue',
             'Gfx_QueueProjectedResourceTriangles', 'Gfx_FlushResourceDrawQueue')


def generate(src, math, body):
    reset = body(src, 'ResetResourceDrawQueue')
    flush = body(src, 'FlushResourceDrawQueue')
    face = body(src, 'QueueProjectedResourceTriangles')
    scale = next(line for line in math.splitlines() if ' g_resourceUvScale = ' in line)
    reset_loop = reset[reset.index('for (i ='):reset.index('g_resourceDrawBuckets')].strip()
    flush_loop = flush[flush.index('for (bucket ='):flush.index('const volatile GfxResourceDrawLink')].strip()
    cull = face[face.index('volatile int32_t by'):face.index('const volatile uint32_t *material_ids')]
    cull = cull.replace('        const volatile GfxProjectedPoint *c = Gfx_QueuedPoint(points, face[3]);', '')
    visible = face[face.index('if ((int32_t)left'):face.index('material_ids = source')].strip()
    depth = face[face.index('depth = (uint32_t)'):face.index('/* Queue links')]
    for i, name in enumerate('abc', 1):
        depth = depth.replace(f'Gfx_QueuedPoint(points, face[{i}])', name)
    uv = face[face.index('for (lane ='):face.index('g_resourceDrawVertexCursor += 8;')]
    uv = uv.replace('const volatile float *uv = source->storage20;', '')
    uv = uv.replace('uv[uv_offset + lane]', 'uv[lane]')
    uv = uv.replace('sprite.words[1]', 'texture->width').replace('sprite.words[2]', 'texture->height')
    uv = uv.replace('((volatile uint32_t *)g_resourceDrawVertexCursor)[2 + lane]', 'out->uv[lane]')
    uv = uv.replace('(uint32_t)(int32_t)scaled', 'low_word(scaled)')
    return f"""
#include <rd/core/gfx/resource_queue.h>
static {scale}
static void resource_draw_noop(void)
{body(src, 'ResourceDrawNoop')}

void rd_queue_reset(RdDrawQueue *queue) {{
    resource_draw_noop();
    int i;
    {reset_loop}
        queue->heads[i] = 0;
    queue->count = 0;
}}

int rd_queue_face(RdDrawQueue *queue, const RdScreenPoint points[3], const float uv[6],
                  const RdTexture *texture) {{
    const RdScreenPoint *a = points, *b = points + 1, *c = points + 2;
    {cull}
    {visible.replace('continue;', 'return 1;')}
    if (!texture || !texture->page) return 1;
    if (queue->count >= queue->capacity) return 0;
    uint32_t depth;
    int32_t bucket;
    {depth}
    // One-based links survive allocation changes and never overlap heads.
    uint32_t index = queue->count++;
    queue->next[index] = queue->heads[bucket];
    queue->heads[bucket] = index + 1;
    RdTriangle *out = queue->packets + index;
    out->point[0] = *a;
    out->point[1] = *b;
    out->point[2] = *c;
    out->page = texture->page;
    uint32_t color = texture->u | (texture->v << 8);
    unsigned lane;
    {uv}
    return 1;
}}

void rd_queue_flush(const RdDrawQueue *queue, RdTriangle *output) {{
    int bucket;
    {flush_loop}
        uint32_t link = queue->heads[bucket];
        while (link) {{
            *output++ = queue->packets[link - 1];
            link = queue->next[link - 1];
        }}
    }}
}}
"""
