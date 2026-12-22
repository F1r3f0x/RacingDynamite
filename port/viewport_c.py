"""Use the track projection, fills and final split divider from Race_RenderViewportFrame."""
from pathlib import Path
import sys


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
