#ifndef IGNITION_RACE_ROAD_SEQUENCE_H
#define IGNITION_RACE_ROAD_SEQUENCE_H
#include <stdint.h>
#include <stddef.h>
#pragma pack(push, 4)
typedef union RaceRoadAngle {
    double value;
    struct { uint32_t low, high; } words;
} RaceRoadAngle;
typedef struct RaceRoadPlacementIndex {
    int32_t section;
    RaceRoadAngle angle;
} RaceRoadPlacementIndex;
#pragma pack(pop)
typedef char RaceRoadPlacement12[(sizeof(RaceRoadPlacementIndex) == 12) ? 1 : -1];
typedef char RaceRoadPlacementAngle4[(offsetof(RaceRoadPlacementIndex, angle) == 4) ? 1 : -1];
extern volatile RaceRoadPlacementIndex * volatile g_roadPlacementLookup553784;
extern volatile int32_t g_roadCandidateCount553074;
int32_t Race_BuildRoadSequence(void);
#endif
