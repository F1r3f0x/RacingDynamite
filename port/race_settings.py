"""Adapt Race_SaveSettings to aligned profile fields and per-world random state."""
from pathlib import Path
import re
import sys

FUNCTIONS = ('Race_SaveSettings',)


def generate(source):
    body = source.split('void Race_SaveSettings(void)\n{', 1)[1].split('\n}', 1)[0]
    # Replace unaligned BTZ byte-address arithmetic with typed fields.
    body = body[:body.index('    volatile uint32_t *order')] + body[body.index('    if (g_gameMode'):]
    body = re.sub(r'\*\(volatile uint32_t \*\)\(\(uint32_t\)order \+ \(uint32_t\)(first|second) \* 4u\)',
                  r'order[\1]', body)
    body = body.replace('uint32_t a, b;', 'int32_t a, b;').replace('__int64', 'long long')
    body = body.replace('Random_GetUnitFloat()', 'draw(seed)').replace('g_raceNetworkState[0]', 'network')
    body = body.split('    *(volatile int32_t *)', 1)[0]
    return f"""#include <rd/core/race/race_settings.h>

void rd_save_race_settings(int32_t g_gameMode, int32_t g_NumRacers, int32_t network,
                           int32_t *order, uint32_t *seed, float (*draw)(uint32_t *),
                           int32_t g_raceScreenSizeShadow, int32_t g_gameResolutionMode,
                           int32_t *size, int32_t *mode)
{{{body}    *size = screen;
    *mode = resolution;
}}
"""


if __name__ == '__main__':
    Path(sys.argv[2]).write_text(generate(Path(sys.argv[1]).read_text()))
