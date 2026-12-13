#ifndef IGNITION_CRT_POWER_KERNEL_H
#define IGNITION_CRT_POWER_KERNEL_H
#include "crt_inverse_trig_entry.h"

#pragma pack(push, 2)
typedef struct CrtPowerExtended {
    uint32_t low, high;
    uint16_t sign_exponent;
} CrtPowerExtended;

typedef struct CrtPowerStorage {
    CrtPowerExtended positive_infinity, negative_infinity;
    CrtPowerExtended log_e_limit, log_2_limit, log10_2;
    double half;
    CrtPowerExtended zero;
    CrtFmodDescriptor power;
    CrtUnaryDescriptor logarithm10, logarithm, exponential;
} CrtPowerStorage;
#pragma pack(pop)
extern CrtPowerStorage g_crtPowerStorage;
typedef char CrtPowerExtendedSize[(sizeof(CrtPowerExtended) == 10) ? 1 : -1];
typedef char CrtPowerStorageSize[(sizeof(CrtPowerStorage) == 244) ? 1 : -1];
typedef char CrtPowerNumericOffsets[(offsetof(CrtPowerStorage, half) == 50 &&
    offsetof(CrtPowerStorage, zero) == 58) ? 1 : -1];
typedef char CrtPowerDescriptorOffsets[(offsetof(CrtPowerStorage, power) == 68 &&
    offsetof(CrtPowerStorage, logarithm10) == 148 && offsetof(CrtPowerStorage, logarithm) == 180 &&
    offsetof(CrtPowerStorage, exponential) == 212) ? 1 : -1];
#endif
