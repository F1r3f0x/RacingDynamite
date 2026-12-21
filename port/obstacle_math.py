"""Build portable collision functions embedded in the Win32 race.c owner."""
from pathlib import Path
import sys

FUNCTIONS = ('Race_ReflectVelocityOnNormal', 'Race_FindPolygonEdgeContacts',
             'Race_CollisionFloatSignBits', 'Race_SolveCollisionImpulse',
             'Race_CaptureImpactParticles')

PREAMBLE = """#include "obstacle_math.h"
#include <stdint.h>
#include <math.h>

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
    impact = ('Average', 'VolumeScale', 'ContactFixed', 'Fixed', 'Spread', 'Bias', 'SpinRange', 'SpinBias')
    for name in ('g_raceImpulseOne', 'g_raceImpulseRestitution', 'g_raceCollisionParallelZero',
                 *('g_raceCollision' + key for key in impact)):
        line, = (s for s in lines if s.startswith('const volatile ') and f' {name} = ' in s)
        yield line
    for name in FUNCTIONS:
        start, = (i for i, s in enumerate(lines) if s.startswith(('void ', 'int ')) and f' {name}(' in s)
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
