#include <rd/core/gfx/lisa/object_matrix.h>
#include "lisa_numeric.hpp"
#include <rd/core/gfx/lisa/lisa_grid.hpp>

#include <algorithm>
#include <cmath>

namespace rd::gfx {
using lisa::radians;
using lisa::trunc_word;

void LisaSystem::set_camera_viewport(i32 width, i32 height) {
    i32 out[5];
    rd_camera_viewport(width, height, out);
    camera.projection_scale_x = out[0];
    camera.projection_scale_y = out[1];
    camera.depth_bias = out[2];
    camera.screen_center_x = out[3];
    camera.screen_center_y = out[4];
}

void LisaSystem::update_camera_orientation() {
    rd_camera_orientation(camera.rotation.data(), camera.position.data(),
                          camera.target_position.data(), camera.target_roll);
}

void LisaSystem::collect_candidates(i32 side) {
    visible_objects.clear();
    camera.candidate_count = camera.visible_object_count = 0;
    if (cells_.empty() || side < 0) return;
    const i64 rows = i64(cells_.size()) / columns_;
    const std::size_t obj_count = spatial_objects.size();
    auto scan = [&](i64 x, i64 z, i32 width) {
        if (z < 0 || z >= rows) return;
        const i64 col_start = std::max<i64>(0, x);
        const i64 col_end = std::min<i64>(columns_, x + width);
        if (col_start >= col_end) return;
        const std::size_t row_base = std::size_t(z) * std::size_t(columns_);
        for (i64 col = col_start; col < col_end; ++col) {
            auto h = cells_[row_base + std::size_t(col)];
            if (!h.valid() || !lookup(h)) continue;
            while (h.value < obj_count) {
                const auto& obj = spatial_objects[h.value];
                const i16 region = i16(obj.binding.option_c);
                if (obj.self == h && (!visibility_region || !region || region == visibility_region))
                    visible_objects.push_back(h);
                h = obj.spatial_link;
            }
        }
    };
    i64 x = trunc_word(camera.position[0]) / 256, z = trunc_word(camera.position[2]) / 256;
    if (side) {
        const auto yaw = camera.rotation[1] * radians;
        x += trunc_word(std::sin(yaw) * (side / 3)) - side / 2;
        z += trunc_word(std::cos(yaw) * (side / 3)) - side / 2;
        const auto end = std::min<i64>(z + side, rows);
        for (i64 row = std::max<i64>(0, z); row < end; ++row)
            scan(x, row, side);
    } else {
        const i32 pitch = trunc_word(camera.rotation[0] * 0.01);
        const auto* offset = rd_scan_offset(pitch, trunc_word(camera.rotation[1] * 0.01));
        x += offset[0] + rd_scan_rows[2] + 1;
        z += offset[1] + rd_scan_rows[1];
        for (int row = 3; rd_scan_rows[row] != -5000; row += 2) {
            scan(x, z++, rd_scan_rows[row]);
            x += rd_scan_rows[row] + rd_scan_rows[row + 1];
        }
    }
    camera.candidate_count = camera.visible_object_count = i32(visible_objects.size());
}

void LisaSystem::collect_orthographic_visible_objects() { collect_candidates(0); }

void LisaSystem::collect_visible_objects() {
    collect_candidates(camera.projection_mode);
    const auto& c = camera;
    std::array<i32, 9> matrix{};
    rd_visibility_matrix(c.rotation.data(), matrix.data());
    std::erase_if(visible_objects, [&](LisaHandle h) {
        const auto& obj = spatial_objects[h.value];
        auto delta = [&](int j) { return u32(trunc_word(obj.position[j] - c.position[j])); };
        return !rd_camera_visible(matrix.data(), delta(0), delta(1), delta(2), i16(obj.binding.radius),
                                  c.depth_bias, c.screen_center_x, c.screen_center_y,
                                  0u - c.projection_scale_x, 0u - c.projection_scale_y,
                                  raster_clip_left_fixed >> 8, raster_clip_right_bound >> 8,
                                  raster_clip_top_bound >> 8, raster_clip_bottom_bound >> 8);
    });
    camera.visible_object_count = i32(visible_objects.size());
}

void LisaSystem::cull_objects() {
    collect_candidates(camera.projection_mode);
    const auto& c = camera;
    const auto [p, y, r] = c.rotation;
    const f64 cp = std::cos(p * radians), sp = std::sin(p * radians);
    const f64 cy = std::cos(y * radians), sy = std::sin(y * radians);
    const f32 cr = f32(std::cos(r * radians)), sp_sy = f32(sp * sy);
    const f64 sr = std::sin(r * radians);
    // Element 2 really is sp*sy in the Windows culler.
    camera_matrix = {f32(cr * cy + sp_sy * sr),
                     f32(f64(cr) * sp_sy - cy * sr),
                     sp_sy,
                     f32(cp * sr),
                     f32(cr * cp),
                     f32(-sp),
                     f32(sr * (sp * cy) - cr * sy),
                     f32(sy * sr + cr * (sp * cy)),
                     f32(cp * cy)};
    if (!c.projection_scale_x || !c.projection_scale_y) {
        visible_objects.clear();
        camera.visible_object_count = 0;
        return;
    }
    auto edge = [](i32 bound, i32 center, i32 margin, i32 scale) {
        return f32((bound + (margin - f64(center)) * 256) * 1000 / (-256.0 * scale));
    };
    const f32 l = edge(raster_clip_left_fixed, c.screen_center_x, -1, c.projection_scale_x);
    const f32 rgt = edge(raster_clip_right_bound, c.screen_center_x, 1, c.projection_scale_x);
    const f32 t = edge(raster_clip_top_bound, c.screen_center_y, -1, c.projection_scale_y);
    const f32 b = edge(raster_clip_bottom_bound, c.screen_center_y, 1, c.projection_scale_y);
    const f32 corners[][2] = {{l, t}, {rgt, t}, {rgt, b}, {l, b}};
    std::array<std::array<i32, 3>, 4> planes{};
    for (int i = 0; i < 4; ++i) {
        auto [x0, y0] = corners[i];
        auto [x1, y1] = corners[(i + 1) % 4];
        const f64 nx = 1000.f * y0 - y1 * 1000.f;
        const f64 ny = x1 * 1000.f - 1000.f * x0;
        const f64 nz = y1 * x0 - x1 * y0;
        const f64 len = std::sqrt(nz * nz + ny * ny + nx * nx);
        if (!len) continue;
        const f64 a = f32(nx / len * 262144), b = f32(ny / len * 262144), d = f32(nz / len * 262144);
        const auto& m = camera_matrix;
        planes[i] = {trunc_word(d * m[2] + b * m[1] + a * m[0]), trunc_word(a * m[3] + b * m[4] + d * m[5]),
                     trunc_word(d * m[8] + b * m[7] + a * m[6])};
    }
    std::erase_if(visible_objects, [&](LisaHandle h) {
        const auto& obj = spatial_objects[h.value];
        u32 mask = 0;
        for (const auto& plane : planes) {
            u32 distance = u32(obj.binding.radius) << 18;
            for (int j = 0; j < 3; ++j)
                distance += (u32(obj.position[j]) - trunc_word(c.position[j])) * plane[j];
            mask |= distance;
        }
        return i32(mask) <= 0;
    });
    camera.visible_object_count = i32(visible_objects.size());
}

} // namespace rd::gfx
