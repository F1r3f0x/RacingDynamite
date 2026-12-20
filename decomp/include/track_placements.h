#ifndef IGNITION_TRACK_PLACEMENTS_H
#define IGNITION_TRACK_PLACEMENTS_H
#include <stdint.h>
extern char g_racePlacementFormats[2][16]; /* Cars and track, VA 0x00498B78. */
extern uint32_t * volatile g_trackCarsPlacements; /* VA 0x00552FC8. */
void Race_LoadTrackPlacements(void);
#endif
