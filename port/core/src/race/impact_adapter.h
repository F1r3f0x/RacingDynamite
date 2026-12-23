// Private services for the unmodified Race_CaptureImpactParticles body.
// Only the first two slots are needed. Preserve its hard-coded byte strides.
#include "impact.h"
#include <stddef.h>

#pragma pack(push, 4)
typedef struct RaceCollisionVehicleView {
    double x, y, z;
    uint8_t unused[0x640 - 24];
    double velocity_x, velocity_z;
} RaceCollisionVehicleView;
typedef struct RaceCollisionCameraView {
    uint8_t unused[0x1b8];
    double impact, contact_x, contact_z;
} RaceCollisionCameraView;
typedef struct ImpactCars {
    RaceCollisionVehicleView first;
    uint8_t gap[18508 - sizeof(RaceCollisionVehicleView)];
    RaceCollisionVehicleView second;
} ImpactCars;
#pragma pack(pop)
_Static_assert(offsetof(ImpactCars, second) == 18508, "car stride");
_Static_assert(sizeof(RaceCollisionCameraView) == 464, "camera stride");

static _Thread_local ImpactCars cars;
static _Thread_local RaceCollisionCameraView cameras_in[2];
static _Thread_local SceneryParticle g_raceParticleScratch;
static _Thread_local ImpactOutput *capture;
static _Thread_local uint32_t *random_seed;
#define g_pGameRacerStates ((uint8_t *)&cars)
#define g_pVehicleCameraStates ((uint8_t *)cameras_in)

#ifdef __cplusplus
extern "C"
#endif
float rd_impact_random(uint32_t *seed);
#define Random_GetUnitFloat() rd_impact_random(random_seed)

static void Race_PlaySpatialSound(int bank, int group, int sample, int loops, int volume,
                                  int frequency, int priority, float x, float z) {
    (void)bank;
    (void)group;
    (void)loops;
    (void)priority;
    capture->sample = sample;
    capture->volume = volume;
    capture->frequency = frequency;
    capture->x = x;
    capture->z = z;
}

static void Race_PublishSceneryParticle(const SceneryParticle *part) {
    if (capture->count < 6) capture->parts[capture->count++] = *part;
}

void Race_CaptureImpactParticles(int32_t first_index, int32_t second_index);

void rd_capture_impact(const ImpactInput pair[2], uint32_t *seed, ImpactOutput *out) {
    for (int i = 0; i < 2; ++i) {
        RaceCollisionVehicleView *v = i ? &cars.second : &cars.first;
        v->x = pair[i].x;
        v->y = pair[i].y;
        v->z = pair[i].z;
        v->velocity_x = pair[i].velocity_x;
        v->velocity_z = pair[i].velocity_z;
        cameras_in[i].impact = pair[i].impact;
        cameras_in[i].contact_x = pair[i].contact_x;
        cameras_in[i].contact_z = pair[i].contact_z;
    }
    capture = out;
    capture->count = 0;
    random_seed = seed;
    Race_CaptureImpactParticles(0, 1);
    capture = NULL;
    random_seed = NULL;
}
