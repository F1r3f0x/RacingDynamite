"""Reuse the menu clocks, controller input, input delay and car preview passes from menu.c."""
from pathlib import Path
import sys


def generate(source):
    text = source.read_text()
    def clock(name):
        start = text.index(f'double {name}(void) {{')
        return text[text.index('\n', start):text.index('\n}', start)]

    step = text.index('            distance = g_viewDistance;', text.index('int32_t Menu_UpdateVehiclePreview(void)'))
    gate = text[step:text.index('            /* Capture time', step)]
    sticks = text.index('            for (j = 0; j < 2; ++j) {', text.index('int32_t Menu_Tick(void)'))
    buttons = text[sticks:text.index('            Input_PollNative();', sticks)]
    factors = text.index('typedef struct MenuFrameRotationFactors {')
    end = text.index('/*', factors)
    macros = text.index('#define FRAME_FTOL', end)
    body = text.index('            count = moving > 0 ? 4 : 3;', macros)
    finish = text.rindex('        }', body, text.index('#undef FRAME_ROTATE', body))
    return f"""#include <rd/core/gfx/menu_preview.h>
#include <rd/core/input/menu_joystick.h>
#include <stddef.h>
#include <math.h>
typedef union {{
    double value;
    struct {{ uint32_t low, high; }} words;
}} MenuStoredDouble;

#define g_menuVehiclePreviewTime (*clock)
double rd_preview_delta(int32_t g_nativeLastFrameTime, double *clock)
{{{clock('Menu_GetVehiclePreviewDeltaTime')}
}}

#undef g_menuVehiclePreviewTime

#define g_menuLastTime (*clock)
double rd_menu_delta(int32_t g_nativeLastFrameTime, double *clock)
{{{clock('Menu_GetDeltaTime')}
}}
#undef g_menuLastTime

int rd_preview_step(int32_t *remaining)
{{
    int32_t distance, ready = 0;
#define g_viewDistance (*remaining)
#define Menu_ProcessControls() (ready = 1)
{gate}
#undef Menu_ProcessControls
#undef g_viewDistance
    return ready;
}}
// Menu_InitConfiguration maps pointer slots 4 and 5 to pages 17 and 16.
typedef RdMenuJoystick JoystickDeviceState;
void rd_menu_joysticks(RdMenuJoystick g_joystickDevices[2], RdMenuJoystickLatches *previous,
                       uint32_t page, uint8_t presses[256])
{{
    const uint32_t g_menuItemPointers[6] = {{0, 0, 0, 0, 17, 16}};
    struct {{ uint32_t saved_current_page; uint8_t *settings_control; }}
        g_menuPageRuntime = {{page, presses}};
    int32_t *g_menuJoystickPrevAxisX = previous->axis_x, *g_menuJoystickPrevAxisY = previous->axis_y;
    int32_t *g_menuJoystickPrevButtonA = previous->button_a, *g_menuJoystickPrevButtonB = previous->button_b;
    int j;
#line {text.count(chr(10), 0, sticks) + 1} "decomp/src/menu.c"
{buttons}
}}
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
