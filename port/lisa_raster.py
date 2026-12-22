"""Adapt Lisa raster packets to caller-owned surfaces and triangle storage."""
from pathlib import Path
import sys

FUNCTIONS = ('Lisa_DrawRasterTransformedQuad', 'Lisa_DrawRasterPoint', 'Lisa_DrawRasterLookupPoint')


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


if __name__ == '__main__':
    path = Path(sys.argv[1])
    source = path.read_text()
    header = (path.parents[1] / 'include/lisa3d.h').read_text()
    Path(sys.argv[2]).write_text('#include <rd/core/gfx/lisa/lisa_packets.h>\n' +
                                 quad(source, header) + points(source, header))
