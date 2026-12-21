"""Extract the stationary and moving car passes from Menu_DrawPageFrame."""
from pathlib import Path
import sys


def generate(source):
    text = source.read_text()
    factors = text.index('typedef struct MenuFrameRotationFactors {')
    end = text.index('/*', factors)
    macros = text.index('#define FRAME_FTOL', end)
    body = text.index('            count = moving > 0 ? 4 : 3;', macros)
    finish = text.rindex('        }', body, text.index('#undef FRAME_ROTATE', body))
    return f"""#include <rd/core/gfx/menu_preview.h>
#include <stddef.h>
#include <math.h>
{text[factors:end]}
{text[macros:text.index('    editing =', macros)].replace('int64_t', 'long long')}
#define Menu_DrawCarModel(...) out[used++] = (RdPreviewCar){{__VA_ARGS__}}
int rd_preview_cars(RdPreviewCar out[4], const int32_t *g_carIndexMap, int32_t g_menuAvailableCarCount,
                    int32_t selected_car, int32_t moving, int32_t direction, double g_menuDeltaTime)
{{
    int32_t count, index, wrapped, limit, car_indices[4], rotation, model, center, used = 0;
    int32_t g_menuCarSelectAnimTimer = moving;
    volatile double distance;
    long double phase, wave, rotation_value;
#line {text.count(chr(10), 0, body) + 1} "decomp/src/menu.c"
{text[body:finish]}
    return used;
}}
"""


if __name__ == '__main__':
    Path(sys.argv[2]).write_text(generate(Path(sys.argv[1])))
