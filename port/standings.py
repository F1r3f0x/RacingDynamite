"""Compile the original standings and Pursue decisions against compact racer fields."""
from pathlib import Path
import sys

FUNCTIONS = ('Race_RecalculateStandings', 'Race_UpdateElimination')


def body(src, name):
    start = src.index('{', src.index('void Race_' + name + '(void)'))
    return src[start+1:src.index('\n}', start)]


def generate(src):
    threshold = src[src.index('const volatile double g_raceStandingsThreshold'):src.index('/* @original Race_RecalculateStandings')]
    threshold = threshold.replace('race_standings_before_threshold(void)', 'race_standings_before_threshold(double g_raceOrderingElapsedTime)')
    rank = body(src, 'RecalculateStandings')
    rank = rank.replace('race_standings_before_threshold()', 'race_standings_before_threshold(elapsed)')
    rank = rank.replace('uint8_t *base;', 'RdStanding *base;').replace('RaceStandingFields', 'RdStanding')
    rank = rank.replace('(uint32_t)(n) * 0x484c', '(n)')
    rank = rank.replace('g_raceOrderingResetState =', '*reset =').replace('g_raceOrderingResult =', '*result =')
    rank = rank[:rank.index('                times[index + 1].word[1]')] + (
        '                times[index + 1].value = racer->race_time_snapshot;\n' +
        rank[rank.index('                order[index + 1] = index;'):])
    rank = rank[:rank.index('        index = g_raceOrderingTrackIndex;')] + (
        '        threshold = progress;\n' + rank[rank.index('        racer = STANDING_AT(g_pGameRacerStates, 0);'):])

    formats = '\n'.join('static const ' + line for line in src.splitlines()
                        if line.startswith('char g_raceElimination') and '[]="%s' in line)
    elim = body(src, 'UpdateElimination')
    scale = next(line for line in src.splitlines() if line.startswith('const double g_raceEliminationSpawnScale'))
    # Expose the original packet fields to the native particle pool. Sound
    # uses the first racer's center even when a remote car was eliminated.
    emit = elim[elim.index('    g_raceParticleScratch.type'):elim.index('    *(int32_t *)(racer + 0x528) = 1;')]
    for offset, field in [('48', 'rear_x'), ('08', 'y'), ('50', 'rear_z')]:
        emit = emit.replace('*(double *)(racer + 0x' + offset + ')', 'racer->' + field)
    emit = emit.replace('Race_PublishSceneryParticle((const SceneryParticle *)&g_raceParticleScratch);',
                        'effects->publish(effects->context, &packet);')
    emit = emit.replace('g_raceParticleScratch.', 'packet.')
    sound = emit[emit.index('Race_PlaySpatialSound('):].split(';', 1)[0]
    emit = emit[:emit.index('    racer = (uint8_t *)')] + """
    {
        float sound_z = (float)cars[0].z;
        float sound_x = (float)cars[0].x;
        """ + sound.replace('Race_PlaySpatialSound(', 'effects->sound(effects->context, ') + ';\n    }\n'
    elim = elim[:elim.index('    offset = (uint32_t)victim')] + """
    if ((uint32_t)victim >= (uint32_t)g_NumRacers || cars[victim].blocked) return -1;
    racer = &cars[victim];
""" + emit + elim[elim.index('    *(int32_t *)(racer + 0x528) = 1;'):]
    elim = elim.replace('    uint32_t offset;', '    SceneryParticle packet = {0};').replace('uint8_t *racer;', 'RdEliminationCar *racer;')
    elim = elim.replace('return;', 'return -1;')
    elim = elim.replace('(uint8_t *)g_pGameRacerStates + (uint32_t)i * 18508u', '&cars[i]')
    for addr, name in (('528', 'done'), ('374', 'laps'), ('3a0', 'place'), ('39c', 'rank')):
        elim = elim.replace('*(int32_t *)(racer + 0x' + addr + ')', 'racer->' + name)
    for addr, index in (('528', 0), ('4d74', 1)):
        elim = elim.replace('*(int32_t *)((uint8_t *)g_pGameRacerStates + 0x' + addr + ')', f'cars[{index}].done')
    elim = elim.replace('g_IsSplitScreen == 1 && cars[0]', 'g_IsSplitScreen == 1 && g_NumRacers > 1 && cars[0]')
    elim = elim.replace('*(int32_t *)((uint8_t *)&g_gameSavedSettings + 0x593)', 'language')
    elim = elim[:elim.index('        const char *name =')] + """
        snprintf(text, sizeof(text), fmt, cars[victim].name);
    } else return -1;
""" + elim[elim.index('    if (g_IsSplitScreen != 0)'):]
    elim = elim.replace('Race_AddNotification(', 'effects->notify(effects->context, ')
    elim = elim.replace('    g_raceActiveRacerCount += 1;', '')
    # Results counts finished rows directly.
    elim = elim.replace('                g_raceActiveRacerCount = g_NumRacers;', '')
    elim = elim.replace('g_raceNetworkState[0]', 'network')
    for symbol, field in (('RaceTimer', 'timer'), ('resetShake', 'shake'), ('resetEliminationCount', 'remaining'),
                          ('gameNetworkEventCode', 'event'), ('gameQuittingPlayerIndex', 'quitting'),
                          ('CinematicCameraAngleState', 'angle'), ('leaderDebounceTimer', 'debounce')):
        elim = elim.replace('g_' + symbol, 'state->' + field)
    return f"""#include <rd/core/race/standings.h>
#include <stdio.h>
#include "scenery_particle.h"
static {scale}
static {threshold}
void rd_standings(RdStanding *g_pGameRacerStates, int32_t g_NumRacers, int32_t g_TrackSplineCount,
                  int32_t g_gameMode, double elapsed, const int32_t *g_raceFallbackOrder,
                  int g_raceOrderingModeFlag, int16_t progress, int32_t *result, uint32_t *reset) {{
    if (g_NumRacers < 1 || g_NumRacers > 8) return;
{rank}
}}

{formats}
int rd_eliminate(RdElimination *state, RdEliminationCar *cars, int g_NumRacers,
                 int g_IsSplitScreen, int network, int language, const RdEliminationEffects *effects) {{
    if (g_NumRacers < 1 || g_NumRacers > 8) return -1;
{elim}
    return victim;
}}
"""


if __name__ == '__main__':
    Path(sys.argv[2]).write_text(generate(Path(sys.argv[1]).read_text()))
