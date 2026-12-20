#ifndef IGNITION_RACE_PARTICLE_MOVING_EFFECT_H
#define IGNITION_RACE_PARTICLE_MOVING_EFFECT_H
#include "race_particle_integrators.h"
#include "race_object_state.h"
#include "race_road_sequence.h"
#include "race_easing_lookup.h"
#pragma pack(push, 4)
typedef union RaceMovingDouble {
    double value;
    struct { uint32_t low, high; } words;
} RaceMovingDouble;
typedef struct RaceMovingPlacementView {
    uint32_t opaque_00;
    int32_t mesh_word_offset;
    uint32_t opaque_08;
    int32_t x, y, z; /* z overlaps the next20-byte placement record. */
} RaceMovingPlacementView;
typedef struct RaceMovingRoadPair {
    RaceRoadPlacementIndex forward, reverse;
} RaceMovingRoadPair;
typedef struct RaceMovingPolygon {
    uint32_t opcode;
    int32_t indices[3];
    uint32_t opaque[7];
} RaceMovingPolygon;
#pragma pack(pop)
typedef char RaceMovingDouble8[(sizeof(RaceMovingDouble) == 8) ? 1 : -1];
typedef char RaceMovingPlacement24[(sizeof(RaceMovingPlacementView) == 24) ? 1 : -1];
typedef char RaceMovingPlacementMesh4[(offsetof(RaceMovingPlacementView, mesh_word_offset) == 4) ? 1 : -1];
typedef char RaceMovingPlacementZ20[(offsetof(RaceMovingPlacementView, z) == 20) ? 1 : -1];
typedef char RaceMovingRoad24[(sizeof(RaceMovingRoadPair) == 24) ? 1 : -1];
typedef char RaceMovingReverse12[(offsetof(RaceMovingRoadPair, reverse) == 12) ? 1 : -1];
typedef char RaceMovingPolygon44[(sizeof(RaceMovingPolygon) == 44) ? 1 : -1];
typedef char RaceMovingVehicle16[(offsetof(SceneryParticle, vel_x) == 16) ? 1 : -1];
typedef char RaceMovingAge20[(offsetof(SceneryParticle, vel_y) == 20) ? 1 : -1];
typedef char RaceMovingLifetime24[(offsetof(SceneryParticle, vel_z) == 24) ? 1 : -1];
typedef char RaceMovingBranch28[(offsetof(SceneryParticle, drag) == 28) ? 1 : -1];
void Race_UpdateMovingParticleType3(SceneryParticle *particle, int32_t slot);
#endif
