#pragma once
#include <rd/core/gfx/resource_c.h>
#ifdef __cplusplus
extern "C" {
#endif

typedef struct { float value[9]; } RdRotation;
typedef struct { double x, y, z; } RdProjectionVector;
int32_t rd_sine_init(int32_t *table);
int32_t rd_sine_fixed(const int32_t *table, uint32_t phase);
int32_t rd_cosine_fixed(const int32_t *table, uint32_t phase);
void rd_rotation(const int32_t *table, RdRotation *out, uint32_t x, uint32_t y, uint32_t z);
void rd_combined_rotation(const int32_t *table, RdRotation *out, uint32_t ax, uint32_t ay,
                          uint32_t az, uint32_t bx, uint32_t by, uint32_t bz);
void rd_project_point(const RdProjectionVector *point, const RdRotation *rotation,
                      RdProjectionVector *output, const RdProjectionVector *translation);
// Output holds three words per vertex. Caller validates mesh storage and capacity.
void rd_project_vertices(const RdMeshParameters *mesh, const RdPrimitiveTwo *lens,
                         const RdRotation *rotation, uint32_t *output, float x, float y, float z);
void rd_project_instance(const int32_t *table, const RdInstance *object, const RdInstance *camera,
                         const RdMeshParameters *mesh, const RdPrimitiveTwo *lens, uint32_t *output);
#ifdef __cplusplus
}
#endif
