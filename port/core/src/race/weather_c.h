#pragma once

#include <stdint.h>
#include "../../../../decomp/include/scenery_particle.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct WeatherPose {
    int32_t position_x, position_y, position_z;
    int32_t parameter_x, parameter_y, parameter_z;
    int32_t runtime_state;
    int bind, movement, remove;
    uint16_t kind, option_b, radius;
} WeatherPose;

typedef struct LightningFrame {
    WeatherPose pose;
    int pending, changed, count;
    uint8_t palette[768];
    SceneryParticle children[12];
} LightningFrame;

uint8_t *Race_FadePalette(const uint8_t *, int32_t, int32_t, int32_t, double, const int32_t *);
void rd_resolution_palette(uint8_t *out, const uint8_t *colors, int active,
                           int split, int type, int32_t faces);
const uint8_t *rd_lightning_mesh(void);
void rd_lightning(SceneryParticle *particle, uint32_t *seed, int views, const uint8_t *palette,
                  LightningFrame *frame);
void rd_point(SceneryParticle *particle, WeatherPose *pose, uint8_t *mesh);

#ifdef __cplusplus
}
#endif
