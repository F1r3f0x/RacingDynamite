"""Use the original finish graphic, sound latch and six effect slots per player."""
from pathlib import Path
import sys


def generate(player, viewport, race, reset):
    hud, view, effects, init = (path.read_text() for path in (player, viewport, race, reset))
    start = hud.index('    if ((HUD_IS_NAN(g_RaceTimer)')
    body = hud[start:hud.index('    /* Notifications run', start)]
    for line in ('uint8_t *racer = g_pGameRacerStates + racer_offset;',
                 'uint8_t *p = g_pGamePlayers + player_offset;'):
        body = body.replace(line, '')
    for raw, name in {
        '*(int32_t *)(g_pGameRacerStates + racer_offset + 0x3a0)': 'place',
        '*(int32_t *)(g_pGameRacerStates + racer_offset + 0x528)': 'done',
        '*(int32_t *)(racer + 0x5d4)': 'state->frames[player_index]',
        '*(int32_t *)(racer + 0x3a0)': 'place',
        '*(int32_t *)(p + 0x2c)': 'left',
        '*(int32_t *)(p + 0x34)': 'right',
        '(&g_raceHudPanelHandle)[place]': 'place',
        'GfxSpriteTransform': 'RdFinishTransform',
        'g_hudFinishX[slot] << 8': 'g_hudFinishX[slot] * 256',
        'g_hudFinishY[slot] << 8': 'g_hudFinishY[slot] * 256',
    }.items():
        body = body.replace(raw, name)
    # The mixer uses the live driver's position at dispatch time.
    a = body.index('                    uint8_t *r2 =')
    b = body.index('                    g_resetFinish', a)
    body = body[:a] + '                    draw.sound = 5;\n' + body[b:]
    a = view.index('    if (g_resetShake[0] <')
    advance = view[a:view.index(' else if (g_PlayerCarChoice', a)]
    # The executable advances both scales on the zero frame (see
    # replay_finish_hud), unlike the strict test in the reconstructed C.
    advance = advance.replace('g_RaceTimer > 0.0', 'g_RaceTimer >= 0.0')
    for line in ('uint8_t *rs = g_pGameRacerStates;', 'rs = g_pGameRacerStates;', 'g_RaceTimer += delta_time;'):
        advance = advance.replace(line, '')
    for offset, name in (('528', 'first'), ('4d74', 'second'), ('5d4', 'state->frames[0]'), ('4e20', 'state->frames[1]')):
        advance = advance.replace(f'*(int32_t *)(rs + 0x{offset})', name)
    def timer_loop(text):
        a = text.rindex('    for (i = 0;', 0, text.index('        g_resetHudTimers[i]'))
        return text[a:text.index('\n    }', a)+6]
    constants = '\n'.join('static ' + line for line in hud.splitlines() if "JitterMinus" not in line and line.startswith(
        ('const double g_hudJitter', 'const double g_hudFinishFrameRange=')))
    return f'''#include <rd/core/gfx/finish_hud.h>
#include <rd/core/gfx/hud_motion.h>
#include <math.h>
{constants}
#define g_resetShake state->age
#define g_resetFinish state->sounded
#define g_resetHudTimers state->timers
#define g_hudFinishX state->x
#define g_hudFinishY state->y
#define g_hudFinishTransform state->transform
#define g_viewportFinishThreshold 120.0
#define HUD_IS_NAN isnan
#define Random_GetUnitFloat() rd_hud_random(seed)
#define Gfx_DrawDispatch(rank,pos,xf) draw = (RdFinishDraw){{rank,(pos)->x,(pos)->y,0,(xf) ? (xf)->scale : 0}}

void rd_finish_reset(RdFinishHud *state) {{
    int i;
    *state = (RdFinishHud){{0}};
    state->age[0] = state->age[1] = 0xffffffffu;
{timer_loop(init)}
}}

void rd_finish_tick(RdFinishHud *state) {{
    int i;
{timer_loop(effects)}
}}

void rd_finish_advance(RdFinishHud *state, double g_RaceTimer, double delta_time, int first, int second) {{
{advance}
}}

RdFinishDraw rd_finish_draw(RdFinishHud *state, int player_index, int g_gameMode, int g_NumRacers,
                            int place, int done, double g_RaceTimer, int left, int right,
                            int top, int bottom, uint32_t *seed) {{
    struct {{ int x,y; }} position;
    RdFinishDraw draw = {{0}};
    if ((unsigned)player_index > 1 || place < 1) return draw;
{body}
    return draw;
}}
'''


if __name__ == '__main__':
    Path(sys.argv[5]).write_text(generate(*(Path(p) for p in sys.argv[1:5])))
