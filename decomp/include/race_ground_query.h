#ifndef IGNITION_RACE_GROUND_QUERY_H
#define IGNITION_RACE_GROUND_QUERY_H
#include "race_road_reset.h"
#include "race.h"
#include "lisa3d.h"
#include <stddef.h>
#pragma pack(push, 4)
typedef struct RaceGroundVertex { int32_t x, y, z; } RaceGroundVertex;
typedef struct RaceGroundCandidate {
    uint32_t material;
    int32_t offset_x, offset_y, offset_z;
    RaceGroundVertex vertices[3];
    uint32_t object_self;
    int32_t option_b, kind;
} RaceGroundCandidate;
/* Non-owning address window, not an allocation extent or candidate capacity.
 * Gaps retain their actual offsets without assigning an original meaning. */
typedef struct RaceGroundStateView {
    RaceRoadResetGroundView result;
    int32_t x[3];
    uint8_t uninterpreted_4c54e4[28];
    int32_t y[3];
    uint8_t uninterpreted_4c550c[28];
    uint8_t candidate_address_window[640];
    int32_t z[3];
} RaceGroundStateView;
typedef struct RaceGroundTriangleView {
    uint32_t material, indices[3], unconsumed[7];
} RaceGroundTriangleView;
#pragma pack(pop)
/* Shared image backing is supplied by windows_zero_fill_layout.md.
 * This remains a consumed address view, not an individual allocation extent. */
extern volatile RaceGroundStateView g_raceGroundQueryState;
extern const char g_raceGroundQueryOverflowMessage[25];
typedef char RaceGroundPacket64[(sizeof(RaceGroundCandidate)==64 && sizeof(RaceRoadResetGroundView)==64)?1:-1];
typedef char RaceGroundCandidateHomes[(offsetof(RaceGroundCandidate,offset_x)==4 && offsetof(RaceGroundCandidate,vertices)==16 && offsetof(RaceGroundCandidate,object_self)==52 && offsetof(RaceGroundCandidate,option_b)==56 && offsetof(RaceGroundCandidate,kind)==60)?1:-1];
typedef char RaceGroundStateHomes[(offsetof(RaceGroundStateView,x)==64 && offsetof(RaceGroundStateView,y)==104 && offsetof(RaceGroundStateView,candidate_address_window)==144 && offsetof(RaceGroundStateView,z)==784 && sizeof(RaceGroundStateView)==796)?1:-1];
typedef char RaceGroundMeshHomes[(sizeof(LisaObjectVertex)==12 && offsetof(LisaObjectMesh,vertices)==8 && sizeof(RaceGroundTriangleView)==44 && offsetof(RaceGroundTriangleView,indices)==4)?1:-1];
typedef char RaceGroundObjectHomes[(offsetof(LisaSpatialObject,self)==0 && offsetof(LisaSpatialObject,mesh)==4 && offsetof(LisaSpatialObject,position_x)==12 && offsetof(LisaSpatialObject,position_y)==16 && offsetof(LisaSpatialObject,position_z)==20 && offsetof(LisaSpatialObject,option_a)==30 && offsetof(LisaSpatialObject,option_b)==32)?1:-1];
typedef char RaceGroundWidths[(sizeof(int32_t)==4 && sizeof(uintptr_t)==4 && sizeof(int16_t)==2)?1:-1];
#endif
