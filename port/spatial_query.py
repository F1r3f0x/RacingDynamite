"""Reuse menu.c surface predicates and ranking after checked SRF and mesh decoding."""
from pathlib import Path
import sys
from textwrap import dedent, indent

FUNCTIONS = ('Menu_TestSpatialPositiveDZ', 'Menu_TestSpatialNegativeDZ',
             'Menu_ComputeSpatialTriangleHeight', 'Menu_RaycastSpatialGrid')


def body(src, name):
    start = src.index('{', src.index('@original ' + name + ' ('))
    return src[start+1:src.index('\n}', start)]


def predicate(scan):
    # Each accepted row goes directly to the checked mesh reader on Linux.
    code = scan[scan.index('        int32_t origin ='):scan.index('                    uint32_t offset;')]
    return dedent(code + '                    return 1;\n                }\n            }\n        }')


def generate(src):
    positive, negative, height, ray = [body(src, name) for name in FUNCTIONS]
    quotient = height[height.index('    /* Wrap before dividing'):]
    # Stream candidates in Windows order without building a table of raw pointers.
    score = ray[ray.index('            delta = (uint32_t)height'):ray.index('            pair = scratch->cursor;')]
    priority = ray[ray.index('            /* Kinds 40'):ray.index('                scratch->selected =')]
    priority = priority.replace('best_kind', 'rank->best_kind').replace('best ', 'rank->best ')
    decision = (score + priority).replace('scratch->score', 'current')
    return f"""#include <rd/core/race/spatial_query.h>

int rd_spatial_contains(const RdSpatialSpan *node, int positive, int32_t x, int32_t z)
{{
    if (positive) {{
{indent(predicate(positive), '        ')}
    }} else {{
{indent(predicate(negative), '        ')}
    }}
    return 0;
}}

int32_t rd_spatial_height(int32_t translation, int32_t a, int32_t b, int32_t c)
{{
    uint32_t sum = (uint32_t)a + b + c;
{quotient}
}}

int rd_spatial_choose(RdSpatialRank *rank, int32_t kind, int32_t height, int32_t y)
{{
    uint32_t delta;
    int32_t score, current;
    int choose;
{indent(dedent(decision), '    ')}    }}
    return choose;
}}
"""


if __name__ == '__main__':
    Path(sys.argv[2]).write_text(generate(Path(sys.argv[1]).read_text()))
