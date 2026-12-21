#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    int32_t old_frequency; // -1 keeps the existing voice, zero stops it
    int32_t sample, loops, volume, frequency;
    float x, z;
} RdSkidSound;

int32_t rd_skid_material(int32_t mat);
int rd_skid_active(int front, int32_t mat, double slip, double speed, int force, int airborne);
RdSkidSound rd_skid_sound(int active, int was_active, int valid, int32_t material,
                          int32_t previous, double speed, double x, double z);

#ifdef __cplusplus
}
#endif
