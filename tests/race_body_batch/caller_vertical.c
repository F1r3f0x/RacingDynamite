/* Native caller for Race_IntegrateVerticalBody (vertical body update & landing). */
#include <stdint.h>
#include <string.h>
#include "platform.h"
#include "race_particle_gateway.h"

extern void Race_IntegrateVerticalBody(int32_t index);
extern int32_t g_NumRacers;
extern int32_t g_soundDisabled;

static uint8_t s_racers[18508 * 2];

int main(void)
{
    memset(s_racers, 0, sizeof(s_racers));
    g_pGameRacerStates = s_racers;
    g_NumRacers = 2;
    g_soundDisabled = 1;

    /* Grounded normal update: y=10, vy=0, ground=10, prev_ground=10 */
    *(double *)(s_racers + 0x08) = 10.0;
    *(double *)(s_racers + 0x20) = 0.0;
    *(double *)(s_racers + 0x120) = 10.0;
    *(double *)(s_racers + 0x128) = 10.0;
    *(int32_t *)(s_racers + 0x270) = 0;
    Race_IntegrateVerticalBody(0);
    if (*(double *)(s_racers + 0x08) != 15.0)
        return 86;

    /* Airborne landing triggering bounce & blowup (surface 0x64) */
    *(double *)(s_racers + 0x08) = 10.0;
    *(double *)(s_racers + 0x20) = 20.0;
    *(double *)(s_racers + 0x120) = 10.0;
    *(double *)(s_racers + 0x128) = 10.0;
    *(int32_t *)(s_racers + 0x270) = 1;
    *(int32_t *)(s_racers + 0x170) = 0x64;
    Race_IntegrateVerticalBody(0);
    if (*(int32_t *)(s_racers + 0x354) != 1 || *(int32_t *)(s_racers + 0x4844) != -1)
        return 87;
    if (*(int32_t *)(s_racers + 0x270) != 0 || *(int32_t *)(s_racers + 0x278) != 1)
        return 87;

    return 0;
}
