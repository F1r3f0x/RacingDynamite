"""Build portable collision functions embedded in the Win32 race.c owner."""
from pathlib import Path
import sys

FUNCTIONS = ('Race_ReflectVelocityOnNormal', 'Race_FindPolygonEdgeContacts',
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
static int32_t Menu_SignDouble(double v) { return !(v >= 0) ? -1 : v > 0; }
#define __cdecl
double Math_SignDouble(double);
_Static_assert(sizeof(RaceCollisionPoint) == 8, "point");
_Static_assert(sizeof(RaceCollisionReflection) == 48, "reflection");
_Static_assert(sizeof(RaceCollisionImpulseBody) == 52, "impulse");
static _Thread_local volatile float g_raceCollisionContactZ[8], g_raceCollisionContactX[8];
static _Thread_local volatile float g_raceCollisionCenterX, g_raceCollisionCenterZ, g_raceCollisionAngle;
"""


def generate(source):
    lines = source.read_text().splitlines()
    yield PREAMBLE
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
        start, = (i for i, s in enumerate(lines) if s.startswith(('void ', 'int ', 'int32_t ')) and f' {name}(' in s)
        # Only top-level closing braces are unindented in the reviewed functions.
        stop = lines.index('}', start)
        body = '\n'.join(lines[start:stop + 1])
        if body.count('{') != body.count('}') or '\n{\n' not in body:
            raise ValueError(name)
        # The x87 polygon products retain double precision until assignment.
        # The impulse routine needs source precision at the mass addition.
        if name == "Race_FindPolygonEdgeContacts":
            yield "#ifdef __clang__\n#pragma clang fp eval_method(double)\n#endif"
        if name == "Race_CollisionFloatSignBits":
            yield "#ifdef __clang__\n#pragma clang fp eval_method(source)\n#endif"
        if name == 'Race_CaptureImpactParticles':
            yield '#include "impact_adapter.h"'
        yield f'#line {start + 1} "decomp/src/race.c"'
        yield body


if __name__ == '__main__':
    Path(sys.argv[2]).write_text('\n'.join(generate(Path(sys.argv[1]))) + '\n')
