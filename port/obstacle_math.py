"""Build portable collision functions embedded in the Win32 race.c owner."""
from pathlib import Path
import re
import sys
from textwrap import dedent, indent

FUNCTIONS = ('Menu_SignDouble', 'Race_ReflectVelocityOnNormal', 'Race_FindPolygonEdgeContacts',
             'Race_CollisionFloatSignBits', 'Race_SolveCollisionImpulse',
             'Race_IntegrateVehicleDynamics', 'Race_TransformFourPoints', 'Race_ResolveVehiclePairResponse',
             'Race_FindVehiclePairContacts', 'Race_ApplySceneCollisionResponse',
             'Race_FindSegmentQuadContacts', 'Race_CaptureImpactParticles', 'Race_UpdateCheckpointCollisions',
             'Race_SpawnScenerySourceParticles')

PREAMBLE = """#include "obstacle_math.h"
#include <rd/core/race/contact.h>
#include <stddef.h>
#include <stdint.h>
#include <math.h>

typedef RaceCollisionMathState RaceDynamicsCameraView;
_Static_assert(sizeof(RaceCollisionMathState) == 0x1d0, "camera stride");
_Static_assert(offsetof(RaceCollisionMathState, x) == 0x68, "position");
_Static_assert(offsetof(RaceCollisionMathState, steering) == 0xac, "steering");
_Static_assert(offsetof(RaceCollisionMathState, drift_mode) == 0xd4, "drift");
_Static_assert(offsetof(RaceCollisionMathState, local_x) == 0xf0, "bounds");
_Static_assert(offsetof(RaceCollisionMathState, impact) == 0x1b8, "impact");
#include <rd/core/math/sign.h>
#define __cdecl
#define Math_SignDouble rd_math_sign
_Static_assert(sizeof(RaceCollisionPoint) == 8, "point");
_Static_assert(sizeof(RaceCollisionReflection) == 48, "reflection");
_Static_assert(sizeof(RaceCollisionImpulseBody) == 52, "impulse");
static _Thread_local volatile float g_raceCollisionContactZ[8], g_raceCollisionContactX[8];
static _Thread_local volatile float g_raceCollisionCenterX, g_raceCollisionCenterZ, g_raceCollisionAngle;
"""


def generate(source):
    lines = source.read_text().splitlines()
    yield PREAMBLE
    menu = source.with_name('menu.c').read_text().splitlines()
    yield next(s for s in menu if s.startswith('const double g_menuSignZero ='))
    for line in lines:
        if line.startswith(('const double g_raceCollision', 'volatile int32_t g_raceCollisionPairEdges',
                            'volatile int32_t g_raceCollisionSceneEdges')):
            yield 'static ' + line
        if line.startswith(('extern volatile double g_raceCollisionPair', 'extern volatile double g_raceCollisionScene')):
            yield line.replace('extern ', 'static _Thread_local ')
    impact = ('Average', 'VolumeScale', 'ContactFixed', 'Fixed', 'Spread', 'Bias', 'SpinRange', 'SpinBias')
    for name in ('g_raceImpulseOne', 'g_raceImpulseRestitution', 'g_raceCollisionParallelZero',
                 *('g_raceCollision' + key for key in impact)):
        line, = (s for s in lines if s.startswith('const volatile ') and f' {name} = ' in s)
        yield line
    for name in FUNCTIONS:
        owner = menu if name == 'Menu_SignDouble' else lines
        start, = (i for i, s in enumerate(owner) if s.startswith(('void ', 'int ', 'int32_t ')) and f' {name}(' in s)
        # Only top-level closing braces are unindented in the reviewed functions.
        stop = owner.index('}', start)
        body = '\n'.join(owner[start:stop + 1])
        if body.count('{') != body.count('}') or '\n{\n' not in body:
            raise ValueError(name)
        # The x87 polygon products retain double precision until assignment.
        # The impulse routine needs source precision at the mass addition.
        if name == "Race_FindPolygonEdgeContacts":
            # At game precision the two sums stay binary64 until the loop
            # exits. Windows spills each to binary32 before the divide.
            body = body.replace('float sum_x = 0.0f, sum_z = 0.0f, max_d2',
                                'double sum_x = 0, sum_z = 0; float max_d2')
            for axis in 'xz':
                body = body.replace(f'= sum_{axis} /', f'= (float)sum_{axis} /')
            assert 'double sum_x' in body and body.count('= (float)sum_') == 2
            # Promote the input operands, retaining the explicit float spills
            # for the edge differences, products and contact coordinates.
            for item in ('ax, az, to_ax, to_az', 'cx, cz, to_cx, to_cz'):
                body = body.replace(f'float {item}, edge_', f'double {item}; float edge_')
            for item in ('z_work', 'ab_x', 'dx', 'dz'):
                body = body.replace(f'{item} * ', f'(double){item} * ')
            for axis in 'XZ':
                body = body.replace(f'(double)(g_raceCollisionContact{axis}[far_a]',
                                    f'((double)g_raceCollisionContact{axis}[far_a]')
        if name == "Race_CollisionFloatSignBits":
            # VC4.2 lowers this pair of comparisons to integer sign tests.
            # Both zeros return zero, NaNs retain their sign bit.
            body = body.replace('if (val < 0.0f)', 'if (val != 0.0f && signbit(val))')
            body = body.replace('if (val > 0.0f)', 'if (val != 0.0f)')
            assert 'signbit(val)' in body
        if name == 'Race_IntegrateVehicleDynamics':
            body = integrate_precision(body)
        if name in ('Race_FindVehiclePairContacts', 'Race_FindSegmentQuadContacts'):
            endpoints = (('a0x', 'a0z', 'b0x', 'b0z') if name == 'Race_FindVehiclePairContacts'
                         else ('x1', 'z1', 'ax', 'az'))
            body = contact_precision(body, endpoints)
        if name == 'Race_TransformFourPoints':
            # The trigonometric results spill, and the rotated offsets stay
            # extended through the four coordinate stores at 40FF5C..40FF7E.
            body = body.replace('double angle, local_x, local_z, rotated_x, rotated_z;',
                                'double angle, local_x, local_z;\n    long double rotated_x, rotated_z;')
            body = body.replace('rotated_x = cosine * local_x - sine * local_z;',
                                'rotated_x = (long double)cosine * local_x - (long double)sine * local_z;')
            body = body.replace('rotated_z = sine * local_x + cosine * local_z;',
                                'rotated_z = (long double)sine * local_x + (long double)cosine * local_z;')
        if name == 'Race_CaptureImpactParticles':
            yield '#include "impact_adapter.h"'
        if name == 'Race_SpawnScenerySourceParticles':
            for line in lines:
                if line.startswith('const volatile double g_raceScenery'):
                    yield 'static ' + line
            yield scenery_source(body)
            continue
        if name == 'Race_UpdateCheckpointCollisions':
            for line in lines:
                if line.startswith(('const double g_raceCheckpoint', 'const float g_raceCheckpoint')):
                    yield 'static ' + line
            yield from checkpoints(body)
            continue
        filename = 'menu.c' if owner is menu else 'race.c'
        yield f'#line {start + 1} "decomp/src/{filename}"'
        yield body


def integrate_precision(body):
    # Preserve the x87 intermediates in the original C integrator. Cast the
    # explicit binary64 saves before reusing those values in later expressions.
    body = re.sub(r'\b(sin|cos|tan|atan|atan2|sqrt|fabs)\(', r'\1l(', body)
    edits = {
        'double tan_pitch, tan_roll, cos_h, sin_h;': 'long double tan_pitch, tan_roll, cos_h, sin_h;',
        'double perp = state->heading': 'long double perp = state->heading',
        'perp = state->heading +': 'perp = (long double)state->heading +',
        'double perp, cos_perp, sin_perp;': 'long double perp, cos_perp, sin_perp;',
        'double sin_p, sin_r;': 'long double sin_p, sin_r;',
        'state->heading += state->yaw_rate *': 'state->heading += (long double)state->yaw_rate *',
        'sinl(perp) * state->vz + cosl(perp) * state->vx':
            '(double)(sinl(perp) * state->vz) + cosl(perp) * state->vx',
        'sinl(state->heading) * state->vz + cosl(state->heading) * state->vx':
            'sinl(state->heading) * state->vz + (double)(cosl(state->heading) * state->vx)',
        'double normal_cos = cosl(state->roll) * cosl(state->pitch);':
            'long double normal_cos = cosl(state->roll) * (double)cosl(state->pitch);',
        'state->traction_coefficient * state->mass': '(long double)state->traction_coefficient * state->mass',
        'state->resistance_coefficient * state->mass': '(long double)state->resistance_coefficient * state->mass',
        'state->front_length + state->rear_length': '(long double)state->front_length + state->rear_length',
        'state->traction_force / state->inertia': '(long double)state->traction_force / state->inertia',
        'sqrtl(state->vz * state->vz + state->vx * state->vx)':
            'sqrtl((long double)state->vz * state->vz + (long double)state->vx * state->vx)',
        'sinl(old_heading - vel_angle)': 'sinl((long double)old_heading - vel_angle)',
        'fabsl(state->yaw_rate - target_yaw_rate)': 'fabsl((long double)state->yaw_rate - target_yaw_rate)',
        # The grounded heading sine and cosine spill. In the grip branch the
        # perpendicular cosine spills before acceleration, the sine after it.
        '        sin_perp = sinl(perp);\n        cos_h = cosl(state->heading);\n        sin_h = sinl(state->heading);':
            '        sin_perp = sinl(perp);\n        cos_h = (double)cosl(state->heading);\n        sin_h = (double)sinl(state->heading);',
        'double a_fwd, lat_vel, max_lat;': 'long double a_fwd;\n            double lat_vel, max_lat;',
        'drive_force / state->mass': '(long double)drive_force / state->mass',
        'cos_perp * sin_r * gravity_scale': '(double)cos_perp * sin_r * gravity_scale',
        'lat_vel = state->vz * sin_perp + state->vx * cos_perp;':
            'lat_vel = (long double)state->vz * (double)sin_perp + (long double)state->vx * (double)cos_perp;',
        'state->resistance_force / state->mass': '(long double)state->resistance_force / state->mass',
        'state->vx -= max_lat * cos_perp;': 'state->vx -= (long double)max_lat * (double)cos_perp;',
        'state->vz -= max_lat * sin_perp;': 'state->vz -= (long double)max_lat * (double)sin_perp;',
        'double drag =': 'long double drag =',
        'cosl(vel_angle) * drag;': 'cosl(vel_angle) * (double)drag;',
        'sinl(vel_angle) * drag;': 'sinl(vel_angle) * (double)drag;',
    }
    for original, adapted in edits.items():
        assert original in body, original
        body = body.replace(original, adapted)
    # Lateral speed is already binary64 at the grip clamp.
    return body.replace('fabsl(lat_vel)', 'fabs(lat_vel)')


def contact_precision(body, endpoints):
    ax, az, bx, bz = endpoints
    # The edge products and denominator spill to binary64. Keep the original
    # numerator order and extended precision through each coordinate divide.
    for axis, start, other, across_start, across_other, step in (
        ('x', ax, bx, az, bz, 'dx'),
        ('z', az, bz, ax, bx, 'dz'),
    ):
        positive, negative = ('prod_a', 'prod_b') if axis == 'x' else ('prod_b', 'prod_a')
        before = (f'{other} * {positive} - {start} * {negative}'
                  f' + ({across_start} - {across_other}) * {step}2 * {step}1')
        after = (f'((long double)({across_start} - {across_other}) * {step}1 * {step}2'
                 f' - (long double){start} * {negative}) + (long double){other} * {positive}')
        assert before in body
        body = body.replace(before, after)
        # Windows accumulates the whole sum before the binary64 spill.
        body = body.replace(f'c{axis} = sum_{axis} / (double)contacts;',
                            f'c{axis} = (double)sum_{axis} / (long double)contacts;')
    return body.replace('sum_x = 0.0, sum_z = 0.0, ', '').replace(
        'max_d2 = 0.0, angle;', 'max_d2 = 0.0, angle;\n    long double sum_x = 0.0L, sum_z = 0.0L;')


def scenery_source(body):
    # The caller supplies one stable placement. A smoke draw can be followed
    # by a spark, while the burst source emits at most one sprite.
    code = body[body.index('        if (row->kind == 302)'):body.index('        offset +=')]
    code = '\n'.join(line for line in code.splitlines() if not line.strip().startswith(
        ('row = ', 'index = ', 'descriptor_offset = ', 'descriptor = ')))
    code = code.replace('SCENERY_SOURCE()', 'row').replace('SCENERY_DESCRIPTOR()', 'descriptor')
    for i, axis in enumerate('xyz'):
        code = code.replace('descriptor->position_' + axis, f'position[{i}]')
    code = code.replace('(int32_t)&g_raceSmokeFrames[9]', '9').replace('(int32_t)g_raceSmokeFrames', '0')
    code = code.replace('Random_GetUnitFloat()', 'rd_impact_random(seed)')
    publish = 'Race_PublishSceneryParticle((const SceneryParticle *)&g_raceParticleScratch);'
    assert code.count(publish) == 3
    code = code.replace(publish, 'out[count++] = particle;').replace('g_raceParticleScratch.', 'particle.')
    return """
int rd_scenery_source(RdSceneryClock *row, const int32_t position[3], uint32_t *seed,
                      SceneryParticle out[2])
{
    int32_t x, y, z, converted;
    int count = 0;
    SceneryParticle particle = {0};
""" + indent(dedent(code), '    ') + """
    return count;
}"""


def checkpoints(body):
    # Split at host services. Resolve the original packed loads through typed
    # fields so no 32-bit addresses or unaligned doubles cross the boundary.
    fields = {
        'cp': {0: 'kind', 4: 'placement', 8: 'active', 0x7c: 'angular', 0x84: 'mass', 0x88: 'inertia',
               0x8c: 'impact', 0x90: 'timer', 0x94: 'ticks'},
        'racer': {0: 'x', 8: 'y', 16: 'z', 0xf8: 'yaw', 0x354: 'wrecked', 0x358: 'submerged',
                  0x35c: 'rolling', 0x634: 'mass', 0x638: 'inertia', 0x63c: 'impact',
                  0x640: 'vx', 0x648: 'vz'},
        'cam': {0x30: 'yaw_rate'},
    }
    for start, name in ((12, 'position'), (36, 'velocity'), (60, 'angle'), (84, 'spin'), (108, 'impulse')):
        for i in range(2 if name == 'impulse' else 3):
            fields['cp'][start + 8*i] = f'{name}[{i}]'
    for offset, name in (('0x2fc', 'lx'), ('0x31c', 'lz')):
        body = body.replace(f'*(double *)(racer + {offset} + corner * 8)', f'car->{name}[corner]')
    pattern = r'\*\((?:double|float|int32_t) \*\)\((cp|racer|cam) \+ (0x\w+)\)'
    body = re.sub(pattern, lambda m: ('cp' if m[1] == 'cp' else 'car') + '->' +
                  fields[m[1]][int(m[2], 16)], body)
    body = '\n'.join(line for line in body.splitlines()
                     if not line.strip().startswith(('cp = ', 'racer = ', 'cam = ')))
    contact = body[body.index('                double dy ='):body.index('                    sound_z =')]
    contact = contact.replace('float sound_z, sound_x;', '').replace('continue;', 'return -1;')
    contact = contact.replace('Random_GetUnitFloat()', 'rd_impact_random(seed)')
    yield """
#include <string.h>
int rd_obstacle_contact(RdObstacle *cp, RdObstacleCar *car, uint32_t *seed)
{
    float g_raceCheckpointCarPolygon[4][2], g_raceCheckpointObjectPolygon[4][2];
""" + indent(dedent(contact), '    ') + """
        return volume;
    }
    return -1;
}"""
    advance = body[body.index('            cp->velocity[0] *='):body.index('            ground =')]
    bounce = body[body.index('            if (ground[0]'):body.index('            {\n                LisaObjectDescriptor')]
    light = body[body.index('            int32_t frame ='):body.rindex('        }')]
    # The sprite renderer uses a tile index in place of a texture rectangle pointer.
    light = light.replace('(int32_t)g_raceCheckpointTextureRects[rect_idx]', 'rect_idx')
    light = light.replace('g_raceParticleScratch.', 'out->')
    light = light.replace('Race_PublishSceneryParticle((const SceneryParticle *)&g_raceParticleScratch);', '')
    for name, args, part in [('advance', '', advance), ('bounce', ', const int32_t ground[13]', bounce),
                             ('light', ', SceneryParticle *out', light)]:
        yield f'void rd_obstacle_{name}(RdObstacle *cp{args})\n{{\n' + indent(dedent(part), '    ') + '\n}'


if __name__ == '__main__':
    Path(sys.argv[2]).write_text('\n'.join(generate(Path(sys.argv[1]))) + '\n')
