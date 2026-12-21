#ifndef RD_CORE_MATH_LIGHTMAP_HPP
#define RD_CORE_MATH_LIGHTMAP_HPP

#include <array>
#include <rd/core/math/vec3.hpp>
#include <rd/core/types.hpp>
#include <span>

namespace rd {

struct TextureSurfaceView {
    i32 width = 0;
    i32 height = 0;
    i32 pitch_pixels = 0;
    const u8* pixels_rgb = nullptr;
};

struct TextureUvTri {
    f32 u0 = 0.0f, v0 = 0.0f;
    f32 u1 = 0.0f, v1 = 0.0f;
    f32 u2 = 0.0f, v2 = 0.0f;
};

struct LightSource {
    f32 intensity = 0.0f;
    i32 color_r = 0;
    i32 color_g = 0;
    i32 color_b = 0;
};

struct LightingParams {
    f32 intensity_scale = 1.0f;
};

struct LightmapVertex {
    f32 x = 0.0f;
    f32 y = 0.0f;
    f32 z = 0.0f;
    f32 u = 0.0f;
    f32 v = 0.0f;
};

struct LightmapMeshView {
    std::span<const i32> vertices; // x,y,z triples
    std::span<const i32> indices;  // 4 ints per triangle; verts at +1,+2,+3
    std::span<const f32> uvs;      // 6 floats per triangle
};

struct LightmapQuadState {
    std::array<LightmapVertex, 3> triangle{};
    std::array<LightmapVertex, 4> quad{};
};

void expand_palette_to_rgb(const u8* src, i32 width, i32 height, i32 src_stride,
                           u8* dst, i32 dst_stride, const u8* palette_rgb) noexcept;

void clear_rgb(u8* dst, i32 width, i32 height, i32 dst_stride) noexcept;

void quantize_rgb_to_palette(const u8* src, i32 width, i32 height, i32 src_stride,
                             u8* dst, i32 dst_stride, const u8* table_32k) noexcept;

void modulate_texture_lightmap(
    const u8* lightmap_src,
    i32 lightmap_u0, i32 lightmap_v0,
    i32 lightmap_u1, i32 lightmap_v1,
    i32 lightmap_stride,
    u8* dst,
    i32 width, i32 height,
    i32 dst_stride,
    const TextureUvTri& uv,
    const TextureSurfaceView& texture) noexcept;

void apply_light(i32 width, i32 height, u8* dst,
                 const Vec3d& p0, const Vec3d& p1,
                 const Vec3d& p2, const Vec3d& p3,
                 const Vec3d& normal, const Vec3d& light_pos,
                 const LightSource& light, const LightingParams& context) noexcept;

void setup_triangle_lightmap_quad(const Vec3d& base_pos, const LightmapMeshView& mesh,
                                  i32 triangle_index, LightmapQuadState& out) noexcept;

} // namespace rd

#endif // RD_CORE_MATH_LIGHTMAP_HPP
