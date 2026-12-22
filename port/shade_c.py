"""Keep the Windows shade traversal with native-width source and destination addresses."""
from pathlib import Path
import sys

FUNCTIONS = ('Race_ShadeBlit', 'Race_DrawLoadingProgress', 'Race_DrawLoadingScreen')


def loading_layer(lines):
    # The host has drawn the four corners. The C compositor owns the title
    # pass and both progress strips, using the same panel code as the menu.
    start = lines.index('void Race_DrawLoadingScreen(void)')
    first = lines.index('    sprintf(text, g_logStringFormat, g_raceLocalizedTrackNames[g_gameLanguageId][g_CurrentTrackIndex]);', start)
    last = lines.index('    g_spriteRenderLookup = g_pShadeTable;', first)
    code = '\n'.join(lines[first:last])
    # Both formats are "%s" and the font callbacks consume immutable labels.
    for label in ('g_raceLocalizedTrackNames[g_gameLanguageId][g_CurrentTrackIndex]',
                  'g_raceLocalizedLoadingLabels[g_gameLanguageId]'):
        code = code.replace(f'sprintf(text, g_logStringFormat, {label});', f'text = {label};')
    code = code.replace('    Gfx_ConfigureDispatch(g_pGameSurfaceBuffer, 320, 320, 480, 8);', '')
    code = code.replace('    g_spriteRenderLookup = g_pGameColorLookup;', '')
    code = code.replace('g_FontId_Medium', '1').replace('g_SystemFonts[3]', '3')
    code = code.replace('Font_GetTextWidth(', 'measure(context, ')
    code = code.replace('    Menu_ClearBackgroundNodes();', '    count = 0;')
    code = code.replace('    Menu_DrawBackground(g_pGameSurfaceBuffer, 320);',
                        '    if (!rd_draw_panels(g_pGameSurfaceBuffer, 64000, 320, tiles, panels, count)) return 0;')
    output = []
    count = 0
    for line in code.splitlines():
        if line.startswith('    Menu_AddBackgroundNode('):
            count += 1
            if count > 2:
                raise ValueError('Loading panel array too small')
            line = '    panels[count++] = (RdMenuPanel){' + line.split('(', 1)[1][:-2] + '};'
        elif line == '    count = 0;':
            count = 0
        elif line.startswith('    Font_DrawText('):
            line = '    if (!draw(context, ' + line.split('(', 1)[1][:-1] + ') return 0;'
        output.append(line)
        if line.startswith('    loading_width ='):
            output.append('    if (loading_width <= 0 || loading_width > 159) return 0;')
    assert code.count('Menu_AddBackgroundNode(') == 5 and code.count('Font_DrawText(') == 3
    return """
int32_t rd_loading_layer(uint8_t *frame, uint8_t *g_pGameSurfaceBuffer, const uint8_t *g_pShadeTable,
                         const uint8_t *tiles, int32_t g_gameLanguageId, int32_t g_CurrentTrackIndex,
                         void *context, int32_t (*measure)(void *, const char *, int32_t),
                         int32_t (*draw)(void *, const char *, int32_t, int32_t, int32_t)) {
    enum { g_gameWidth = 320, g_gameHeight = 200 };
    int32_t index, pixels, track_width, loading_width;
    const char *text;
    RdMenuPanel panels[2];
    size_t count;
    if ((uint32_t)g_gameLanguageId >= 6 || (uint32_t)g_CurrentTrackIndex >= 7) return 0;
    memset(g_pGameSurfaceBuffer, 0, 64000);
""" + '\n'.join(output) + """
    return loading_width;
}
"""


def generate(source):
    lines = source.read_text().splitlines()
    first = lines.index('void Race_ShadeBlit(')
    last = lines.index('}', first)
    body = '\n'.join(lines[first:last + 1])
    for old, new in (
        ('uint32_t source_row, destination_row, rows;', 'uintptr_t source_row, destination_row; uint32_t rows;'),
        # Sign extend each wrapped offset before adding it to a native base.
        ('(uint32_t)(uintptr_t)pSrc + (uint32_t)srcTop * srcStride + srcLeft',
         '(uintptr_t)pSrc + (int32_t)((uint32_t)srcTop * srcStride + srcLeft)'),
        ('(uint32_t)(uintptr_t)pDest + (uint32_t)destY * destStride + destX',
         '(uintptr_t)pDest + (int32_t)((uint32_t)destY * destStride + destX)'),
    ):
        if body.count(old) != 1:
            raise ValueError(old)
        body = body.replace(old, new)
    # The caller has already measured the label while drawing its two layers.
    # Pass the live buffers as parameters and leave presentation to the video service.
    labels = lines.index('char g_raceLocalizedLoadingLabels[6][30] = {')
    table = '\n'.join(lines[labels:lines.index('#pragma data_seg()', labels)])
    titles = lines.index('char g_raceLocalizedTrackNames[6][7][15] = {')
    names = '\n'.join(lines[titles:lines.index('#pragma data_seg()', titles)])
    progress = lines.index('void Race_DrawLoadingProgress(int32_t progress)')
    factor = next(line for line in lines if line.startswith('const double g_raceLoadingProgressFactor ='))
    restore = lines.index('    /* Restore only the label area. A previous store can change the picture')
    measure = lines.index('    font = g_FontId_Medium;', restore)
    product = next(i for i in range(measure, len(lines)) if lines[i].startswith('    product ='))
    present = lines.index('    Race_PresentScreen();', product)
    code = '\n'.join(lines[progress + 1:measure] + lines[product:present + 2])
    for declaration in ('    volatile int32_t font;\n', '    uintptr_t label;\n',
                        'text_width, ', '    Race_PresentScreen();\n'):
        if code.count(declaration) != 1:
            raise ValueError(declaration)
        code = code.replace(declaration, '')
    code = code.replace('__int64', 'long long')
    return f"""#include "shade_c.h"
#include <rd/core/gfx/menu_panels.h>
#include <string.h>
#line {first + 1} "decomp/src/race.c"
{body}
static const {table}
static const {names}
{loading_layer(lines)}
static {factor}
#line {progress + 1} "decomp/src/race.c"
void Race_DrawLoadingProgress(int32_t progress, int32_t text_width, int32_t g_gameWidth,
    const uint8_t *g_pLoadingScreenPicture, const uint8_t *g_pGameSurfaceBuffer,
    uint8_t *g_gameSurfaceBuffer, const uint8_t *g_pShadeTable)
{code}
"""


if __name__ == '__main__':
    Path(sys.argv[2]).write_text(generate(Path(sys.argv[1])))
