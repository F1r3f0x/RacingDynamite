#include "race.h"
#include "race_checkpoint_collision.h"
#include "pos_animation.h"
#include "platform.h"
#include <string.h>

extern int32_t g_raceCheckpointCount54F954;

static uint8_t s_cps[0x98 * 2];
static uint8_t s_descs[32 * 2];
static uint8_t s_racers[0x484c];
static uint8_t s_cams[0x1d0];

static int fail(int code) { (void)code; return 86; }

int main(void)
{
    memset(s_cps, 0, sizeof(s_cps));
    memset(s_descs, 0, sizeof(s_descs));
    memset(s_racers, 0, sizeof(s_racers));
    memset(s_cams, 0, sizeof(s_cams));

    g_raceCheckpointRecords = (RaceCheckpointRecord *)s_cps;
    g_posAnimatedDescriptors = (LisaObjectDescriptor *)s_descs;
    g_pGameRacerStates = s_racers;
    g_pVehicleCameraStates = s_cams;
    g_NumRacers = 0;
    g_raceCheckpointCount54F954 = 1;

    /* Kind 4 inactive checkpoint: anim_frame=0.0f, anim_limit=20 (limit/5 = 4 > 0) */
    *(int32_t *)(s_cps + 0x00) = 4;
    *(int32_t *)(s_cps + 0x04) = 0;
    *(int32_t *)(s_cps + 0x08) = 0;
    *(double *)(s_cps + 0x0c) = 100.0;
    *(double *)(s_cps + 0x14) = 50.0;
    *(double *)(s_cps + 0x1c) = 200.0;
    *(float *)(s_cps + 0x90) = 0.0f;
    *(int32_t *)(s_cps + 0x94) = 20;

    Race_UpdateCheckpointCollisions();
    if (*(float *)(s_cps + 0x90) != 1.0f) return fail(1);

    /* Wrap check: anim_frame=19.0f -> 20.0f >= 20 -> wraps to 0.0f */
    *(float *)(s_cps + 0x90) = 19.0f;
    Race_UpdateCheckpointCollisions();
    if (*(float *)(s_cps + 0x90) != 0.0f) return fail(2);

    return 0;
}
