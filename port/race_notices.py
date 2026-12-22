"""Bind Windows notification slots, viewports and wrong-way timer to the Linux HUD."""
from pathlib import Path
import sys

FUNCTIONS = ('Race_AddNotification', 'Race_UpdateNotifications', 'Race_DrawNotifications',
             'Race_UpdateWrongWayWarning')


def generate(src):
    def body(name):
        start = src.index('{', src.index('Race_' + name + '('))
        return src[start+1:src.index('\n}', start)]

    add = body('AddNotification').replace(
        'sprintf(g_pRaceNotifications[i].text, g_logStringFormat, text);',
        '''if (length) memmove(g_pRaceNotifications[i].text, text, length);
    g_pRaceNotifications[i].text[length] = 0;''')
    draw = body('DrawNotifications')
    draw = draw[:draw.index('        font =')] + draw[draw.index('        layout ='):draw.index('        Font_DrawText')]
    draw = draw.replace('        ((volatile FontSlot *)g_fonts)[font].alignment = 1;', '')
    draw = draw.replace('x, y, font;', 'x, y;').replace('volatile RaceNotification *slot', 'const volatile RaceNotification *slot')
    draw = draw.replace('volatile RacePlayerViewport *', 'const volatile RacePlayerViewport *')
    draw = draw.replace('*(volatile int32_t *)&g_gameWidth', 'g_gameWidth')
    draw = draw.replace('if (target == -1)', 'if (target < -1 || target > 1) continue;\n        if (target == -1)')
    warning = body('UpdateWrongWayWarning')
    warning = warning[warning.index('    volatile double track_angle,'):]
    warning = warning[:warning.index('    racer =')] + '''
    track_angle = road_angle - g_raceWrongWayAngles[0];
''' + warning[warning.index('    track_angle = Math_WrapRange'):]
    warning = warning.replace('    racer = (volatile RaceWrongWayRacerView *)(g_pGameRacerStates + racer_offset);', '')
    warning = warning.replace('timer = &racer->warning_timer;', '').replace('racer->heading', 'heading')
    angles = next(line for line in src.splitlines() if line.startswith('const double g_raceWrongWayAngles'))
    return f"""#include <rd/core/gfx/race_notices.h>
#include <math.h>
#include <string.h>
#define RACE_MAX_NOTIFICATIONS 5
typedef RdRaceNoticeSlot RaceNotification;
typedef RdNoticeView RacePlayerViewport;
_Static_assert(sizeof(RaceNotification) == 120, "Windows slot stride");
extern double Math_WrapRange(double, double);

int32_t rd_notice_add(RaceNotification g_pRaceNotifications[5], const char *text, size_t length,
                      int32_t duration_ticks, int32_t y_offset, int32_t target_player) {{
    if (target_player < -1 || target_player > 1 || length >= sizeof(g_pRaceNotifications->text)) return -1;
    {add}
}}

void rd_notice_tick(RaceNotification g_pRaceNotifications[5]) {{
    {body('UpdateNotifications')}
}}

void rd_notice_draw(const RaceNotification g_pRaceNotifications[5], const RacePlayerViewport g_pGamePlayers[2],
                    int32_t g_gameWidth, int32_t g_raceHudFontLayoutIndex, RdRaceTextPosition output[5]) {{
    memset(output, 0, 5 * sizeof(*output));
    {draw}
        output[i] = (RdRaceTextPosition){{1, x, y}};
    }}
}}

static {angles}
typedef union {{ double value; uint32_t words[2]; }} RaceWrongWayValue;
int32_t rd_warning_timer(double road_angle, double heading, int32_t value, double delta_time) {{
    volatile int32_t *timer = &value;
    {warning}
    return value;
}}
"""


if __name__ == '__main__':
    Path(sys.argv[2]).write_text(generate(Path(sys.argv[1]).read_text()))
