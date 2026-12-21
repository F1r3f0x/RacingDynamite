#include <rd/core/math/lightmap.hpp>

extern "C" void rd_lightmap_quad(LightmapVertex*, LightmapVertex*, const Vec3d*, const LightmapMesh*,
                                 int32_t);

namespace rd {
void expand_palette_to_rgb(const u8* src, i32 width, i32 height, i32 src_stride, u8* dst, i32 dst_stride,
                           const u8* palette_rgb) noexcept {
    Math3d_ExpandPaletteToRGB(src, width, height, src_stride, dst, dst_stride, palette_rgb);
}

void clear_rgb(u8* dst, i32 width, i32 height, i32 dst_stride) noexcept {
    Math3d_ClearRGB(dst, width, height, dst_stride);
}

void quantize_rgb_to_palette(const u8* src, i32 width, i32 height, i32 src_stride, u8* dst, i32 dst_stride,
                             const u8* table_32k) noexcept {
    Math3d_QuantizeRGBToPalette(src, width, height, src_stride, dst, dst_stride, table_32k);
}

void modulate_texture_lightmap(const u8* lightmap_src, i32 lightmap_u0, i32 lightmap_v0, i32 lightmap_u1,
                               i32 lightmap_v1, i32 lightmap_stride, u8* dst, i32 width, i32 height,
                               i32 dst_stride, const TextureUvTri& uv,
                               const TextureSurfaceView& texture) noexcept {
    if (width <= 0 || height <= 0 || !lightmap_src || !dst || !texture.pixels_rgb || texture.width <= 0 ||
        texture.height <= 0 || texture.width >= 32768 || texture.height >= 32768)
        return;
    const TextureUVMatrix matrix{{}, uv.u0, uv.v0, {}, uv.u1, uv.v1, {}, uv.u2, uv.v2};
    const TextureSurface surface{0, texture.width,      texture.height,
                                 0, texture.pixels_rgb, texture.pitch_pixels};
    Math3d_ModulateTextureLightmap(0, 0, 0, 0, 0, 0, lightmap_src, lightmap_u0, lightmap_v0, lightmap_u1,
                                   lightmap_v1, lightmap_stride, dst, width, height, dst_stride, &matrix,
                                   &surface);
}

void apply_light(i32 width, i32 height, u8* dst, const Vec3d& p0, const Vec3d& p1, const Vec3d& p2,
                 const Vec3d& p3, const Vec3d& normal, const Vec3d& light_pos, const LightSource& light,
                 const LightingParams& context) noexcept {
    if (width <= 0 || height <= 0 || !dst)
        return;
    const ::LightSource source{0, light.color_r, light.color_g, light.color_b, {}, light.intensity};
    const ::LightingParams params{{}, context.intensity_scale};
    Math3d_ApplyLight(width, height, dst, &p0, &p1, &p2, &p3, &normal, &light_pos, &source, &params);
}

void setup_triangle_lightmap_quad(const Vec3d& base_pos, const LightmapMeshView& mesh, i32 triangle_index,
                                  LightmapQuadState& out) noexcept {
    if (triangle_index < 0 || size_t(triangle_index) >= mesh.indices.size() / 4 ||
        size_t(triangle_index) >= mesh.uvs.size() / 6)
        return;
    const auto indices = mesh.indices.subspan(size_t(triangle_index) * 4, 4);
    for (const auto vertex : indices.subspan(1))
        if (vertex < 0 || size_t(vertex) >= mesh.vertices.size() / 3)
            return;
    const LightmapMesh view{0, mesh.vertices.data(), 0,
                            0, indices.data(),       mesh.uvs.data() + size_t(triangle_index) * 6};
    rd_lightmap_quad(out.triangle.data(), out.quad.data(), &base_pos, &view, 0);
}
} // namespace rd
