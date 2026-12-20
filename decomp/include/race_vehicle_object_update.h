#ifndef IGNITION_RACE_VEHICLE_OBJECT_UPDATE_H
#define IGNITION_RACE_VEHICLE_OBJECT_UPDATE_H
#include "race_particle_integrators.h"
#include "race_object_state.h"
#include "race_ghost_motion.h"
/* Base labels are authenticated; total storage extents are still unresolved.
 * Incomplete external arrays deliberately provide no guessed allocation. */
/* Original image backing: windows_zero_fill_layout.md; individual end unknown. */
extern volatile uint8_t g_raceWheelGeometryScratch[]; /* VA005537D0 */
extern volatile uint8_t g_raceShadowGeometryScratch[]; /* VA00603710 */
extern uint8_t * volatile g_pCarNameHandles553788; /* game_state-owned cell */
typedef struct RaceVehicleWheelScratchSpan { uint8_t bytes[0x820]; } RaceVehicleWheelScratchSpan;
typedef struct RaceVehicleShadowScratchSpan { uint8_t bytes[0x78]; } RaceVehicleShadowScratchSpan;
typedef char RaceVehicleWheelSpan2080[(sizeof(RaceVehicleWheelScratchSpan) == 2080) ? 1 : -1];
typedef char RaceVehicleRacerWheelStride8320[(sizeof(RaceVehicleWheelScratchSpan) * 4 == 8320) ? 1 : -1];
typedef char RaceVehicleShadowSpan120[(sizeof(RaceVehicleShadowScratchSpan) == 120) ? 1 : -1];
void Race_UpdateVehicleObjects(int32_t index);
#endif
