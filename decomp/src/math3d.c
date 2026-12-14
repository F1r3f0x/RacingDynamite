/*
 * math3d.c - Recovered paletted lighting and lightmap operations
 * Target: IGN_WIN.EXE (Windows standard release, 1997)
 */

#include "math3d.h"
#include <math.h>

extern const volatile float g_math3dUnitAndZero[2];
/* @original Math3d_ExpandPaletteToRGB (IGN_WIN.EXE @ 0x00465030) */
void Math3d_ExpandPaletteToRGB(const uint8_t *src, int32_t width, int32_t height,
                               int32_t src_stride, uint8_t *dst, int32_t dst_stride,
                               const uint8_t *palette)
{
    int32_t x, y;

    for (y = 0; y < height; ++y) {
        const volatile uint8_t *row = (const uint8_t *)((uintptr_t)src + (uint32_t)y * src_stride);
        volatile uint8_t *pixel = (uint8_t *)((uintptr_t)dst + (uint32_t)y * dst_stride);
        for (x = 0; x < width; ++x) {
            const volatile uint8_t *color = palette + 3u * row[x];
            /* The palette may overlap the destination. */
            pixel[0] = color[0];
            pixel[1] = color[1];
            pixel[2] = color[2];
            pixel += 3;
        }
    }
}

/* @original Math3d_ClearRGB (IGN_WIN.EXE @ 0x00464FF0) */
void Math3d_ClearRGB(uint8_t *dst, int32_t width, int32_t height, int32_t dst_stride)
{
    int32_t x, y;

    /* The ambient level is 12 in every channel, even without lights. */
    for (y = 0; y < height; ++y) {
        volatile uint8_t *pixel = dst;
        for (x = 0; x < width; ++x) {
            pixel[0] = 12;
            pixel[1] = 12;
            pixel[2] = 12;
            pixel += 3;
        }
        dst = (uint8_t *)((uintptr_t)dst + dst_stride);
    }
}

/* @original Math3d_QuantizeRGBToPalette (IGN_WIN.EXE @ 0x00464B80) */
void Math3d_QuantizeRGBToPalette(const uint8_t *src, int32_t width, int32_t height,
                                 int32_t src_stride, uint8_t *dst, int32_t dst_stride,
                                 const uint8_t *table_32k)
{
    int32_t x, y;

    for (y = 0; y < height; ++y) {
        const volatile uint8_t *pixel = src;
        for (x = 0; x < width; ++x) {
            /* Green is read first. The cube index is RGB555. */
            volatile uint32_t green = pixel[1] >> 3;
            volatile uint32_t red = pixel[0] >> 3;
            uint32_t blue = pixel[2] >> 3;
            dst[x] = table_32k[(red << 10) | (green << 5) | blue];
            pixel += 3;
        }
        /* Unlike the expander, the original advances the actual cdecl
         * argument slots after every row, including an empty one. */
        *(const uint8_t *volatile *)&src = (const uint8_t *)((uintptr_t)src + src_stride);
        *(uint8_t *volatile *)&dst = (uint8_t *)((uintptr_t)dst + dst_stride);
    }
}

extern const volatile float g_math3dLightmapScale;

typedef char Math3d_TextureLayout[(sizeof(TextureSurface) == 24 && offsetof(TextureSurface, width) == 4 && offsetof(TextureSurface, height) == 8
    && offsetof(TextureSurface, pixels) == 16 && offsetof(TextureSurface, pitch) == 20
    && offsetof(TextureUVMatrix, u0) == 12 && offsetof(TextureUVMatrix, v0) == 16
    && offsetof(TextureUVMatrix, u1) == 32 && offsetof(TextureUVMatrix, v1) == 36
    && offsetof(TextureUVMatrix, u2) == 72 && offsetof(TextureUVMatrix, v2) == 76) ? 1 : -1];

/* @original Math3d_ModulateTextureLightmap (IGN_WIN.EXE @ 0x00464C00) */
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
    const TextureSurface *texture)
{
    const volatile TextureUVMatrix *uv = uv_matrix;
    const volatile TextureSurface *surface = texture;
    const uint8_t *pixels;
    volatile float texture_width, texture_height;
    int32_t period_u, period_v, pitch;
    int32_t du_dx, du_dy, dv_dx, dv_dy, start_u, start_v;
    volatile int32_t light_dx, light_dy;
    int32_t light_v, x, y;
    double endpoint, origin, span;

    /* Each column derivative uses texture width, each row derivative
     * uses height. Separating multiply, divide and scale prevents VC4.2
     * from rounding a reciprocal before the product. */
    texture_width = (float)surface->width;
    period_u = (int32_t)((uint32_t)surface->width << 16);
    endpoint = uv->u1;
    origin = uv->u0;
    span = texture_width * (endpoint - origin);
    span /= width;
    du_dx = (int32_t)(span * g_math3dLightmapScale);
    texture_height = (float)surface->height;
    period_v = (int32_t)((uint32_t)surface->height << 16);
    endpoint = uv->u2;
    origin = uv->u0;
    span = texture_height * (endpoint - origin);
    span /= height;
    du_dy = (int32_t)(span * g_math3dLightmapScale);
    endpoint = uv->v1;
    origin = uv->v0;
    span = texture_width * (endpoint - origin);
    span /= width;
    dv_dx = (int32_t)(span * g_math3dLightmapScale);
    endpoint = uv->v2;
    origin = uv->v0;
    span = texture_height * (endpoint - origin);
    span /= height;
    dv_dy = (int32_t)(span * g_math3dLightmapScale);

    /* Origins are already 16.16. Only endpoints are whole pixels.
     * Both signed divisions precede the height test, even for zero. */
    light_dx = (int32_t)(((uint32_t)lightmap_u1 << 16) - lightmap_u0) / width;
    light_dy = (int32_t)(((uint32_t)lightmap_v1 << 16) - lightmap_v0) / height;
    pitch = surface->pitch;

    /* A positive step of exactly one period survives. */
#define REDUCE_STEP(step, period) \
    do { \
        while ((step) > (period)) (step) -= (uint32_t)(period); \
        while ((step) < 0) (step) += (uint32_t)(period); \
    } while (0)
    REDUCE_STEP(du_dx, period_u);
    REDUCE_STEP(dv_dx, period_v);
    REDUCE_STEP(du_dy, period_u);
    REDUCE_STEP(dv_dy, period_v);
#undef REDUCE_STEP

    start_u = (int32_t)((double)uv->u0 * texture_width * g_math3dLightmapScale);
    start_v = (int32_t)((double)uv->v0 * texture_height * g_math3dLightmapScale);
    while (start_u > period_u) start_u %= period_u;
    while (start_u < 0) start_u += (uint32_t)period_u;
    while (start_v > period_v) start_v %= period_v;
    while (start_v < 0) start_v += (uint32_t)period_v;

    pixels = surface->pixels;
    light_v = lightmap_v0;
    for (y = 0; y < height; ++y) {
        int32_t u = start_u, v = start_v, light_u = lightmap_u0;
        uintptr_t row = (uintptr_t)lightmap_src + (uint32_t)(light_v / 65536) * lightmap_stride;
        volatile uint8_t *out = dst;

        for (x = 0; x < width; ++x) {
            /* Texture pitch counts pixels. Lightmap and output strides count bytes. */
            uint32_t index = (uint32_t)(v / 65536) * pitch + u / 65536;
            const volatile uint8_t *texel = (const uint8_t *)((uintptr_t)pixels + 3 * index);
            const volatile uint8_t *light = (const uint8_t *)(row + 3u * (light_u / 65536));
            uint32_t red = light[0];
            uint32_t green, blue, light_blue;

            red = (red * texel[0]) >> 7;
            green = light[1];
            green = (green * texel[1]) >> 7;
            blue = texel[2];
            light_blue = light[2];

            /* A saturated channel has two observable writes. */
            out[0] = (uint8_t)red;
            blue = (blue * light_blue) >> 7;
            if (red >= 256) out[0] = 255;
            out[1] = (uint8_t)green;
            if (green >= 256) out[1] = 255;
            out[2] = (uint8_t)blue;
            if (blue >= 256) out[2] = 255;
            out += 3;

            light_u += (uint32_t)light_dx;
            u += (uint32_t)du_dx;
            v += (uint32_t)dv_dx;
            if (v > period_v) v -= (uint32_t)period_v;
            if (u > period_u) u -= (uint32_t)period_u;
        }
        light_v += (uint32_t)light_dy;
        start_u += (uint32_t)du_dy;
        start_v += (uint32_t)dv_dy;
        if (start_v > period_v) start_v -= (uint32_t)period_v;
        if (start_u > period_u) start_u -= (uint32_t)period_u;
        *(uint8_t *volatile *)&dst = (uint8_t *)((uintptr_t)dst + dst_stride);
    }
}

typedef char Math3d_LightmapVertex20[(sizeof(LightmapVertex) == 20) ? 1 : -1];
typedef char Math3d_LightmapMesh24[(sizeof(LightmapMesh) == 24) ? 1 : -1];
typedef char Math3d_LightmapIndices16[(offsetof(LightmapMesh, indices) == 16) ? 1 : -1];
typedef char Math3d_LightmapUVs20[(offsetof(LightmapMesh, uvs) == 20) ? 1 : -1];

extern LightmapVertex g_lightmapTriangleVertices[3];
extern LightmapVertex g_lightmapQuadVertices[4];


/*
 * @original Math3d_ApplyLight (IGN_WIN.EXE @ 0x004655F0, math3d.c)
 * @fidelity EXACT
 * Complete native C instruction/precision and write-order reconstruction; see
 * windows_math3d_apply_light_matching.md. The nonpositive-height guard follows
 * edge setup and scale reads, and the signed channel results only clamp high.
 */
void Math3d_ApplyLight(int32_t width, int32_t height, uint8_t *dst,
                       const Vec3d *p0, const Vec3d *p1,
                       const Vec3d *p2, const Vec3d *p3,
                       const Vec3d *normal, const Vec3d *light_pos,
                       const LightSource *light, const LightingParams *context) {
    float dot;
    double dist;
    double atten;
    double light_val;
    Vec3d pt_curr;
    Vec3d pt_step;
    Vec3d left_curr;
    Vec3d left_step;
    Vec3d right_curr;
    Vec3d right_step;
    float scale_r;
    float scale_g;
    float scale_b;
    float width_scale;
    int32_t row;
    int32_t col;
    int32_t row_offset;

    dot = Vec3d_NormalizedDiffDot(normal, p0, light_pos);
    dist = Vec3d_Distance(p0, light_pos);
    atten = 300.0f / ((float)(dist * dist) + g_math3dUnitAndZero[0]);
    light_val = context->intensity_scale * dot;
    light_val *= *(const float *)((uint32_t)light + offsetof(LightSource, intensity));
    light_val *= atten;

    if (light_val < 0.005) {
        return;
    }

    left_curr = *p0;
    left_step = *p2;
    Vec3d_Subtract(&left_step, p0);
    Vec3d_ScaleDiv(&left_step, (float)height);

    right_curr = *p1;
    right_step = *p3;
    Vec3d_Subtract(&right_step, p1);
    Vec3d_ScaleDiv(&right_step, (float)height);

    scale_r = (float)light->color_r * context->intensity_scale * light->intensity;
    scale_g = (float)light->color_g * context->intensity_scale * light->intensity;
    scale_b = (float)light->color_b * context->intensity_scale * light->intensity;

    if (height <= 0) {
        return;
    }

    width_scale = (float)width;
    row_offset = 0;
    for (row = height; row != 0; --row) {
        pt_curr = left_curr;
        pt_step = right_curr;
        Vec3d_Subtract(&pt_step, &left_curr);
        Vec3d_ScaleDiv(&pt_step, width_scale);

        if (width > 0) {
            int32_t pixel_offset = row_offset;
            for (col = width; col != 0; --col) {
                dot = Vec3d_NormalizedDiffDot(normal, &pt_curr, light_pos);
                if (dot > g_math3dUnitAndZero[1]) {
                    double dist_sq = Vec3d_DistanceSquared(&pt_curr, light_pos);
                    double factor = (300.0f / ((float)dist_sq + g_math3dUnitAndZero[0])) * dot;
                    uint8_t *pix = dst + pixel_offset;
                    int32_t r = (int32_t)((int32_t)pix[0] + factor * scale_r);
                    int32_t g = (int32_t)((int32_t)pix[1] + factor * scale_g);
                    int32_t b = (int32_t)((int32_t)pix[2] + factor * scale_b);

                    if (r < 256) pix[0] = (uint8_t)r;
                    else pix[0] = 255;
                    if (g < 256) pix[1] = (uint8_t)g;
                    else pix[1] = 255;
                    if (b < 256) pix[2] = (uint8_t)b;
                    else pix[2] = 255;
                }
                Vec3d_Add(&pt_curr, &pt_step);
                pixel_offset += 3;
            }
        }

        Vec3d_Add(&left_curr, &left_step);
        Vec3d_Add(&right_curr, &right_step);
        row_offset += 0x300;
    }
}
/* @original Math3d_SetupTriangleLightmapQuad (IGN_WIN.EXE @ 0x004650B0, original Windows source unknown) */
/* @fidelity EXACT
 * Complete native C form; see windows_math3d_quad_matching.md. Base coordinates
 * stay cached while mesh/index/UV fields are reloaded after each publication.
 * The two work vectors and float scalar cells are reused across phases. */
void Math3d_SetupTriangleLightmapQuad(const Vec3d *base_pos, const LightmapMesh *mesh, int32_t triangle_index)
{
    Vec3d tri_pos[3];
    Vec3d edge_vec;
    Vec3d apex_vec;
    Vec3d corner2;
    Vec3d corner3;
    float len_apex;
    float len_edge;
    float t;
    double delta_u;
    double delta_v;
    int32_t longest_edge;
    int32_t v_start;
    int32_t v_apex;
    int32_t v_end;
    int i;
    double base_x, base_y, base_z;

    base_x = base_pos->x;
    base_y = base_pos->y;
    base_z = base_pos->z;

    g_lightmapTriangleVertices[0].x = (float)(mesh->vertices[mesh->indices[triangle_index * 4 + 1] * 3 + 0] + base_x);
    g_lightmapTriangleVertices[0].y = (float)(mesh->vertices[mesh->indices[triangle_index * 4 + 1] * 3 + 1] + base_y);
    g_lightmapTriangleVertices[0].z = (float)(mesh->vertices[mesh->indices[triangle_index * 4 + 1] * 3 + 2] + base_z);

    g_lightmapTriangleVertices[1].x = (float)(mesh->vertices[mesh->indices[triangle_index * 4 + 2] * 3 + 0] + base_x);
    g_lightmapTriangleVertices[1].y = (float)(mesh->vertices[mesh->indices[triangle_index * 4 + 2] * 3 + 1] + base_y);
    g_lightmapTriangleVertices[1].z = (float)(mesh->vertices[mesh->indices[triangle_index * 4 + 2] * 3 + 2] + base_z);

    g_lightmapTriangleVertices[2].x = (float)(mesh->vertices[mesh->indices[triangle_index * 4 + 3] * 3 + 0] + base_x);
    g_lightmapTriangleVertices[2].y = (float)(mesh->vertices[mesh->indices[triangle_index * 4 + 3] * 3 + 1] + base_y);
    g_lightmapTriangleVertices[2].z = (float)(mesh->vertices[mesh->indices[triangle_index * 4 + 3] * 3 + 2] + base_z);

    g_lightmapTriangleVertices[0].u = mesh->uvs[triangle_index * 6 + 0];
    g_lightmapTriangleVertices[0].v = mesh->uvs[triangle_index * 6 + 1];
    g_lightmapTriangleVertices[1].u = mesh->uvs[triangle_index * 6 + 2];
    g_lightmapTriangleVertices[1].v = mesh->uvs[triangle_index * 6 + 3];
    g_lightmapTriangleVertices[2].u = mesh->uvs[triangle_index * 6 + 4];
    g_lightmapTriangleVertices[2].v = mesh->uvs[triangle_index * 6 + 5];

    for (i = 0; i < 3; ++i) {
        tri_pos[i].x = (double)g_lightmapTriangleVertices[i].x;
        tri_pos[i].y = (double)g_lightmapTriangleVertices[i].y;
        tri_pos[i].z = (double)g_lightmapTriangleVertices[i].z;
    }

    edge_vec = tri_pos[0];
    apex_vec = tri_pos[1];
    /* len_apex/len_edge first hold the selected squared distance and candidate;
     * their later assignments reuse those native cells for the two lengths. */
    len_apex = (float)Vec3d_DistanceSquared(&edge_vec, &apex_vec);
    longest_edge = 0;

    {
        /* Original compares ST0 before publishing its rounded float. */
        edge_vec = tri_pos[1];
        apex_vec = tri_pos[2];
        len_edge = Vec3d_DistanceSquared(&edge_vec, &apex_vec);
        if (len_edge > len_apex) {
            longest_edge = 1;
            len_apex = (float)len_edge;
        }
    }

    {
        float dist2;
        edge_vec = tri_pos[2];
        apex_vec = tri_pos[0];
        dist2 = Vec3d_DistanceSquared(&edge_vec, &apex_vec);
        if (dist2 > len_apex) {
            longest_edge = 2;
        }
    }

    v_start = (longest_edge + 1) % 3;
    v_apex  = (longest_edge + 2) % 3;
    v_end   = (longest_edge + 3) % 3;

    edge_vec = tri_pos[v_end];
    Vec3d_Subtract(&edge_vec, &tri_pos[v_start]);

    apex_vec = tri_pos[v_apex];
    Vec3d_Subtract(&apex_vec, &tri_pos[v_start]);

    len_edge = (float)Vec3d_Length(&edge_vec);
    len_apex = (float)Vec3d_Length(&apex_vec);

    Vec3d_Normalize(&edge_vec);
    Vec3d_Normalize(&apex_vec);

    t = (float)((Vec3d_DotProduct(&apex_vec, &edge_vec) * (double)len_apex) / (double)len_edge);

    edge_vec = tri_pos[v_end];
    Vec3d_Subtract(&edge_vec, &tri_pos[v_start]);
    Vec3d_ScaleMul(&edge_vec, t);
    Vec3d_Add(&edge_vec, &tri_pos[v_start]);

    apex_vec = tri_pos[v_apex];
    Vec3d_Subtract(&apex_vec, &edge_vec);

    corner2 = tri_pos[v_start];
    Vec3d_Add(&corner2, &apex_vec);

    corner3 = tri_pos[v_end];
    Vec3d_Add(&corner3, &apex_vec);

    g_lightmapQuadVertices[0].x = (float)tri_pos[v_end].x;
    g_lightmapQuadVertices[0].y = (float)tri_pos[v_end].y;
    g_lightmapQuadVertices[0].z = (float)tri_pos[v_end].z;
    g_lightmapQuadVertices[0].u = g_lightmapTriangleVertices[v_end].u;
    g_lightmapQuadVertices[0].v = g_lightmapTriangleVertices[v_end].v;

    g_lightmapQuadVertices[1].x = (float)tri_pos[v_start].x;
    g_lightmapQuadVertices[1].y = (float)tri_pos[v_start].y;
    g_lightmapQuadVertices[1].z = (float)tri_pos[v_start].z;
    g_lightmapQuadVertices[1].u = g_lightmapTriangleVertices[v_start].u;
    g_lightmapQuadVertices[1].v = g_lightmapTriangleVertices[v_start].v;

    delta_u = g_lightmapTriangleVertices[v_apex].u -
              ((g_lightmapQuadVertices[0].u - g_lightmapQuadVertices[1].u) * t + g_lightmapQuadVertices[1].u);
    delta_v = g_lightmapTriangleVertices[v_apex].v -
              ((g_lightmapQuadVertices[0].v - g_lightmapQuadVertices[1].v) * t + g_lightmapQuadVertices[1].v);

    g_lightmapQuadVertices[2].x = (float)corner2.x;
    g_lightmapQuadVertices[2].y = (float)corner2.y;
    g_lightmapQuadVertices[2].z = (float)corner2.z;
    g_lightmapQuadVertices[2].u = g_lightmapQuadVertices[1].u + delta_u;
    g_lightmapQuadVertices[2].v = g_lightmapQuadVertices[1].v + delta_v;

    g_lightmapQuadVertices[3].x = (float)corner3.x;
    g_lightmapQuadVertices[3].y = (float)corner3.y;
    g_lightmapQuadVertices[3].z = (float)corner3.z;
    g_lightmapQuadVertices[3].u = g_lightmapQuadVertices[0].u + delta_u;
    g_lightmapQuadVertices[3].v = g_lightmapQuadVertices[0].v + delta_v;
}

/* Shared rotation, screen projection and lightmap constants at VA 0x0047AEF0. */
#pragma data_seg(".rdata$L3")
const volatile double g_resourceRotationScale = 1.0 / 2147483648.0; /* VA0047AEF0 */
const volatile float g_math3dLightmapScale = 65536.0f; /* VA0047AEF8 */
const volatile float g_resourceProjectCenterX = 40960.0f; /* VA0047AEFC */
const volatile float g_resourceProjectCenterY = 25600.0f; /* VA0047AF00 */
const volatile float g_resourceUvScale = 256.0f;
const volatile double g_resourceBakeZero = 0.0;
const volatile float g_math3dUnitAndZero[2] = {1.0f, 0.0f};
#pragma data_seg()
