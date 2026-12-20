#include "main.h"
#include "platform.h"
#include "race_collision_capture.h"
#include "race_vehicle_wreck.h"

extern int32_t g_soundDisabled;
static uint8_t cars[2][18508];
static RaceCollisionCameraView cameras[2];

int main(void)
{
    int i, next;
    const SceneryParticle *p;
    g_pGameRacerStates = cars[0];
    g_pVehicleCameraStates = (uint8_t *)cameras;
    g_soundDisabled = 1;
    cameras[1].impact = 5000;
    cameras[1].contact_x = 1;
    cameras[1].contact_z = -2;
    ((RaceCollisionVehicleView *)cars[1])->y = -2.5;
    ((RaceCollisionVehicleView *)cars[0])->y = 4;
    memset(g_SceneryParticles, 0, sizeof(g_SceneryParticles));
    memset((void *)&g_raceParticleScratch, 0x5a, 100);
    srand(13);
    for (i = 0; i < 36; ++i) rand();
    next = rand();
    srand(13);
    Race_CaptureImpactParticles(1, 0);
    if (rand() != next || g_SceneryParticles[6].type) return 71;
    for (i = 0; i < 6; ++i) {
        p = &g_SceneryParticles[i];
        if (p->type != 5 || p->pos_x != 22282 || p->pos_z != -44564 ||
            p->pos_y != 768 || p->life != 0x5a5a5a5a || p->field_60 != 0x5a5a5a5a) return 72;
        if (p->gravity != -614) return 73;
    }
    return 0;
}
