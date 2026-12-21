"""Bind Pursue's HUD, overlay descriptors and elimination timer to native storage."""
from pathlib import Path
import sys


def generate(hud, race):
    text = hud.read_text()
    core = race.read_text()
    # Use offsets relative to the PIC header. The loader owns decoded pixels.
    start = core.rindex('    for (row = 0;', 0, core.index('            g_raceHudAssetGridHandles['))
    assets = core[start:core.index('    RACE_HUD_DESCRIPTOR(153, 50', start)]
    assets = assets.replace('(uint32_t)g_raceHudAssetSourceB', '0')
    assets = assets.replace('(uint32_t)g_raceHudAssetSourceWideB', '0')
    start = text.index('        player = g_pGamePlayers + player_offset;', text.index('/* Mode 3 last-place'))
    draw = text[start:text.index('\n    }\n\n    /* Countdown panels', start)]
    for declaration in ('uint8_t *vp;', 'player = g_pGamePlayers + player_offset;', 'int32_t r_off = i * HUD_RACER_STRIDE;',
                        'int32_t p_off = i * HUD_PLAYER_STRIDE;', 'uint8_t *vp = g_pGamePlayers + player_offset;',
                        'vp = g_pGamePlayers + player_offset;', 'uint8_t *ri = g_pGameRacerStates + r_off;'):
        draw = draw.replace(declaration, '')
    for ptr in ('vp', 'player'):
        for offset, field in (('2c', 'left'), ('30', 'top')):
            draw = draw.replace(f'*(int32_t *)({ptr} + 0x{offset})', field)
    for offset, field in (('364', 'section'), ('528', 'done'), ('39c', 'rank')):
        draw = draw.replace(f'*(int32_t *)(g_pGameRacerStates + r_off + 0x{offset})', 'cars[i].' + field)
    for raw, value in {
        '*(int32_t *)(g_pGamePlayers + p_off)': 'cars[i].model',
        '*(int32_t *)(ri + 0x528)': 'cars[i].done',
        '*(int32_t *)(ri + 0x3a0)': 'cars[i].place',
        '*(double *)(ri + 0x60c)': 'cars[i].animation',
        '*(int32_t *)(g_pGameRacerStates + 0x4d74)': 'cars[1].done',
        '*(int32_t *)(g_pGameRacerStates + 0x4bb0)': 'cars[1].section',
        '*(int32_t *)(g_pGamePlayers + 0x4c)': 'cars[1].model',
    }.items():
        draw = draw.replace(raw, value)
    start = core.index('        if (*(const volatile double *)(racer + 0x60c) >')
    step = core[start:core.index('\n    }', start)]
    for qualifier in ('const volatile', 'volatile'):
        step = step.replace(f'*({qualifier} double *)(racer + 0x60c)', 'frame')
    constants = '\n'.join('static ' + line for line in (text + '\n' + core).splitlines()
                          if line.startswith(('const double g_hudProgressDelay=', 'const double g_hudFinishedFrames=',
                                              'const volatile double g_raceVisualTenths =',
                                              'const volatile double g_raceVisualSplashStep =')))
    return f'''#include <rd/core/gfx/pursue_hud.h>
#include <math.h>
{constants}
#define g_raceHudAssetGridHandles sprites->cars
#define g_raceHudSmallGridHandles sprites->flashes
#define g_raceHudTallHandle sprites->short_bar
#define g_raceHudWideTallHandle sprites->tall_bar
#define g_raceHudMarkerHandle sprites->leader

#define RACE_HUD_DESCRIPTOR(w,h,address,pitch,x,y) id = load(ctx, pitch == 256, (address), pitch, w, h)
#define Gfx_HandleOpDispatch(desc,unused) id
void rd_progress_assets(RdProgressSprites *sprites, RdLoadProgressSprite load, void *ctx) {{
    int row, column;
    uint32_t id;
{assets}
}}

#define HUD_LT_OR_UNORD(a,b) (!((a) >= (b)))
#define Gfx_DrawDispatch(id,pos,xf) draws[used++] = (RdProgressDraw){{id, (pos)->x, (pos)->y}}
int rd_progress_draw(const RdProgressSprites *sprites, const RdProgressCar *cars, int g_NumRacers,
                     int player_index, int left, int top, int g_gameResolutionMode,
                     int g_TrackSplineCount, double g_raceOrderingElapsedTime, RdProgressDraw draws[18]) {{
    int used = 0, i, progress_height;
    double progress[8];
    struct {{ int32_t x, y; }} position;
    if (g_NumRacers < 1 || g_NumRacers > 8 || (unsigned)player_index >= (unsigned)g_NumRacers ||
        g_TrackSplineCount <= 0) return 0;
    for (i = 0; i < g_NumRacers; ++i) {{
        if ((unsigned)cars[i].model >= 12 || !(cars[i].animation >= 0)) return 0;
    }}
{draw}
    return used;
}}

double rd_progress_step(double frame) {{
{step}
    return frame;
}}
'''


if __name__ == '__main__':
    Path(sys.argv[3]).write_text(generate(Path(sys.argv[1]), Path(sys.argv[2])))
