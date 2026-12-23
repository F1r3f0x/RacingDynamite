"""Bind the original gradient builder and wave rasterizers to caller-owned buffers."""
from pathlib import Path
import sys


def routine(src, signature):
    return src.split(signature, 1)[1].split('\n}', 1)[0] + '\n}\n'


platform, menu, race, output = map(Path, sys.argv[1:])
builder = routine(platform.read_text(), 'void Game_InitViewGradientTable(void) {')
builder = builder.replace('    g_gameViewGradientTable = (uint8_t *)Mem_Calloc(g_gameMainPoolId, 324000);', '')
code = """#include <rd/core/math/x87_trig.h>
#include <math.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define GRADIENT_PIXEL(column, offset) g_gameViewGradientTable[(offset) + (column)]
void rd_wave_build(uint8_t *g_gameViewGradientTable) {
""" + builder

for page, src in [('Menu', menu.read_text()), ('Race', race.read_text())]:
    name = f'const double g_{page.lower()}WaveCoefficients'
    code += 'static ' + name + src.split(name, 1)[1].split(';', 1)[0] + ';\n'
    body = routine(src, f'void {page}_DrawTransitionWave(').split('{', 1)[1]
    # No PE pointer slots. The tables are read-only and SDL services audio separately.
    body = body.replace('__int64', 'long long').replace('*(uint8_t *volatile *)&', '')
    body = body.replace('uint8_t *volatile surface, *volatile gradient', 'uint8_t *volatile surface; const uint8_t *volatile gradient')
    body = body.replace('    uint8_t *volatile gradient', '    const uint8_t *volatile gradient')
    if page == 'Menu':
        code += """
typedef struct { int32_t width, height; } ScreenResolution;
void rd_wave_menu(uint8_t *g_menuFrameBuffer, int32_t w, int32_t h,
                  const uint8_t *g_menuShadeTablePtr, const uint8_t *g_gameViewGradientTable,
                  volatile double progress) {
    ScreenResolution g_screenResolutions[] = {{w, h}};
    int32_t g_menuResolutionMode = 0;
"""
        body = body.replace('    Menu_UpdateAudio();', '')
    else:
        # The live race uses x87 extended precision through the integer
        # conversion of the gradient row. A rounded double can move the edge.
        body = body.replace('double normalized, arc;', 'rd_ext80_t normalized, arc;')
        body = body.replace('factors[2] * radius', '(rd_ext80_t)factors[2] * radius')
        body = body.replace('asin(normalized)', 'rd_x87_asin(normalized)').replace('cos(arc)', 'rd_x87_cos(arc)')
        code += """
void rd_wave_race(uint8_t *g_gameSurfaceBuffer, int32_t g_gameWidth, int32_t g_gameHeight,
                  const uint8_t *g_pShadeTable, const uint8_t *g_gameViewGradientTable,
                  int32_t progress) {
"""
    code += body
code += '#ifdef __cplusplus\n}\n#endif\n'
output.write_text(code)
