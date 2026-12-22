"""Run the original remote prediction and landing steps on one borrowed car."""
from pathlib import Path
import sys

FUNCTIONS = ('Race_HandleVehicleLanding', 'Race_UpdateCameraTracking')


def generate(source, header):
    # Only the two packed records cross this boundary. The separate x86
    # call frame requires 32-bit pointers and is never used here.
    types = header[header.index('#pragma pack(push'):header.index('typedef struct RaceDynamicsFrame')]
    layouts = header[header.index('typedef char RaceDynamicsRacerLayout'):header.index('typedef char RaceDynamicsFrameLayout')]
    start = source.index('const double g_raceDynamicsLandingMargin =')
    end = source.index('/* @original Race_TransformFourPoints', start)
    code = source[start:end]
    for name in FUNCTIONS:
        code = code.replace('void '+name+'(int32_t index)',
                            'static void remote_'+name+'(RemoteViews *views, int32_t index)')
    return '''#include <rd/core/hal/remote_motion.h>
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
'''


if __name__ == '__main__':
    Path(sys.argv[3]).write_text(generate(Path(sys.argv[1]).read_text(), Path(sys.argv[2]).read_text()))
