"""Reuse HUD vibration, instruments and countdown logic with local state."""
from pathlib import Path
import re
import sys


def panels(hud):
    # Only the gear level is mutable here. The original stores its clamp
    # through two words of the same double before reusing the scratch slot.
    gear = hud[hud.index('        int32_t target_int ='):hud.index('        position.x = (g_raceHudCoordinateTable[3]')]
    gear = re.sub(r'^ +(?:double level =|divisor_bits\.|racer = |\*\(uint32_t \*\)\(racer \+ 0x284\) = ).*\n', '', gear, flags=re.M)
    gear = gear.replace('*(int32_t *)(racer + 0x27c) << 2', '(int32_t)((uint32_t)gear << 2)')
    gear = gear.replace('*(double *)(racer + 0x280)', 'level')
    gear = gear.replace('*(uint32_t *)(racer + 0x280) = divisor_bits.u[0]', 'level = target')

    warn = hud[hud.index('        if (warn_state == 0 &&'):hud.index('    /* Signed road direction')]
    warn = warn[:warn.rindex('    }')]
    warn = re.sub(r'^ +(?:int32_t \*flash_timer;|flash_timer = |position\.).*\n', '', warn, flags=re.M)
    warn = warn.replace('*flash_timer', 'flash').replace('flash + 1;', '(int32_t)((uint32_t)flash + 1u);')
    warn = warn.replace('*(int32_t *)(g_pGameRacerStates + racer_offset + 0x540)', 'flash')
    warn = warn.replace('g_raceNetworkState[0]', 'network')
    warn = re.sub(r'Gfx_DrawDispatch\(g_raceHudAssetHandles\[([^\]]+)\], &position, 0\);',
                  lambda m: 'icon = ' + {'15': '0', '16': '1', 'icon_idx + 15': 'icon_idx'}[m[1]] + ';', warn)

    # Sound dispatch belongs to the race tick. Retain the four draw predicates.
    countdown = hud[hud.index('    /* Countdown panels'):hud.index('    /* Finish panel gating')]
    choices = re.findall(r'if \(([^{}]+)\) \{\s*uint8_t \*p\b.*?g_raceHudAssetHandles\[(\d+)\]', countdown, re.S)
    assert [handle for _, handle in choices] == ['29', '30', '31', '32']
    start = '\n    else '.join(f'if ({cond}) start = {int(handle)-29};' for cond, handle in choices)
    return f'''
RdHudPanels rd_hud_panels(int gear, double level, int warn_state, double power, int flash,
                          double g_raceDeltaTime, double g_RaceTimer_P2, double g_raceOrderingElapsedTime,
                          int g_racePaused, int network) {{
    int icon = -1, start = -1;
    {{
{gear}
{warn}
    }}
    {start}
    return (RdHudPanels){{level, flash, icon, start}};
}}
'''


def bar_packets(hud):
    layout = hud[hud.index('    /* Font-specific divisor'):hud.index('    /* Publish two 48-byte')]
    first = hud.index('        ((volatile uint32_t *)g_lisaRasterPacketStorage)[0] = 0xf;')
    body = hud[first:hud.index('        Race_ExecuteRasterCommands', first)]
    body = body.replace('((volatile uint32_t *)g_lisaRasterPacketStorage)', 'packets')
    body = body.replace('        pkt = (volatile uint32_t *)g_lisaRasterPacketStorage;\n', '')
    body = body.replace('pkt[22]', 'packets[22]').replace(' << 8', ' * 256')
    body = body.replace('*(double *)(g_pGameRacerStates + racer_offset + 0x534)', 'power')
    # The retail x87 keeps the quotient and subtraction through the integer
    # conversion. Rounding either to binary64 can drop the top row of the bar.
    body = body.replace('power_val / divisor', '(rd_ext80_t)power_val / divisor')
    return f'''
void rd_hud_bar(uint32_t packets[24], const int32_t *g_raceHudCoordinateTable,
                int g_ActiveFontColor, int right, int bottom, double power) {{
    union {{ double d; uint32_t u[2]; }} divisor_bits = {{0}};
{layout}
    double divisor = divisor_bits.d, power_val;
    int32_t y_base;
{body}
}}
'''


def generate(player, helpers):
    hud = player.read_text()
    speed = helpers.read_text()
    start = hud.index('    /* Only signed-zero shake')
    bounds = hud[start:hud.index('    /* Lap-clock panels', start)]
    bounds = bounds.replace('        player = g_pGamePlayers + player_offset;\n', '')
    bounds = bounds.replace('*(double *)(g_pVehicleConfigs + config_offset + 0x38)', 'vibration')
    bounds = bounds.replace('double jitter = shake *', 'rd_ext80_t jitter = (rd_ext80_t)shake *')
    start = speed.index('    jitter_cfg =')
    jitter = speed[start:speed.index('    pos[0] =', start)].replace('*(double *)(cfg + 0x38)', '(rd_ext80_t)vibration')
    # Both live jitter paths retain the product through the pixel conversion.
    motion = bounds + jitter
    for offset, name in zip(('2c', '30', '34', '38'), ('x', 'y', 'end_x', 'end_y'), strict=True):
        motion = motion.replace(f'*(int32_t *)(player + 0x{offset})', name)
    start = speed.index('    angle = *(double *)(racer + 0x290)')
    needle = speed[start:speed.index('    ctx =', start)]
    needle = needle.replace('*(double *)(racer + 0x290)', '*stored').replace('*(double *)(racer + 0x288)', 'rpm')
    needle = needle.replace('rpm * g_speedTargetScale', '(rd_ext80_t)rpm * g_speedTargetScale')
    # The live game reloads the saved double before projecting each vertex.
    # Keep extended precision until the final truncation to a pixel.
    needle = needle.replace('a1 = (angle +', 'a1 = ((rd_ext80_t)*stored +')
    needle = needle.replace('a2 = (angle +', 'a2 = ((rd_ext80_t)*stored +')
    needle = needle.replace('a3 = angle *', 'a3 = (rd_ext80_t)*stored *')
    needle = needle.replace('cos(', 'rd_x87_cos(').replace('sin(', 'rd_x87_sin(')
    digits = speed[speed.index('    spd = (int32_t)'):speed.index('    base_x = *(int32_t *)(player + 0x34)')]
    digits = digits.replace('*(double *)(cam + 0x98)', '(rd_ext80_t)speed').replace('sprintf(text,', 'snprintf(text, 16,')
    constants = '\n'.join('static ' + line for line in (hud + '\n' + speed).splitlines()
                          if line.startswith(('const double g_hudHalf=', 'const double g_hudJitterPlus=',
                                              'const double g_hudJitterMinus=', 'const double g_speed', 'char g_speedDisplayFormat',
                                              'const double g_hudDecrease=', 'const double g_hudLowPower=',
                                              'const double g_hudCountdown', 'const double g_hudNoCountdown=',
                                              'const double g_hudProgressDelay=')))
    return f'''#include <rd/core/gfx/hud_motion.h>
#include <rd/core/math/x87_trig.h>
#include <math.h>
#include <stdio.h>
{constants}
#define Random_GetUnitFloat() rd_hud_random(seed)
#define HUD_IS_NAN isnan
#define HUD_EQ_OR_UNORD(a,b) (!((a) < (b)) && !((a) > (b)))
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
    const int hud[13] = {{0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, base, radius}};
    int cx, cy, x0, y0, x1, y1, x2, y2;
    double angle, r1, r2;
    rd_ext80_t a1, a2, a3;
{needle}
    points[0] = x0; points[1] = y0;
    points[2] = x1; points[3] = y1;
    points[4] = x2; points[5] = y2;
}}
void rd_hud_speed(char text[16], double speed) {{
    int32_t spd;
{digits}
}}

{panels(hud)}
{bar_packets(hud)}
'''


if __name__ == '__main__':
    Path(sys.argv[3]).write_text(generate(Path(sys.argv[1]), Path(sys.argv[2])))
