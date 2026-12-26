// The C routines operate on one isolated slot. Linux publishes the resulting
// descriptor, mesh and child packets to its own Lisa grid in slot order.
#include "weather_c.h"
#include <stddef.h>
#include <string.h>

typedef long long __int64;
typedef WeatherPose LisaObjectDescriptor;
typedef RdVertex LisaObjectVertex;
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
typedef struct {
    int32_t vertex_count, polygon_count;
    LisaObjectVertex vertex;
    int32_t field_14, field_18, u0, v0, u1, v1, field_2c, width, height;
} RaceSpriteParticleMesh;
typedef struct {
    int32_t vertex_count, polygon_count;
    LisaObjectVertex vertices[4];
    struct { int32_t field_00, vertex_index, size; } faces[4];
} RaceBillboardPointMesh;
_Static_assert(sizeof(RaceSpriteParticleMesh) == 56, "sprite mesh");
_Static_assert(sizeof(RaceBillboardPointMesh) == 104, "dirt mesh");
typedef struct {
    int32_t vertex_count, polygon_count;
    LisaObjectVertex vertices[4];
    struct { int32_t field_00, indices[3], coordinates[6]; uint32_t texture; } faces[2];
} RaceBillboardQuadMesh;
_Static_assert(sizeof(RaceBillboardQuadMesh) == 144, "splash mesh");
typedef struct {
    int32_t vertex_count, polygon_count;
    LisaObjectVertex vertices[3];
    struct { int32_t field_00, indices[3], field_10; } faces[2];
} RaceRandomParticleMesh;
_Static_assert(sizeof(RaceRandomParticleMesh) == 84, "fragment mesh");
static _Thread_local union {
    RaceRandomParticleMesh fragment;
    RacePointParticleMesh point;
    RaceSpriteParticleMesh sprite;
    RaceBillboardPointMesh dirt;
    RaceBillboardQuadMesh quad;
} geometry;
static _Thread_local void *g_sceneryGeometryPtr;
static _Thread_local int32_t g_raceProjectionWidth, g_raceProjectionHeight;
static _Thread_local const int32_t (*frames)[4];
static _Thread_local const int32_t *override_uv;
#define PARTICLE_DESCRIPTOR() ((LisaObjectDescriptor *)((uintptr_t)g_pSceneryObjectDescriptors + offset))
#define SPRITE_UV(index) ((int32_t)((uint32_t)(override_uv ? override_uv : frames[frame])[index] << 8))
void Race_UpdateSpriteParticleType1(SceneryParticle *, int32_t);
void Race_UpdateSpriteParticleType4(SceneryParticle *, int32_t);
void Race_UpdateMeshParticleType8(SceneryParticle *, int32_t);
static _Thread_local SceneryParticle g_raceParticleScratch;
static _Thread_local WeatherPose *g_pSceneryObjectDescriptors;
static _Thread_local uint32_t *random_seed;
static _Thread_local LightningFrame *frame;
static _Thread_local int g_WeatherViewportCount, g_raceEventPendingFlag;
#define g_sceneryGeometryRecords g_sceneryGeometryPtr
#define g_pTrackCOL track_colors
#define LIGHTNING_DESCRIPTOR() (&g_pSceneryObjectDescriptors[slot])
// The single smoke strip is represented by its starting tile in Linux.
#define g_raceEffectFrames 0

extern float rd_weather_random(uint32_t *);
#define Random_GetUnitFloat() rd_weather_random(random_seed)
// Defer spatial operations until the owning C++ scene receives the pose.
static void bind_weather(WeatherPose *pose, uint32_t texture, int kind, int option_b, int radius) {
    pose->texture = texture;
    pose->bind = 1;
    pose->kind = kind;
    pose->option_b = option_b;
    pose->radius = radius;
}
#define Lisa_SetDynamicObjectMesh(d, mesh, sheet, a, b, r, c) bind_weather(d, (uint32_t)(uintptr_t)(sheet), a, b, r)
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
    if (((uintptr_t)mesh & 3u) == 0) {
        g_sceneryGeometryPtr = mesh;
        Race_UpdatePointParticleType2(particle, 0);
    } else {
        g_sceneryGeometryPtr = &geometry;
        memcpy(&geometry.point, mesh, sizeof(geometry.point));
        Race_UpdatePointParticleType2(particle, 0);
        memcpy(mesh, &geometry.point, sizeof(geometry.point));
    }
    g_pSceneryObjectDescriptors = NULL;
}
