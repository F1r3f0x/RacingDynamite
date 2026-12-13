#ifndef IGNITION_RACE_IMMEDIATE_RASTER_H
#define IGNITION_RACE_IMMEDIATE_RASTER_H
#include "lisa3d.h"

/* Native line frontend writes one word beyond the consumed36-byte packet;
 * its actual shading word is deliberately retained from prior storage. */
typedef struct RaceImmediateLinePacket {
    LisaRasterFlatLineCommand line;
    uint32_t trailing_word;
} RaceImmediateLinePacket;
typedef char RaceImmediateLine40[(sizeof(RaceImmediateLinePacket) == 40) ? 1 : -1];
typedef char RaceImmediateLineShade32[(offsetof(RaceImmediateLinePacket, line) + offsetof(LisaRasterFlatLineCommand, shading_word) == 32) ? 1 : -1];
typedef char RaceImmediateLineTrailing36[(offsetof(RaceImmediateLinePacket, trailing_word) == 36) ? 1 : -1];
typedef char RaceImmediatePoint24[(sizeof(LisaRasterPointCommand) == 24) ? 1 : -1];
void Race_DrawImmediateFlatLine(int32_t x1, int32_t y1, int32_t x2, int32_t y2, uint32_t color);
void Race_DrawImmediatePoint(int32_t x, int32_t y, uint32_t color);
#endif
