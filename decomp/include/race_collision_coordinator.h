#ifndef IGNITION_RACE_COLLISION_COORDINATOR_H
#define IGNITION_RACE_COLLISION_COORDINATOR_H
#include <stdint.h>
#include <stddef.h>
#pragma pack(push,4)
typedef union RaceCoordinatorScalar { double value; uint32_t words[2]; } RaceCoordinatorScalar;
typedef struct RaceCollisionCoordinatorFrame {
    uint32_t player_offset;
    RaceCoordinatorScalar temporary;
    int32_t next_pair;
    int32_t volume;
    int32_t first_racer;
    uint32_t player_or_racer_cursor;
    int32_t second_racer;
    uint32_t first_camera_offset;
} RaceCollisionCoordinatorFrame;
#pragma pack(pop)
void Race_StepPhysicsFrame(double elapsed_units);
typedef char CoordinatorFrame36[(sizeof(RaceCollisionCoordinatorFrame)==36)?1:-1];
typedef char CoordinatorTemporary4[(offsetof(RaceCollisionCoordinatorFrame,temporary)==4)?1:-1];
typedef char CoordinatorFirstRacer20[(offsetof(RaceCollisionCoordinatorFrame,first_racer)==20)?1:-1];
typedef char CoordinatorFirstCamera32[(offsetof(RaceCollisionCoordinatorFrame,first_camera_offset)==32)?1:-1];
typedef char CoordinatorWidths[(sizeof(void*)==4 && sizeof(double)==8 && sizeof(long double)==8)?1:-1];
#endif
