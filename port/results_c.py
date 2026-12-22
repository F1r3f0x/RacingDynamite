"""Bind the original row animation and shade passes to local board buffers."""
from pathlib import Path
import re
import sys
from textwrap import dedent, indent


def board_tables(ui, text):
    helpers = ui.with_name('race_results_helpers.c').read_text()
    for source, names in [(helpers, ('Title', 'PlayAgain', 'WaitingHost', 'Continue')),
                          (text, ('TrackScore', 'TotalScore', 'Completed', 'Advance'))]:
        for name in names:
            start = source.index('char g_results'+name+'[6]')
            yield 'static const ' + source[start:source.index('};', start)+2]

    # Read the three sets of badge and panel positions in original draw order.
    start = text.index('        row_y = 0x28;', text.index('/* Page 0 -> 1:'))
    first = text[start:text.index('                if (g_raceOrderingModeFlag', start)]
    points = text[text.index('static void results_draw_points_rows'):text.index('static void results_capture_rank_order')]
    for name, body in [('pursue', first.split('} else {')[0]), ('times', first.split('} else {')[1]),
                       ('points', points)]:
        badge = re.search(r'(?:position\.|pos->)x = (0x[0-9a-f]+);', body)[1]
        panels = re.findall(r'Menu_AddBackgroundNode\((0x[0-9a-f]+), 0, (0x[0-9a-f]+), row_y, 0\)', body)
        if name == 'pursue':
            panels.append(('0', '0'))
        (x, w), (sx, sw) = panels
        yield f'static const RdBoardLayout {name}_layout = {{{badge} >> 8, {x}, {w}, {sx}, {sw}}};'


def generate(race, ui):
    source = race.read_text()
    # Supply the caller's prior stack word explicitly. No uninitialized
    # storage or 32-bit pointers cross the native boundary.
    start = source.index('int32_t Race_UpdateLeader(void)')
    leader = source[source.index('    int32_t mode, rank,', start):source.index('\n}', start)]
    leader = leader.replace('*count', 'count')
    leader = leader.replace('        racer = g_pGameRacerStates;\n', '')
    leader = leader.replace('            racer += 0x484c;\n', '')
    for offset, field in [('0x528', 'finished'), ('0x39c', 'rank')]:
        leader = leader.replace(f'*(const volatile int32_t *)(racer + {offset})', f'racers[index].{field}')
    start = source.index('            g_resetTurbo += 10;')
    step = source[start:source.index('\n        }\n    }', start)]
    # The caller already checked that both local drivers have finished.
    step = step.replace('*(const volatile int32_t *)(g_pGameRacerStates + 0x528)', '1')
    text = ui.read_text()
    tables = '\n'.join(board_tables(ui, text))
    start = text.index('        for (i = 0; i < g_NumRacers;', text.index('/* Refresh standings rows'))
    end = text.index('        if (g_raceActiveRacerCount', start)
    totals = text[start:end]
    totals = totals[:totals.index('            uint8_t *racer')] + '            int32_t place = places[i];\n' + totals[totals.index('            uint32_t saved'):]
    totals = totals.replace('g_ghostSavePointWords[place]', 'rd_board_points(place)')
    start = text.index('            for (pass = g_NumRacers;', end)
    totals += indent(dedent(text[start:text.index('\n        }', start)]), '        ')
    totals = totals.replace('frame.', 'frame->')
    # Page 6 sorts equal totals in driver order before applying promotions.
    start = text.index('            for (pass = g_NumRacers;', text.index('/* Page 6 -> 7:'))
    sort = text[start:text.index('            if (g_resultsRankedPlayers[0]', start)]
    award = text[text.index('                if (*(int32_t *)(settings + 0xf3)', start):
                 text.index('\n            }\n        }\n    }', start)]
    for offset, field in [('0xf3', 'stage'), ('0xc', '(*tier)'), ('0x587', '(*limit)'), ('0x58b', '(*bonus)')]:
        award = award.replace('*(int32_t *)(settings + ' + offset + ')', field)
    assert 'settings +' not in award
    end = text.index('    /* Pages 6/7: award')
    banner = text[text.rindex('    if (g_gameResolutionMode == 0) {', 0,
                              text.index('    /* Pages 1..5: top')):end]
    start = text.index('    /* Row shade-blit transitions')
    rows = text[start:text.index('    if (g_raceNetworkState[0] != 2)', start)]
    # The ghost is already drawn on the layer, even while the viewport
    # still shows only one row. Preserve the integer seconds comparison.
    ghost = rows[rows.index('        if (g_raceOrderingModeFlag'):rows.index('        for (i = 0;')]
    ghost = ghost.replace('results_le_or_unord((double)(g_ghostBestTime / 100), g_raceTime)',
                          '!((double)(g_ghostBestTime / 100) > g_raceTime)')
    rows = rows[:rows.index('        if (g_raceOrderingModeFlag')] + """
        for (i = 0; i < rows; ++i) {
            if ((row_mask & (1u << i)) && """ + rows[rows.index('g_PlayerCarChoice > 0'):]
    return f'''#include <rd/core/results_c.h>
#include <rd/core/championship.h>
#include "shade_c.h"
{tables}

int32_t rd_update_leader(const RdLeaderEntry *racers, int32_t count, int32_t g_gameMode,
                         int32_t prior, int32_t *leader, int32_t *timer) {{
{leader}
}}

unsigned rd_ghost_rows(int g_ghostBestTime, double g_raceTime) {{
    const int g_raceOrderingModeFlag = 1;
    int rows = 1;
{indent(dedent(ghost.rstrip()), '    ')}
    return (1u << rows) - 1;
}}

RdBoardLayout rd_board_layout(int points, int pursue) {{
    return points ? points_layout : pursue ? pursue_layout : times_layout;
}}

RdBoardText rd_board_text(unsigned lang, int page, int mode, int network, int qualified, int last) {{
    if (lang >= 6) lang = 5;
    RdBoardText text = {{g_resultsTitle[lang], g_resultsContinue[lang]}};
    if (page == 1) {{
        if (network == 4) text.prompt = g_resultsWaitingHost[lang];
        else if (mode) text.prompt = g_resultsPlayAgain[lang];
    }} else if (page == 3) {{
        text.title = g_resultsTrackScore[lang];
    }} else {{
        text.title = g_resultsTotalScore[lang];
        if (page == 5 && qualified)
            text.prompt = last ? g_resultsCompleted[lang] : g_resultsAdvance[lang];
    }}
    return text;
}}

void rd_board_totals(RdBoardTotals *frame, int g_NumRacers, const int32_t *places,
                     const int32_t *g_resetSavedPositions) {{
    int i, j, pass;
    if (g_NumRacers < 1 || g_NumRacers > 6) return;
{indent(dedent(totals), '    ')}
}}

int rd_results_rank(int driver, int g_NumRacers, int32_t *g_resultsTotalPoints) {{
    int g_resultsRankedPlayers[8], pass, j;
    if (driver < 0 || driver >= g_NumRacers || g_NumRacers > 8) return 0;
    for (j = 0; j < g_NumRacers; ++j) g_resultsRankedPlayers[j] = j;
{indent(dedent(sort.rstrip()), '    ')}
    for (j = 0; j < g_NumRacers; ++j)
        if (g_resultsRankedPlayers[j] == driver) return j + 1;
    return 0;
}}

void rd_results_promote(int stage, int32_t *tier, uint32_t *limit, uint32_t *bonus) {{
{indent(dedent(award), '    ')}
}}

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
