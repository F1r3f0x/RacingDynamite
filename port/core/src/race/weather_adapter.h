// The C routines operate on one isolated slot. Linux publishes the resulting
// descriptor, mesh and child packets to its own Lisa grid in slot order.
#include "weather_c.h"
#include <stddef.h>
#include <string.h>

typedef long long __int64;
typedef WeatherPose LisaObjectDescriptor;
typedef struct { int32_t x, y, z; } LisaObjectVertex;
typedef struct { int32_t opcode, indices[3], payload; } RaceLightningFace;
typedef struct {
    int32_t vertex_count, polygon_count;
    LisaObjectVertex vertices[17];
    RaceLightningFace faces[22];
} RaceLightningMesh;
typedef struct {
    int32_t vertex_count, polygon_count;
    LisaObjectVertex vertex;
    int32_t field_14, field_18, size;
} RacePointParticleMesh;
typedef struct { uint8_t bytes[800]; } RaceSceneryGeometryRecord;
_Static_assert(sizeof(RaceLightningMesh) == 652, "lightning mesh");
_Static_assert(sizeof(RacePointParticleMesh) == 32, "point mesh");

extern RaceLightningMesh g_raceLightningMesh;
static _Thread_local uint8_t g_raceFadedPalette[768], track_colors[776];
static _Thread_local RacePointParticleMesh point;
static _Thread_local SceneryParticle g_raceParticleScratch;
static _Thread_local WeatherPose *g_pSceneryObjectDescriptors;
static _Thread_local uint32_t *random_seed;
static _Thread_local LightningFrame *frame;
static _Thread_local int g_WeatherViewportCount, g_raceEventPendingFlag;
#define g_sceneryGeometryRecords (&point)
#define g_pTrackCOL track_colors
#define LIGHTNING_DESCRIPTOR() (&g_pSceneryObjectDescriptors[slot])
// The single smoke strip is represented by its starting tile in Linux.
#define g_raceEffectFrames 0

extern float rd_weather_random(uint32_t *);
#define Random_GetUnitFloat() rd_weather_random(random_seed)
// Defer spatial operations until the owning C++ scene receives the pose.
static void bind_weather(volatile WeatherPose *pose, int kind, int option_b, int radius) {
    pose->bind = 1;
    pose->kind = kind;
    pose->option_b = option_b;
    pose->radius = radius;
}
#define Lisa_SetDynamicObjectMesh(d, mesh, sheet, a, b, r, c) bind_weather(d, a, b, r)
#define Lisa_MoveDynamicObject(d) ((d)->movement = 1)
#define Lisa_UpdateObjectSpatialGrid(d) ((d)->movement = 2, 0)
#define Lisa_RemoveObjectFromCell(d) (g_pSceneryObjectDescriptors->remove = 1)
#define Log_Printf(...) ((void)0)

static void Race_PublishSceneryParticle(const SceneryParticle *p) {
    if (frame->count < 12) frame->children[frame->count++] = *p;
}

static void Gfx_SetPaletteNative(const uint8_t *colors) {
    memcpy(frame->palette, colors, 768);
    frame->changed = 1;
}

void Race_UpdatePaletteParticleType6(SceneryParticle *, int32_t);
void Race_UpdatePointParticleType2(SceneryParticle *, int32_t);

const uint8_t *rd_lightning_mesh(void) { return (const uint8_t *)&g_raceLightningMesh; }

void rd_lightning(SceneryParticle *particle, uint32_t *seed, int views, const uint8_t *palette,
                  LightningFrame *out) {
    frame = out;
    frame->count = frame->changed = 0;
    g_pSceneryObjectDescriptors = &out->pose;
    g_WeatherViewportCount = views;
    g_raceEventPendingFlag = out->pending;
    random_seed = seed;
    memcpy(track_colors + 8, palette, 768);
    Race_UpdatePaletteParticleType6(particle, 0);
    out->pending = g_raceEventPendingFlag;
    frame = NULL;
    random_seed = NULL;
    g_pSceneryObjectDescriptors = NULL;
}

void rd_point(SceneryParticle *particle, WeatherPose *pose, uint8_t *mesh) {
    g_pSceneryObjectDescriptors = pose;
    memcpy(&point, mesh, sizeof(point));
    Race_UpdatePointParticleType2(particle, 0);
    memcpy(mesh, &point, sizeof(point));
    g_pSceneryObjectDescriptors = NULL;
}
