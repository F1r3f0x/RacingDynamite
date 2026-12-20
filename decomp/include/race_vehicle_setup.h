#ifndef IGNITION_RACE_VEHICLE_SETUP_H
#define IGNITION_RACE_VEHICLE_SETUP_H
#include <stdint.h>

/* Setup writes 200-byte records from VA00527F80. The existing body-projection
 * consumer view begins 20 bytes later; neither view proves the allocation end.
 * Physical storage belongs to the shared original PE data region. */
extern volatile unsigned char g_raceSetupProjection[];

/* Setup converts the first live racer's X/Y/Z doubles through the real _ftol
 * helper and publishes its low signed DWORD results at these original cells. */
extern volatile int32_t g_raceFirstPositionX5530BC;
extern volatile int32_t g_raceFirstPositionY5530C0;
extern volatile int32_t g_raceFirstPositionZ5530C4;

void Race_SetupVehicles(void);

#endif
