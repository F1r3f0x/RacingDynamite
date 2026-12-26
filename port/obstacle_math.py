"""Build portable collision functions embedded in the Win32 race.c owner."""
from pathlib import Path
import re
import sys
from textwrap import dedent, indent

FUNCTIONS = ('Menu_SignDouble', 'Menu_Div16', 'Race_ReflectVelocityOnNormal', 'Race_FindPolygonEdgeContacts',
             'Race_CollisionFloatSignBits', 'Race_SolveCollisionImpulse',
             'Race_IntegrateVehicleDynamics', 'Race_TransformFourPoints', 'Race_ResolveVehiclePairResponse',
             'Race_FindVehiclePairContacts', 'Race_ApplySceneCollisionResponse',
             'Race_FindSegmentQuadContacts', 'Race_CaptureImpactParticles', 'Race_UpdateCheckpointCollisions',
             'Race_SpawnScenerySourceParticles', 'Race_TestSegmentIntersection', 'Race_ComputeHeadingAngle')

PREAMBLE = """#include "obstacle_math.h"
#include <rd/core/race/contact.h>
#include <stddef.h>
#include <stdint.h>
#include <math.h>
#include <rd/core/math/x87_trig.h>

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
        if line.startswith(('const double g_raceCollision', 'const double g_raceLine', 'const double g_raceHeading',
                            'volatile int32_t g_raceCollisionPairEdges',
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
        owner = menu if name in ('Menu_SignDouble', 'Menu_Div16') else lines
        start, = (i for i, s in enumerate(owner) if s.startswith(('void ', 'int ', 'int32_t ', 'double ')) and f' {name}(' in s)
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
        if name == 'Race_ResolveVehiclePairResponse':
            body = pair_response_precision(body)
        if name == 'Race_ApplySceneCollisionResponse':
            body = wall_response_precision(body)
        if name in ('Race_FindVehiclePairContacts', 'Race_FindSegmentQuadContacts'):
            endpoints = (('a0x', 'a0z', 'b0x', 'b0z') if name == 'Race_FindVehiclePairContacts'
                         else ('x1', 'z1', 'ax', 'az'))
            body = contact_precision(body, endpoints)
        if name == 'Race_FindVehiclePairContacts':
            # Keep edge products and denominators in x87 extended precision
            # before their binary64 spills, and use hardware fpatan for angle.
            for before, after in (
                ('prod_a = dz2 * dx1;', 'prod_a = (rd_ext80_t)dz2 * dx1;'),
                ('prod_b = dx2 * dz1;', 'prod_b = (rd_ext80_t)dx2 * dz1;'),
                ('denom1 = prod_a - prod_b;', 'denom1 = (rd_ext80_t)prod_a - prod_b;'),
                ('denom2 = prod_b - prod_a;', 'denom2 = (rd_ext80_t)prod_b - prod_a;'),
                ('angle = atan2(fdz, fdx);', 'angle = rd_x87_atan2(fdz, fdx);'),
            ):
                assert body.count(before) == 1, before
                body = body.replace(before, after)
        if name == 'Race_FindSegmentQuadContacts':
            # The edge products use extended precision before each binary64 spill.
            for product in ('dz2 * dx1', 'dx2 * dz1'):
                before = f'= {product};'
                assert body.count(before) == 1
                body = body.replace(before, f'= (rd_ext80_t){product};')
            # Evaluate the angle in extended precision before the binary64 store.
            angle = 'angle = atan2(dz, dx);'
            assert body.count(angle) == 1
            body = body.replace(angle, 'angle = rd_x87_atan2(dz, dx);')
        if name == 'Race_TransformFourPoints':
            # The trigonometric results spill, and the rotated offsets stay
            # extended through the four coordinate stores at 40FF5C..40FF7E.
            body = body.replace('double angle, local_x, local_z, rotated_x, rotated_z;',
                                'double angle, local_x, local_z;\n    rd_ext80_t rotated_x, rotated_z;')
            body = body.replace('rotated_x = cosine * local_x - sine * local_z;',
                                'rotated_x = (rd_ext80_t)cosine * local_x - (rd_ext80_t)sine * local_z;')
            body = body.replace('rotated_z = sine * local_x + cosine * local_z;',
                                'rotated_z = (rd_ext80_t)sine * local_x + (rd_ext80_t)cosine * local_z;')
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
        'double tan_pitch, tan_roll, cos_h, sin_h;': 'rd_ext80_t tan_pitch, tan_roll, cos_h, sin_h;',
        'double perp = state->heading': 'rd_ext80_t perp = state->heading',
        'perp = state->heading +': 'perp = (rd_ext80_t)state->heading +',
        'double perp, cos_perp, sin_perp;': 'rd_ext80_t perp, cos_perp, sin_perp;',
        'double sin_p, sin_r;': 'rd_ext80_t sin_p, sin_r;',
        'state->heading += state->yaw_rate *': 'state->heading += (rd_ext80_t)state->yaw_rate *',
        'sinl(perp) * state->vz + cosl(perp) * state->vx':
            '(double)(rd_x87_sin(perp) * state->vz) + rd_x87_cos(perp) * state->vx',
        'sinl(state->heading) * state->vz + cosl(state->heading) * state->vx':
            'rd_x87_sin(state->heading) * state->vz + (double)(rd_x87_cos(state->heading) * state->vx)',
        'double normal_cos = cosl(state->roll) * cosl(state->pitch);':
            'rd_ext80_t normal_cos = rd_x87_cos(state->roll) * (double)rd_x87_cos(state->pitch);',
        'state->traction_coefficient * state->mass': '(rd_ext80_t)state->traction_coefficient * state->mass',
        'state->resistance_coefficient * state->mass': '(rd_ext80_t)state->resistance_coefficient * state->mass',
        'state->front_length + state->rear_length': '(rd_ext80_t)state->front_length + state->rear_length',
        'state->traction_force / state->inertia': '(rd_ext80_t)state->traction_force / state->inertia',
        'sqrtl(state->vz * state->vz + state->vx * state->vx)':
            'rd_x87_sqrt((rd_ext80_t)state->vz * state->vz + (rd_ext80_t)state->vx * state->vx)',
        'sinl(old_heading - vel_angle)': 'rd_x87_sin((rd_ext80_t)old_heading - vel_angle)',
        'fabsl(state->yaw_rate - target_yaw_rate)': 'rd_x87_fabs((rd_ext80_t)state->yaw_rate - target_yaw_rate)',
        # The grounded heading sine and cosine spill. In the grip branch the
        # perpendicular cosine spills before acceleration, the sine after it.
        '        sin_perp = sinl(perp);\n        cos_h = cosl(state->heading);\n        sin_h = sinl(state->heading);':
            '        sin_perp = rd_x87_sin(perp);\n        cos_h = (double)rd_x87_cos(state->heading);\n        sin_h = (double)rd_x87_sin(state->heading);',
        'double a_fwd, lat_vel, max_lat;': 'rd_ext80_t a_fwd;\n            double lat_vel, max_lat;',
        'drive_force / state->mass': '(rd_ext80_t)drive_force / state->mass',
        'cos_perp * sin_r * gravity_scale': '(double)cos_perp * sin_r * gravity_scale',
        'lat_vel = state->vz * sin_perp + state->vx * cos_perp;':
            'lat_vel = (rd_ext80_t)state->vz * (double)sin_perp + (rd_ext80_t)state->vx * (double)cos_perp;',
        'state->resistance_force / state->mass': '(rd_ext80_t)state->resistance_force / state->mass',
        'state->vx -= max_lat * cos_perp;': 'state->vx -= (rd_ext80_t)max_lat * (double)cos_perp;',
        'state->vz -= max_lat * sin_perp;': 'state->vz -= (rd_ext80_t)max_lat * (double)sin_perp;',
        'double drag =': 'rd_ext80_t drag =',
        'cosl(vel_angle) * drag;': 'rd_x87_cos(vel_angle) * (double)drag;',
        'sinl(vel_angle) * drag;': 'rd_x87_sin(vel_angle) * (double)drag;',
    }
    for original, adapted in edits.items():
        assert original in body, original
        body = body.replace(original, adapted)
    # Lateral speed is already binary64 at the grip clamp.
    body = body.replace('fabsl(lat_vel)', 'fabs(lat_vel)')
    # Match hardware x87 transcendental range reduction (66-bit pi) on x86.
    for old_fn, new_fn in (
        ('sinl', 'rd_x87_sin'),
        ('cosl', 'rd_x87_cos'),
        ('tanl', 'rd_x87_tan'),
        ('atanl', 'rd_x87_atan'),
        ('atan2l', 'rd_x87_atan2'),
    ):
        body, count = re.subn(rf'\b{old_fn}\(', f'{new_fn}(', body)
        assert count > 0, old_fn
    for old_fn, new_fn in (('sqrtl', 'rd_x87_sqrt'), ('fabsl', 'rd_x87_fabs')):
        body = re.sub(rf'\b{old_fn}\(', f'{new_fn}(', body)
    return body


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
        after = (f'((rd_ext80_t)({across_start} - {across_other}) * {step}1 * {step}2'
                 f' - (rd_ext80_t){start} * {negative}) + (rd_ext80_t){other} * {positive}')
        assert before in body
        body = body.replace(before, after)
        # Windows accumulates the whole sum before the binary64 spill.
        body = body.replace(f'c{axis} = sum_{axis} / (double)contacts;',
                            f'c{axis} = (double)sum_{axis} / (rd_ext80_t)contacts;')
    return body.replace('sum_x = 0.0, sum_z = 0.0, ', '').replace(
        'max_d2 = 0.0, angle;', 'max_d2 = 0.0, angle;\n    rd_ext80_t sum_x = RD_EXT80(0.0), sum_z = RD_EXT80(0.0);')


def response_precision(body, edits):
    body = re.sub(r'\b(sin|cos|atan2|sqrt)\(', r'\1l(', body)
    for original, adapted in edits.items():
        assert original in body, original
        body = body.replace(original, adapted)
    return body


def pair_response_precision(body):
    # The two radii, projected velocities and impulses spill to binary64.
    # Car B's sine and cosine also have saved copies for the lever arm.
    # Only the second angular response factor spills before the impulses.
    return response_precision(body, {
        'double restitution = *(double *)(pa + 0x10) *': 'double restitution = (rd_ext80_t)*(double *)(pa + 0x10) *',
        'double sin_a, cos_a, sin_b, cos_b;': 'double sin_a, cos_a;\n    rd_ext80_t sin_b, cos_b;',
        'double vax, vaz, vbx, vbz, rel, impact;': 'double vax, vaz, vbx, vbz, impact;\n    rd_ext80_t rel;',
        'double ma, mb, ia, ib, msum, fa, fb, la, lb, imp_a, imp_b;':
            'double ma, mb, ia, ib, fb, imp_a, imp_b;\n    rd_ext80_t msum, fa, la, lb;',
        'sqrtl(dx_a * dx_a + dz_a * dz_a)': 'rd_x87_sqrt((rd_ext80_t)dx_a * dx_a + (rd_ext80_t)dz_a * dz_a)',
        'sqrtl(dx_b * dx_b + dz_b * dz_b)': 'rd_x87_sqrt((rd_ext80_t)dx_b * dx_b + (rd_ext80_t)dz_b * dz_b)',
        'dx_a * sin_n - dz_a * cos_n': '(rd_ext80_t)dx_a * sin_n - (rd_ext80_t)dz_a * cos_n',
        '*(double *)(pa + 0x30) * rad_a': '(rd_ext80_t)*(double *)(pa + 0x30) * rad_a',
        '*(double *)(pb + 0x30) * rad_b': '(rd_ext80_t)*(double *)(pb + 0x30) * rad_b',
        '(vax - vbx) * sin_n - (vaz - vbz) * cos_n':
            '((rd_ext80_t)vax - vbx) * sin_n - ((rd_ext80_t)vaz - vbz) * cos_n',
        '(vbx * sin_n - vbz * cos_n) - (vax * sin_n - vaz * cos_n)':
            '((rd_ext80_t)vbx * sin_n - (rd_ext80_t)vbz * cos_n)\n'
            '        - ((rd_ext80_t)vax * sin_n - (rd_ext80_t)vaz * cos_n)',
        'fabs(rel)': 'rd_x87_fabs(rel)',
        'msum = mb + ma;': 'msum = (rd_ext80_t)mb + ma;',
        'cosl(angle - ang_a)': 'rd_x87_cos((rd_ext80_t)angle - ang_a)',
        'cosl(angle - ang_b)': 'rd_x87_cos((rd_ext80_t)angle - ang_b)',
        '(sin_n * sin_a + cos_n * cos_a)': '((rd_ext80_t)sin_n * sin_a + (rd_ext80_t)cos_n * cos_a)',
        '(sin_n * sin_b + cos_n * cos_b)': '((rd_ext80_t)sin_n * (double)sin_b + (rd_ext80_t)cos_n * (double)cos_b)',
        '(1.0 + restitution)': '(RD_EXT80(1.0) + restitution)',
        'sin_n * imp_a;': '(rd_ext80_t)sin_n * imp_a;',
        'cos_n * imp_a;': '(rd_ext80_t)cos_n * imp_a;',
        'sin_n * imp_b;': '(rd_ext80_t)sin_n * imp_b;',
        'cos_n * imp_b;': '(rd_ext80_t)cos_n * imp_b;',
        'fb * imp_b;': '(rd_ext80_t)fb * imp_b;',
        '(double)sx * sin_n': '(rd_ext80_t)sx * sin_n',
        '(double)sz * cos_n': '(rd_ext80_t)sz * cos_n',
    })


def wall_response_precision(body):
    # The sign test uses the live tangential projection. The impulse reloads
    # the saved binary64 projection, and the velocity writes reload its spill.
    return response_precision(body, {
        'double p1, p2, v_n, v_t, rel, torque, imp;':
            'double v_n, rel, torque;\n    rd_ext80_t p1, p2, v_t, torque_work, imp;',
        '*(double *)(base + 0x10) * g_raceCollisionSceneRestitution':
            '(rd_ext80_t)*(double *)(base + 0x10) * g_raceCollisionSceneRestitution',
        'sqrtl(dx * dx + dz * dz)': 'rd_x87_sqrt((rd_ext80_t)dx * dx + (rd_ext80_t)dz * dz)',
        'dz * ca - dx * sa': '(rd_ext80_t)dz * ca - (rd_ext80_t)dx * sa',
        '*(double *)(base + 0x30) * radius': '(rd_ext80_t)*(double *)(base + 0x30) * radius',
        'rel = v_n - v_t;': 'rel = (rd_ext80_t)v_n - (double)v_t;',
        'torque = (cosl(angle - theta)': 'torque_work = (rd_x87_cos((rd_ext80_t)angle - theta)',
        'if (!(torque <= g_raceCollisionSceneTorqueMaximum))\n        torque = 0.1;':
            'torque = torque_work <= g_raceCollisionSceneTorqueMaximum ? (double)torque_work : 0.1;',
        '(1.0 + rest)': '(RD_EXT80(1.0) + rest)',
        '(sa * st + ct * ca)': '((rd_ext80_t)sa * st + (rd_ext80_t)ct * ca)',
        '-= imp * sa;': '-= (rd_ext80_t)(double)imp * sa;',
        '+= imp * ca;': '+= (rd_ext80_t)(double)imp * ca;',
        '(double)Menu_SignDouble(imp)': '(rd_ext80_t)Menu_SignDouble(imp)',
    })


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
    emitted = '\n'.join(generate(Path(sys.argv[1]))) + '\n'
    for old_fn, new_fn in (
        ('sinl', 'rd_x87_sin'),
        ('cosl', 'rd_x87_cos'),
        ('tanl', 'rd_x87_tan'),
        ('atanl', 'rd_x87_atan'),
        ('atan2l', 'rd_x87_atan2'),
        ('asinl', 'rd_x87_asin'),
        ('sqrtl', 'rd_x87_sqrt'),
        ('fabsl', 'rd_x87_fabs'),
    ):
        emitted = re.sub(rf'\b{old_fn}\(', f'{new_fn}(', emitted)
    emitted = emitted.replace('(long double)', '(rd_ext80_t)').replace('long double', 'rd_ext80_t')
    emitted = re.sub(r'\b(\d+\.\d+)L\b', r'RD_EXT80(\1)', emitted)
    emitted = re.sub(
        r'\bvolatile (SceneryParticle|LisaObjectDescriptor|uint8_t|uint32_t|uint16_t|int32_t|int16_t)\b',
        r'\1',
        emitted,
    )
    emitted = re.sub(r'\bconst volatile (double|float)\b', r'const \1', emitted)
    Path(sys.argv[2]).write_text(emitted)
