#pragma once

#include <stdint.h>
#include "../../../../decomp/include/scenery_particle.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct ImpactInput {
    double x, y, z, velocity_x, velocity_z, impact, contact_x, contact_z;
} ImpactInput;

typedef struct ImpactOutput {
    int sample, volume, frequency;
    float x, z;
    int count;
    SceneryParticle parts[6];
} ImpactOutput;

void rd_capture_impact(const ImpactInput pair[2], uint32_t *seed, ImpactOutput *out);

#ifdef __cplusplus
}
#endif
