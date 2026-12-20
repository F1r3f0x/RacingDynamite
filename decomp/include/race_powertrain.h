#ifndef IGNITION_RACE_POWERTRAIN_H
#define IGNITION_RACE_POWERTRAIN_H
#include <stdint.h>
typedef union RacePowertrainValue {
    double value;
    uint32_t words[2];
} RacePowertrainValue;
typedef char RacePowertrainValue8[(sizeof(RacePowertrainValue) == 8) ? 1 : -1];
void Race_UpdateVehiclePowertrain(int32_t throttle, int32_t mode);
#endif
