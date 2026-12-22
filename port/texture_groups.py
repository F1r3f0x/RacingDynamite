"""Adapt the track texture group routines to validated MSH byte offsets."""
from pathlib import Path
import re
import sys
from textwrap import dedent, indent

FUNCTIONS = ('Menu_CountGroupItems', 'Menu_TestPointInBounds', 'Menu_TestTriangleInBounds',
             'Menu_CountMatchingTriangles', 'Menu_CollectMatchingTriangles',
             'Menu_AddItemGroup', 'Menu_UpdateItemGroups')


def generate(source):
    def function(name):
        start = re.search(r'^(?:static __inline )?(?:int32_t|int|void) ' + name + r'\(', source, re.M).start()
        return source[start:source.index('\n}', start) + 2]

    def section(text, begin, end):
        i = text.index(begin)
        return text[i:text.index(end, i)]

    count = function('Menu_CountGroupItems')
    count = count[count.index('    for (count ='):]
    count = count.replace('if (!Menu_IsGroupPolygon(record))', '''if (record >= size) return -1;
        if (!Menu_IsGroupPolygon(mesh + record))''')
    count = count.replace('record +=', 'if (size - record < 44u) return -1;\n        record +=')
    tag = function('Menu_IsGroupPolygon').replace('uint32_t record', 'const uint8_t *record')
    tag = tag.replace('*(const volatile uint32_t *)record', '*record')
    point = function('Menu_TestPointInBounds')
    triangle = function('Menu_TestTriangleInBounds')
    triangle = triangle.replace('const int32_t *poly', 'const uint8_t *triangle')
    triangle = triangle.replace('    const volatile int32_t *triangle = poly;', '')
    triangle = re.sub(r'triangle\[(.*?)\]', r'(int32_t)word(triangle, \1)', triangle)

    def scan(name):
        # The caller validates and truncates the run at the first other opcode.
        start = source.index('    for (i = 0; i < total;', source.index(name))
        loop = source[start:source.index('\n    return ', start)]
        loop = loop.replace('        if (!Menu_IsGroupPolygon(record))\n            break;\n', '')
        loop = loop.replace('(const int32_t *)record', 'mesh + record')
        loop = loop.replace('sizeof(int32_t *)', 'sizeof(uint32_t)')
        return loop.replace('*(volatile uint32_t *)output = record;\n            output += sizeof(uint32_t);',
                            'out[bytes / 4u] = record;\n            bytes += sizeof(uint32_t);')

    add = function('Menu_AddItemGroup')
    cells = section(add, '        component = poly[4]', '        group = Menu_GroupByTable();')
    cells = re.sub(r'poly\[(\d+)\]', r'word(mesh + record, \1)', cells)
    cells = re.sub(r'\(\(volatile uint32_t \*\)Menu_GroupBy\w+\(\)->(coords|layers)\)', r'\1', cells)
    duplicate = section(add, '                int32_t layer = layers[i];', '            if (duplicate)')
    duplicate = duplicate.replace('                        const volatile int32_t *coords = group->coords;', '')
    duplicate = duplicate.removesuffix('            }\n')
    duplicate = indent(dedent(duplicate), '    ').replace('int32_t ', 'uint32_t ')

    update = function('Menu_UpdateItemGroups')
    step = section(update, '            previous =', '            ++j;')
    step = re.sub(r'^ +(?:layers|coords|list) = .*?;\n', '', step, flags=re.M)
    step = step.replace('group->prev_index', '*prev').replace('group->current_index', '*next')
    # Avoid negative array subscripts if a long session crosses INT32_MAX.
    step = step.replace('(int32_t)((uint32_t)', '((uint32_t)')
    step = step.replace('volatile uint32_t *poly = *list;', 'uint8_t *poly = mesh + *list;')
    step = step.replace('while (*list) {', 'while (*list) {\n                if (*list > size || size - *list < 44u) return;')
    step = re.sub(r'poly\[(.*?)\] \+= (.*?);', r'add_word(poly, \1, \2);', step)
    step = indent(dedent(step), '        ')
    return f'''#include <rd/core/race/texture_groups.h>
#include <string.h>

static uint32_t word(const uint8_t *poly, uint32_t index)
{{
    uint32_t result;
    memcpy(&result, poly + index * 4u, 4);
    return result;
}}

static void add_word(uint8_t *poly, uint32_t index, uint32_t delta)
{{
    uint32_t result = word(poly, index) + delta;
    memcpy(poly + index * 4u, &result, 4);
}}

{tag}

int32_t rd_group_count(const uint8_t *mesh, uint32_t size, uint32_t first, int32_t total)
{{
    uint32_t record = first;
    int32_t count;
{count}

static {point}

static {triangle}

void rd_group_cells(const uint8_t *mesh, RdPolygonRun marker, uint32_t *coords, uint32_t *layers)
{{
    uint32_t component, record = marker.first;
    for (uint32_t i = 0; i < marker.count; ++i, record += 44u) {{
{cells}    }}
}}

int rd_group_duplicate(const uint32_t *coords, const uint32_t *layers, int32_t i)
{{
    int duplicate = 0;
    int32_t j;
{duplicate}
    return duplicate;
}}

uint32_t rd_group_matches(const uint8_t *mesh, RdPolygonRun run, const uint32_t xy[2],
                          int32_t target_layer, uint32_t *out)
{{
    int32_t x_min = (int32_t)xy[0], y_min = (int32_t)xy[1];
    int32_t x_max = (int32_t)(xy[0] + 0x4000u), y_max = (int32_t)(xy[1] + 0x4000u);
    uint32_t bytes = 0, record = run.first, total = run.count, i;
    if (out) {{
{indent(scan('Menu_CollectMatchingTriangles(const int32_t **out_ptrs'), '    ')}
    }} else {{
{indent(scan('Menu_CountMatchingTriangles(int32_t count'), '    ')}
    }}
    return bytes / 4u;
}}

void rd_group_update(uint8_t *mesh, uint32_t size, int32_t count, const uint32_t *coords,
                     const uint32_t *layers, const uint32_t *list, uint32_t *prev, uint32_t *next)
{{
    for (int32_t j = 0; j < count; ++j) {{
        int32_t previous, current;
        uint32_t old_layer, new_layer, old_x, new_x, old_y, new_y, dx, dy;
{step}
        ++list;
    }}
    *prev = *next;
    ++*next;
}}
'''


if __name__ == '__main__':
    Path(sys.argv[2]).write_text(generate(Path(sys.argv[1]).read_text()))
