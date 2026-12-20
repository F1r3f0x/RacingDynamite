#ifndef IGNITION_RACE_PARTICLE_RANDOM_SPRITE_H
#define IGNITION_RACE_PARTICLE_RANDOM_SPRITE_H
#include "race_particle_integrators.h"
/* Consumed prefix of one canonical 800-byte geometry record. */
typedef struct RaceRandomParticleFace {
    int32_t field_00;
    int32_t indices[3];
    int32_t field_10;
} RaceRandomParticleFace;
typedef struct RaceRandomParticleMesh {
    int32_t vertex_count, polygon_count;
    LisaObjectVertex vertices[3];
    RaceRandomParticleFace faces[2];
} RaceRandomParticleMesh;
typedef char RaceRandomFace20[(sizeof(RaceRandomParticleFace) == 20) ? 1 : -1];
typedef char RaceRandomMesh84[(sizeof(RaceRandomParticleMesh) == 84) ? 1 : -1];
typedef char RaceRandomVertices8[(offsetof(RaceRandomParticleMesh, vertices) == 8) ? 1 : -1];
typedef char RaceRandomFaces44[(offsetof(RaceRandomParticleMesh, faces) == 44) ? 1 : -1];
typedef char RaceRandomFaceWord60[(offsetof(RaceRandomParticleMesh, faces) + offsetof(RaceRandomParticleFace, field_10) == 60) ? 1 : -1];
typedef char RaceRandomSecond64[(offsetof(RaceRandomParticleMesh, faces) + sizeof(RaceRandomParticleFace) == 64) ? 1 : -1];
typedef char RaceRandomAngleX36[(offsetof(SceneryParticle, field_24) == 36) ? 1 : -1];
typedef char RaceRandomSteps48[(offsetof(SceneryParticle, rot_x) == 48) ? 1 : -1];
typedef char RaceRandomMaterial60[(offsetof(SceneryParticle, field_3c) == 60) ? 1 : -1];
typedef char RaceRandomMode68[(offsetof(SceneryParticle, field_44) == 68) ? 1 : -1];
typedef char RaceRandomAge72[(offsetof(SceneryParticle, field_48) == 72) ? 1 : -1];
typedef char RaceRandomLifetime76[(offsetof(SceneryParticle, field_4c) == 76) ? 1 : -1];
void Race_UpdateFlyingPartParticleType5(SceneryParticle *particle, int32_t slot);
#endif
