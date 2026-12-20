#ifndef IGNITION_RACE_PARTICLE_INTEGRATORS_H
#define IGNITION_RACE_PARTICLE_INTEGRATORS_H
#include "race.h"
#include "lisa_dynamic_object.h"
#include "lisa_object_visibility.h"
#include "crt_float_to_integer.h"
#include <stddef.h>
typedef struct RacePointParticleMesh {
    int32_t vertex_count;
    int32_t polygon_count;
    LisaObjectVertex vertex;
    int32_t field_14;
    int32_t field_18;
    int32_t size;
} RacePointParticleMesh;
typedef char RacePointMeshSize32[(sizeof(RacePointParticleMesh) == 32) ? 1 : -1];
typedef char RacePointMeshVertex8[(offsetof(RacePointParticleMesh, vertex) == 8) ? 1 : -1];
typedef char RacePointMeshStyle20[(offsetof(RacePointParticleMesh, field_14) == 20) ? 1 : -1];
typedef char RacePointMeshSize28[(offsetof(RacePointParticleMesh, size) == 28) ? 1 : -1];
typedef char RacePointGeometry800[(sizeof(RaceSceneryGeometryRecord) == 800) ? 1 : -1];
typedef char RacePointDescriptor32[(sizeof(LisaObjectDescriptor) == 32) ? 1 : -1];
typedef char RacePointParticle100[(sizeof(SceneryParticle) == 100) ? 1 : -1];
typedef char RacePointDrag28[(offsetof(SceneryParticle, drag) == 28) ? 1 : -1];
typedef char RacePointGravity32[(offsetof(SceneryParticle, gravity) == 32) ? 1 : -1];
typedef char RacePointSize36[(offsetof(SceneryParticle, field_24) == 36) ? 1 : -1];
typedef char RacePointGrowth40[(offsetof(SceneryParticle, field_28) == 40) ? 1 : -1];
typedef char RacePointVariant44[(offsetof(SceneryParticle, field_2c) == 44) ? 1 : -1];
typedef char RacePointAge48[(offsetof(SceneryParticle, rot_x) == 48) ? 1 : -1];
typedef char RacePointLifetime52[(offsetof(SceneryParticle, rot_y) == 52) ? 1 : -1];
void Race_UpdatePointParticleType2(SceneryParticle *particle, int32_t slot);
#endif
