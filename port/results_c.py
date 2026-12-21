"""Bind the original row animation and shade passes to local board buffers."""
from pathlib import Path
import sys


def generate(race, ui):
    source = race.read_text()
    start = source.index('            g_resetTurbo += 10;')
    step = source[start:source.index('\n        }\n    }', start)]
    # The caller already checked that both local drivers have finished.
    step = step.replace('*(const volatile int32_t *)(g_pGameRacerStates + 0x528)', '1')
    text = ui.read_text()
    end = text.index('    /* Pages 6/7: award')
    banner = text[text.rindex('    if (g_gameResolutionMode == 0) {', 0,
                              text.index('    /* Pages 1..5: top')):end]
    start = text.index('    /* Row shade-blit transitions')
    rows = text[start:text.index('    if (g_raceNetworkState[0] != 2)', start)]
    # The native layer already contains the ghost if eligible and rows have
    # been assigned their display ranks (including championship points).
    rows = rows[:rows.index('        if (g_raceOrderingModeFlag')] + """
        for (i = 0; i < rows; ++i) {
            if ((row_mask & (1u << i)) && """ + rows[rows.index('g_PlayerCarChoice > 0'):]
    return f'''#include <rd/core/results_c.h>
#include "shade_c.h"

void rd_results_step(int *position, int *width, int g_gameMode, int g_raceActiveRacerCount,
                     int g_ghostBestTime, double g_raceTime) {{
    int g_resetRacePosition = *position, g_resetTurbo = *width;
{step}
    *position = g_resetRacePosition;
    *width = g_resetTurbo;
}}

void rd_results_blit(const uint8_t *g_pGameSurfaceBuffer, uint8_t *g_gameSurfaceBuffer,
                     const uint8_t *g_pShadeTable, int g_gameWidth, int g_gameHeight,
                     int g_PlayerCarChoice, int g_gameMode, unsigned row_mask,
                     int g_resetRacePosition, int g_resetTurbo) {{
    const int g_resultsCarPreviewToggle = 1, g_NumRacers = 6;
    const int g_gameResolutionMode = g_gameWidth != 320;
    int i, row_y, row_step;
    if (g_gameWidth < (g_gameResolutionMode ? 640 : 320) ||
        g_gameHeight < (g_gameResolutionMode ? 308 : 198) ||
        g_resetTurbo < 0 || g_resetTurbo > 319) return;
{banner}
{rows}
}}
'''


if __name__ == '__main__':
    Path(sys.argv[3]).write_text(generate(Path(sys.argv[1]), Path(sys.argv[2])))
