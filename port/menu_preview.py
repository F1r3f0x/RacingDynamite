"""Reuse the menu clocks, controller input, input delay and car preview passes from menu.c."""
from pathlib import Path
import re
import struct
import sys


def generate(source):
    text = source.read_text()
    def clock(name):
        start = text.index(f'double {name}(void) {{')
        return text[text.index('\n', start):text.index('\n}', start)]

    flag = text.index('uint8_t Menu_ConsumeControlFlag(')
    consume = text[text.index('{', flag):text.index('\n}', flag)+2]
    table = text.index('volatile uint8_t g_menuScanText[84] =')
    characters = text[table:text.index('};', table) + 2].replace('volatile', 'static const')
    edit = text.index('                character = g_menuScanText[scan];')
    editor = text[edit:text.index('            } else if (MODE == 3)', edit)]
    editor = editor.replace('EDITOR(editor)->maximum_length', '4')
    editor = editor.replace('STATE.editor_length', 'length')
    save = text.index('void Menu_SaveVehiclePreviewState(void)')
    save = text[text.index('    volatile uint32_t page,', save):text.index('\n}', save)]
    save = save.replace('state->page_history', 'pages').replace('g_menuSelectionHistory.items', 'selections')
    for field in ('current_page', 'depth', 'selected_item'):
        save = save.replace('state->' + field, 'live_' + field)
    update = text.index('int32_t Menu_UpdateVehiclePreview(void)')
    step = text.index('    next_delta = Menu_ReadVehiclePreviewDeltaTime();', update)
    loop = text[step:text.index('    if (g_menuPageRuntime.exit_flag)', step)]
    # Publish the full double directly instead of writing two x86 words.
    loop = (loop[:loop.index('                /* The original full step')] +
            '                g_menuVehiclePreviewStepFraction = 1.0;\n' +
            loop[loop.index('            }\n            distance ='):])
    loop = loop.replace('g_menuPageRuntime.delta_time', 'delta')
    loop = loop.replace('g_menuPageRuntime.step_index', 'steps->step_index')
    loop = loop.replace('g_menuVehiclePreviewStepFraction', 'steps->fraction')
    sticks = text.index('            for (j = 0; j < 2; ++j) {', text.index('int32_t Menu_Tick(void)'))
    buttons = text[sticks:text.index('            Input_PollNative();', sticks)]
    factors = text.index('typedef struct MenuFrameRotationFactors {')
    end = text.index('/*', factors)
    macros = text.index('#define FRAME_FTOL', end)
    body = text.index('            count = moving > 0 ? 4 : 3;', macros)
    finish = text.rindex('        }', body, text.index('#undef FRAME_ROTATE', body))
    # Resolve the Windows framebuffer displacement without manufacturing
    # pointers outside the Linux surface. Placement lookup is done at load.
    coefficients = text.index('const double g_menuCarCameraCoefficients[3] =')
    constants = text[coefficients:text.index(';', coefficients)+1]
    model = text.index('int32_t Menu_DrawCarModel(int32_t car_id')
    # The scene creates eleven descriptors in PLC order. DrawCarModel
    # searches those same placements by ID, falling back to slot zero.
    search = text[text.index('    for (index = 0; index < 11;', model):text.index('    model_offset =', model)]
    search = search[:search.index('        placement =')] + search[search.index('        if (placement->model_id'):]
    search = search.replace('placement->model_id', 'ids[index]')
    scene = text.split('void Menu_InitSceneResources(void)', 1)[1].split('\n}', 1)[0]
    setup = []
    for field, high in re.findall(r'camera->(position\[.\]|zoom)\.words.high = (0x[0-9a-f]+);', scene):
        value, = struct.unpack('<d', struct.pack('<II', 0, int(high, 16)))
        setup.append(f'    out->{field} = {value};')
    assert len(setup) == 4
    for field in ('target_position[0]', 'target_position[1]', 'target_position[2]', 'target_roll', 'screen_center_x'):
        expr = scene.split('g_menuCameraObject)->' + field + ' = ', 1)[1].split(';', 1)[0]
        setup.append('    out->' + field.replace('target_position', 'target').replace('target_roll', 'roll')
                     + ' = ' + expr + ';')
    cars = scene[scene.index('    for (i = 0; i < 11;'):scene.index('        placement =')]
    for i, field in enumerate(('position_x', 'position_y', 'position_z', 'parameter_x', 'parameter_y', 'parameter_z')):
        cars = cars.replace('((volatile LisaObjectDescriptor *)g_menuModelObjects)[i].' + field,
                            f'out->cars[i][{i}]')
    setup = '\n'.join(setup)
    offset = text[text.index('    row_offset =', model):text.index('    frame_address =', model)]
    pose = text[text.index('    negative_y_scale =', model):text.index('    Lisa_UpdateObjectSpatialGrid(descriptor);', model)]
    pose = '\n'.join(line for line in pose.splitlines() if not line.strip().startswith(
        ('g_menuRasterContext.', 'camera =', 'descriptor =', '((uintptr_t)g_menuModelObjects')))
    pose = pose.replace('camera->position[1]', '*camera_y_out').replace('camera->position[2]', '*camera_z_out')
    pose = pose.replace('descriptor->parameter_y', '*angle')
    return f"""#include <rd/core/gfx/menu_preview.h>
#include <rd/core/math/x87_trig.h>
#include <rd/core/input/menu_joystick.h>
#include <stddef.h>
#include <math.h>
typedef union {{
    double value;
    struct {{ uint32_t low, high; }} words;
}} MenuStoredDouble;

void rd_preview_setup(RdPreviewSetup *out, int32_t width) {{
    int i;
{setup}
{cars}    }}
}}

int32_t rd_preview_slot(const int32_t ids[11], int32_t car_id) {{
    int32_t index;
{search}    return index;
}}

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

uint8_t rd_menu_consume_flag(uint8_t *g_menuSettingsControl, int16_t offset)
{consume}

{characters}
#define BYTE(address) (*(uint8_t *)(address))
void rd_edit_player_name(char name[15], uint32_t scan)
{{
    if (scan >= 84) return;
    int32_t length = 0, limit, maximum_length;
    uint8_t character;
    char *text = name, *destination;
    while (length < 14 && name[length]) ++length;
{editor}
}}
#undef BYTE

void rd_preview_save(RdPreviewSnapshot *state, const int32_t pages[16], const int32_t selections[16],
                     uint32_t live_current_page, uint32_t g_menuVehiclePrevIndex, uint32_t live_depth,
                     uint32_t live_selected_item, uint32_t g_menuVehiclePrevSelection,
                     uint16_t g_menuVehiclePreviewMode)
{{
{save}
}}

#define Menu_ReadVehiclePreviewDeltaTime() delta
#define g_viewDistance (*remaining)
#define Menu_ProcessControls() do {{ if (poll) poll(context); }} while (0)
void rd_preview_controls(double delta, int32_t *remaining, RdPreviewSteps *steps, RdPreviewPoll poll, void *context)
{{
    int32_t integral, step, distance;
    double next_delta;
{loop}
}}
#undef Menu_ReadVehiclePreviewDeltaTime
#undef Menu_ProcessControls
#undef g_viewDistance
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
static {constants}
uint32_t rd_preview_pose(const RdPreviewCar *pass, int32_t *angle, double *camera_y_out, double *camera_z_out) {{
    const int32_t width = 320, height = 200, center_y = pass->y, center_x = pass->x;
    const double distance = pass->distance;
    const int32_t rotation_delta = pass->rotation;
    uint32_t row_offset;
    int32_t area, rotation, camera_y, camera_z;
    volatile double negative_y_scale, negative_z_scale, negative_bias, y_scale, z_scale, z_bias;
    double z_value;
{offset}
{pose}
    return row_offset + (uint32_t)center_x;
}}

#define Menu_DrawCarModel(...) out[used++] = (RdPreviewCar){{__VA_ARGS__}}
int rd_preview_cars(RdPreviewCar out[4], const int32_t *g_carIndexMap, int32_t g_menuAvailableCarCount,
                    int32_t selected_car, int32_t moving, int32_t direction, double g_menuDeltaTime)
{{
    int32_t count, index, wrapped, limit, car_indices[4], rotation, model, center, used = 0;
    int32_t g_menuCarSelectAnimTimer = moving;
    volatile double distance;
    rd_ext80_t phase, wave, rotation_value;
#line {text.count(chr(10), 0, body) + 1} "decomp/src/menu.c"
{text[body:finish]}
    return used;
}}
"""


if __name__ == '__main__':
    import re as _re
    emitted = generate(Path(sys.argv[1]))
    emitted = emitted.replace('(long double)', '(rd_ext80_t)').replace('long double', 'rd_ext80_t')
    emitted = _re.sub(r'\b(\d+\.\d+)L\b', r'RD_EXT80(\1)', emitted)
    Path(sys.argv[2]).write_text(emitted)
