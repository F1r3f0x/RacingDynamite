"""Adapt race.c prediction, suspension, landing and body projection to portable records."""
from pathlib import Path
import sys

REMOTE = ('Race_HandleVehicleLanding', 'Race_UpdateCameraTracking')
FUNCTIONS = REMOTE + ('Race_IntegrateVerticalBody', 'Race_ClampBodyAcceleration')


def generate(source, header):
    # Only the two packed records cross this boundary. The separate x86
    # call frame requires 32-bit pointers and is never used here.
    types = header[header.index('#pragma pack(push'):header.index('typedef struct RaceDynamicsFrame')]
    layouts = header[header.index('typedef char RaceDynamicsRacerLayout'):header.index('typedef char RaceDynamicsFrameLayout')]
    start = source.index('const double g_raceDynamicsLandingMargin =')
    end = source.index('/* @original Race_TransformFourPoints', start)
    code = source[start:end]
    for name in REMOTE:
        code = code.replace('void '+name+'(int32_t index)',
                            'static void remote_'+name+'(RemoteViews *views, int32_t index)')
    return '''#include <rd/core/hal/remote_motion.h>
#include <rd/core/math/x87_trig.h>
#include <stddef.h>
''' + types + '#pragma pack(pop)\n' + layouts + '''

typedef struct {
    RaceDynamicsRacerView racer;
    RaceDynamicsCameraView camera;
} RemoteViews;
#define g_pGameRacerStates (&views->racer)
#define g_pVehicleCameraStates (&views->camera)
''' + code + '''
void rd_remote_motion(RdRemoteMotion *car) {
    RemoteViews views;
    views.racer.y = car->y;
    views.racer.ground_y = car->ground;
    views.racer.airborne = car->airborne;
    views.racer.landing_impact = car->impact;
    views.racer.tracking_gate = car->received;
    views.camera.x = car->x;
    views.camera.z = car->z;
    views.camera.velocity_x = car->vx;
    views.camera.velocity_z = car->vz;
    remote_Race_UpdateCameraTracking(&views, 0);
    remote_Race_HandleVehicleLanding(&views, 0);
    car->x = views.camera.x;
    car->z = views.camera.z;
    car->airborne = views.racer.airborne;
    car->impact = views.racer.landing_impact;
}
''' + body_motion(source) + visual_angles(source)


def visual_angles(source):
    start = source.index('const volatile double g_raceVisualDegrees =')
    constants = source[start:source.index('const volatile double g_raceVisualSplashStep', start)]
    start = source.index('        if (*(const volatile int32_t *)(racer + 0x554)', start)
    code = source[start:source.index('        Race_SpawnWaterSplashParticles();', start)]
    code = code.replace('*(const volatile int32_t *)(racer + 0x554)', 'spin')
    for offset, field in [('0x108', 'pitch'), ('0x110', 'roll'), ('0xb8', 'lateral'),
                          ('0xc0', 'longitudinal'), ('0x584', '(*body_pitch)'), ('0x58c', '(*body_roll)')]:
        for qualifier in ('const ', ''):
            code = code.replace(f'*({qualifier}volatile double *)(racer + {offset})', field)
    return constants + """
void rd_visual_angles(int32_t spin, double pitch, double roll, double lateral, double longitudinal,
                      double *body_pitch, double *body_roll) {
""" + code + '}\n'


def body_motion(source):
    start = source.index('const double g_raceVerticalSlowLimit =')
    end = source.index('#include "race_elimination.h"', start)
    code = source[start:end]
    # The active slot is always zero. A second aligned slot captures the
    # uniform height assigned to every nonleader in the finish branch.
    code = code.replace('18508u', '18512u')
    code = code.replace('void Race_IntegrateVerticalBody(int32_t index)',
                        'static void Race_IntegrateVerticalBody(uint8_t *slot, RdVerticalBody *body, int32_t index)')
    code = code.replace('void Race_ClampBodyAcceleration(int32_t index)',
                        'static void Race_ClampBodyAcceleration(uint8_t *slot, int32_t index)')
    if code.count('Race_PublishSceneryParticle(') != 2:
        raise ValueError('review landing particle capacity')
    # The x87 ground comparison precedes the binary64 ride-height store.
    # Gravity also stores the new velocity before the separate Y update.
    code = code.replace('double delta, ride, neg_floor;', 'double delta, neg_floor;\n    rd_ext80_t ride;')
    code = code.replace('delta = *(double *)', 'delta = (rd_ext80_t)*(double *)')
    code = code.replace('fabs(*(double *)(racer + 0x118) * g_raceVerticalSlopeScale)',
                        'rd_x87_fabs((rd_ext80_t)*(double *)(racer + 0x118) * g_raceVerticalSlopeScale)')
    code = code.replace('+= g_raceVerticalGravity;', '= (rd_ext80_t)*(double *)(racer + 0x20) + g_raceVerticalGravity;')
    code = code.replace('*(double *)(racer + 0x08) -= *(double *)(racer + 0x20);',
                        '*(double *)(racer + 0x08) = (rd_ext80_t)*(double *)(racer + 0x08) - *(double *)(racer + 0x20);')
    code = code.replace('ride = *(double *)', 'ride = (rd_ext80_t)*(double *)')
    for factor in ('HardBounce', 'SoftBounce'):
        code = code.replace(f'*= g_raceVertical{factor};',
                            f'= (rd_ext80_t)*(double *)(racer + 0x20) * g_raceVertical{factor};')
    code = code.replace('fabs(*(double *)(racer + 0x20) * g_raceVerticalVolumeScale)',
                        'rd_x87_fabs((rd_ext80_t)*(double *)(racer + 0x20) * g_raceVerticalVolumeScale)')
    # Remote cars get lean from the network. Project the same coordinates
    # at placement time for both paths, without applying damping twice.
    split = code.index('    if (*(int32_t *)((uint8_t *)g_pGamePlayers')
    # Scene setup and live resolution changes set the final two sprite
    # dimensions separately, even while a car is stationary.
    vertices = code[code.index('        proj[0]', split):code.index('        proj[28]', split)]
    code = code[:split] + '}\n'
    return '''
#undef g_pGameRacerStates
#include <rd/core/hal/body_motion.h>
#include <math.h>
#define g_pGameRacerStates slot
#define g_NumRacers 2
#define g_raceParticleScratch scratch
#define Race_PublishSceneryParticle(p) (body->particles[body->count++] = scratch)
#define Race_PlaySpatialSound(a,b,c,d,v,f,g,x,z) ((void)(x), (void)(z), body->volume = (v))
''' + code.replace('    double delta, neg_floor;', '''
    RdLandingParticle scratch = {0};
    double delta, neg_floor;''') + '''
#define D(off) (*(double *)(slot + (off)))
#define I(off) (*(int32_t *)(slot + (off)))
void rd_vertical_body(RdVerticalBody *body) {
    _Alignas(8) uint8_t slot[18512 + 16];
    D(0) = body->x;
    D(8) = body->y;
    D(0x10) = body->z;
    D(0x20) = body->vy;
    D(0x48) = body->rear_x;
    D(0x50) = body->rear_z;
    D(0x118) = body->speed;
    D(0x120) = body->ground;
    D(0x128) = body->previous;
    I(0x170) = body->material;
    I(0x270) = body->airborne;
    I(0x274) = body->raised;
    I(0x278) = body->impact;
    I(0x354) = I(0x358) = 0;
    I(0x4844) = body->signal;
    I(0x528) = body->finished;
    I(0x604) = body->follow;
    D(18512 + 8) = 0;
    body->volume = body->count = 0;
    Race_IntegrateVerticalBody(slot, body, 0);
    body->y = D(8);
    body->vy = D(0x20);
    body->airborne = I(0x270);
    body->impact = I(0x278);
    body->wreck = I(0x354);
    body->water = I(0x358);
    body->signal = I(0x4844);
    body->other_height = D(18512 + 8);
}

void rd_body_lean(RdBodyLean *body) {
    _Alignas(8) uint8_t slot[0x100];
    D(0x18) = body->dx;
    D(0x28) = body->dz;
    D(0x30) = body->previous_dx;
    D(0x40) = body->previous_dz;
    D(0xb8) = body->lateral;
    D(0xc0) = body->longitudinal;
    D(0xc8) = D(0xd0) = .97;
    D(0xd8) = 35;
    D(0xe0) = 20;
    D(0xf8) = body->yaw;
    Race_ClampBodyAcceleration(slot, 0);
    body->lateral = D(0xb8);
    body->longitudinal = D(0xc0);
}

void rd_attachment(double lateral, double longitudinal, int32_t proj[9]) {
    _Alignas(8) uint8_t racer[0xc8];
    *(double *)(racer + 0xb8) = lateral;
    *(double *)(racer + 0xc0) = longitudinal;
''' + vertices + '}\n'


if __name__ == '__main__':
    import re
    emitted = generate(Path(sys.argv[1]).read_text(), Path(sys.argv[2]).read_text())
    emitted = re.sub(
        r'\bvolatile (uint8_t|uint32_t|uint16_t|int32_t|int16_t)\b',
        r'\1',
        emitted,
    )
    emitted = re.sub(r'\bconst volatile (double|float)\b', r'const \1', emitted)
    Path(sys.argv[3]).write_text(emitted)
