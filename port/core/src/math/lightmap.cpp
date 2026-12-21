#include <rd/core/math/lightmap.hpp>

#include <algorithm>

namespace rd {

namespace {

constexpr f32 kLightmapScale = 65536.0f;

i32 reduce_step(i32 step, i32 period) noexcept {
    if (period <= 0) return step;
    while (step > period) step -= period;
    while (step < 0) step += period;
    return step;
}

i32 reduce_start(i32 start, i32 period) noexcept {
    if (period <= 0) return start;
    while (start > period) start %= period;
    while (start < 0) start += period;
    return start;
}

} // namespace

void expand_palette_to_rgb(const u8* src, i32 width, i32 height, i32 src_stride,
                           u8* dst, i32 dst_stride, const u8* palette_rgb) noexcept {
    for (i32 y = 0; y < height; ++y) {
        const u8* row = src + static_cast<std::ptrdiff_t>(y) * src_stride;
        u8* pixel = dst + static_cast<std::ptrdiff_t>(y) * dst_stride;
        for (i32 x = 0; x < width; ++x) {
            const u8* color = palette_rgb + 3u * row[x];
            pixel[0] = color[0];
            pixel[1] = color[1];
            pixel[2] = color[2];
            pixel += 3;
        }
    }
}

void clear_rgb(u8* dst, i32 width, i32 height, i32 dst_stride) noexcept {
    for (i32 y = 0; y < height; ++y) {
        u8* pixel = dst;
        for (i32 x = 0; x < width; ++x) {
            pixel[0] = 12;
            pixel[1] = 12;
            pixel[2] = 12;
            pixel += 3;
        }
        dst += dst_stride;
    }
}

void quantize_rgb_to_palette(const u8* src, i32 width, i32 height, i32 src_stride,
                             u8* dst, i32 dst_stride, const u8* table_32k) noexcept {
    for (i32 y = 0; y < height; ++y) {
        const u8* pixel = src;
        for (i32 x = 0; x < width; ++x) {
            const u32 green = pixel[1] >> 3;
            const u32 red = pixel[0] >> 3;
            const u32 blue = pixel[2] >> 3;
            dst[x] = table_32k[(red << 10) | (green << 5) | blue];
            pixel += 3;
        }
        src += src_stride;
        dst += dst_stride;
    }
}

void modulate_texture_lightmap(
    const u8* lightmap_src,
    i32 lightmap_u0, i32 lightmap_v0,
    i32 lightmap_u1, i32 lightmap_v1,
    i32 lightmap_stride,
    u8* dst,
    i32 width, i32 height,
    i32 dst_stride,
    const TextureUvTri& uv,
    const TextureSurfaceView& texture) noexcept {
    // Rule #5: guard zero/negative dimensions (x86 traps SIGFPE, ARM returns 0).
    if (width <= 0 || height <= 0 || !lightmap_src || !dst || !texture.pixels_rgb) {
        return;
    }
    const f32 tw = static_cast<f32>(texture.width);
    const f32 th = static_cast<f32>(texture.height);
    const i32 period_u = static_cast<i32>(static_cast<u32>(texture.width) << 16);
    const i32 period_v = static_cast<i32>(static_cast<u32>(texture.height) << 16);

    i32 du_dx = static_cast<i32>(((tw * (static_cast<f64>(uv.u1) - uv.u0)) / width) * kLightmapScale);
    i32 du_dy = static_cast<i32>(((th * (static_cast<f64>(uv.u2) - uv.u0)) / height) * kLightmapScale);
    i32 dv_dx = static_cast<i32>(((tw * (static_cast<f64>(uv.v1) - uv.v0)) / width) * kLightmapScale);
    i32 dv_dy = static_cast<i32>(((th * (static_cast<f64>(uv.v2) - uv.v0)) / height) * kLightmapScale);

    const i32 light_dx = static_cast<i32>((static_cast<u32>(lightmap_u1) << 16) - static_cast<u32>(lightmap_u0)) / width;
    const i32 light_dy = static_cast<i32>((static_cast<u32>(lightmap_v1) << 16) - static_cast<u32>(lightmap_v0)) / height;

    du_dx = reduce_step(du_dx, period_u);
    dv_dx = reduce_step(dv_dx, period_v);
    du_dy = reduce_step(du_dy, period_u);
    dv_dy = reduce_step(dv_dy, period_v);

    i32 start_u = reduce_start(static_cast<i32>(static_cast<f64>(uv.u0) * tw * kLightmapScale), period_u);
    i32 start_v = reduce_start(static_cast<i32>(static_cast<f64>(uv.v0) * th * kLightmapScale), period_v);

    i32 light_v = lightmap_v0;
    for (i32 y = 0; y < height; ++y) {
        i32 u = start_u;
        i32 v = start_v;
        i32 light_u = lightmap_u0;
        const u8* row = lightmap_src + static_cast<std::ptrdiff_t>(light_v / 65536) * lightmap_stride;
        u8* out = dst;
        for (i32 x = 0; x < width; ++x) {
            const i32 tex_idx = (v / 65536) * texture.pitch_pixels + (u / 65536);
            const u8* texel = texture.pixels_rgb + static_cast<std::ptrdiff_t>(tex_idx) * 3;
            const u8* light = row + static_cast<std::ptrdiff_t>(light_u / 65536) * 3;
            const u32 r = (static_cast<u32>(light[0]) * texel[0]) >> 7;
            const u32 g = (static_cast<u32>(light[1]) * texel[1]) >> 7;
            const u32 b = (static_cast<u32>(texel[2]) * light[2]) >> 7;
            out[0] = static_cast<u8>(r >= 256 ? 255 : r);
            out[1] = static_cast<u8>(g >= 256 ? 255 : g);
            out[2] = static_cast<u8>(b >= 256 ? 255 : b);
            out += 3;

            light_u += light_dx;
            u += du_dx;
            v += dv_dx;
            if (v > period_v) v -= period_v;
            if (u > period_u) u -= period_u;
        }
        light_v += light_dy;
        start_u += du_dy;
        start_v += dv_dy;
        if (start_v > period_v) start_v -= period_v;
        if (start_u > period_u) start_u -= period_u;
        dst += dst_stride;
    }
}

void apply_light(i32 width, i32 height, u8* dst,
                 const Vec3d& p0, const Vec3d& p1,
                 const Vec3d& p2, const Vec3d& p3,
                 const Vec3d& normal, const Vec3d& light_pos,
                 const LightSource& light, const LightingParams& context) noexcept {
    if (width <= 0 || height <= 0 || !dst) return;

    f32 dot = static_cast<f32>(vec3_normalized_diff_dot(normal, p0, light_pos));
    const f64 dist = vec3_distance(p0, light_pos);
    const f64 atten = 300.0f / (static_cast<f32>(dist * dist) + 1.0f);
    const f64 light_val = static_cast<f64>(context.intensity_scale * dot) * light.intensity * atten;
    if (light_val < 0.005) {
        return;
    }

    Vec3d left_curr = p0;
    Vec3d left_step = p2;
    vec3_sub(left_step, p0);
    vec3_scale_div(left_step, static_cast<f32>(height));

    Vec3d right_curr = p1;
    Vec3d right_step = p3;
    vec3_sub(right_step, p1);
    vec3_scale_div(right_step, static_cast<f32>(height));

    const f32 scale_r = static_cast<f32>(light.color_r) * context.intensity_scale * light.intensity;
    const f32 scale_g = static_cast<f32>(light.color_g) * context.intensity_scale * light.intensity;
    const f32 scale_b = static_cast<f32>(light.color_b) * context.intensity_scale * light.intensity;
    const f32 width_scale = static_cast<f32>(width);

    i32 row_offset = 0;
    for (i32 row = 0; row < height; ++row) {
        Vec3d pt_curr = left_curr;
        Vec3d pt_step = right_curr;
        vec3_sub(pt_step, left_curr);
        vec3_scale_div(pt_step, width_scale);

        i32 pixel_offset = row_offset;
        for (i32 col = 0; col < width; ++col) {
            dot = static_cast<f32>(vec3_normalized_diff_dot(normal, pt_curr, light_pos));
            if (dot > 0.0f) {
                const f64 dist_sq = vec3_distance_sq(pt_curr, light_pos);
                const f64 factor = (300.0f / (static_cast<f32>(dist_sq) + 1.0f)) * dot;
                u8* pix = dst + pixel_offset;
                const i32 r = static_cast<i32>(pix[0] + factor * scale_r);
                const i32 g = static_cast<i32>(pix[1] + factor * scale_g);
                const i32 b = static_cast<i32>(pix[2] + factor * scale_b);
                pix[0] = static_cast<u8>(std::min(r, 255));
                pix[1] = static_cast<u8>(std::min(g, 255));
                pix[2] = static_cast<u8>(std::min(b, 255));
            }
            vec3_add(pt_curr, pt_step);
            pixel_offset += 3;
        }
        vec3_add(left_curr, left_step);
        vec3_add(right_curr, right_step);
        row_offset += 0x300;
    }
}

void setup_triangle_lightmap_quad(const Vec3d& base_pos, const LightmapMeshView& mesh,
                                  i32 triangle_index, LightmapQuadState& out) noexcept {
    const std::size_t idx_base = static_cast<std::size_t>(triangle_index) * 4u;
    const std::size_t uv_base = static_cast<std::size_t>(triangle_index) * 6u;
    for (std::size_t i = 0; i < 3; ++i) {
        const std::size_t vi = static_cast<std::size_t>(mesh.indices[idx_base + 1u + i]) * 3u;
        out.triangle[i].x = static_cast<f32>(mesh.vertices[vi + 0] + base_pos.x);
        out.triangle[i].y = static_cast<f32>(mesh.vertices[vi + 1] + base_pos.y);
        out.triangle[i].z = static_cast<f32>(mesh.vertices[vi + 2] + base_pos.z);
        out.triangle[i].u = mesh.uvs[uv_base + i * 2u + 0u];
        out.triangle[i].v = mesh.uvs[uv_base + i * 2u + 1u];
    }

    Vec3d tri_pos[3];
    for (std::size_t i = 0; i < 3; ++i) {
        tri_pos[i] = {out.triangle[i].x, out.triangle[i].y, out.triangle[i].z};
    }

    f32 max_dist_sq = static_cast<f32>(vec3_distance_sq(tri_pos[0], tri_pos[1]));
    i32 longest = 0;
    const f32 d12 = static_cast<f32>(vec3_distance_sq(tri_pos[1], tri_pos[2]));
    if (d12 > max_dist_sq) {
        longest = 1;
        max_dist_sq = d12;
    }
    const f32 d20 = static_cast<f32>(vec3_distance_sq(tri_pos[2], tri_pos[0]));
    if (d20 > max_dist_sq) {
        longest = 2;
    }

    const i32 v_start = (longest + 1) % 3;
    const i32 v_apex = (longest + 2) % 3;
    const i32 v_end = (longest + 3) % 3;

    Vec3d edge_vec = tri_pos[v_end];
    vec3_sub(edge_vec, tri_pos[v_start]);
    Vec3d apex_vec = tri_pos[v_apex];
    vec3_sub(apex_vec, tri_pos[v_start]);

    const f32 len_edge = static_cast<f32>(vec3_length(edge_vec));
    const f32 len_apex = static_cast<f32>(vec3_length(apex_vec));
    if (len_edge == 0.0f) return;

    vec3_normalize(edge_vec);
    vec3_normalize(apex_vec);
    const f32 t = static_cast<f32>((vec3_dot(apex_vec, edge_vec) * len_apex) / len_edge);

    edge_vec = tri_pos[v_end];
    vec3_sub(edge_vec, tri_pos[v_start]);
    vec3_scale_mul(edge_vec, t);
    vec3_add(edge_vec, tri_pos[v_start]);

    apex_vec = tri_pos[v_apex];
    vec3_sub(apex_vec, edge_vec);

    Vec3d corner2 = tri_pos[v_start];
    vec3_add(corner2, apex_vec);
    Vec3d corner3 = tri_pos[v_end];
    vec3_add(corner3, apex_vec);

    out.quad[0] = {static_cast<f32>(tri_pos[v_end].x), static_cast<f32>(tri_pos[v_end].y),
                   static_cast<f32>(tri_pos[v_end].z),
                   out.triangle[v_end].u, out.triangle[v_end].v};
    out.quad[1] = {static_cast<f32>(tri_pos[v_start].x), static_cast<f32>(tri_pos[v_start].y),
                   static_cast<f32>(tri_pos[v_start].z),
                   out.triangle[v_start].u, out.triangle[v_start].v};

    const f64 du = out.triangle[v_apex].u - ((out.quad[0].u - out.quad[1].u) * t + out.quad[1].u);
    const f64 dv = out.triangle[v_apex].v - ((out.quad[0].v - out.quad[1].v) * t + out.quad[1].v);

    out.quad[2] = {static_cast<f32>(corner2.x), static_cast<f32>(corner2.y),
                   static_cast<f32>(corner2.z),
                   static_cast<f32>(out.quad[1].u + du), static_cast<f32>(out.quad[1].v + dv)};
    out.quad[3] = {static_cast<f32>(corner3.x), static_cast<f32>(corner3.y),
                   static_cast<f32>(corner3.z),
                   static_cast<f32>(out.quad[0].u + du), static_cast<f32>(out.quad[0].v + dv)};
}

} // namespace rd
