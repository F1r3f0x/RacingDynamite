#ifndef IGNITION_RACE_VEHICLE_CONTACTS_H
#define IGNITION_RACE_VEHICLE_CONTACTS_H
#include "race_ground_query.h"
#pragma pack(push,4)
typedef union RaceContactScalar { double value; uint32_t words[2]; } RaceContactScalar;
typedef struct RaceVehicleContactsFrame {
    uint32_t racer_offset;
    RaceContactScalar temporary;
    uint32_t racer_word_cursor, packet_cursor, untouched_word, wheel_racer_offset;
    RaceContactScalar negative_height_sum, side_a, side_b, diagonal_a, diagonal_b;
    double wheel_x;
    double wheel_heights[4];
    RaceGroundCandidate packets[4];
} RaceVehicleContactsFrame;
#pragma pack(pop)
void Race_ResolveVehicleContacts(int32_t racer_index,int32_t contact_event);
typedef char VehicleContactsFrame364[(sizeof(RaceVehicleContactsFrame)==364)?1:-1];
typedef char VehicleContactsTemporary4[(offsetof(RaceVehicleContactsFrame,temporary)==4)?1:-1];
typedef char VehicleContactsSum28[(offsetof(RaceVehicleContactsFrame,negative_height_sum)==28)?1:-1];
typedef char VehicleContactsWheelX68[(offsetof(RaceVehicleContactsFrame,wheel_x)==68)?1:-1];
typedef char VehicleContactsHeights76[(offsetof(RaceVehicleContactsFrame,wheel_heights)==76)?1:-1];
typedef char VehicleContactsPackets108[(offsetof(RaceVehicleContactsFrame,packets)==108)?1:-1];
typedef char VehicleContactsWidths[(sizeof(void*)==4 && sizeof(long double)==8 && sizeof(RaceGroundCandidate)==64)?1:-1];
#endif
