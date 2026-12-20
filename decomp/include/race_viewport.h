#ifndef IGNITION_RACE_VIEWPORT_H
#define IGNITION_RACE_VIEWPORT_H
#include "race.h"
#include <stddef.h>
#pragma pack(push,4)
typedef struct RaceViewportFrame {
    double temporary;
    double primary_heading, secondary_heading;
    double primary_x, primary_z, primary_y, primary_tilt;
    double secondary_x, secondary_z, secondary_tilt;
    Point2D border_position;
    uint32_t retained_gap;
    double secondary_y;
    double flyby_work[4];
} RaceViewportFrame;
#pragma pack(pop)
typedef char ViewportFrame132[(sizeof(RaceViewportFrame)==132)?1:-1];
typedef char ViewportPrimaryHeading8[(offsetof(RaceViewportFrame,primary_heading)==8)?1:-1];
typedef char ViewportPrimaryX24[(offsetof(RaceViewportFrame,primary_x)==24)?1:-1];
typedef char ViewportSecondaryX56[(offsetof(RaceViewportFrame,secondary_x)==56)?1:-1];
typedef char ViewportBorder80[(offsetof(RaceViewportFrame,border_position)==80)?1:-1];
typedef char ViewportSecondaryY92[(offsetof(RaceViewportFrame,secondary_y)==92)?1:-1];
typedef char ViewportWork100[(offsetof(RaceViewportFrame,flyby_work)==100)?1:-1];
typedef char ViewportNoExtendedC[(sizeof(long double)==8)?1:-1];
void Race_RenderViewportFrame(double delta_time);
#endif
