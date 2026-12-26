"""Adapt Windows spline geometry to the engine's native rows and decoded mesh fields."""
from pathlib import Path
import sys

FUNCTIONS = ('Menu_ComputeTrackCentroid', 'Menu_FindTrackSplineNode', 'Race_LoadTrackSplines', 'Race_UpdateAiController', 'Race_SetupAiOpponents')


def generate(source):
    menu = source.with_name('menu.c').read_text()
    loader = source.read_text()

    def block(text, first, after):
        i = text.index(first)
        return text[i:text.index(after, i)]

    yield '''#include "spline_c.h"
#include <rd/core/math/x87_trig.h>
#include "track_spline_load.h"
#include <math.h>
#include <string.h>'''
    yield block(menu, '#pragma pack(push, 4)\ntypedef struct MenuSplineModelView', 'typedef char MenuSplineRoadLayout')
    yield '''
void rd_track_centroid(const void *vertices_data, int32_t vertex_count, const void *triangles_data,
                       int32_t triangle_count, const int32_t world_coords[3], int32_t center[2])
{
    MenuSplineModelView header = {vertex_count, triangle_count};
    const MenuSplineModelView *g_pTrackModelHeader = &header;
    const int32_t *g_pTrackWorldCoords = world_coords;
    int32_t g_FilteredTriangles[50], g_MatchedVertices[50];
    int32_t g_NumFilteredTriangles, g_NumMatchedVertices;
    int32_t *g_FilteredTrianglesCursor, *g_MatchedVerticesCursor;
    MenuSplineTriangleView face;
    MenuSplineVertexView point;
#define g_AverageTrackPositionX center[0]
#define g_AverageTrackPositionZ center[1]
'''
    # Read the C++ vertex and polygon representations through memcpy. A
    # decoded mesh has no unaligned fields or 32-bit application pointers.
    body = block(menu, 'void Menu_ComputeTrackCentroid(void)', '\n}').split('{', 1)[1]
    body = body.replace('*triangles, *triangle;', '*triangle = &face;')
    body = body.replace('    const volatile MenuSplineVertexView * volatile vertices;\n', '')
    body = body.replace('*vertex;', '*vertex = &point;')
    for line in body.splitlines():
        if 'triangles = *(' in line or 'vertices = *(' in line:
            continue
        if 'triangle = (const volatile' in line:
            offset = line.split('(uintptr_t)triangles + ')[1].split(');')[0]
            indent = line[:len(line)-len(line.lstrip())]
            line = f'{indent}memcpy(&face, (const uint8_t *)triangles_data + {offset}, sizeof(face));'
        if 'vertex = (const volatile' in line:
            line = '            memcpy(&point, (const uint8_t *)vertices_data + (uint32_t)index * 12u, sizeof(point));'
        yield line
    yield '''}
#undef g_AverageTrackPositionX
#undef g_AverageTrackPositionZ'''

    # Keep the search and the Canada exception. Resolve Windows pointer
    # loads against native rows and bound a malformed all-marker cycle.
    body = block(menu, 'void Menu_FindTrackSplineNode(int16_t section_idx', '\n}')
    yield '''
int rd_find_spline(const void *rows, RdSplineRead read, int32_t g_TrackSplineCount,
                   int32_t g_CurrentTrackIndex, int16_t section_idx, int16_t rail_idx,
                   int16_t step_dir, int16_t result[2])
{
    int attempts = 2 * g_TrackSplineCount;
    int32_t count;'''
    yield block(body, '    volatile int32_t *count_word', '    uint32_t section_offset').replace(
        'volatile uint16_t *count_low = (volatile uint16_t *)&g_TrackSplineCount;',
        'uint16_t low = (uint16_t)g_TrackSplineCount; const uint16_t *count_low = &low;')
    yield block(body, '    count = *count_word;', '        section_offset =')
    yield '''        if (!attempts--) return 0;
        if (!read(rows, section, rail)) rail = (uint16_t)(1u - rail);
        if (read(rows, section, rail) != 2) goto advance_section;
        if (!read(rows, section, 1) && read(rows, previous, 1)) goto advance_section;'''
    yield block(body, '        if (*(volatile int32_t *)&g_CurrentTrackIndex', '    *(volatile int16_t *)&g_SplineResultSection')
    yield '''    result[0] = (int16_t)section;
    result[1] = (int16_t)rail;
    return 1;
}'''

    yield block(loader, '#define MODEL_TUNING_ROW', 'char g_trackSplineTriPathFormat').replace(
        '#pragma data_seg(".RTEXT$2")', '').replace('#pragma data_seg()', '')
    # Keep the original tier branches and all nine model fields. Player
    # selection already resolved the 76-byte stride, and mutable passing
    # values are per world instead of being written into the common table.
    tuning = block(loader, '        if (g_gameSavedSettings.difficulty_tier', '        player_offset+=')
    tuning = tuning.replace('g_gameSavedSettings.difficulty_tier', 'tier').replace('model=PLAYER_MODEL;', '')
    tuning = tuning.replace('*(volatile double *)(STATS+stats_offset)', 'out->tuning_params[0]')
    tuning = tuning.replace('*(volatile int32_t *)(STATS+stats_offset+72)', 'out->model_setting')
    for i, offset in enumerate((0, 8, 16, 24, 32, 40, 56, 64)):
        field = f'tuning_params[{i}]' if i < 6 else ('curve_influence' if i == 6 else 'slope_influence')
        tuning = tuning.replace(f'COPY_TUNING({i},{offset})', f'out->{field}=g_trackSplineModelTuning[model].values[{i}].value')
    yield '''
void rd_spline_stats(int model, int tier, const double *passing, RdSplineStats *out)
{
    memset(out, 0, sizeof(*out));'''
    yield tuning
    yield '''    if (passing) out->tuning_params[5] = passing[model];
}
uint32_t rd_spline_seed(double position_x)
{
    // Sign extend the low word of the truncated first racer's X position.
    // The x87 indefinite integer also has a zero low word.
    double x = trunc(position_x);
    return x >= -2147483648. && x < 2147483648. ? (uint32_t)(int16_t)(int32_t)x : 0u;
}'''
    setup = source.with_name('race_ai_setup.c').read_text()
    tables = block(setup, 'int32_t g_raceAiPreferredModels', 'typedef char RaceAiCode4')
    for line in tables.splitlines():
        if line.startswith('#pragma'):
            continue
        if line.startswith(('int32_t ', 'char ')):
            line = 'static const ' + line
        if line.startswith('const double '):
            line = 'static ' + line
        yield line
    # Native rows replace byte offsets into two Windows allocations. Keep the
    # mutable sixth tuning value per model, separate from the shared defaults.
    body = setup[setup.index('    int32_t occupied'):setup.rindex('}')]
    body = body.replace('(volatile int32_t *)(g_pGamePlayers + i * 0x4c)', 'rows[i].player')
    body = body.replace('(volatile int32_t *)(g_pGameRacerStates + i * 0x484c + 0x524)', '&rows[i].adjustment')
    body = body.replace('sprintf((char *)player + 0x3c, g_logStringFormat, g_raceAiModelCodes[player[0]])',
                        'memcpy(rows[i].name, g_raceAiModelCodes[player[0]], 4)')
    body = body.replace('g_trackSplineModelTuning[player[0]].values[5].value', 'passing[player[0]]')
    body = body.replace('model = preferences[alternate++];',
                        'if (alternate >= 10) return 0;\n                model = preferences[alternate++];')
    yield """
int rd_setup_opponents(RdOpponent *rows, int g_NumRacers, int g_raceTrackStyle, double passing[11])
{
    if (g_NumRacers < 0 || g_NumRacers > 8 || g_raceTrackStyle < 0 || g_raceTrackStyle > 3)
        return 0;
    for (int k = 0; k < 11; ++k)
        if (!passing[k]) passing[k] = g_trackSplineModelTuning[k].values[5].value;
"""
    yield body
    yield '    return 1;\n}'
    ai = source.with_name('race_ai_control.c').read_text()
    views = (source.parent.parent / 'include/race_ai_control.h').read_text()
    yield block(views, 'typedef struct RaceAiDecisionPoint', '#pragma pack(pop)')
    steering = block(ai, '        rel_hdg =', '        cur_err =') + block(
        ai, '            steering = ((curvature', '\n        }')
    passing = block(ai, '            double ov_range;', '\n        }')
    passing = passing.replace('*(double *)(stats + 0x28)', 'range_factor').replace(
        '*(double *)(g_pRacerStats + (uint32_t)nearest * 0x7cu + 0x58)', 'progress')
    # Follow the executable for zero angle (0x4144cb) and both edge
    # comparisons (0x414561..0x41458d). The reconstructed C reverses them.
    passing = passing.replace('ang <= g_aiControlZero', 'ang < g_aiControlZero').replace(
        'OppositeLine && ov_steer >', 'OppositeLine && ov_steer <').replace(
        '>= g_aiControlSameLine && ov_steer <', '> g_aiControlSameLine && ov_steer >')
    for line in ai.splitlines():
        if line.startswith('const double ') and line.split()[2].split('=')[0] in steering + passing:
            yield 'static ' + line
            continue
        if line.startswith(('const double g_aiControlDecision', 'const double g_aiControlRandomScale=',
                            'const double g_aiControlNoSpeedLimit=', 'const double g_aiControlSpecialSpeedLimit=',
                            'const double g_aiControlHalf=', 'const double g_aiControlKphScale=')):
            yield 'static ' + line
    yield '''
double rd_ai_steering(double steer_ang, double yaw, double motion, double curvature,
                      int model_id, int diff_level, double *heading)
{
    double rel_hdg, blend_hdg, diff_hdg, aim_err, steering;'''
    yield steering.replace('*(double *)(racer + 0x100)', 'motion').replace(
        '*(double *)(racer + 0xf8)', 'yaw')
    yield '''    *heading = blend_hdg;
    return steering;
}'''
    yield '''
double rd_ai_pass(double steering, double curvature, double angle, double range_factor,
                  double nearest_dist, double progress)
{
    double ang = angle + g_aiControlHalfPi;'''
    yield passing
    yield '''    return steering;
}'''
    tables = block(ai, 'int16_t g_aiLookaheadOffsets', '#pragma data_seg()')
    yield tables.replace('int16_t g_aiLookahead', 'const int16_t g_aiLookahead').replace(
        'RaceAiDecisionPoint g_', 'static const RaceAiDecisionPoint g_').replace(
        'RaceAiSpeedLimit g_', 'static const RaceAiSpeedLimit g_')
    yield '''static int spline_order(int track) {
    int16_t g_trackSplineOrder[7];'''
    yield block(loader, '    g_trackSplineOrder[5]=', '    g_pRacerStats=')
    yield '''    return g_trackSplineOrder[track];
}
void rd_ai_choose_fork(int g_CurrentTrackIndex, int abs_sec, double bias, double *roll_out,
                       int16_t *rail, int16_t *mode, uint32_t *seed, int32_t (*draw)(uint32_t *))
{
    int i;'''
    ai = ai.replace('g_trackSplineOrder[g_CurrentTrackIndex]', 'spline_order(g_CurrentTrackIndex)')
    fork = block(ai, '        int32_t ord_track = spline_order', '\n    }')
    for slot, field in [('int16_t *)(stats + 0x66)', '*mode'), ('int16_t *)(stats + 0x64)', '*rail'),
                        ('double *)(stats + 0x6c)', '*roll_out'), ('double *)(stats + 0x20)', 'bias')]:
        fork = fork.replace('*(' + slot, field)
    yield fork.replace('rand()', 'draw(seed)')
    yield '''}
int rd_ai_speed_limit(int g_CurrentTrackIndex, int signed_sec, double speed, double metric, int *braking)
{
    int brake = 0;
    double speed_limit = g_aiControlNoSpeedLimit;'''
    limit = block(ai, '        int32_t ord_track = spline_order(g_CurrentTrackIndex);\n        int32_t even_sec',
                  '    diff_level =')
    yield '    {'
    yield limit.replace('*(double *)(g_pVehicleCameraStates + cam_off + 0x98)', 'speed').replace(
        '*(double *)(racer + 0x118)', 'metric')
    yield '''    *braking = brake;
    return (int)speed_limit;
}'''
    yield block(loader, '#define TRACK_ADD', '#define ROAD_AT')
    # Decode the byte offsets into array indices. The 75-byte Windows node
    # puts its first int32 at offset two and cannot be dereferenced as int32*.
    # Keep the inset sum at x87 precision until its integer conversion.
    yield r'''
#define WRITE_HEADING(offset,dy,dx) heading[((offset)-42)/4] = (float)atan2((double)(dy), (double)(dx))
#define WRITE_INSET(out,coord,angle,fn) inset[((out)-26)/4] = (int32_t)( \
    (rd_ext80_t)coordinates[((coord)-2)/4] + rd_x87_##fn((rd_ext80_t)heading[((angle)-42)/4]) * g_trackSplineInsetRadius)
'''
    yield block(loader, '#define COMPLETE_DIRECTIONS()', '\n\n')
    yield '''
void rd_spline_directions(const int32_t start[3], const int32_t end[3],
                          const int32_t next_start[3], const int32_t next_end[3],
                          float heading[8], int32_t inset[4])
{
    const int32_t coordinates[] = {start[0], start[1], start[2], end[0], end[1], end[2]};
    const TrackSplineNode first = {.x=start[0], .y=start[1], .z=start[2],
                                    .end_x=end[0], .end_y=end[1], .end_z=end[2]};
    const TrackSplineNode second = {.x=next_start[0], .y=next_start[1], .z=next_start[2],
                                     .end_x=next_end[0], .end_y=next_end[1], .end_z=next_end[2]};
    const TrackSplineNode *node = &first, *next = &second;
    COMPLETE_DIRECTIONS();
}'''


if __name__ == '__main__':
    import re
    emitted = '\n'.join(generate(Path(sys.argv[1]))) + '\n'
    emitted = re.sub(
        r'\bvolatile (MenuSplineTriangleView|MenuSplineVertexView|uint8_t|uint32_t|uint16_t|int32_t|int16_t)\b',
        r'\1',
        emitted,
    )
    emitted = re.sub(r'\bconst volatile (double|float)\b', r'const \1', emitted)
    Path(sys.argv[2]).write_text(emitted)
