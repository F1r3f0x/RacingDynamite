#ifndef MATH3D_H
#define MATH3D_H

#include <stddef.h>
#include <stdint.h>

#pragma pack(push, 8)
typedef struct Vec3d {
    double x;
    double y;
    double z;
} Vec3d;
#pragma pack(pop)

#pragma pack(push, 8)
typedef struct LightSource {
    int32_t unk0;
    int32_t color_r;
    int32_t color_g;
    int32_t color_b;
    uint8_t pad10[12];
    float intensity;
} LightSource;

typedef struct LightingParams {
    uint8_t pad0[20];
    float intensity_scale;
} LightingParams;

typedef struct TextureUVMatrix {
    float pad0[3];
    float u0;
    float v0;
    float pad1[3];
    float u1;
    float v1;
    float pad2[8];
    float u2;
    float v2;
} TextureUVMatrix;

typedef struct TextureSurface {
    int32_t unk0;
    int32_t width;
    int32_t height;
    int32_t unk0c;
    const uint8_t *pixels;
    int32_t pitch;
} TextureSurface;

typedef struct LightmapVertex {
    float x;
    float y;
    float z;
    float u;
    float v;
} LightmapVertex;

typedef struct LightmapMesh {
    int32_t unk0;
    const float *vertices;     /* float[3] per vertex: x, y, z */
    int32_t unk8;
    int32_t unkc;
    const int32_t *indices;    /* int32_t[4] per triangle: flags, idx0, idx1, idx2 */
    const float *uvs;          /* float[6] per triangle: u0, v0, u1, v1, u2, v2 */
} LightmapMesh;
#pragma pack(pop)

extern LightmapVertex g_lightmapTriangleVertices[3];
extern LightmapVertex g_lightmapQuadVertices[4];

#ifdef __cplusplus
extern "C" {
#endif

double Vec3d_NormalizedDiffDot(const Vec3d *target, const Vec3d *a, const Vec3d *b);
double Vec3d_DotProduct(const Vec3d *a, const Vec3d *b);
void Vec3d_ComputeNormal(const Vec3d *a, const Vec3d *b, const Vec3d *c, Vec3d *out);
void Vec3d_CrossProduct(const Vec3d *a, const Vec3d *b, Vec3d *out);
double Vec3d_Distance(const Vec3d *a, const Vec3d *b);
double Vec3d_DistanceSquared(const Vec3d *a, const Vec3d *b);
double Vec3d_Length(const Vec3d *v);
void Vec3d_Normalize(Vec3d *v);
void Vec3d_ScaleDiv(Vec3d *v, float scale);
void Vec3d_ScaleMul(Vec3d *v, float scale);
void Vec3d_Subtract(Vec3d *a, const Vec3d *b);
const Vec3d *Vec3d_Add(Vec3d *a, const Vec3d *b);

void Math3d_ExpandPaletteToRGB(const uint8_t *src, int32_t width, int32_t height,
                               int32_t src_stride, uint8_t *dst, int32_t dst_stride,
                               const uint8_t *palette);
void Math3d_ClearRGB(uint8_t *dst, int32_t width, int32_t height, int32_t dst_stride);
void Math3d_QuantizeRGBToPalette(const uint8_t *src, int32_t width, int32_t height,
                                 int32_t src_stride, uint8_t *dst, int32_t dst_stride,
                                 const uint8_t *table_32k);
void Math3d_ApplyLight(int32_t width, int32_t height, uint8_t *dst,
                       const Vec3d *p0, const Vec3d *p1,
                       const Vec3d *p2, const Vec3d *p3,
                       const Vec3d *normal, const Vec3d *light_pos,
                       const LightSource *light, const LightingParams *context);
void Math3d_ModulateTextureLightmap(
    int32_t unused1, int32_t unused2, int32_t unused3,
    int32_t unused4, int32_t unused5, int32_t unused6,
    const uint8_t *lightmap_src,
    int32_t lightmap_u0, int32_t lightmap_v0,
    int32_t lightmap_u1, int32_t lightmap_v1,
    int32_t lightmap_stride,
    uint8_t *dst,
    int32_t width, int32_t height,
    int32_t dst_stride,
    const TextureUVMatrix *uv_matrix,
    const TextureSurface *texture
);
void Math3d_SetupTriangleLightmapQuad(const Vec3d *base_pos, const LightmapMesh *mesh, int32_t triangle_index);

double Math_SignDouble(double val);
int32_t Math_SignInt(int32_t val);
double Math_NormalizeAngleDegrees(double angle);
double Math_NormalizeAngleRadians(double angle);
double Math_WrapRange(double val, double range);

#ifdef __cplusplus
}
#endif

#endif /* MATH3D_H */
