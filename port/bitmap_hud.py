"""Bind the bitmap text loop and its two race callers to bounded Linux buffers."""
from pathlib import Path
import re
import sys

FUNCTIONS = ('Menu_DrawHUDText', 'Race_DrawDebugCoords', 'Race_DrawTelemetryOverlay')


def body(source, name):
    start = source.index('\n{', source.index('void ' + name + '('))
    return source[start:source.index('\n}', start)+2]


def generate(menu, race):
    text = body(menu, 'Menu_DrawHUDText')
    text = text.replace('    uintptr_t font = (uintptr_t)font_data;', '''    if (hud->font_size < 1350 || hud->pitch <= 0 || !size) return x;
    const uint8_t *font = hud->font;
    int stride = hud->pitch;''')
    text = re.sub(r'\*\(const volatile int16_t \*\)\(font \+ (\d)\)', r'(int16_t)le16(font + \1)', text)
    text = text.replace('        int width =', '        if (glyph < -6) return (int32_t)cursor;\n        int width =')
    text = text.replace('*(const volatile uint32_t *)(font + 0x1c6 + glyph * 4)',
                        'le32(font + (0x1c6 + glyph * 4))')
    text = text.replace('uintptr_t pixels = font + 0x546 + offset;', 'uint32_t pixels = 0x546u + offset;')
    text = text.replace('volatile uint8_t *out = (volatile uint8_t *)((uintptr_t)framebuffer + cursor + row);',
                        'uint32_t out = cursor + row;')
    text = text.replace('uint8_t color = *(const volatile uint8_t *)(pixels + col);',
                        '''if (pixels + col >= hud->font_size || out + col >= hud->capacity) continue;
                uint8_t color = font[pixels + col];''')
    text = text.replace('out[col] =', 'hud->pixels[out + col] =')
    text = text.replace('uint32_t row;', 'uint32_t row; int remaining = height;')
    text = text.replace('(int32_t)row < (int32_t)end;', 'remaining-- > 0 && (int32_t)row < (int32_t)end;')
    text = text.replace('        ++*next;', '        if (!--size) break;\n        ++*next;')
    text = text[:-1] + '    return (int32_t)cursor;\n}'
    debug = body(race, 'Race_DrawDebugCoords').replace('g_ShowDebugCoords', 'state->enabled')
    for suffix, field in zip(('PosX', 'PosY', 'PosZ', 'AngleX', 'AngleY'), ('x', 'y', 'z', 'angle_x', 'angle_y')):
        debug = debug.replace('*(const double *)&g_Camera' + suffix, 'state->' + field)
    debug = debug.replace('sprintf(buf,', 'snprintf(buf, sizeof(buf),')
    formats = race[race.index('struct RaceTelemetryFormats {'):race.index('typedef char Race_TelemetryFormatsSize')]
    telemetry = body(race, 'Race_DrawTelemetryOverlay')
    telemetry = telemetry[:telemetry.index('    {\n        /* Both fields')] + '''    sprintf(text, g_raceTelemetryFormats.difference, fabs(state->old_ground_y - state->ground_y));
''' + telemetry[telemetry.index('    DRAW_TELEMETRY(0, 60);'):]
    for original, field in [('g_raceShowFps', 'show_fps'), ('g_timerFrameRateEstimate', 'fps'),
                            ('g_raceShowRecording', 'recording'), ('g_raceConfirmDialogActive', 'confirm'),
                            ('g_viewportDebugFlags', 'flags'), ('*(int32_t *)(g_pGameRacerStates + 0x364)', 'road'),
                            ('*(int32_t *)(g_pGameRacerStates + 0x4dac)', 'squashed'),
                            ('*(int32_t *)(g_pGamePlayers + 4)', 'type1'),
                            ('*(int32_t *)(g_pGamePlayers + 0x50)', 'type2'),
                            ('*(const double *)(g_pGameRacerStates + 0x118)', 'speed')]:
        telemetry = telemetry.replace(original, 'state->' + field)
    telemetry = telemetry.replace('sprintf(text, g_raceTelemetryFormats.recording);',
                                  'sprintf(text, "%s", g_raceTelemetryFormats.recording);')
    telemetry = telemetry.replace('sprintf(text,', 'snprintf(text, sizeof(text),')
    return '''#include <rd/core/gfx/bitmap_hud.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static uint32_t le16(const uint8_t *p) { return p[0] | ((uint32_t)p[1] << 8); }
static uint32_t le32(const uint8_t *p) { return le16(p) | (le16(p+2) << 16); }

int rd_bitmap_text(const RdBitmapHud *hud, int x, int y, const char *text, size_t size, uint8_t color_offset)
''' + text + '''
#define Menu_DrawHUDText(x,y,s,frame,width,font,color) rd_bitmap_text(hud,x,y,s,strlen(s),color)
void rd_debug_coords(const RdBitmapHud *hud, const RdDebugCoords *state)
''' + debug + '\nstatic const ' + formats + '''
void rd_telemetry(const RdBitmapHud *hud, const RdTelemetry *state)
''' + telemetry + '\n'


if __name__ == '__main__':
    Path(sys.argv[3]).write_text(generate(Path(sys.argv[1]).read_text(), Path(sys.argv[2]).read_text()))
