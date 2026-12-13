#ifndef IGNITION_RACE_SCENE_INIT_H
#define IGNITION_RACE_SCENE_INIT_H
#include "race.h"
#include <stddef.h>
/* These four canonical fields occupy one authenticated initialized-data span.
 * Their compiled offsets and all84 bytes are checked by the workflow. The
 * twelve-DWORD mesh prefix is a view, not a general mesh allocation bound. */
extern int32_t g_sceneFlareMeshPrefix[12]; /* VA00498448 */
extern int32_t g_racePathIntervals498480[7];
typedef char RaceSceneFlarePrefix48[(sizeof(g_sceneFlareMeshPrefix)==48 && sizeof(g_racePathIntervals498480)==28)?1:-1];

/* Incomplete original PE-region views, with no slot/allocation end inferred. */
extern volatile int32_t g_sceneLensFlareCount54F9B8;
extern volatile LisaObjectDescriptor * volatile g_sceneLensFlareDescriptors553460;
extern volatile int32_t g_scenePostInitState563D98;
extern volatile uint8_t g_sceneArrowMesh552F80[];
extern volatile uint8_t g_sceneCarNameMeshes639940[];
void Race_InitSceneAndCars(void);
#endif
