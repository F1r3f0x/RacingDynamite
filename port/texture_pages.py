"""Bind Race_LoadTexturePages to per-world page vectors and Linux file operations."""
from pathlib import Path
import re
import sys

FUNCTIONS = ('Race_LoadTexturePages',)


def generate(source):
    body = source.split('void Race_LoadTexturePages(void)', 1)[1].split('#undef TEXTURE_OPEN', 1)[0]
    names = dict(re.findall(r'char (g_race\w+TextureName)\[16\] = "(\w+)";', source))
    slots = {'g_raceDivSpriteTexture': 2, 'g_raceLightTexture': 3, 'g_raceSmokeTexture': 4,
             'g_raceDarkSmokeTexture': 5, 'g_raceBoomTexture': 6, 'g_raceExSmokeTexture': 7}
    rounding = re.search(r'total = (\(bytes \+ .*?);', body)[1]
    result = '''#include <stdint.h>

int rd_texture_pages(void *ctx, const char *track,
                     int (*measure)(void *, const char *, uint32_t *),
                     int (*read_page)(void *, const char *, int, uint32_t, uint32_t))
{
    uint32_t lengths[8], sizes[8], bytes;
'''
    for phase in ('SIZE', 'READ'):
        entries = re.findall(r'TEXTURE_' + phase + r'_GENERAL\((g_race\w+), (g_race\w+), \w+\);', body)
        assert sorted(slots[target] for _, target in entries) == list(range(2, 8))
        paths = [(0, 'track'), (1, '"CARS/CARS.TEX"')]
        paths.extend((slots[target], f'"GENERAL/{names[name]}.TEX"') for name, target in entries)
        for slot, path in paths:
            if phase == 'SIZE':
                result += f'''    if (!measure(ctx, {path}, &bytes)) return 0;
    sizes[{slot}] = {rounding};
    lengths[{slot}] = ''' + ('sizes[0];\n' if slot == 0 else 'bytes;\n')
            else:
                result += f'    if (!read_page(ctx, {path}, {slot}, lengths[{slot}], sizes[{slot}])) return 0;\n'
    return result + '    return 1;\n}\n'


if __name__ == '__main__':
    Path(sys.argv[2]).write_text(generate(Path(sys.argv[1]).read_text()))
