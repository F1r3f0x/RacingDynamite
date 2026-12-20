#ifndef IGNITION_INPUT_VEHICLE_CONTROLS_H
#define IGNITION_INPUT_VEHICLE_CONTROLS_H
#include <stdint.h>
#include <stddef.h>
#include "race_gear_selection.h"
#include "race_vehicle_control_sink.h"
typedef struct InputVehiclePointers {
    volatile uint32_t racer;
    volatile uint32_t heading;
} InputVehiclePointers;
typedef char InputVehicleHeading4[(offsetof(InputVehiclePointers, heading) == 4) ? 1 : -1];
typedef union InputVehicleScratch {
    InputVehiclePointers pointers;
    double number;
    volatile uint32_t words[2];
    volatile int32_t integer;
} InputVehicleScratch;
typedef char InputVehicleScratch8[(sizeof(InputVehicleScratch) == 8) ? 1 : -1];
void Input_ApplyKeyboardVehicleControls(void);
#endif
