#include <rd/core/gfx/lisa/lisa_grid.hpp>

#include <algorithm>
#include <cmath>
#include <limits>

namespace rd::gfx {
namespace {
constexpr f64 radians = 0.0017453292519943333;

i32 trunc_word(f64 v) {
    if (v >= -2147483648.0 && v < 2147483648.0) return static_cast<i32>(v);
    return std::numeric_limits<i32>::min();
}

// First quadrant of g_lisaVisibilityOffsets. Pitch reflects at 180 degrees,
// and the Z component is the X component at the complementary yaw.
i32 offset(i32 pitch, i32 yaw) {
    constexpr i8 offsets[10][10] = {{0, 1, 2, 4, 5, 6, 7, 7, 8, 8}, {0, 1, 2, 4, 5, 6, 7, 7, 8, 8},
                                    {0, 1, 2, 3, 5, 6, 6, 7, 7, 7}, {0, 1, 2, 3, 4, 5, 6, 6, 7, 7},
                                    {0, 1, 2, 3, 4, 4, 5, 6, 6, 6}, {0, 0, 1, 2, 3, 4, 4, 5, 5, 5},
                                    {0, 0, 1, 2, 2, 3, 3, 3, 4, 4}, {0, 0, 0, 1, 1, 2, 2, 2, 2, 2},
                                    {0, 0, 0, 0, 0, 1, 1, 1, 1, 1}, {}};
    pitch = std::abs(pitch % 36);
    pitch = std::min(pitch, 36 - pitch);
    yaw = (yaw % 36 + 36) % 36;
    const int sign = (pitch > 9) == (yaw > 18) ? 1 : -1;
    yaw %= 18;
    return sign * offsets[std::min(pitch, 18 - pitch)][std::min(yaw, 18 - yaw)];
}
} // namespace

void LisaSystem::set_camera_viewport(i32 width, i32 height) {
    const f64 scaled = width * 0.003125;
    camera.projection_scale_x = trunc_word(scaled * 253);
    camera.projection_scale_y = trunc_word(height * 0.005 * 207.45999999999998);
    camera.depth_bias = trunc_word((scaled + height * 0.004166666666666667) * 0.3333333333333333 * 40);
    camera.screen_center_x = width / 2;
    camera.screen_center_y = height / 2;
}

void LisaSystem::update_camera_orientation() {
    auto& c = camera;
    const f64 dx = c.target_position[0] - c.position[0], dz = c.target_position[2] - c.position[2];
    const i32 x = trunc_word(dx), y = trunc_word(c.position[1] - c.target_position[1]), z = trunc_word(dz);
    const f32 distance = f32(std::sqrt(dz * dz + dx * dx));
    auto angle = [](f64 ratio, i32 base) {
        return trunc_word(std::atan2(ratio, 1.0) * 572.957795130822 + base);
    };
    if (!y)
        c.rotation[0] = 0;
    else if (!distance)
        c.rotation[0] = y < 0 ? 2700 : 900;
    else if (y > 0)
        c.rotation[0] = angle(f64(y) / distance, 0);
    else
        c.rotation[0] = angle(distance / -f64(y), 2700);

    // Coincident horizontal coordinates retain the previous yaw.
    if (x && z) {
        if ((x > 0) == (z > 0))
            c.rotation[1] = angle(f64(x) / z, x > 0 ? 0 : 1800);
        else
            c.rotation[1] = angle(-f64(z) / x, x > 0 ? 900 : 2700);
    } else if (z)
        c.rotation[1] = z > 0 ? 0 : 1800;
    else if (x)
        c.rotation[1] = x > 0 ? 900 : 2700;
    c.rotation[2] = c.target_roll;
}

void LisaSystem::collect_candidates(i32 side) {
    visible_objects.clear();
    camera.candidate_count = camera.visible_object_count = 0;
    if (cells_.empty() || side < 0) return;
    auto scan = [&](i64 x, i64 z, i32 width) {
        if (z < 0 || z >= i64(cells_.size()) / columns_) return;
        for (i64 col = std::max<i64>(0, x); col < std::min<i64>(columns_, x + width); ++col) {
            auto h = cells_[z * columns_ + col];
            if (!lookup(h)) continue;
            while (h.value < spatial_objects.size()) {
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
        const auto end = std::min<i64>(z + side, cells_.size() / columns_);
        for (i64 row = std::max<i64>(0, z); row < end; ++row)
            scan(x, row, side);
    } else {
        const i32 pitch = trunc_word(camera.rotation[0] * 0.01);
        const i32 yaw = trunc_word(camera.rotation[1] * 0.01) % 36;
        x += offset(pitch, yaw) - 3; // -4 and a pre-increment before the first read
        z += offset(pitch, 9 - yaw) - 10;
        constexpr i32 rows[][2] = {{8, -10},  {12, -13}, {14, -15}, {16, -17}, {18, -18},
                                   {18, -19}, {20, -20}, {19, -19}, {19, -19}, {19, -19},
                                   {19, -19}, {19, -19}, {19, -19}, {19, -18}, {17, -17},
                                   {16, -15}, {14, -13}, {12, -11}, {10, -8},  {2, 0}};
        for (auto [width, step] : rows) {
            scan(x, z++, width);
            x += width + step;
        }
    }
    camera.candidate_count = camera.visible_object_count = i32(visible_objects.size());
}

void LisaSystem::collect_orthographic_visible_objects() { collect_candidates(0); }

void LisaSystem::collect_visible_objects() {
    collect_candidates(camera.projection_mode);
    const auto& c = camera;
    const auto [p, y, r] = c.rotation;
    const f64 cx = std::cos(-p * radians), sx = std::sin(-p * radians);
    const f64 cy = std::cos(-y * radians), sy = std::sin(-y * radians);
    const f64 cz = std::cos(-r * radians), sz = std::sin(-r * radians);
    const f64 m[] = {cz * cy - sx * sy * sz,
                     -cx * sz,
                     cz * sy + sx * cy * sz,
                     cy * sz + cz * (sx * sy),
                     cz * cx,
                     sy * sz - cz * (sx * cy),
                     -cx * sy,
                     sx,
                     cx * cy};
    std::array<i32, 9> matrix{};
    for (int i = 0; i < 9; ++i)
        matrix[i] = trunc_word(m[i] * 16384);
    std::erase_if(visible_objects, [&](LisaHandle h) {
        const auto& obj = spatial_objects[h.value];
        auto dot = [&](int row) {
            u32 sum = 0;
            for (int j = 0; j < 3; ++j)
                sum += u32(trunc_word(obj.position[j] - c.position[j])) * matrix[row * 3 + j];
            return i32(sum) >> 15;
        };
        const i32 radius = i16(obj.binding.radius);
        i32 depth = i32(u32(dot(2)) + c.depth_bias);
        if (i32(u32(depth) + radius) < 0) return true;
        depth = std::max(depth, c.depth_bias);
        if (!depth) return true;
        auto project = [&](i32 value, i32 scale) {
            return u32(i64(i32(u32(value) * (0u - scale))) / depth);
        };
        u32 center = c.screen_center_x + project(dot(0), c.projection_scale_x);
        u32 extent = 2u - project(radius, c.projection_scale_x);
        // Both horizontal misses are required by Lisa_CollectVisibleObjects.
        if (i32(center + extent) < (raster_clip_left_fixed >> 8) &&
            i32(center - extent) > (raster_clip_right_bound >> 8))
            return true;
        center = c.screen_center_y + project(dot(1), c.projection_scale_y);
        extent = 2u - project(radius, c.projection_scale_y);
        return i32(center + extent) <= (raster_clip_top_bound >> 8) ||
               i32(center - extent) >= (raster_clip_bottom_bound >> 8);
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
