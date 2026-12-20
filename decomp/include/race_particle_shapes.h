#ifndef IGNITION_RACE_PARTICLE_SHAPES_H
#define IGNITION_RACE_PARTICLE_SHAPES_H
#include "race_particle_integrators.h"
typedef struct RaceSpriteParticleMesh {
    int32_t vertex_count;
    int32_t polygon_count;
    LisaObjectVertex vertex;
    int32_t field_14;
    int32_t field_18;
    int32_t u0, v0, u1, v1;
    int32_t field_2c;
    int32_t width, height;
} RaceSpriteParticleMesh;
typedef char RaceSpriteMesh56[(sizeof(RaceSpriteParticleMesh) == 56) ? 1 : -1];
typedef char RaceSpriteMeshU28[(offsetof(RaceSpriteParticleMesh, u0) == 28) ? 1 : -1];
typedef char RaceSpriteMeshWidth48[(offsetof(RaceSpriteParticleMesh, width) == 48) ? 1 : -1];
typedef char RaceSpriteMeshHeight52[(offsetof(RaceSpriteParticleMesh, height) == 52) ? 1 : -1];
typedef char RaceSpriteFrames56[(offsetof(SceneryParticle, rot_z) == 56) ? 1 : -1];
typedef char RaceSpriteIntegerAge84[(offsetof(SceneryParticle, field_54) == 84) ? 1 : -1];
typedef char RaceSpriteIntegerLifetime88[(offsetof(SceneryParticle, field_58) == 88) ? 1 : -1];
typedef char RaceSpriteTexture36[(offsetof(SceneryParticle, field_24) == 36) ? 1 : -1];
typedef char RaceSpriteFrame40[(offsetof(SceneryParticle, field_28) == 40) ? 1 : -1];
typedef char RaceSpriteFrameStep44[(offsetof(SceneryParticle, field_2c) == 44) ? 1 : -1];
typedef char RaceSpriteSize48[(offsetof(SceneryParticle, rot_x) == 48) ? 1 : -1];
typedef char RaceSpriteSizeStep52[(offsetof(SceneryParticle, rot_y) == 52) ? 1 : -1];
typedef char RaceSpriteFloatingAge60[(offsetof(SceneryParticle, field_3c) == 60) ? 1 : -1];
typedef char RaceSpriteFloatingLifetime64[(offsetof(SceneryParticle, field_40) == 64) ? 1 : -1];
void Race_UpdateSpriteParticleType1(SceneryParticle *particle, int32_t slot);
void Race_UpdateSpriteParticleType4(SceneryParticle *particle, int32_t slot);
#endif
