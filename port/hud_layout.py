"""Bind projection scales, HUD tables and clock/rank draw order to portable frame data."""
from pathlib import Path
import re
import sys


def display_setup(race):
    # Use the hardware-independent part of Race_ConfigureScreenResolution.
    # Windows stores the depth bias as the upper word of a double.
    configure = race.split('int32_t Race_ConfigureScreenResolution(void)', 1)[1].split('Race_RestorePalette();', 1)[0]
    def expression(name):
        return re.search(r'^ +'+re.escape(name)+r' = (.+);$', configure, re.M)[1]
    scale_x = expression('config->distance58')
    scale_y = expression('config->distance5c')
    bias = expression('config->value60.words.high')
    start = race.index('ScreenScaleFactor g_viewportScreenScaleTable')
    table = race[start:race.index('};', start)+2]
    # The game sets every driver's rectangle, then replaces the second
    # rectangle in split mode. Linux only stores the two displayed views.
    init = race.split('void Race_InitGraphicsScene(void)', 1)[1]
    sizes = init[init.index('    scale = &'):init.index('    projection = (int32_t)(width * g_raceSceneFactors[1]')]
    sizes = sizes.replace('    height = *game_height;\n', '').replace('    width = *game_width;\n', '')
    sizes = sizes.replace('g_ScreenSizeSetting', 'size')
    # The live x87 keeps both scale products until conversion. A double
    # rounded up here can move both edges of a reduced viewport.
    sizes = sizes.replace('width * scale->x', 'width * (rd_ext80_t)scale->x')
    sizes = sizes.replace('height * scale->y', 'height * (rd_ext80_t)scale->y')
    start = init.index('    if (split && g_SplitScreenMode != 1)')
    views = init[start:init.index('    split = g_IsSplitScreen &&', start)]
    views = views.replace('split && g_SplitScreenMode != 1', 'split')
    views = views.replace('*(volatile int32_t *)&g_NumRacers', 'count')
    views = views.replace('(volatile RacePlayerViewport *)g_pGamePlayers', 'views')
    views = views.replace('*game_width', 'width').replace('*game_height', 'height')
    # All players use the same resolution. No per-driver config copy is needed.
    views = '\n'.join(line for line in views.splitlines() if 'configs' not in line)
    return f'''
RdRaceDisplay rd_race_display(int mode) {{
    if ((unsigned)mode >= 3) return (RdRaceDisplay){{0}};
    int width = {expression('width')}, height = {expression('height')};
    int distance = {expression('distance')};
    unsigned long long bits = (unsigned long long)({bias}) << 32;
    double depth;
    memcpy(&depth, &bits, sizeof(depth));
    return (RdRaceDisplay){{width, height, {scale_x}, {scale_y}, (int)depth}};
}}
typedef struct {{ double x, y; }} ScreenScaleFactor;
static const {table}
int rd_player_views(RdPlayerView views[2], int width, int height, int size, int split) {{
    if ((unsigned)size >= 4 || (unsigned)split > 1) return 0;
    const ScreenScaleFactor *scale;
    RdPlayerView *player;
    int count = 1 + split, i, projection, g_CameraViewportWidth, g_CameraViewportHeight;
    int half_w, half_h, half_vw, half_vh, three_quarters_w, quarter_w;
{sizes}
{views}
    return count;
}}
'''


def generate(race, scene, hud):
    # Race_InitGraphicsScene uses the full surface, even for split views.
    factors = next(line for line in race.splitlines() if line.startswith('const volatile double g_raceSceneFactors'))
    begin = race.index('    projection = (int32_t)(width * g_raceSceneFactors[1]')
    projection = race[begin:race.index('\n\n', begin)]
    projection = '\n'.join(line for line in projection.splitlines()
                           if line.startswith(('    projection =', '    g_raceProjection')))
    scales = '\n'.join(line for line in race.splitlines()
                       if line.startswith(('    g_raceProjectionScaleX =', '    g_raceProjectionScaleY =')))
    if len(projection.splitlines()) != 4 or len(scales.splitlines()) != 2:
        raise ValueError('Incomplete race projection')
    tables = []
    layouts = []
    for i, name in enumerate(('Compact', 'Standard', 'Wide')):
        names = ['g_raceHud'+prefix+name for prefix in ('AssetTable', 'AssetCoordinate', 'Position')]
        for table in names:
            source = hud if table == 'g_raceHudAssetCoordinateWide' else race
            start = re.search(r'^int32_t '+table+r'\[\d+\] =', source, re.M).start()
            tables.append('static const '+source[start:source.index('};', start)+2])
        branch = race.split('void Race_RebuildHudAssets(void)', 1)[1].split(
            f'if (g_ActiveFontColor == {i}) {{', 1)[1].split('}', 1)[0]
        pitches = [re.search('g_raceHudAsset'+kind+r'Pitch = (\d+);', branch)[1] for kind in ('', 'Tile')]
        layouts.append('    {'+', '.join(pitches+names)+'},')
    selector = '\n'.join(re.findall(r'^    g_raceHudLayoutSelectorTable\[\d+\] = \d+;', scene, re.M))
    if len(selector.splitlines()) != 24:
        raise ValueError('Incomplete HUD layout selector')
    index = next(line for line in race.splitlines() if 'uint32_t index = (mode * 4 + size)' in line)
    body = hud[hud.index('    /* Lap-clock panels'):hud.index('    Race_DrawSpeedometer(player_index);')]
    body = re.sub(r'^ *(?:uint8_t \*racer;|racer = .*;|g_spriteRenderLookup = .*;)\n', '', body, flags=re.M)
    fields = {'374': 'laps', '39c': 'rank', '3a0': 'place', '528': 'finished', '3a4': 'total',
              '3ac': 'current', '3bc': 'splits[0]', '3c4': 'splits[1]', '3cc': 'splits[2]'}
    body = re.sub(r'\*\((?:double|int32_t) \*\)\(racer \+ 0x(\w+)\)', lambda m: 'times->'+fields[m[1]], body)
    body = body.replace(' << 8;', ';')  # The native blitter takes integer pixels.
    body = re.sub(r'g_raceHudAssetHandles\[([^\]]+)\]', r'(\1)', body)
    body = body.replace('sprintf(text,', 'snprintf(text, sizeof(text),')
    literals = '\n'.join('static '+line for line in hud.splitlines() if line.startswith((
        'const double g_hudNoCountdown=', 'char g_hudBlankLapTime[', 'char g_hudPositionFormat[',
        'char g_hudPositionTotalFormat[')))
    return '''#include <rd/core/gfx/hud_layout.h>
#include <rd/core/math/x87_trig.h>
#include <rd/core/gfx/menu_records.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
'''+'\n'.join(tables)+'''
static '''+factors+display_setup(race)+'''
RdRaceProjection rd_race_projection(int width, int height) {
    int32_t projection, g_raceProjectionWidth, g_raceProjectionHeight;
    int32_t g_raceProjectionScaleX, g_raceProjectionScaleY;
'''+projection+'\n'+scales+'''
    return (RdRaceProjection){g_raceProjectionWidth, g_raceProjectionHeight,
                              g_raceProjectionScaleX, g_raceProjectionScaleY};
}
const RdHudLayout rd_hud_layouts[3] = {
'''+'\n'.join(layouts)+'''
};
int rd_select_hud_layout(int mode, int size, int split) {
    if ((unsigned)mode >= 3 || (unsigned)size >= 4 || (unsigned)split >= 2) return -1;
    int32_t g_raceHudLayoutSelectorTable[24];
'''+selector+'\n'+index+'''
    return g_raceHudLayoutSelectorTable[index];
}
'''+literals+'''
#define HUD_EQ_OR_UNORD(a,b) ((a) == (b) || isnan(a))
#define Gfx_DrawDispatch(id, pos, xf) out[count++] = (RdHudReadout){id, (pos)->x, (pos)->y, ""}
#define Race_FormatLapTime(seconds) (rd_race_time(clock, seconds), clock)
#define Font_DrawText(str, id, x, y) do { \\
    out[count] = (RdHudReadout){id, x, y, ""}; \\
    snprintf(out[count++].label, sizeof(out[0].label), "%s", str); \\
} while (0)

int rd_hud_readouts(RdHudReadout out[8], const RdHudTimes *times, int g_ActiveFontColor,
                    int left, int top, int bottom, int g_gameMode, int g_NumRacers,
                    int g_raceOrderingModeFlag, int g_resetEliminationCount, double g_RaceTimer_P2) {
    const RdHudLayout *layout = &rd_hud_layouts[g_ActiveFontColor];
    const int32_t *g_SpeedoPosition = layout->text, *g_raceHudCoordinateTable = layout->coordinates;
    struct { int x, y; } position;
    int count = 0;
    char clock[48], text[32];
'''+body+'''
    return count;
}
'''


if __name__ == '__main__':
    Path(sys.argv[4]).write_text(generate(*(Path(p).read_text() for p in sys.argv[1:4])))
