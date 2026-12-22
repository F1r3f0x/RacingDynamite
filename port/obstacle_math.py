"""Build portable collision functions embedded in the Win32 race.c owner."""
from pathlib import Path
import sys

FUNCTIONS = ('Menu_SignDouble', 'Race_ReflectVelocityOnNormal', 'Race_FindPolygonEdgeContacts',
             'Race_CollisionFloatSignBits', 'Race_SolveCollisionImpulse',
             'Race_IntegrateVehicleDynamics', 'Race_TransformFourPoints', 'Race_ResolveVehiclePairResponse',
             'Race_FindVehiclePairContacts', 'Race_ApplySceneCollisionResponse',
             'Race_FindSegmentQuadContacts', 'Race_CaptureImpactParticles')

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
        if name == 'Race_CaptureImpactParticles':
            yield '#include "impact_adapter.h"'
        filename = 'menu.c' if owner is menu else 'race.c'
        yield f'#line {start + 1} "decomp/src/{filename}"'
        yield body


if __name__ == '__main__':
    Path(sys.argv[2]).write_text('\n'.join(generate(Path(sys.argv[1]))) + '\n')
