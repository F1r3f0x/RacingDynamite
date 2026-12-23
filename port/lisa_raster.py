"""Adapt Lisa raster packets to caller-owned surfaces and triangle storage."""
from pathlib import Path
import re
import sys

EMITTERS = {1: 'Lisa_EmitPointPacket', 2: 'Lisa_EmitShadedPointPacket',
            11: 'Lisa_EmitLinePacket', 12: 'Lisa_EmitZeroTailLinePacket', 13: 'Lisa_EmitPayloadLinePacket'}
SCENE = {7: ('Lisa_EmitShadedBillboard', 'LisaSceneBillboardPacket'),
         8: ('Lisa_EmitLookupBillboard', 'LisaSceneBillboardPacket'),
         15: ('Lisa_EmitIndexedTriangle48', 'LisaIndexedTrianglePacket'),
         16: ('Lisa_EmitIndexedTriangle56', 'LisaZeroedTrianglePacket'),
         20: ('Lisa_EmitShadowTriangle', 'LisaShadowTrianglePacket')}
BLEND = {18: 'Lisa_EmitTransparentDepthBlendTriangle', 19: 'Lisa_EmitShadedDepthBlendTriangle',
         22: 'Lisa_EmitBiasedTransparentDepthBlendTriangle', 23: 'Lisa_EmitBiasedShadedDepthBlendTriangle'}
TABLES = ('Lisa_InitRasterizerTables', 'Lisa_InitRasterizerBridge', 'Lisa_InitRasterizerPerspectiveTables',
          'Lisa_InitRasterizerWidthStepsA', 'Lisa_InitRasterizerWidthStepsB', 'Lisa_InitRasterizerWidthStepsC')
TRIANGLES = ('Lisa_InitLookupTriangleLeftEdge', 'Lisa_InitLookupTriangleRightEdge',
             'Lisa_DrawLookupTriangleRows', 'Lisa_DrawRasterLookupTriangle',
             'Lisa_DrawShadedTriangleRows', 'Lisa_DrawRasterShadedTriangle', 'Lisa_DrawRasterFlatTriangle')
FUNCTIONS = ('Lisa_ExecuteRasterCommands', 'Race_ExecuteRasterCommands', 'Race_SceneReset',
             'Race_DrawImmediatePoint', 'Race_DrawImmediateFlatLine', 'Race_MirrorViewportH', *TRIANGLES, *TABLES, 'Lisa_ClearRasterCommand', 'Lisa_SelectScenePolygonHandlers', 'Lisa_EmitAdaptivePerspectiveBatch',
             'Lisa_EmitDepthBlendTriangle', *BLEND.values(), *EMITTERS.values(), *[name for name, _ in SCENE.values()],
             'Lisa_DrawRasterTransformedQuad', 'Lisa_DrawRasterPoint', 'Lisa_DrawRasterLookupPoint',
             'Lisa_DrawRasterFlatLine', 'Lisa_DrawRasterShadedLine', 'Lisa_DrawRasterLookupLine')





def triangles(source, header):
    def through(text, start, end):
        i = text.index(start)
        return text[i:text.index(end, i) + len(end)]

    types = through(header, 'typedef struct LisaRasterLookupTriangleCommand', '} LisaRasterLookupTriangleWork;')
    types += '\n' + through(header, 'typedef struct LisaRasterCommandRect', '} LisaRasterCommandRect;')
    types += '\n#pragma pack(push, 1)\n' + through(header, 'typedef union LisaRasterTriangleX',
                                                  '} LisaRasterShadedTriangleRow;')
    # Each C helper receives the same caller-owned work area, including the
    # two halves of a shaded triangle and both sides of a lookup triangle.
    def block(begin, last):
        start = source.index(begin)
        stop = source.index('\n}', source.index('void ' + last + '(', start))
        return source[start:stop+2]

    lookup = block('#define LISA_LOOKUP_SAR8', 'Lisa_DrawRasterLookupTriangle')
    color = block('void Lisa_DrawShadedTriangleRows(', 'Lisa_DrawRasterFlatTriangle')
    body = lookup + '\n' + color
    for name in (*TRIANGLES, 'Lisa_OrderLookupEdges'):
        # Add the context to each definition and each indented call.
        body = re.sub(r'(?m)^( +)' + name + r'\(', r'\1' + name + '(ctx, ', body)
        body = body.replace('(ctx, );', '(ctx);')
        body = body.replace('void ' + name + '(', 'void ' + name + '(RdTriangle *ctx, ')
        body = body.replace('(RdTriangle *ctx, void)', '(RdTriangle *ctx)')
        body = body.replace('\nvoid ' + name, '\nstatic void ' + name)
    # Work only in row-relative indices. A clipped inverted shaded span
    # can start outside the allocation and still write its right pixel.
    body = body.replace('    uintptr_t clip_address = (uintptr_t)&g_lisaRasterCommandClip;', '')
    body = body.replace('*(const volatile uint16_t *)clip_address', '(uint16_t)ctx->clip.left')
    body = body.replace('*(const volatile uint16_t *)(clip_address + 8u)', '(uint16_t)ctx->clip.right')
    body = body.replace('uint8_t *dst;', 'uint32_t dst;').replace('dst += (int32_t)row->frame_delta;', 'dst += row->frame_delta;')
    body = body.replace('dst[(int32_t)count] = pixel;', """if (dst + count < ctx->limit) ctx->target->frame[dst + count] = pixel;""")
    body = body.replace('(int32_t)(work->left_shade - work->right_shade) / diff',
                        '(long long)(int32_t)(work->left_shade - work->right_shade) / diff')
    body = body.replace('        if (diff != 0)', '        row->shade_step = 0;\n        if (diff != 0)')
    body = body.replace('*(const uint8_t *)(uintptr_t)(lookup_hi | ((shade >> 8) & 0xffu))',
                        'ctx->target->page[lookup_hi | ((shade >> 8) & 0xffu)]')
    body = body.replace('*(volatile uint8_t *)(uintptr_t)(pixel - 1u)', 'ctx->target->frame[pixel - 1u]')
    body = body.replace('*(volatile uint8_t *)(uintptr_t)pixel', 'ctx->target->frame[pixel]')
    body = body.replace('*(const volatile uint8_t *)(uintptr_t)(lookup + index)', 'ctx->target->page[lookup + index]')
    body = body.replace('*(const volatile uint8_t *)(uintptr_t)value', 'ctx->target->page[value]')
    # Flat spans use the same byte in all four lanes. Avoid unaligned stores.
    start = body.index('        right -= 3;')
    body = body[:start] + """        if (destination < ctx->limit && right < ctx->limit - destination)
            memset(ctx->target->frame + destination, (uint8_t)pattern, right + 1u);
""" + body[body.index('    }\nrow_done:', start):]
    for name, value in {
        'RasterLookupTriangleWork': 'ctx->lookup', 'FlatTriangleWork': 'ctx->flat',
        'ShadedTrianglePacket': 'ctx->packet', 'ShadedTriangleWork': 'ctx->shaded',
        'ShadedTriangleRows': 'ctx->rows', 'RasterCommandClip': 'ctx->clip',
        'RasterClipRightEnd': '(ctx->clip.right + 1)', 'RasterClipBottomRow': '(ctx->clip.bottom + 1)',
        'RasterizerWidth': 'ctx->target->width', 'RowOffsets': 'ctx->target->rows',
        'ReciprocalTableAddressA': '0u', 'ReciprocalTableAddressB': '0u',
        'RasterCommandLookup': '0u', 'RasterCommandFrame': '0u',
    }.items():
        body = body.replace('g_lisa' + name, value)
    body = body.replace('(uint32_t)(uintptr_t)0u', '0u').replace('(uintptr_t)0u', '0u')
    assert 'g_lisa' not in body and 'uintptr_t' not in body
    divide = through(source, '#define LISA_DIVIDE_EDGE_STEP(', '} while (0)')
    divide = divide.replace('LISA_RAISE_INTEGER_DIVIDE_FAULT();', 'return 0;')
    half = next(line for line in source.splitlines() if line.startswith('#define LISA_TRI_HALF_SIGNED'))
    return '\n' + types + '\n' + divide + '\n' + half + """
#define LISA_TRI_RECIP(i) (ctx->reciprocals[(i)])
#define LISA_TRI_RECIP_PREVIOUS(i) (ctx->reciprocals[(i)-1u])
typedef struct {
    const RdRasterTarget *target;
    const uint32_t *reciprocals;
    LisaRasterCommandRect clip;
    uint32_t limit;
    LisaRasterLookupTriangleWork lookup;
    LisaRasterFlatTriangleWork flat;
    LisaRasterShadedTriangleWorkPacket packet;
    LisaRasterShadedTriangleWork shaded;
    LisaRasterShadedTriangleRow *rows;
} RdTriangle;
""" + body + """
void rd_raster_triangle(const RdRasterTarget *target, const uint32_t reciprocals[15002],
                        uint32_t opcode, const int32_t xy[6], const uint32_t shades[3],
                        uint32_t color, uint32_t shading)
{
    RdTriangle ctx = {0};
    ctx.target = target;
    ctx.reciprocals = reciprocals;
    ctx.clip = (LisaRasterCommandRect){target->left, target->top, target->right, target->bottom};
    ctx.limit = (target->bottom + 1) * target->width;
    if (opcode == 15) {
        LisaRasterFlatTriangleCommand cmd = {0};
        cmd.color_index_word = color;
        cmd.shading_word = shading;
        for (int i = 0; i < 3; ++i)
            cmd.vertices[i] = (LisaRasterLineEndpoint){xy[2*i], xy[2*i+1], 0};
        Lisa_DrawRasterFlatTriangle(&ctx, &cmd);
    } else if (opcode == 16) {
        LisaRasterShadedTriangleRow rows[600];
        ctx.rows = rows;
        LisaRasterShadedTriangleCommand cmd = {0};
        cmd.color_index_word = color;
        for (int i = 0; i < 3; ++i)
            cmd.vertices[i] = (LisaRasterShadedTriangleVertex){xy[2*i], xy[2*i+1], 0, shades[i]};
        Lisa_DrawRasterShadedTriangle(&ctx, &cmd);
    } else {
        LisaRasterLookupTriangleCommand cmd = {0};
        cmd.color_index_word = color;
        for (int i = 0; i < 3; ++i)
            cmd.vertices[i] = (LisaRasterVertex8){xy[2*i], xy[2*i+1]};
        Lisa_DrawRasterLookupTriangle(&ctx, &cmd);
    }
}
"""


def clear(source, header):
    types = header[header.index('typedef struct LisaRasterClearWork'):header.index('typedef struct LisaRasterClearCursor')]
    start = source.index('void Lisa_ClearRasterCommand(')
    setup = source[source.index('    rows = g_lisaRasterCommandClip.bottom;', start):source.index('    do {', start)]
    setup = setup.replace('g_lisaRasterCommandClip.', 'target->').replace('g_lisaRasterizerWidth', 'target->width')
    setup = setup.replace('    output += (uint32_t)(uintptr_t)g_lisaRasterCommandFrame;', '')
    setup = setup.replace('command->shading_word', 'shading').replace('0xffff00ffu', '0xffu')
    setup = setup.replace('*(const volatile uint8_t *)&command->color_index_word', '(uint8_t)color')
    setup = setup.replace('(uintptr_t)g_lisaRasterCommandLookup', 'target->page')
    # Avoid unaligned word stores and a zero-block do/while underflow.
    return types + """
void rd_raster_clear(const RdRasterTarget *target, uint32_t color, uint32_t shading)
{
    LisaRasterClearWork storage, *work = &storage;
    uint32_t width, output, index, rows, fill;
    const volatile uint8_t *shade;
""" + setup + """
    do {
        memset(target->frame + output, (uint8_t)fill, width);
        output += width + work->row_skip;
    } while (--work->rows);
}
"""


def tables(source):
    def body(name):
        start = source.index('{', source.index(name + '(int32_t width,'))
        return source[start:source.index('\n}', start) + 2]

    # The portable span loops use native storage and direct reciprocal indices.
    # Keep only callbacks that publish numeric state, in the Windows table loop.
    steps = []
    for index, name in enumerate(TABLES[3:]):
        steps.append(body(name).replace('g_lisaWidthSteps' + name[-1], f'state->steps[{index}]'))
    perspective = body(TABLES[2])
    perspective = perspective[perspective.index('    for (i = 16;'):perspective.rindex('    _control87')]
    perspective = perspective.replace('g_lisaPerspectiveScratch.integer', 'scratch')
    perspective = perspective.replace('g_lisaPerspectiveUnitScale', '1.0f')
    for key in ('Steps', 'Reciprocals', 'Scale'):
        perspective = perspective.replace('g_lisaPerspective' + key, 'state->perspective_' + key.lower())
    init = body(TABLES[0]).replace('    LisaRasterizerCallbackFn volatile *slot;', '    (void)mode;')
    init = init[:init.index('    /* Carry')] + '\n'.join(steps) + """
    {
        int32_t i, step, scratch;
""" + perspective + '    }\n' + init[init.index('    offset = 0;'):]
    for key, replacement in (('RasterizerWidth', 'state->width'), ('RasterizerHeight', 'state->height'),
                             ('ReciprocalTable', 'reciprocals'), ('RowOffsets', 'state->rows')):
        init = init.replace('g_lisa' + key, replacement)
    bridge = body(TABLES[1]).replace('Lisa_InitRasterizerTables(', 'rd_raster_tables(state, reciprocals, ')
    assert 'g_lisa' not in init
    args = '(RdRasterState *state, uint32_t reciprocals[15002], int32_t width, int32_t height, int32_t mode)\n'
    return '\nint32_t rd_raster_tables' + args + init + '\nint32_t rd_raster_bridge' + args + bridge + '\n'


def quad(source, header):
    def function(signature):
        start = source.index(signature)
        return source[start:source.index('\n}', start) + 2]

    types = header[header.index('typedef struct LisaRasterVertex8'):header.index('extern volatile LisaRasterQuadWork')]
    submit = function('static void Lisa_SubmitQuadTriangle(')
    submit = submit.replace('int i0,', 'const LisaRasterQuadWork *work, RdQuadCorner *out, int i0,')
    submit = submit.replace('g_lisaRasterQuadWork.', 'work->')
    submit = submit.replace('volatile LisaRasterQuadTemporary *temp = &g_lisaRasterQuadTemporary;',
                            'LisaRasterQuadTemporary storage, *temp = &storage;')
    # The renderer has already resolved the texture and lookup pages. Emit
    # both triangles in submission order with caller-owned temporary storage.
    submit = submit.replace('Lisa_DrawRasterCompositedTriangle((const LisaRasterCompositedCommand *)&temp->command);',
                            '''for (int i = 0; i < 3; ++i) {
        LisaRasterVertex8 p = temp->command.triangle.vertices[i];
        out[i] = (RdQuadCorner){p.x8_8, p.y8_8, temp->uv[i].u, temp->uv[i].v};
    }''')
    body = function('void Lisa_DrawRasterTransformedQuad(')
    body = body.replace('const LisaRasterQuadCommand *command)', 'const LisaRasterQuadCommand *command, RdQuadCorner *out)')
    body = body.replace('    int32_t neg_ox', '    LisaRasterQuadWork g_lisaRasterQuadWork;\n    int32_t neg_ox')
    for axis in ('x', 'y'):
        body = body.replace(f'-(int32_t)source->origin_{axis}', f'(int32_t)(0u - source->origin_{axis})')
    assert body.count('Lisa_SubmitQuadTriangle(') == 2
    for i in range(2):
        body = body.replace(f'Lisa_SubmitQuadTriangle({i},', f'Lisa_SubmitQuadTriangle(&g_lisaRasterQuadWork, out + {3*i}, {i},')
    return '\n'.join((types, function('static int32_t Lisa_Mul16_16('), submit, 'static ' + body, '''
void rd_quad_triangles(int32_t x, int32_t y, int32_t ox, int32_t oy, const int32_t uv[4],
                       int32_t ux, int32_t uy, int32_t vx, int32_t vy, RdQuadCorner corners[6])
{
    const LisaRasterQuadSource source = {ox, oy, uv[0], uv[1], uv[2], uv[3], 0, 0};
    const LisaRasterQuadMatrix matrix = {ux, uy, vx, vy};
    const LisaRasterQuadCommand command = {7, &source, &matrix, x, y};
    Lisa_DrawRasterTransformedQuad(&command, corners);
}
'''))


def points(source, header):
    types = header[header.index('typedef struct LisaRasterPointClip'):header.index('typedef struct LisaRasterLineEndpoint')]
    start = source.index('static __inline int Lisa_PointInsideClip')
    code = source[start:source.index('static int32_t Lisa_Sar8', start)]
    code = code.replace('Lisa_PointInsideClip(', 'Lisa_PointInsideClip(clip, ')
    code = code.replace('clip, int32_t x', 'LisaRasterPointClip clip, int32_t x')
    code = code.replace('g_lisaRasterPointClip.', 'clip.')
    code = code.replace('Lisa_PointAddress(', 'Lisa_PointAddress(rows, ')
    code = code.replace('rows, uint32_t x', 'const int32_t *rows, uint32_t x')
    # After clipping both coordinates are nonnegative. Keep frame addresses
    # as byte offsets and resolve the Windows aligned page before dispatch.
    code = code.replace('g_lisaRowOffsets[LISA_LOOKUP_SAR8(y)]', 'rows[y >> 8]')
    code = code.replace('(uint32_t)(uintptr_t)g_lisaRasterCommandFrame + offset + LISA_LOOKUP_SAR8(x)', 'offset + (x >> 8)')
    code = code.replace('void Lisa_DrawRaster', 'static void Lisa_DrawRaster')
    code = code.replace('*command)\n{', '''*command, LisaRasterPointClip clip,
    const int32_t *rows, uint8_t *frame, const uint8_t *table)
{''')
    code = code.replace('(uint32_t)(uintptr_t)g_lisaRasterCommandLookup + ', '')
    code = code.replace('*(volatile uint8_t *)(uintptr_t)output', 'frame[output]')
    code = code.replace('*(const volatile uint8_t *)(uintptr_t)lookup', 'table[lookup]')
    code = code.replace('*(const volatile uint8_t *)&packet->color_index_word', 'packet->color_index_word & 255u')
    code = code.replace('((const volatile uint8_t *)&packet->shading_word)[1]', '(packet->shading_word >> 8) & 255u')
    return types + code + '''
void rd_raster_point(uint8_t *frame, const uint8_t *page, const int32_t *rows,
                     int32_t left, int32_t top, int32_t right, int32_t bottom,
                     int32_t x, int32_t y, uint32_t color, uint32_t shade, int lookup)
{
    LisaRasterPointClip clip = {left, top, right, bottom};
    if (lookup) {
        LisaRasterLookupPointCommand cmd = {2, x, y, color, 0};
        Lisa_DrawRasterLookupPoint(&cmd, clip, rows, frame, page);
    } else {
        LisaRasterPointCommand cmd = {1, x, y, 0, color, shade};
        Lisa_DrawRasterPoint(&cmd, clip, rows, frame, page);
    }
}
'''


def lines(source, header):
    types = header[header.index('typedef struct LisaRasterLineEndpoint'):header.index('extern volatile LisaRasterFlatLineClipWork')]
    types += header[header.index('typedef struct LisaRasterShadedLineCommand'):header.index('extern volatile LisaRasterAttributeLineWork')]
    # Lookup addresses become offsets into the already resolved 64 KiB page.
    types = types.replace('uint8_t *lookup_base;', 'uint32_t lookup_base;')
    helpers = source[source.index('static int32_t Lisa_Sar8('):source.index('static int32_t Lisa_Mul16_16(')]
    helpers += source[source.index('static uint32_t Lisa_ClipRatio31('):source.index('static void Lisa_SubmitQuadTriangle(')]
    code = source[source.index('void Lisa_DrawRasterFlatLine('):source.index('#define LISA_TRI_HALF_SIGNED')]
    for name in ('Flat', 'Shaded', 'Lookup'):
        fn = f'void Lisa_DrawRaster{name}Line('
        code = code.replace(fn, 'static ' + fn + 'const RdRasterTarget *target, ')
    code = code.replace('Lisa_DrawAttributeLine(', 'Lisa_DrawAttributeLine(target,')
    code = code.replace('static void Lisa_DrawAttributeLine(target,', 'static void Lisa_DrawAttributeLine(const RdRasterTarget *target,')
    code = code.replace('    volatile LisaRasterFlatLineClipWork *work', """    LisaRasterFlatLineClipWork g_lisaFlatLineClipWork;
    LisaRasterFlatLineSteps g_lisaFlatLineSteps;
    uint8_t g_lisaFlatLineColor;
    volatile LisaRasterFlatLineClipWork *work""")
    for name in ('Shaded', 'Lookup'):
        start = code.index('    Lisa_DrawAttributeLine(target,', code.index(f'void Lisa_DrawRaster{name}Line'))
        code = code[:start] + f"""    LisaRasterAttributeLineWork g_lisa{name}LineWork;
    LisaRasterAttributeLineSteps g_lisa{name}LineSteps;
""" + code[start:]
    code = code.replace('g_lisaRasterCommandClip.', 'target->').replace('g_lisaRasterizerWidth', 'target->width')
    # Advancing past the last pixel can leave the allocation. Advance an
    # integer cursor, forming a pointer only at a clipped pixel access.
    code = code.replace('uint8_t *pixel;', 'int32_t pixel;')
    code = code.replace('g_lisaRasterCommandFrame + g_lisaRowOffsets', 'target->rows')
    code = code.replace('*pixel', 'target->frame[pixel]')
    code = code.replace('*(const volatile uint8_t *)((uintptr_t)g_lisaRasterCommandLookup + lookup_off)', 'target->page[lookup_off]')
    code = code.replace('(uint32_t)(uintptr_t)g_lisaRasterCommandLookup', '0u')
    code = code.replace('(uint32_t)(uintptr_t)', '').replace('(uint8_t *)(uintptr_t)base', 'base')
    code = code.replace('*(const volatile uint8_t *)(uintptr_t)addr', 'target->page[addr & 0xffffu]')
    assert 'uintptr_t' not in code and 'g_lisaRaster' not in code
    return types + helpers + code + """
void rd_raster_line(const RdRasterTarget *target, uint32_t opcode,
                    int32_t x0, int32_t y0, int32_t x1, int32_t y1,
                    uint32_t color, uint32_t shading, const uint32_t attributes[2])
{
    const LisaRasterLineEndpoint a = {x0, y0, 0}, b = {x1, y1, 0};
    if (opcode == 11) {
        LisaRasterFlatLineCommand cmd = {11, {a, b}, color, shading};
        Lisa_DrawRasterFlatLine(target, &cmd);
    } else if (opcode == 12) {
        LisaRasterShadedLineCommand cmd = {12, {a, b}, color, attributes[0], attributes[1]};
        Lisa_DrawRasterShadedLine(target, &cmd);
    } else {
        LisaRasterLookupLineCommand cmd = {13, {a, b}, 0, attributes[0], attributes[1]};
        Lisa_DrawRasterLookupLine(target, &cmd);
    }
}
"""


def emitters(source):
    # The scene reader has already checked vertex indices. Replace the
    # 32-bit address walks and list publication, retaining packet construction.
    depth = source[source.index('#define LISA_PRIMITIVE_DEPTH'):source.index('/* Keep the next packet publication')]
    result = depth + """
#define LISA_PRIMITIVE_PUBLISH(cursor, packet, bytes, depth) do { \
    *bucket = (int32_t)(depth) >= 6000 ? 5999 : (int32_t)(depth); \
    return bytes; \
} while (0)
int rd_emit_primitive(uint32_t header, int16_t material, const uint32_t xyz[6],
                      const uint32_t payload_words[3], uint32_t shade_page,
                      uint32_t packet[10], int32_t *bucket)
{
    const uint32_t *vertex = xyz, *first = xyz, *second = xyz + 3;
    switch (header & 255u) {
"""
    for op, name in EMITTERS.items():
        start = source.index(f'void {name}(void)')
        body = source[start:source.index('    g_lisaScenePolygon =', start)]
        if op < 11:
            body = body[body.index('    depth = vertex[2];'):]
            declarations = 'uint32_t depth, first_x, first_y, payload, ' + ('opcode;' if op == 1 else 'shade;')
        else:
            body = body[body.index('    z1 = second[2];' if op == 13 else '    z0 = first[2];'):]
            declarations = 'uint32_t z0, z1, depth, opcode, first_x, first_y, second_x, second_y, payload;'
        body = '\n'.join('    ' + line for line in body.splitlines()
                         if not line.strip().startswith(('cursor =', 'packet =', 'object =', 'material =')))
        body = body.replace('polygon[0]', 'header').replace('(uint32_t)(uintptr_t)g_lisaActiveShadeTable', 'shade_page')
        for i in range(3):
            body = body.replace(f'polygon[{i + (2 if op < 11 else 3)}]', f'payload_words[{i}]')
        assert 'polygon[' not in body and 'uintptr_t' not in body
        result += f'    case {op}: {{\n        {declarations}\n{body}\n        break;\n    }}\n'
    return result + '    }\n    return 0;\n}\n'


def scene_coordinates(body):
    for axis, i in zip('xyz', range(3)):
        body = body.replace(f'vertex->{axis}', f'xyz[{i}]')
        for vertex in ('first', 'second', 'third'):
            body = body.replace(f'{vertex}->{axis}', f'{vertex}[{i}]')
    for side, field in zip(('LeftFixed', 'TopBound', 'RightBound', 'BottomBound'),
                           ('left', 'top', 'right', 'bottom')):
        body = body.replace('g_lisaRasterClip' + side, 'view->' + field)
    body = body.replace('g_lisaSceneOrientationMask', 'view->orientation')
    return body


def depth_blend(source):
    start = source.index('typedef struct LisaBatchTrianglePacket')
    types = source[start:source.index('enum {', start)]
    for field in ('const int32_t *uv', 'uint8_t *texture', 'void *lookup'):
        types = types.replace(field, 'uint32_t ' + field.split('*')[1])
    constant = next(line for line in source.splitlines() if line.startswith('const float g_lisaSceneDepthBlendStep ='))
    start = source.index('void Lisa_EmitDepthBlendTriangle(void *lookup')
    text = source[start:source.index('    buckets =', start)]
    body = text[text.index('    first_x = first->x;'):]
    skip = ('cursor =', 'object =', 'packet =', 'material =', 'camera =', 'mips =', 'texture_base =',
            'next_cursor =', 'packet_end =', '*(volatile uint32_t *)', 'expanded_packet =', 'direct_packet =')
    body = '\n'.join(line.rstrip() for line in body.splitlines() if not line.strip().startswith(skip))
    body = scene_coordinates(body).replace('goto consume_polygon;', 'return 0;')
    body = body.replace('camera->render_pass_options[8]', 'view->perspective')
    body = body.replace('polygon->opcode', 'header').replace('polygon->uv', 'payload_words')
    body = body.replace('polygon->texture_offset', 'payload_words[6]')
    body = body.replace('(uint32_t)(uintptr_t)polygon + 16u', '16u')
    body = body.replace('(const int32_t *)(uintptr_t)uv0', 'uv0')
    body = body.replace('(uint8_t *)(uintptr_t)', '').replace('(int64_t)', '(long long)')
    assert 'uintptr_t' not in body
    declarations = text[text.index('    volatile uint32_t first_x'):text.index('    polygon =')]
    declarations = declarations.replace(', object, next_cursor, packet_end', '').replace(', previous', '')
    declarations = declarations.replace(', material,', ',').replace('texture_base,', 'texture_base = 0,')
    return types + 'static ' + constant + """
static int blend(const RdSceneView *view, uint32_t header, int16_t material, const int32_t xyz[9],
                 const uint32_t payload_words[7], uint32_t output[18], int32_t *bucket,
                 uint32_t lookup, int32_t bias)
{
    const int32_t *first = xyz, *second = xyz + 3, *third = xyz + 6;
    LisaExpandedTrianglePacket expanded_storage, *expanded_packet = &expanded_storage;
    LisaLookupTrianglePacket direct_storage, *direct_packet = &direct_storage;
    _Static_assert(sizeof(expanded_storage) == 72 && sizeof(direct_storage) == 40, "blend stride");
""" + declarations + body + """
    *bucket = (int32_t)depth;
    if (expanded) {
        memcpy(output, expanded_packet, sizeof(expanded_storage));
        return sizeof(expanded_storage);
    }
    memcpy(output, direct_packet, sizeof(direct_storage));
    return sizeof(direct_storage);
}
"""


def scene(source):
    # Replace Windows pointer slots by 32-bit offsets or table identifiers.
    result = '#include <string.h>\n#include <rd/core/math/x87_trig.h>\n'
    for kind in dict.fromkeys(kind for _, kind in SCENE.values()):
        start = source.index('typedef struct ' + kind + ' {')
        end = source.index('} ' + kind + ';', start)
        decl = source[start:source.index(';', end)+1]
        decl = decl.replace('int32_t *rectangle, *extent;', 'uint32_t rectangle, extent;')
        for field in ('uint8_t *texture', 'void *lookup', 'void *shade'):
            decl = decl.replace(field, 'uint32_t ' + field.split('*')[1])
        result += decl + '\n'
    result += depth_blend(source)
    result += 'static ' + next(line for line in source.splitlines()
                               if line.startswith('const volatile double g_lisaBillboardDepthScale ='))
    result += """
int rd_emit_scene(const RdSceneView *view, uint32_t header, int16_t material,
                  const int32_t xyz[9], const uint32_t payload_words[7],
                  uint32_t output[18], int32_t *bucket)
{
    switch (header & 255u) {
"""
    for op, name in BLEND.items():
        line = next(line for line in source.splitlines() if line.startswith('void ' + name + '(void) {'))
        args = line.split('Lisa_EmitDepthBlendTriangle(')[1].split(')')[0]
        args = args.replace('g_pLisaTransparencyLUT', 'view->transparency').replace('g_lisaActiveShadeTable', 'view->active_shade')
        result += f'    case {op}: return blend(view, header, material, xyz, payload_words, output, bucket, {args});\n'
    for op, (name, kind) in SCENE.items():
        start = source.index(f'void {name}(void)')
        text = source[start:source.index('consume_polygon:', start)]
        sprite = op in (7, 8)
        depth = 'depth_value' if sprite else 'depth'
        size = {7: 68, 8: 68, 15: 48, 16: 56, 20: 36}[op]
        result += f"""    case {op}: {{
        {kind} storage, *packet = &storage;
        _Static_assert(sizeof(storage) == {size}, "Lisa packet stride");
        memcpy(packet, output, sizeof(storage));
"""
        if sprite:
            result += ''.join('    ' + line.replace('    double ', '    rd_ext80_t ', 1) + '\n'
                              for line in text.splitlines()
                              if 'static const volatile' in line or line.startswith('    double '))
            result += """        uint32_t depth_z, u0, u1, v0, v1, sum, sign, half, x, y;
        uint32_t width_input, height_input, width_value, height_value;
        uint32_t depth_value, texture_offset, texture = 0, shade;
"""
            begin = text.index('    depth_z =')
        else:
            result += """        const int32_t *first = xyz, *second = xyz + 3, *third = xyz + 6;
        uint32_t depth, winding, mask, payload;
        int32_t first_x, second_x, third_x, first_y, second_y, third_y;
        int32_t minimum, maximum, bound;
"""
            result += '        uint32_t cross0, cross1, delta_x, delta_y, shade;\n' if op == 20 else '        uint32_t opcode;\n'
            begin = text.index('    first_x =')
            if op == 20:
                text = text[:text.index('    third_index = polygon[3];', begin)] + text[text.index('    second_x = second->x;', begin):]
        # Publication uses the Linux bucket vector after the native depth clamp.
        body = text[begin:text.index('    buckets =', begin)]
        skip = ('cursor =', 'packet =', 'polygon =', 'object =', 'material =', 'camera =',
                'mips =', 'texture =', 'next_cursor =', 'cursor[2]', '*(volatile uint32_t *)',
                '(uint32_t)(uintptr_t)packet +', 'projection_y =')
        body = '\n'.join('    ' + line.rstrip() for line in body.splitlines()
                         if line.strip() and not line.strip().startswith(skip))
        body = body.replace('goto consume_polygon;', 'return 0;')
        body = scene_coordinates(body)
        body = body.replace('polygon[0]', 'header')
        for i in range(7):
            body = body.replace(f'polygon[{i + (2 if sprite else 4)}]', f'payload_words[{i}]')
        body = body.replace('(uint32_t)(uintptr_t)g_lisaActiveShadeTable', 'view->active_shade')
        body = body.replace('(uint32_t)(uintptr_t)g_pLisaShadeTable', 'view->shade')
        body = body.replace('projection_y', 'view->projection_y').replace('(int64_t)', '(long long)')
        if sprite:
            # The live x87 keeps the billboard extents and depth product
            # through conversion. Rounding up can change the sort bucket.
            body = body.replace('(double)billboardSize', '(rd_ext80_t)billboardSize')
        for offset in (20, 52):
            body = body.replace(f'(int32_t *)((uint8_t *)packet + {offset}u)', f'{offset}u')
        body = body.replace('(void *)(uintptr_t)shade', 'shade').replace('(uint8_t *)(uintptr_t)texture', 'texture')
        assert 'uintptr_t' not in body and 'polygon[' not in body, (name, [l for l in body.splitlines() if 'uintptr_t' in l or 'polygon[' in l])
        result += body + f"""
        *bucket = (int32_t){depth};
        memcpy(output, packet, sizeof(storage));
        return sizeof(storage);
    }}
"""
    return result + '    }\n    return 0;\n}\n'



def opaque(source):
    start = source.index('void Lisa_SelectScenePolygonHandlers(void)\n{')
    select = source[source.index('    volatile uint32_t depth', start):source.index('\n}', start)]
    # Encode the two selected callbacks as capabilities for the shared kernel.
    mapping = {
        'camera->depth_bias': 'bias', 'camera->render_pass_options[8]': 'batch',
        'camera->depth_command_count': 'out.primary_count',
        'camera->secondary_command_count': 'out.secondary_count',
        'g_lisaSceneDepthQuarter': 'out.quarter', 'g_lisaSceneDepthRemainder': 'out.remainder',
        'g_lisaTextureExpansionMode': 'expansion_mode', 'g_lisaSceneResetState': 'state',
        'dispatch[17]': 'out.normal', 'dispatch[21]': 'out.extended',
        'Lisa_EmitDefaultTexturedBatch': '0',
        'Lisa_EmitMipTexturedBatch': 'RD_MIP',
        'Lisa_EmitAdaptiveTexturedBatch': 'RD_MIP | RD_ADAPTIVE',
        'Lisa_EmitTexturedPolygonBatch': 'RD_PERSPECTIVE | mip',
        'Lisa_EmitAdaptivePerspectiveBatch': 'RD_MIP | RD_ADAPTIVE | RD_PERSPECTIVE',
        'Lisa_EmitDefaultExtendedTexturedBatch': 'RD_EXTENDED | mip | (batch ? RD_PERSPECTIVE : 0)',
        'Lisa_EmitAdaptiveExtendedPerspectiveBatch': 'RD_EXTENDED | RD_MIP | RD_ADAPTIVE | RD_PERSPECTIVE',
    }
    for name, replacement in mapping.items():
        select = select.replace(name, replacement)
    assert 'Lisa_Emit' not in select
    macros = '\n'.join(line for line in source.splitlines() if line.startswith('#define LISA_SCENE_')
                       and line.split('(')[0].split('_')[-1] in ('ADD', 'SUB', 'MUL', 'MIN', 'MAX', 'MAGNITUDE'))
    # Resolve vertex indices and sheet pointers in the caller. Use the shared
    # winding, area thresholds and binary32 blend from the adaptive handler.
    start = source.index('void Lisa_EmitAdaptivePerspectiveBatch(void)\n{')
    kernel = source[start:source.index('\n}', start)]
    def part(begin, end):
        i = kernel.index(begin)
        return kernel[i:kernel.index(end, i)]

    clip = part('        if (full_bounds)', '        cursor =')
    clip = scene_coordinates('\n'.join(line for line in clip.splitlines()
        if 'g_lisaAdaptivePerspective' not in line and 'full_bounds =' not in line
        and 'restores the fast path' not in line and 'if (pair_bound <' not in line
        and 'retail min path' not in line))
    clip = clip.replace('if (full_bounds) {', '{').replace('goto advance_polygon;', 'return 0;')
    mip = part('        if (reset == 1)', '        /* The bucket bias')
    mip = '\n'.join(line for line in mip.splitlines() if 'g_lisaAdaptivePerspective' not in line)
    mip = mip.replace('reset == 1', 'flags & RD_MIP').replace('polygon->uv', 'uv')
    eligible = part('        use_perspective =', '        if (use_perspective)')
    blend = part('            if (g_lisaAdaptivePerspectiveDepth <= 480)', '            x0 = vertices[first];')
    blend = blend.replace('g_lisaAdaptivePerspectiveDepthBlend', 'factor').replace('g_lisaAdaptivePerspectiveDepth', 'depth')
    blend = blend.replace('g_lisaAdaptivePerspectiveMeanDepth', 'average').replace('perspective->', 'out->')
    blend = blend.replace('depth = depth;', '')
    blend = blend.replace('g_lisaAdaptivePerspectiveThirdDepth = z2;', '')
    return macros + """
RdHandlers rd_select_handlers(int32_t bias, int32_t expansion_mode, int32_t batch, int32_t state)
{
    RdHandlers out;
    uint32_t mip = state == 1 ? RD_MIP : 0;
""" + select + """
    return out;
}

int rd_opaque(const RdSceneView *view, uint32_t flags, int16_t material,
              const int32_t vertices[9], const int32_t uv[6], uint32_t offset,
              int expanded, RdOpaque *out)
{
    const int first = 0, second = 3, third = 6;
    int32_t x0, y0, z0, x1, y1, z1, x2, y2, z2, edge, pair_bound, area, mask, sum;
    int32_t sx0, sy0, sx1, sy1, sx2, sy2, u0, v0, u1, v1, u2, v2;
    int32_t screen_area, uv_area, mip_index = (flags & RD_MIP) ? -4 : -5;
    int32_t mean, average, steps, scaled, use_perspective;
    float factor;
""" + clip + mip + """
    int32_t depth = sum >> 4;
    out->mip = mip_index + 5;
    if (!(flags & RD_ADAPTIVE) && out->mip > 2) out->mip = 2;
""" + eligible + """
    use_perspective = use_perspective && (flags & RD_PERSPECTIVE);
    if (use_perspective) {
""" + blend + """
    } else {
        out->z0 = z0;
        out->z1 = z1;
        out->z2 = z2;
    }
    out->opcode = use_perspective ? 20 : 17;
    out->slot = -1;
    out->offset = offset;
    memcpy(out->uv, uv, sizeof(out->uv));
    if ((flags & RD_ADAPTIVE) && expanded && !out->mip) {
        int32_t column = uv[0] >> 14, row = uv[1] >> 14;
        if ((uint32_t)column >= 4 || (uint32_t)row >= 4) return -1;
        out->slot = column * 4;
        out->offset = (offset + ((uint32_t)row << 14)) << 2;
        if (use_perspective) {
            for (int i = 0; i < 6; ++i) out->uv[i] = (uv[i] & 0x3fff) << 2;
        } else out->opcode = 22;
    }
    if (flags & RD_EXTENDED) depth -= 80;
    if (material >= 100) depth -= material == 210 ? 84 : 92;
    out->bucket = depth < 0 ? 0 : depth > 5999 ? 5999 : depth;
    return 1;
}
"""


def frontend(source, header, race):
    def body(name):
        start = race.index('{', race.index('@original ' + name + ' ('))
        return race[start+1:race.index('\n}', start)]

    # The Windows list contains pointers. Read each opcode from the live
    # indexed or contiguous Linux list and pass the selected renderer back.
    start = source.index('    for (;;) {', source.index('int32_t Lisa_ExecuteRasterCommands('))
    loop = source[start:source.index('\n}', start)]
    loop = loop[:loop.index('        const void *command')] + '''        const uint32_t *command = context->next(context->user);
''' + loop[loop.index('        if (command == NULL)'):]
    start = loop.index('            {', loop.index('case 0:'))
    loop = loop[:start] + '            Lisa_ClearRasterCommand(&cursor);\n' + loop[loop.index('            break;', start):]
    handlers = {'ClearRasterCommand': 'CLEAR', 'DrawRasterPoint': 'POINT', 'DrawRasterLookupPoint': 'POINT',
                'DrawRasterTransformedQuad': 'AFFINE', 'DrawRasterFlatLine': 'LINE', 'DrawRasterShadedLine': 'LINE',
                'DrawRasterLookupLine': 'LINE', 'DrawRasterFlatTriangle': 'TRIANGLE',
                'DrawRasterShadedTriangle': 'TRIANGLE', 'DrawRasterLookupTriangle': 'TRIANGLE',
                'DrawRasterTexturedTriangle': 'AFFINE', 'DrawRasterCompositedTriangle': 'AFFINE',
                'DrawRasterPerspectiveTriangle': 'PERSPECTIVE_TRIANGLE', 'DrawRasterWrappedUvTriangle': 'AFFINE'}
    loop = re.sub(r'Lisa_(\w+)\([^;]+;', lambda m: 'if (!context->draw(context->user, RD_' + handlers[m[1]] + ')) return -1;', loop)
    code = 'static int32_t Lisa_ExecuteRasterCommands(const RdRasterQueue *context) {\n' + loop + '\n}\n'
    code += 'int32_t rd_race_execute(const RdRasterQueue *context) {' + body('Race_ExecuteRasterCommands') + '\n}\n'

    # Preserve untouched words, including the previous line shade at +32.
    # A one-element index list supplies the packet and implicit terminator.
    code += '#include <string.h>\n'
    a = header.index('typedef struct LisaRasterClearCommand {')
    code += header[a:header.index('} LisaRasterClearCommand;', a)] + '} LisaRasterClearCommand;\n'
    code += '''typedef struct { LisaRasterFlatLineCommand line; uint32_t trailing_word; } RaceImmediateLinePacket;
_Static_assert(sizeof(RaceImmediateLinePacket) == 40, "line storage");
_Static_assert(sizeof(LisaRasterPointCommand) == 24, "point storage");
_Static_assert(sizeof(LisaRasterClearCommand) == 12, "clear storage");
'''
    for name, packet_type, signature in (
            ('Race_SceneReset', 'LisaRasterClearCommand', 'rd_scene_reset(uint32_t packet[10])'),
            ('Race_DrawImmediatePoint', 'LisaRasterPointCommand', 'rd_immediate_point(uint32_t packet[10], int32_t x, int32_t y, uint32_t color)'),
            ('Race_DrawImmediateFlatLine', 'RaceImmediateLinePacket', 'rd_immediate_line(uint32_t packet[10], int32_t x1, int32_t y1, int32_t x2, int32_t y2, uint32_t color)')):
        stores = body(name)
        prefix = '((volatile ' + packet_type + ' *)g_lisaRasterPacketStorage)->'
        stores = stores[stores.index(prefix):stores.index('    (void)Race_ExecuteRasterCommands')]
        stores = stores.replace(prefix, 'data.').replace(' = list_word;', ' = 0;')
        code += 'void ' + signature + ' {\n    ' + packet_type + ' data;\n    memcpy(&data, packet, sizeof(data));\n    '
        code += stores + '    memcpy(packet, &data, sizeof(data));\n}\n'

    mirror = body('Race_MirrorViewportH')
    code += '''void rd_mirror_view(uint8_t *g_gameSurfaceBuffer, int32_t g_gameWidth,
                    int32_t left_edge, int32_t top_edge, int32_t right_edge, int32_t bottom_edge) {
    struct Bounds { int32_t left, top, right, bottom; } bounds = {left_edge, top_edge, right_edge, bottom_edge};
    const volatile struct Bounds *player = &bounds;
''' + mirror[mirror.index('    const volatile int32_t *width'):] + '\n}\n'
    return code


if __name__ == '__main__':
    path = Path(sys.argv[1])
    source = path.read_text()
    header = (path.parents[1] / 'include/lisa3d.h').read_text()
    Path(sys.argv[2]).write_text('#include <rd/core/gfx/lisa/lisa_packets.h>\n' +
                                 quad(source, header) + points(source, header) + lines(source, header) + emitters(source) + scene(source) + opaque(source) + tables(source) + clear(source, header) + triangles(source, header) + frontend(source, header, path.with_name('race.c').read_text()))
