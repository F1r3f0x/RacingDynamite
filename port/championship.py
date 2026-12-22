"""Bind the championship branch of Race_SaveGhostAndStandings to per-race arrays."""
from pathlib import Path
import re
import struct
import sys


def generate(race, save):
    sequence = race.read_text().split('g_raceTrackSequence[28] = ', 1)[1].split(';', 1)[0]
    source = save.read_text()
    awards = re.search(r'g_raceGhostStyleScores=\{\{[^}]+\},\{([^}]+)\}\};', source)[1]
    last_grip = re.search(r'g_raceGhostStyleScores=\{\{([^}]+)', source)[1].split(',')[-1]
    zero_word = struct.unpack('<II', struct.pack('<d', float(last_grip)))[1]
    assert len(awards.split(',')) == 8 and len(sequence.split(',')) == 28
    # Results::advance has already selected this branch. Replace the two
    # Windows byte-stride walks with the corresponding typed finish slots.
    body = source.split('g_resetTrack > g_CurrentTrackIndex) {', 1)[1].split('\n    }\n    Race_SaveSettings();')[0]
    assert body.count('*(int32_t *)(racer + 0x3a0)') == 2
    body = body.replace('*(int32_t *)(racer + 0x3a0)', 'places[i]')
    body = re.sub(r' +racer = g_pGameRacerStates;\n', '', body).replace(', racer += 0x484c', '')
    body = body.replace('g_gameSavedSettings.track_index', 'stage').replace('g_gameSavedSettings.driver_order', 'order')
    body = body.replace('g_ghostSavePointWords[rank]', 'rd_finish_points(rank)')
    return f'''#include <rd/core/championship.h>
const int32_t rd_course_sequence[28] = {sequence};

int32_t rd_finish_points(int32_t rank)
{{
    static const int32_t awards[] = {{{awards}}};
    // Only completed places in a six-car race score points.
    return rank >= 1 && rank <= 6 ? awards[rank - 1] : 0;
}}

int32_t rd_board_points(int32_t rank)
{{
    // race_ghost_scores.h places slot zero over the high word of grip[3].
    // This lookup is for the display scratch table only.
    return rank == 0 ? {zero_word} : rd_finish_points(rank);
}}

int32_t rd_advance_round(int32_t stage, int32_t racers, const int32_t *places,
                         int32_t *g_resetSavedPositions, int32_t *order)
{{
    const int32_t *racer_count = &racers;
    int32_t progress, count, rank, i;
{body}
    return stage;
}}
'''


if __name__ == '__main__':
    Path(sys.argv[3]).write_text(generate(Path(sys.argv[1]), Path(sys.argv[2])))
