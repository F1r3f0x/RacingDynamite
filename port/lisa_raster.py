"""Adapt Lisa raster packets to caller-owned surfaces and triangle storage."""
from pathlib import Path
import sys

EMITTERS = {1: 'Lisa_EmitPointPacket', 2: 'Lisa_EmitShadedPointPacket',
            11: 'Lisa_EmitLinePacket', 12: 'Lisa_EmitZeroTailLinePacket', 13: 'Lisa_EmitPayloadLinePacket'}
FUNCTIONS = (*EMITTERS.values(), 'Lisa_DrawRasterTransformedQuad', 'Lisa_DrawRasterPoint', 'Lisa_DrawRasterLookupPoint',
             'Lisa_DrawRasterFlatLine', 'Lisa_DrawRasterShadedLine', 'Lisa_DrawRasterLookupLine')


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
        code = code.replace(fn, 'static ' + fn + 'const RdLineTarget *target, ')
    code = code.replace('Lisa_DrawAttributeLine(', 'Lisa_DrawAttributeLine(target,')
    code = code.replace('static void Lisa_DrawAttributeLine(target,', 'static void Lisa_DrawAttributeLine(const RdLineTarget *target,')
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
void rd_raster_line(const RdLineTarget *target, uint32_t opcode,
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


if __name__ == '__main__':
    path = Path(sys.argv[1])
    source = path.read_text()
    header = (path.parents[1] / 'include/lisa3d.h').read_text()
    Path(sys.argv[2]).write_text('#include <rd/core/gfx/lisa/lisa_packets.h>\n' +
                                 quad(source, header) + points(source, header) + lines(source, header) + emitters(source))
