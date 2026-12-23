"""Compile contact response from the two Windows ticks after Linux raycasts."""
from pathlib import Path
import re
import sys


def between(source, start, stop):
    first = source.index(start)
    return source[first:source.index(stop, first)]


def fields(code):
    # Bind only the reviewed record accesses. Any new offset fails generation.
    names = {
        '0x08': 'y', '0x20': 'vy', '0x108': 'pitch', '0x110': 'roll', '0x118': 'speed',
        '0x120': 'ground', '0x130': 'air_step', '0x148': 'grip', '0x270': 'airborne',
        '0x274': 'raised', '0x2fc': 'x0', '0x314': 'x1', '0x31c': 'z0', '0x324': 'z1',
        '0x554': 'spin', '0x57c': 'wall', '0x5cc': 'scale', '0x5fc': 'half',
        **{hex(0x150 + i*4): f'material[{i}]' for i in range(4)},
    }
    code = re.sub(r'\*\((?:double|int32_t) \*\)\(racer \+ (0x[0-9a-f]+)\)',
                  lambda m: 's->' + names[m[1]], code)
    return code.replace('s->air_step', '0.01')  # Race_SetupVehicles, racer + 0x130


def grip(source):
    code = between(source, 'if (mat0 >= 0 && mat0 < 0x1e', '\n    for (w = 0; w < 4; ++w)')
    # Local grip lives in an extra scope with the four material reads.
    if code.count('}') == code.count('{') + 1:
        code = code[:code.rindex('}')]
    if code.count('}') != code.count('{'):
        raise ValueError('unbalanced grip block')
    code = re.sub(r' *\b(player|cam) = g_p[^;]+;', '', code)
    return fields(code.replace('*(int32_t *)player', 's->model')
                  .replace('*(int32_t *)(player + 4)', 's->ai')
                  .replace('*(double *)(cam + 0xc4)', 's->traction')
                  .replace('*(double *)(cam + 0xcc)', 's->resistance')
                  .replace('((const double *)&g_raceGhostStyleScores)', 'style')
                  .replace('g_raceTrackStyle', 's->tier'))


def generate(local, remote, ai, ghost):
    constants = re.findall(r'^(?:const double|double) (g_physics\w+.*?;)', local, re.M)
    rank = re.search(r'int32_t g_raceAiModelRankIndex\[11\]=.*?;', ai)[0]
    style = re.search(r'g_raceGhostStyleScores=\{(\{[^}]+\})', ghost)[1]
    wall = between(local, 'above_margin = !', '        ground -= wheel_heights[w];')
    inner = between(local[local.index('const volatile int32_t *hpkt;'):],
                    'if (mat >= 0x0a', '            ground -= wheel_heights[w];')
    fallback = between(local, '        double susp_limit =', '    {\n        double avg_ground')
    # At exactly the suspension limit the executable still uses the ray.
    fallback = fallback.replace('delta >= susp_limit', 'delta > susp_limit')
    fallback = fallback.replace('packets[w][0]', 's->cached[w]')
    # Compare the truncated magnitude without overflowing abs(INT_MIN)
    # or converting an out-of-range plane intersection to a signed integer.
    fallback = fallback.replace('int32_t delta = abs((int32_t)', 'double delta = trunc(fabs(')
    fallback = fallback.replace('wheel_heights[w])));', 'wheel_heights[w]))));')
    # The fallback stores the ground total after all four height subtractions.
    sum_start = '        ground = 0.0;'
    sum_update = '            ground -= wheel_heights[w];'
    assert fallback.count(sum_start) == fallback.count(sum_update) == 1
    fallback = fallback.replace(sum_start, '        rd_ext80_t fallback_ground = RD_EXT80(0.0);')
    fallback = fallback.replace(sum_update, '            fallback_ground -= wheel_heights[w];')
    end = fallback.rindex('    }')
    fallback = fallback[:end] + '        ground = (double)fallback_ground;\n' + fallback[end:]
    tilt = between(local, '        double target_roll, target_pitch;', '        *(double *)(racer + 0x128)')
    # The executable scales only the longitudinal span (replay_contact).
    tilt = tilt.replace('(*(double *)(racer + 0x31c) - *(double *)(racer + 0x324)) * *(double *)(racer + 0x5cc)',
                        '(*(double *)(racer + 0x31c) - *(double *)(racer + 0x324))')
    publish = between(local, '        if (*(int32_t *)(racer + 0x270) == 0 && *(int32_t *)(racer + 0x554)', '        } else if')
    air = between(local, '        } else if (*(double *)(racer + 0x110) <', '\n    }\n\n    if (impact')
    body = '''
#include <rd/core/race/suspension.h>
#include <rd/core/math/x87_trig.h>
#include <math.h>

void rd_suspension(RdSuspension *s, int remote) {
    int w, above_margin = 0, miss_count = 0;
    double ground = 0, side_a = 0, side_b = 0, diag_a = 0, diag_b = 0;
    double wheel_heights[4], fallback_heights[4];
    int mat0 = s->material[0], mat1 = s->material[1], mat2 = s->material[2], mat3 = s->material[3];
    if ((unsigned)s->model >= 11 || (unsigned)s->tier >= 4) return;
    if (remote) {
        ''' + grip(remote) + '''
    } else {
        ''' + grip(local) + '''
    }
    for (w = 0; w < 4; ++w) {
        wheel_heights[w] = s->outer_height[w];
        if (!remote && s->material[w] < 0) continue;
        s->cached[w] = s->material[w];
    }
    if (!remote) {
        for (w = 0; w < 4; ++w) {
            int mat = s->outer[w];
            ''' + fields(wall) + '''
        }
        if (s->half) for (w = 0; w < 4; ++w) {
            int mat = s->material[w];
            ''' + fields(inner) + '''
        }
    }
    for (w = 0; w < 4; ++w) {
        fallback_heights[w] = wheel_heights[w] = s->height[w];
        ground -= wheel_heights[w];
        if (w > 1) side_b += wheel_heights[w]; else side_a += wheel_heights[w];
        if (w == 0 || w == 3) diag_a += wheel_heights[w]; else diag_b += wheel_heights[w];
    }
    if (remote) {
        s->ground = ground * g_contactsQuarter;
        return;
    }
    {
''' + fields(fallback) + '''
    {
''' + fields(tilt) + '''
        s->ground = ground * g_physicsQuarter;
        // Spin advances in the shared terrain event handler.
        if (s->spin) return;
''' + fields(publish + air) + '''
    }
}
'''
    # Degenerate model bounds retain the previous angle on that axis.
    for axis in ('x', 'z'):
        body = body.replace(f'/ span_{axis};', f'/ (span_{axis} ? span_{axis} : 1.0);')
    body = body.replace(
        's->pitch = target_roll;', 'if (s->z0 != s->z1) s->pitch = target_roll;').replace(
        's->roll = target_pitch;', 'if (s->x0 != s->x1) s->roll = target_pitch;')
    tables = [f'static const double {line}' for line in constants if line.split('[')[0].split('=')[0] in body]
    tables.extend(['static const '+rank, 'static const double style[4] = '+style+';',
                   re.search(r'const double g_contactsQuarter.*?;', remote)[0]])
    return body.replace('void rd_suspension', '\n'.join(tables)+'\n\nvoid rd_suspension')


def tilt_precision(body):
    # Preserve x87 extended-precision intermediates from IGN_WIN.EXE at FPCW 0x037f
    # (0x425a6e..0x425b92 for grip/resistance and 0x425c09..0x425dda for tilt).
    edits = {
        '(model_grip * avg_grip) * style[s->tier]':
            '((rd_ext80_t)model_grip * avg_grip) * style[s->tier]',
        '(g_physicsAiGrip[ai_idx] * avg_grip) * base_grip':
            '((rd_ext80_t)g_physicsAiGrip[ai_idx] * avg_grip) * base_grip',
        '(g_physicsGroundGrip[mat2] +':
            '((rd_ext80_t)g_physicsGroundGrip[mat2] +',
        '(g_physicsGroundGrip[mat3] +':
            '((rd_ext80_t)g_physicsGroundGrip[mat3] +',
        'double span_x = fabs((s->x0 - s->x1) * s->scale) / denom;':
            'rd_ext80_t span_x = rd_x87_fabs(((rd_ext80_t)s->x0 - s->x1) * s->scale) / denom;',
        'double span_z = fabs((s->z0 - s->z1)) / denom;':
            'rd_ext80_t span_z = rd_x87_fabs((rd_ext80_t)s->z0 - s->z1) / denom;',
        'double sin_pitch = ((side_b * g_physicsHalf) - (side_a * g_physicsHalf)) / (span_x ? span_x : 1.0);':
            'double sin_pitch = (((rd_ext80_t)side_b * g_physicsHalf) - ((rd_ext80_t)side_a * g_physicsHalf)) / (span_x ? span_x : RD_EXT80(1.0));',
        'sin_roll = ((diag_a * g_physicsHalf) - (diag_b * g_physicsHalf)) / (span_z ? span_z : 1.0);':
            'sin_roll = ((rd_ext80_t)(diag_a * g_physicsHalf) - (rd_ext80_t)(diag_b * g_physicsHalf)) / (span_z ? span_z : RD_EXT80(1.0));',
        'target_pitch = asin(sin_pitch);':
            'target_pitch = rd_x87_asin(sin_pitch);',
        'target_roll = asin(sin_roll * g_physicsAirTurnScale);':
            'target_roll = rd_x87_asin((rd_ext80_t)sin_roll * g_physicsAirTurnScale);',
        'if (target_pitch - s->roll':
            'if ((rd_ext80_t)target_pitch - s->roll',
        'if (target_roll - s->pitch':
            'if ((rd_ext80_t)target_roll - s->pitch',
    }
    for original, adapted in edits.items():
        assert original in body, original
        body = body.replace(original, adapted)
    return body


if __name__ == '__main__':
    Path(sys.argv[-1]).write_text(tilt_precision(generate(*(Path(p).read_text() for p in sys.argv[1:-1]))))
