"""Extract PFM expansion and PSQ cursor logic for the native menu renderer."""
from pathlib import Path
import re
import sys

FUNCTIONS = ('Menu_UpdateModelBufferSizeA', 'Menu_UpdateModelBufferSizeB',
             'Menu_ParseModelChunkSingleTable', 'Menu_ParseModelChunkDualTable',
             'Menu_BuildScriptFrameCommands', 'Menu_RenderScriptPlayerFrame',
             'Menu_LoadShadeTables', 'Menu_LoadTexturePages')


def generate(source):
    text = source.read_text()

    def body(signature):
        start = text.index('{', text.index(signature))
        return text[start:text.index('\n}', start) + 2]

    def peak(letter):
        code = body('void Menu_UpdateModelBufferSize' + letter + '(')
        code = code.replace('*(const uint32_t *)((const uint8_t *)chunk + 4)', 'length')
        return code.replace('g_menuModelBufferSize' + letter, '(*peak)')

    def records(kind, tag):
        code = body('int32_t Menu_ParseModelChunk' + kind + 'Table(')
        loop = code[code.index('    for (; count'):code.index('    return 0;')]
        # PFM headers and fields can start at odd byte addresses.
        loop = loop.replace('src += 8', 'src += 16')
        loop = loop.replace('*(const volatile uint32_t *)(src + 6)',
                            'le16(src + 12) | ((uint32_t)le16(src + 14) << 16)')
        loop = re.sub(r'src\[(\w+)\]', r'le16(src + 2 * \1)', loop)
        loop = loop.replace('g_menuModelChunkLi' + tag + 'Table', 'out')
        for table, key in [('lookup_table', 'index'), ('table_a', 'value'), ('table_b', 'value')]:
            loop = loop.replace(f'((const volatile uint32_t *){table})[{key}]', key)
        return loop

    build = body('int32_t Menu_BuildScriptFrameCommands(')
    points = build[build.index('    if ((int32_t)remaining'):build.index('    list =')]
    points = points.replace('*(const volatile int16_t *)(uintptr_t)coordinates',
                            '(int16_t)le16(coordinates)')
    points = points.replace('*(volatile uint32_t *)(uintptr_t)point_output', '*out++')
    points = points.replace('            point_output += 4u;', '')
    # Keep the group strides and each opcode's field reads, replacing x86
    # packet addresses with indices into the two expanded record tables.
    stride = build[build.index('switch (opcode)'):build.index('        while (count != 0)')]
    stride = re.sub(r'source_size = (\d+); packet_size = \d+; break;', r'return \1;', stride)
    stride = stride.replace('source += count * 7u; continue;', 'return 7;')
    packet = build[build.index('            if (opcode == 7)'):build.index('            source += source_size;')]
    packet = re.sub(r' +(?:quad|quad_table|point_table|line|flat|lookup|textured|composited) = .*?;\n', '', packet)
    packet = re.sub(r' +/\* Capture the live table .*?\*/\n', '', packet)
    packet = re.sub(r'\*\(const volatile (?:u?int16_t) \*\)\(uintptr_t\)(source|\(source \+ [^)]*\))',
                    r'le16(\1)', packet)
    packet = re.sub(r'\*\(const volatile uint8_t \*\)\(uintptr_t\)\(source \+ (\du)\)', r'source[\1]', packet)
    packet = packet.replace('(uint32_t)(int32_t)le16', '(uint32_t)(int32_t)(int16_t)le16')
    packet = re.sub(r'point = .*?;', 'if (index >= pairs) return 0;', packet)
    packet = re.sub(r'quad->command.source = .*?;\n +quad->command.matrix = .*?;', 'out.record = index;', packet)
    packet = packet.replace('quad->matrix.u_axis_x16_16', 'out.width').replace('quad->matrix.v_axis_y16_16', 'out.height')
    packet = re.sub(r' +quad->matrix.\w+ = 0;\n', '', packet)
    packet = packet.replace('quad->command.translate_x8_8', 'out.xy[0]')
    packet = packet.replace('MENU_SCRIPT_READ_POINT(quad->command.translate_y8_8, y8_8);', 'out.xy[1] = points[2*index+1];')
    packet = re.sub(r'\w+->\w+\[vertex\]\.x8_8', 'out.xy[vertex*2]', packet)
    packet = re.sub(r'MENU_SCRIPT_READ_POINT\(.*?\);', 'out.xy[vertex*2+1] = points[2*index+1];', packet)
    packet = packet.replace('point->x8_8', 'points[2*index]')
    packet = re.sub(r'\w+->color_index_word', 'out.color', packet)
    packet = re.sub(r'\w+->shading_word', 'out.shading', packet)
    packet = re.sub(r'value = \*\(const volatile uint32_t .*?lookup->lookup_word = value;',
                    'out.lookup = index;', packet, flags=re.S)
    packet = re.sub(r'offset = index \* 28u;.*?textured->texture_page = texture_record->texture_page;',
                    'out.record = index;', packet, flags=re.S)
    packet = re.sub(r'composited->lookup_page = .*?;', 'out.lookup = index;', packet, flags=re.S)
    assert 'uintptr_t' not in packet and '->' not in packet and packet.count('index >= pairs') == 4

    blend = body('int32_t Menu_LoadShadeTables(')
    blend = blend[blend.index('    for (i ='):blend.index('    g_menuShadeLookupPages[2]')]
    pages = body('int32_t Menu_LoadTexturePages(')
    pages = pages[pages.index('        if (size <= 0)'):pages.index('        File_ReadAt')].replace('return -1;', 'return 0;')
    player = body('void Menu_RenderScriptPlayerFrame(')
    cursor = player[player.index('    next_offset ='):player.index('    commands =')]
    cursor = cursor[:cursor.index('    row =')] + cursor[cursor.index('    frame +='):]
    cursor = cursor.replace('sequence->first_frame', 'first').replace('sequence->frame_count', 'length')
    cursor = cursor.replace('g_menuScriptTableByteSize / 12', 'sequences')
    cursor = cursor.replace('g_menuScriptSeqIndex', '(*index)').replace('g_menuScriptFrameOffset', '(*offset)')
    return f'''#include <rd/core/gfx/menu_script.h>
#include <string.h>

void rd_script_blend(uint8_t page[65536]) {{
    uint8_t *ptr = page;
    int32_t i, row;
{blend}
}}
uint32_t rd_script_page_count(int32_t size) {{
{pages}
    return ((uint32_t)size + 0xffffu) >> 16;
}}

static uint16_t le16(const uint8_t *p) {{
    return (uint16_t)(p[0] | (p[1] << 8));
}}
void rd_script_size_a(int32_t *peak, uint32_t length)
{peak('A')}
void rd_script_size_b(int32_t *peak, uint32_t length)
{peak('B')}
void rd_script_triangles(const uint8_t *src, uint32_t count, uint32_t *out) {{
    uint32_t offset = 0;
{records('Single', '02')}
}}
void rd_script_quads(const uint8_t *src, uint32_t count, uint32_t *out) {{
    uint32_t offset = 0;
{records('Dual', '03')}
}}
void rd_script_points(const uint8_t *coordinates, uint32_t remaining, uint32_t *out) {{
    uint32_t value;
{points}
}}
static uint32_t rd_script_stride(uint8_t opcode) {{
    {stride}
}}
int rd_script_build(const uint8_t *source, uint32_t length, const uint32_t *points,
                    uint32_t pairs, void *ctx, int (*emit)(void *, const RdScriptPacket *)) {{
    while (length) {{
        uint32_t opcode = *source++;
        if (opcode == 255) return 1;
        if (length < 2) return 0;
        uint32_t count = *source++;
        uint32_t stride = rd_script_stride(opcode);
        length -= 2;
        if (!stride || count * stride > length) return 0;
        length -= count * stride;
        if (opcode == 13) {{
            source += count * stride;
            continue;
        }}
        for (; count; --count, source += stride) {{
            uint32_t index, vertex, value;
            RdScriptPacket out = {{0}};
            out.opcode = opcode;
{packet}
            if (!emit(ctx, &out)) return 0;
        }}
    }}
    return 0;
}}
uint32_t rd_script_next(int32_t first, int32_t length, int32_t sequences, int32_t *index,
                        int32_t *offset) {{
    uint32_t frame, next_offset, next_sequence;
    int32_t sequence_count;
{cursor}
    return frame;
}}
'''


if __name__ == '__main__':
    Path(sys.argv[2]).write_text(generate(Path(sys.argv[1])))
