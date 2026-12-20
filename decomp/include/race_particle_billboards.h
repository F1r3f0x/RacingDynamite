#ifndef IGNITION_RACE_PARTICLE_BILLBOARDS_H
#define IGNITION_RACE_PARTICLE_BILLBOARDS_H
#include "race_particle_integrators.h"
typedef struct RaceBillboardPointFace {
    int32_t field_00;
    int32_t vertex_index;
    int32_t size;
} RaceBillboardPointFace;
typedef struct RaceBillboardPointMesh {
    int32_t vertex_count, polygon_count;
    LisaObjectVertex vertices[4];
    RaceBillboardPointFace faces[4];
} RaceBillboardPointMesh;
typedef struct RaceBillboardTriangle {
    int32_t field_00;
    int32_t indices[3];
    int32_t coordinates[6];
    uint32_t texture;
} RaceBillboardTriangle;
typedef struct RaceBillboardQuadMesh {
    int32_t vertex_count, polygon_count;
    LisaObjectVertex vertices[4];
    RaceBillboardTriangle faces[2];
} RaceBillboardQuadMesh;
typedef char RaceBillboardPointFace12[(sizeof(RaceBillboardPointFace) == 12) ? 1 : -1];
typedef char RaceBillboardPointMesh104[(sizeof(RaceBillboardPointMesh) == 104) ? 1 : -1];
typedef char RaceBillboardPointFaces56[(offsetof(RaceBillboardPointMesh, faces) == 56) ? 1 : -1];
typedef char RaceBillboardPointSize64[(offsetof(RaceBillboardPointMesh, faces) + offsetof(RaceBillboardPointFace, size) == 64) ? 1 : -1];
typedef char RaceBillboardTriangle44[(sizeof(RaceBillboardTriangle) == 44) ? 1 : -1];
typedef char RaceBillboardQuad144[(sizeof(RaceBillboardQuadMesh) == 144) ? 1 : -1];
typedef char RaceBillboardQuadUV72[(offsetof(RaceBillboardQuadMesh, faces) + offsetof(RaceBillboardTriangle, coordinates) == 72) ? 1 : -1];
typedef char RaceBillboardQuadSecond100[(offsetof(RaceBillboardQuadMesh, faces) + sizeof(RaceBillboardTriangle) == 100) ? 1 : -1];
typedef char RaceBillboardQuadTexture140[(offsetof(RaceBillboardQuadMesh, faces) + sizeof(RaceBillboardTriangle) + offsetof(RaceBillboardTriangle, texture) == 140) ? 1 : -1];
typedef char RaceBillboardOrientationX48[(offsetof(SceneryParticle, rot_x) == 48) ? 1 : -1];
typedef char RaceBillboardAngularX60[(offsetof(SceneryParticle, field_3c) == 60) ? 1 : -1];
typedef char RaceBillboardAngularY64[(offsetof(SceneryParticle, field_40) == 64) ? 1 : -1];
typedef char RaceBillboardAngularZ68[(offsetof(SceneryParticle, field_44) == 68) ? 1 : -1];
typedef char RaceBillboardPointAge72[(offsetof(SceneryParticle, field_48) == 72) ? 1 : -1];
typedef char RaceBillboardPointLifetime76[(offsetof(SceneryParticle, field_4c) == 76) ? 1 : -1];
typedef char RaceBillboardQuadFrames52[(offsetof(SceneryParticle, rot_y) == 52) ? 1 : -1];
typedef char RaceBillboardQuadTexture56[(offsetof(SceneryParticle, rot_z) == 56) ? 1 : -1];
typedef char RaceBillboardQuadAge80[(offsetof(SceneryParticle, life) == 80) ? 1 : -1];
typedef char RaceBillboardQuadLifetime84[(offsetof(SceneryParticle, field_54) == 84) ? 1 : -1];
void Race_UpdateMeshParticleType8(SceneryParticle *particle, int32_t slot);
void Race_UpdateSnapshotQuadParticleType9(SceneryParticle *particle, int32_t slot);
#endif
