#ifndef IGNITION_RACE_PHYSICS_TICK_H
#define IGNITION_RACE_PHYSICS_TICK_H
#include "race_collision_leaf.h"
#include "race_dynamics.h"
#include "race_ghost_scores.h"
#include "race_vehicle_object_update.h"
#pragma pack(push,4)
typedef union RacePhysicsScalar { double value; uint32_t words[2]; } RacePhysicsScalar;
typedef struct RacePhysicsTickFrame {
    RacePhysicsScalar temporary;
    uint32_t ray_result;
    int32_t impact;
    RacePhysicsScalar ground;
    int32_t terrain_event, supported_wheels;
    uint32_t source_or_cursor, temporary_word;
    double diagonal_a, diagonal_b;
    RacePhysicsScalar tilt_work;
    double fallback_heights[3];
    uint32_t wheel_offset;
    double wheel_heights[4];
    double side_a, side_b;
    RacePhysicsScalar wheel_z;
    uint32_t temporary_offset, current_packet, racer_word_offset, packet_cursor;
    uint32_t racer_offset, wheel_racer_offset;
    double wheel_x;
    RaceGroundCandidate packets[4];
    char record_message[100];
} RacePhysicsTickFrame;
typedef struct RacePhysicsRecordMessages {
    char track_fr[20];
    char track_sv[12];
    char track_es[16];
    char track_it[20];
    char track_de[16];
    char track_en[16];
    char lap_fr[16];
    char lap_sv[12];
    char lap_es[20];
    char lap_it[16];
    char lap_de[16];
    char lap_en[12];
} RacePhysicsRecordMessages;
#pragma pack(pop)
void Race_UpdateVehiclePhysics(int32_t racer_index);
extern volatile int32_t g_physicsTransformSoundCooldown;
typedef char PhysicsTickFrame536[(sizeof(RacePhysicsTickFrame)==536)?1:-1];
typedef char PhysicsTickGround16[(offsetof(RacePhysicsTickFrame,ground)==16)?1:-1];
typedef char PhysicsTickWheelHeights92[(offsetof(RacePhysicsTickFrame,wheel_heights)==92)?1:-1];
typedef char PhysicsTickWheelX172[(offsetof(RacePhysicsTickFrame,wheel_x)==172)?1:-1];
typedef char PhysicsTickPackets180[(offsetof(RacePhysicsTickFrame,packets)==180)?1:-1];
typedef char PhysicsTickText436[(offsetof(RacePhysicsTickFrame,record_message)==436)?1:-1];
typedef char PhysicsTickRecordMessages192[(sizeof(RacePhysicsRecordMessages)==192)?1:-1];
typedef char PhysicsTickWidths[(sizeof(void*)==4 && sizeof(double)==8 && sizeof(long double)==8 && sizeof(RaceGroundCandidate)==64 && sizeof(RaceGroundTriangleView)==44)?1:-1];
#endif
