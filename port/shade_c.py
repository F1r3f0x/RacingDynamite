"""Keep the Windows shade traversal with native-width source and destination addresses."""
from pathlib import Path
import sys

FUNCTIONS = ('Race_ShadeBlit', 'Race_DrawLoadingProgress')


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
#line {first + 1} "decomp/src/race.c"
{body}
const {table}
const {names}
static {factor}
#line {progress + 1} "decomp/src/race.c"
void Race_DrawLoadingProgress(int32_t progress, int32_t text_width, int32_t g_gameWidth,
    const uint8_t *g_pLoadingScreenPicture, const uint8_t *g_pGameSurfaceBuffer,
    uint8_t *g_gameSurfaceBuffer, const uint8_t *g_pShadeTable)
{code}
"""


if __name__ == '__main__':
    Path(sys.argv[2]).write_text(generate(Path(sys.argv[1])))
