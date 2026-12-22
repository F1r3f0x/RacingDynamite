"""Use the track projection, fills and final split divider from Race_RenderViewportFrame."""
from pathlib import Path
import sys
import re


FUNCTIONS = ('Race_InitVehicleConfigs', 'Race_UpdateIntroCamera', 'Race_RenderViewportFrame')


def setup(race):
    # Keep the original packed stores private to C. The engine owns the
    # checked roster, so no game memory pool or 32-bit pointers are needed.
    a = race.index('typedef union RaceConfigDouble')
    types = race[a:race.index('typedef struct RaceConfigRacerView', a)]
    a = race.index('typedef struct VehicleConfigNumericView')
    numbers = race[a:race.index('#define RACE_CONFIG(i)', a)]
    a = race.index('    for (i = 0;', race.index('void Race_InitVehicleConfigs(void)'))
    stores = race[a:race.index('\n}', a)]
    stores = stores.replace('*(volatile int32_t *)&g_NumRacers', 'count')
    stores = stores.replace('        RACE_CONFIG(i)->distance50', '''        RaceVehicleConfig record = {0};
        RaceVehicleConfig *config = &record;
        const RdCameraSource *racer = drivers + i;
        RACE_CONFIG(i)->distance50''')
    stores = stores.replace('RACE_CONFIG(i)->', 'config->')
    stores = re.sub(r'^        (?:racer = RACE_CONFIG_SOURCE|config = RACE_CONFIG)\(i\);\n', '', stores, flags=re.M)
    stores = stores.replace('racer->position_y.value', 'racer->y').replace('racer->position_x', 'racer->x').replace('racer->position_z', 'racer->z')
    stores = stores.replace('racer->position_y', 'racer->y')
    stores = re.sub(r'COPY_CONFIG_DOUBLE\(config->(\w+), racer->(\w+)\);', r'memcpy(&config->\1, &racer->\2, sizeof(double));', stores)
    stores = stores.replace('        heading_high = racer->heading.words.high;\n', '')
    stores = stores.replace('''        config->heading_copy.words.high = heading_high;
        config->heading_copy.words.low = racer->heading.words.low;''', '        config->heading_copy = config->heading;')
    stores = stores.replace('    }\n\n    /* Reset', '''        memcpy(out + i, config, sizeof(record));
    }

    /* Reset''')
    for i, field in enumerate(('PosX', 'PosY', 'PosZ', 'AngleX', 'AngleY', 'AngleZ')):
        stores = stores.replace(f'CAMERA_WORDS(g_Camera{field})', f'camera[{i}].words')
    stores = stores.replace('g_raceConfirmDialogActive = 0;', 'memcpy(free_view, camera, sizeof(camera));\n    *debug = 0;')
    a = race.index('const double g_raceIntroCameraCoefficients')
    constants = race[a:race.index('\n', a)]
    a = race.index('    if (!(*timer > constants[0])')
    intro = race[a:race.index('    id = g_ActiveVehicleIndex;\n    dest =', a)]
    intro = re.sub(r'^    (?:id|config|racer) = g_.*;\n', '', intro, flags=re.M)
    for offset, field in (('0x54', 'distance'), ('8', 'heading'), ('0x78', 'forward[0]'), ('0x88', 'forward[2]')):
        intro = re.sub(r'\*\(volatile (?:int32_t|double) \*\)\(config \+ ' + offset + r'\)', 'config->' + field, intro)
    intro = intro.replace('*(const volatile double *)(racer + 0x10)', 'racer->z').replace('*(const volatile double *)racer', 'racer->x')
    return '''#include <string.h>
#include <stddef.h>
''' + types + numbers + '''
_Static_assert(sizeof(RaceVehicleConfig) == 200 && sizeof(RdVehicleCamera) == 200, "camera layout");
_Static_assert(offsetof(RdVehicleCamera, forward) == 0x78 && offsetof(RdVehicleCamera, desired) == 0xa8, "camera fields");
void rd_camera_init(RdVehicleCamera *out, const RdCameraSource *drivers, int count,
                    double free_view[6], int32_t *debug) {
    int32_t i, distance;
    double heading;
    RaceConfigDouble camera[6];
    const VehicleConfigNumericView *numbers = &g_raceVehicleConfigNumbers;
''' + stores + '''
}
static ''' + constants + '''
void rd_camera_intro(RdVehicleCamera *config, const RdCameraSource *racer, double clock) {
    const double *constants = g_raceIntroCameraCoefficients;
    const double *timer = &clock;
    int32_t distance;
    double target;
''' + intro + '''    memcpy(&config->desired, &racer->heading, sizeof(double));
}
'''


def chase(text, store):
    a = text.index('    if (*(int32_t *)(racer0 + 0x5a4)')
    primary = text[a:text.index('    if (g_gameStateArray[5]', a)]
    a = text.index('        if (*(int32_t *)(g_pGameRacerStates + 0x4df0)')
    second = text[a:text.index('        if (g_gameStateArray[5]', a)]
    primary = primary.replace('*(int32_t *)(racer0 + 0x5a4)', 'rear')
    second = second.replace('*(int32_t *)(g_pGameRacerStates + 0x4df0)', 'rear')
    poses = '    if (secondary) {\n' + second.replace('sec_', 'prim_') + '    } else ' + primary.lstrip()
    for offset, field in ((0, 'height'), (0x30, 'roll'), (0x38, 'height_offset'), (0x40, 'pitch'),
                          (0x48, 'smoothing'), (0x68, 'yaw'), (0x70, 'rear_yaw'), (0x78, 'forward[0]'),
                          (0x88, 'forward[2]'), (0x90, 'rear[0]'), (0xa0, 'rear[2]')):
        poses = re.sub(r'\*\(double \*\)\(cfg1? \+ 0x%02x\)' % offset, 'cfg->' + field, poses)
    a = text.index('        int32_t ready = 0;')
    ready = text[a:text.index('        if (ready)', a)]
    ready = ready.replace('        uint8_t *rs = g_pGameRacerStates;\n', '')
    ready = ready.replace('*(int32_t *)(rs + 0x528)', 'first').replace('*(int32_t *)(rs + 0x4d74)', 'second')
    return '''void rd_viewport_chase(double position[3], double rotation[3], const RdVehicleCamera *cfg,
                       int rear, int secondary) {
    double prim_x, prim_y, prim_z, prim_pitch, prim_yaw;
''' + poses + store + '''
}
int rd_viewport_cinematic(int g_IsSplitScreen, int first, int second, double finish, int page) {
    if (page != 7 && finish >= g_viewportFinishThreshold) {
''' + ready + '''        return ready;
    }
    return 0;
}
'''


def generate(source):
    text = source.read_text()
    constants = '\n'.join('static ' + line for line in text.splitlines()
                          if line.startswith(('const double g_viewportBlink', 'const double g_viewportFinishThreshold')))
    # Bind both views to the same pose calculation. Lisa stores vertical
    # coordinates in the second slot. The original locals call that axis z.
    camera_constants = '\n'.join('static ' + line for line in text.splitlines()
        if line.startswith(('const double g_viewportWave', 'const double g_viewportOrbit',
                            'const double g_viewportNegative', 'const double g_viewportQuarter',
                            'const double g_viewportAngle', 'const double g_viewportFull',
                            'const double g_viewportFlyby', 'const float g_viewportFlyby')))
    start = text.index('        prim_x = cos(heading)')
    orbit = text[start:text.index('\n    }', start)]
    for offset, name in [('0x00', 'x'), ('0x08', 'y'), ('0x10', 'z')]:
        orbit = orbit.replace(f'*(double *)(racer0 + {offset})', name)
    start = text.index('                int32_t idx = (g_CurrentTrackIndex * 3')
    flyby = text[start:text.index('                if (split_active)', start)]
    # Keep the degree product in floating point registers as on x87.
    flyby = flyby.replace('g_TrackFlybyCameras', 'rd_flyby').replace('* g_viewportFlybyDegrees', '* (double)g_viewportFlybyDegrees')
    start = text.index('        volatile float phase =')
    zoom = text[start:text.index('\n    }', start)]
    zoom = zoom.replace('*(volatile float *)&g_viewportWavePhase', '*value')
    zoom = zoom.replace('*(double *)((uint8_t *)g_lisaCamera + 0x30) =', 'return')
    store = """
    position[0] = prim_x;
    position[1] = prim_z;
    position[2] = prim_y;
    rotation[0] = prim_pitch;
    rotation[1] = prim_yaw;
    rotation[2] = 0;"""
    # The second driver exists only in split-screen races. The debug camera
    # flag is independent of the normal pause confirmation dialog.
    start = text.index('        int32_t all_done = 0;')
    gate = text[start:text.index('\n    }', start)]
    gate = gate.replace('*(int32_t *)(rs + 0x528)', 'first')
    gate = gate.replace('*(int32_t *)(rs + 0x4d74)', 'second')
    gate = gate.replace('Race_UpdateResultsUi();', 'return 1;')
    # Both views use the same start-grid arrow cadence.
    start = text.index('if (g_RaceTimer_P2 >= g_viewportBlinkBegin')
    blink = text[start + 3:text.index(' {', start)]
    if ' '.join(text.split()).count(' '.join(blink.split())) != 2:
        raise ValueError('Primary and secondary arrow conditions differ')
    colors = next(line for line in text.splitlines() if line.startswith('int32_t g_viewportTrackBackground'))
    start = text.index('    if (g_CurrentTrackIndex == 5)')
    body = text[start:text.index('    racer0 =', start)]
    # Replace only the Windows record accesses. The caller supplies the active
    # camera's road section and the two displayed player rectangles.
    body = body.replace('*(int32_t *)(g_pGameRacerStates + leader_off + 0x364)', 'section')
    body = body.replace('*(int32_t *)(lisa_cam + 0xa4)', 'projection')
    body = body.replace('g_gameStateArray[5]', 'orbit')
    body = body.replace('g_IsSplitScreen == 1 && g_SplitScreenMode == 0', 'split')
    for i, (name, expr) in enumerate((('p', 'g_pGamePlayers + (uint32_t)leader * 0x4cu'),
                                      ('p1', 'g_pGamePlayers'))):
        body = body.replace(f'uint8_t *{name} = {expr};', f'const RdPlayerView *{name} = &views[{i}];')
        for j, field in enumerate(('left', 'top', 'right', 'bottom')):
            offset = 0x2c + i * 0x4c + 4 * j
            body = body.replace(f'*(int32_t *)({name} + {offset:#x})', f'{name}->{field}')
    start = text.index('        int32_t mid = g_gameWidth / 2;')
    divider = text[start:text.index('\n    }', start)]
    # Do not form a pointer past one-past-the-end after the last store.
    divider = divider.replace('dst += g_gameWidth;', 'if (y + 1 < h) dst += g_gameWidth;')
    return f'''#include "viewport.h"
#include <math.h>
#include <rd/core/race/voices.h>
{camera_constants}

double rd_viewport_zoom(float *value) {{
{zoom}
}}

void rd_viewport_orbit(double position[3], double rotation[3], double x, double y, double z, double heading) {{
    double prim_x, prim_y, prim_z, prim_pitch, prim_yaw;
{orbit}
{store}
}}

void rd_viewport_flyby(double position[3], double rotation[3], int g_CurrentTrackIndex,
                       int g_CinematicCameraAngleState, double g_raceOrderingElapsedTime) {{
    double prim_x, prim_y, prim_z, prim_pitch, prim_yaw;
{flyby}
{store}
}}

static const {colors}
{constants}
{setup(source.with_name('race.c').read_text())}
{chase(text, store)}
int rd_viewport_results(int g_IsSplitScreen, int first, int second, double g_RaceTimer,
                        int g_raceTrialLimitFlag, int g_raceConfirmDialogActive)
{{
{gate}
    return 0;
}}

int32_t rd_viewport_arrow(double g_RaceTimer_P2)
{{
    return {blink};
}}

int32_t rd_viewport_background(uint8_t *g_gameSurfaceBuffer, int32_t g_gameWidth, int32_t g_gameHeight,
                               const RdPlayerView views[2], int32_t split, int32_t orbit,
                               int32_t g_CurrentTrackIndex, int32_t section, int32_t projection)
{{
{body}    return projection;
}}

void rd_viewport_divider(uint8_t *g_gameSurfaceBuffer, int32_t g_gameWidth, int32_t g_gameHeight)
{{
{divider}
}}
'''


if __name__ == '__main__':
    Path(sys.argv[2]).write_text(generate(Path(sys.argv[1])))
