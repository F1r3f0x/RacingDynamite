"""Adapt the menu record table, drawing passes and both clocks to per-call storage."""
from pathlib import Path
import sys

FUNCTIONS = ('Menu_DrawTrackRecords', 'Menu_FormatLapTime', 'Race_FormatLapTime')


def clock(source, prefix):
    start = source.index('{', source.index(f'char *{prefix}_FormatLapTime('))
    body = source[start:source.index('\n}', start)]
    body = body[:body.index('    return ')]
    # The executable multiplies by a binary64 reciprocal on the x87 stack.
    body = body.replace('(rd_ext80_t)seconds * RD_EXT80(0.016666666666666666)', 'seconds * 0.016666666666666666')
    body = body.replace('seconds * 0.016666666666666666', '(rd_ext80_t)seconds * 0.016666666666666666')
    body = body.replace('(seconds - (double)converted)', '((rd_ext80_t)seconds - converted)')
    body = body.replace('sprintf((char *)g_menuFormattedTime,', 'snprintf(text, 48,')
    body = body.replace('sprintf(g_raceFormattedTime,', 'snprintf(text, 48,')
    body = body.replace('    minutes = (int32_t)', '''    if (!isfinite(seconds) || seconds < INT_MIN || seconds > INT_MAX) {
        strcpy(text, "--:--:--");
        return;
    }
    minutes = (int32_t)''', 1)
    return f'void rd_{prefix.lower()}_time(char text[48], double seconds) ' + body + '}'


def generate(menu, race):
    yield '''#include <rd/core/gfx/menu_records.h>
#include <rd/core/math/x87_trig.h>
#include "menu_key_option_labels.h"
#include <math.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
typedef struct { char names[5][4]; struct { double seconds; } times[5]; } MenuTrackRecord;
'''
    start = menu.index('MenuTrackRecord g_menuDefaultRecords[14] =')
    yield 'static const ' + menu[start:menu.index('};', start)+2]
    yield '''
void rd_record_defaults(uint8_t records[840]) {
    for (int i = 0; i < 14; ++i) {
        const MenuTrackRecord *record = &g_menuDefaultRecords[i];
        memcpy(records + 60*i, record->names, 20);
        memcpy(records + 60*i + 20, record->times, 40);
    }
}
'''
    yield 'static ' + clock(menu, 'Menu')
    yield clock(race, 'Race')
    start = menu.index('void Menu_DrawTrackRecords(void)')
    draw = menu[start:menu.index('\n}}', start)]

    def section(first, last):
        i = draw.index(first)
        return draw[i:draw.index(last, i)]

    # The caller resolves the selected track and table in the loaded profile.
    # Preserve separate panel and centered text passes on the menu surface.
    yield '''void rd_record_layer(RdRecordLayer *layer, const char names[20], const double times[5]) {
    const char *ranks[5];
    int row, y, offset, cell, count = 0;
    ''' + section('ranks[0] =', 'resolution =') + section('for (y = 77;', 'resolution =').replace(
        'Menu_AddBackgroundNode(', 'layer->panels[count++] = (RdMenuPanel){').replace(');', '};')
    yield '    ' + section('for (row = 0, y =', '        name = ranks[row];').rstrip()
    yield '''        RdRecordCaption *line = layer->captions + 3*row;
        char time[48];
        rd_menu_time(time, times[row]);'''
    for i, arg in enumerate(('name', 'name', 'Menu_FormatLapTime(time.seconds)')):
        draw = draw[draw.index(f'Font_DrawText({arg}, font, ')+len(f'Font_DrawText({arg}, font, '):]
        xy = draw[:draw.index(');')]
        yield f'        line[{i}] = (RdRecordCaption){{{xy}, {{0}}}};'
    yield '''        strcpy(line[0].text, ranks[row]);
        memcpy(line[1].text, names + 4*row, 4);
        strcpy(line[2].text, time);
    }
}'''


if __name__ == '__main__':
    import re as _re
    emitted = '\n'.join(generate(Path(sys.argv[1]).read_text(), Path(sys.argv[2]).read_text())) + '\n'
    emitted = emitted.replace('(long double)(rd_ext80_t)', '(rd_ext80_t)').replace('(long double)', '(rd_ext80_t)').replace('long double', 'rd_ext80_t')
    emitted = _re.sub(r'\b(\d+\.\d+)L\b', r'RD_EXT80(\1)', emitted)
    Path(sys.argv[3]).write_text(emitted)
