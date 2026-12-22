#pragma once

#include <stdbool.h>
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
    uint32_t texture;
    uint16_t kind, option_b, radius;
} WeatherPose;

typedef struct LightningFrame {
    WeatherPose pose;
    int pending, changed, count;
    uint8_t palette[768];
    SceneryParticle children[12];
} LightningFrame;

uint8_t *Race_FadePalette(const uint8_t *, int32_t, int32_t, int32_t, double, const int32_t *);
void rd_weather_bounds(int32_t track, int32_t type, int32_t view, int32_t split,
                       int32_t section, bool active[2]);
void rd_resolution_palette(uint8_t *out, const uint8_t *colors, int active,
                           int split, int type, int32_t faces);
const uint8_t *rd_lightning_mesh(void);
void rd_lightning(SceneryParticle *particle, uint32_t *seed, int views, const uint8_t *palette,
                  LightningFrame *frame);
typedef struct RdVertex { int32_t x, y, z; } RdVertex;
typedef struct RdSplash {
    int32_t type;
    RdVertex vertices[4];
    uint32_t texture;
    RdVertex anchor;
    int32_t frame, step, age, lifetime;
} RdSplash;
typedef struct RdOrbit {
    int32_t type;
    int32_t angle_x, angle_y, angle_z, step_x, step_y, step_z, age, lifetime;
    double x, y, z;
} RdOrbit;

// Returns whether the original update requests the impact sound.
int rd_fragment(SceneryParticle *p, WeatherPose *pose, uint8_t *mesh, uint32_t *seed,
                void *context, uint32_t (*publish)(void *, const SceneryParticle *));
void rd_quad(RdSplash *p, WeatherPose *pose, uint8_t *mesh);
void rd_orbit(RdOrbit *p, WeatherPose *pose, uint8_t *mesh, int width, int height);
void rd_shape(SceneryParticle *particle, WeatherPose *pose, uint8_t *mesh,
              int width, int height, int first, const int32_t *custom_uv);
void rd_point(SceneryParticle *particle, WeatherPose *pose, uint8_t *mesh);

#ifdef __cplusplus
}
#endif
