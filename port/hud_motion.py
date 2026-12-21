"""Reuse both HUD vibration draws and speedometer geometry with local state."""
from pathlib import Path
import sys


def generate(player, helpers):
    hud = player.read_text()
    speed = helpers.read_text()
    start = hud.index('    /* Only signed-zero shake')
    bounds = hud[start:hud.index('    /* Lap-clock panels', start)]
    bounds = bounds.replace('        player = g_pGamePlayers + player_offset;\n', '')
    bounds = bounds.replace('*(double *)(g_pVehicleConfigs + config_offset + 0x38)', 'vibration')
    start = speed.index('    jitter_cfg =')
    jitter = speed[start:speed.index('    pos[0] =', start)].replace('*(double *)(cfg + 0x38)', 'vibration')
    motion = bounds + jitter
    for offset, name in zip(('2c', '30', '34', '38'), ('x', 'y', 'end_x', 'end_y'), strict=True):
        motion = motion.replace(f'*(int32_t *)(player + 0x{offset})', name)
    # Keep the product live through the integer conversion, as on x87.
    motion = motion.replace('double jitter = shake', 'long double jitter = (long double)shake')
    motion = motion.replace('vibration * g_speed', '(long double)vibration * g_speed')
    start = speed.index('    angle = *(double *)(racer + 0x290)')
    needle = speed[start:speed.index('    ctx =', start)]
    needle = needle.replace('*(double *)(racer + 0x290)', '*stored').replace('*(double *)(racer + 0x288)', 'rpm')
    # The Windows compiler keeps the radian conversion and trig results
    # in x87 registers. Binary64 rounding moves the base at the 270° stop.
    needle = needle.replace('g_speedRadians', '(long double)g_speedRadians')
    needle = needle.replace('cos(', 'cosl(').replace('sin(', 'sinl(')
    constants = '\n'.join('static ' + line for line in (hud + '\n' + speed).splitlines()
                          if line.startswith(('const double g_hudHalf=', 'const double g_hudJitterPlus=',
                                              'const double g_hudJitterMinus=', 'const double g_speed'))
                          and 'DisplayScale' not in line)
    return f'''#include <rd/core/gfx/hud_motion.h>
#include <math.h>
{constants}
#define Random_GetUnitFloat() rd_hud_random(seed)
#define HUD_NONZERO(value) ((value) != 0.0)
#define HUD_LT_OR_UNORD(a,b) (!((a) >= (b)))
RdHudBounds rd_hud_bounds(int x, int y, int end_x, int end_y, double vibration,
                          int g_racePaused, uint32_t *seed) {{
    int left, top, right, bottom, px, py;
    double jitter_cfg;
{motion}
    return (RdHudBounds){{left, top, right, bottom, px, py}};
}}

void rd_hud_needle(double *stored, double rpm, int px, int py, int base, int radius, int points[6]) {{
    const int hud[13] = {{[11] = base, [12] = radius}};
    int cx, cy, x0, y0, x1, y1, x2, y2;
    double angle, r1, r2;
    long double a1, a2, a3;
{needle}
    points[0] = x0; points[1] = y0;
    points[2] = x1; points[3] = y1;
    points[4] = x2; points[5] = y2;
}}
'''


if __name__ == '__main__':
    Path(sys.argv[3]).write_text(generate(Path(sys.argv[1]), Path(sys.argv[2])))
