#ifndef IGNITION_RACE_COLLISION_LEAF_H
#define IGNITION_RACE_COLLISION_LEAF_H
#include "race_ground_query.h"
#include "lisa_orthographic_cull.h"
#pragma pack(push,4)
/* Consumed address window only; neither a capacity nor an allocation extent. */
typedef struct RaceCollisionLeafState {
    RaceGroundCandidate result;
    int32_t x[3];
    uint8_t unconsumed_4c581c[28];
    int32_t y[3];
    uint8_t unconsumed_4c5844[668];
    int32_t z[3];
} RaceCollisionLeafState;
typedef struct RaceCollisionLeafFrame {
    const volatile LisaSpatialObject *object;
    const volatile RaceGroundTriangleView *triangle;
    int32_t edge_index, triangle_index;
    int32_t object_x, object_y, object_z;
    void * volatile *visible_cursor;
    int32_t object_index, radius, near_height;
    volatile int32_t *visible_count;
    int32_t any_hit;
    const volatile LisaObjectMesh *mesh;
} RaceCollisionLeafFrame;
typedef struct RaceCollisionLeafEntry {
    void *return_address;
    int32_t x, y, z, racer_index;
} RaceCollisionLeafEntry;
#pragma pack(pop)
extern volatile RaceCollisionLeafState g_raceCollisionLeafState;
extern const double g_raceCollisionLeafCameraHeight;
const volatile RaceGroundCandidate *__cdecl Race_FindGroundTriangle(int32_t x,int32_t y,int32_t z,int32_t racer_index);
typedef char CollisionLeafState796[(sizeof(RaceCollisionLeafState)==796)?1:-1];
typedef char CollisionLeafStateHomes[(offsetof(RaceCollisionLeafState,x)==64 && offsetof(RaceCollisionLeafState,y)==104 && offsetof(RaceCollisionLeafState,z)==784)?1:-1];
typedef char CollisionLeafPacket64[(sizeof(RaceGroundCandidate)==64 && offsetof(RaceGroundCandidate,object_self)==52 && offsetof(RaceGroundCandidate,option_b)==56 && offsetof(RaceGroundCandidate,kind)==60)?1:-1];
typedef char CollisionLeafNativeWidths[(sizeof(void*)==4 && sizeof(double)==8 && sizeof(long double)==8 && sizeof(int16_t)==2)?1:-1];
typedef char CollisionLeafFrame56[(sizeof(RaceCollisionLeafFrame)==56 && offsetof(RaceCollisionLeafFrame,any_hit)==48 && offsetof(RaceCollisionLeafFrame,mesh)==52)?1:-1];
typedef char CollisionLeafEntry20[(sizeof(RaceCollisionLeafEntry)==20 && offsetof(RaceCollisionLeafEntry,racer_index)==16)?1:-1];
#endif
