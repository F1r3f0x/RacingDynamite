#ifndef IGNITION_RACE_PARTICLE_PALETTE_H
#define IGNITION_RACE_PARTICLE_PALETTE_H
#include "race_particle_integrators.h"
#include "race_state_reset.h"
/* Original count-directed mesh: seventeen vertices, twenty-two20-byte faces. */
typedef struct RaceLightningFace {
    int32_t opcode;
    int32_t indices[3];
    int32_t payload;
} RaceLightningFace;
typedef struct RaceLightningMesh {
    int32_t vertex_count, polygon_count;
    LisaObjectVertex vertices[17];
    RaceLightningFace faces[22];
} RaceLightningMesh;
typedef char RaceLightningFace20[(sizeof(RaceLightningFace) == 20) ? 1 : -1];
typedef char RaceLightningMesh652[(sizeof(RaceLightningMesh) == 652) ? 1 : -1];
typedef char RaceLightningVertices8[(offsetof(RaceLightningMesh, vertices) == 8) ? 1 : -1];
typedef char RaceLightningFaces212[(offsetof(RaceLightningMesh, faces) == 212) ? 1 : -1];
typedef char RaceLightningPayload228[(offsetof(RaceLightningMesh, faces) + offsetof(RaceLightningFace, payload) == 228) ? 1 : -1];
typedef char RaceLightningAge20[(offsetof(SceneryParticle, vel_y) == 20) ? 1 : -1];
typedef char RaceLightningLifetime24[(offsetof(SceneryParticle, vel_z) == 24) ? 1 : -1];
void Race_UpdatePaletteParticleType6(SceneryParticle *particle, int32_t slot);
#endif
