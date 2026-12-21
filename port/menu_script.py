"""Extract PFM expansion and PSQ cursor logic for the native menu renderer."""
from pathlib import Path
import re
import sys

FUNCTIONS = ('Menu_UpdateModelBufferSizeA', 'Menu_UpdateModelBufferSizeB',
             'Menu_ParseModelChunkSingleTable', 'Menu_ParseModelChunkDualTable',
             'Menu_BuildScriptFrameCommands', 'Menu_RenderScriptPlayerFrame')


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
    # LisaRasterCommand replaces the different x86 packet layouts.
    stride = build[build.index('switch (opcode)'):build.index('        while (count != 0)')]
    stride = re.sub(r'source_size = (\d+); packet_size = \d+; break;', r'return \1;', stride)
    stride = stride.replace('source += count * 7u; continue;', 'return 7;')

    player = body('void Menu_RenderScriptPlayerFrame(')
    cursor = player[player.index('    next_offset ='):player.index('    commands =')]
    cursor = cursor[:cursor.index('    row =')] + cursor[cursor.index('    frame +='):]
    cursor = cursor.replace('sequence->first_frame', 'first').replace('sequence->frame_count', 'length')
    cursor = cursor.replace('g_menuScriptTableByteSize / 12', 'sequences')
    cursor = cursor.replace('g_menuScriptSeqIndex', '(*index)').replace('g_menuScriptFrameOffset', '(*offset)')
    return f'''#include <rd/core/gfx/menu_script.h>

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
uint32_t rd_script_stride(uint8_t opcode) {{
    {stride}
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
