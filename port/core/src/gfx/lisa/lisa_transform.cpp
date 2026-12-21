#include "lisa_numeric.hpp"
#include <rd/core/gfx/lisa/lisa_grid.hpp>

#include <algorithm>
#include <cmath>

namespace rd::gfx {
namespace {
using Vec = std::array<i32, 3>;
using Matrix = std::array<i32, 9>;

std::array<f32, 9> projection(const LisaCamera& c, bool panorama) {
    const auto [x, y, z] = c.rotation;
    const f64 cx = std::cos(-x * lisa::radians), sx = std::sin(-x * lisa::radians);
    const f64 cy = std::cos(-y * lisa::radians), sy = std::sin(-y * lisa::radians);
    const f32 cz = f32(std::cos(-z * lisa::radians));
    const f64 sz = std::sin(-z * lisa::radians);
    const f64 scale = panorama ? 256 : 1024;
    const f32 xs = f32(-f64(c.projection_scale_x) * c.zoom * scale);
    const f32 ys = f32(-f64(c.projection_scale_y) * scale);
    const f32 sx_sy = f32(sx * sy), sx_cy = f32(sx * cy);
    return {f32((cz * cy - sx_sy * sz) * xs), f32(-((xs * cx) * sz)), f32((cz * sy + sx_cy * sz) * xs),
            f32((cy * sz + sx_sy * cz) * ys), f32((ys * cx) * cz),    f32((sz * sy - sx_cy * cz) * ys),
            f32(-(sy * cx) * 262144),         f32(sx * 262144),       f32(cy * cx * 262144)};
}

Matrix object_matrix(LisaSpatialObject& object, const std::vector<f32>& sine,
                     const std::array<f32, 9>& camera) {
    // Positive full turns retain 3600, negative full turns become zero.
    for (auto& parameter : object.parameter) {
        const i32 a = i16(parameter);
        if (a < 0) parameter = u16((a % 3600 + 3600) % 3600);
        if (a > 3600) parameter = u16(1 + (a - 1) % 3600);
    }
    const auto [yaw, roll, pitch] = object.parameter;
    const auto cy = sine[6300 - yaw], cr = sine[6300 - roll], cp = sine[2700 + pitch];
    const auto sy = sine[5400 - yaw], sr = sine[5400 - roll], sp = sine[1800 + pitch];
    const f32 t0 = sy * sr, t1 = sy * cr;
    const f32 r[] = {cr * cp + sp * t0, t0 * cp - sp * cr, cy * sr, -(sp * cy), -(cy * cp), sy,
                     t1 * sp - sr * cp, sr * sp + t1 * cp, cy * cr};
    Matrix result{};
    for (int row = 0; row < 9; row += 3)
        for (int j = 0; j < 3; ++j)
            result[row + j] = lisa::trunc_word(r[6 + j] * camera[row + 2] + r[3 + j] * camera[row + 1] +
                                               r[j] * camera[row]);
    return result;
}

i32 dot(const Matrix& m, int row, const Vec& v) {
    return i32(u32(m[3 * row]) * v[0] + u32(m[3 * row + 1]) * v[1] + u32(m[3 * row + 2]) * v[2]);
}
} // namespace

bool LisaSystem::transform_vertices() {
    vertices.clear();
    visible_submeshes.clear();
    camera.transformed_vertex_count = 0;
    const bool panorama = camera.projection_scale_x > 300;
    mirrored_ = camera.zoom <= 0;
    const i32 min_depth = i32(u32(camera.depth_bias) * 4);
    if (min_depth < 0) return false;
    camera_matrix = projection(camera, panorama);
    Matrix translation{};
    std::transform(camera_matrix.begin(), camera_matrix.end(), translation.begin(), lisa::trunc_word);
    Vec position{}, fraction{}, origin{};
    for (int i = 0; i < 3; ++i) {
        position[i] = lisa::trunc_word(camera.position[i]);
        fraction[i] = lisa::trunc_word((camera.position[i] - position[i]) * 4096);
    }
    for (int i = 0; i < 3; ++i)
        origin[i] = dot(translation, i, fraction) / 4096;

    // Validate every stream before publishing ranges or normalizing angles.
    u32 total = 0;
    for (auto h : visible_objects) {
        const auto* obj = lookup(h);
        if (!obj || (obj->parameter != std::array<u16, 3>{} && sine.size() != 8100)) return false;
        BinaryReader reader(obj->binding.mesh);
        u32 count, polygons;
        if (!reader.read_u32_le(count) || !reader.read_u32_le(polygons) ||
            count > reader.remaining() / 12 || count > 20000 - total ||
            polygons > (reader.remaining() - count * 12) / 4)
            return false;
        total += count;
    }
    vertices.reserve(total);
    for (auto h : visible_objects) {
        auto& obj = spatial_objects[h.value];
        BinaryReader reader(obj.binding.mesh);
        u32 count = 0, polygons = 0;
        reader.read_u32_le(count);
        reader.read_u32_le(polygons);
        visible_submeshes.push_back({h, u32(vertices.size()), count, polygons});
        Vec relative{}, base{};
        for (int i = 0; i < 3; ++i)
            relative[i] = i32(u32(obj.position[i]) - position[i]);
        for (int i = 0; i < 3; ++i)
            base[i] = i32(u32(dot(translation, i, relative)) - origin[i]);
        Matrix m = translation;
        if (obj.parameter != std::array<u16, 3>{})
            m = object_matrix(obj, sine, camera_matrix);
        else
            for (int i : {1, 4, 7})
                m[i] = i32(0u - m[i]);

        for (u32 i = 0; i < count; ++i) {
            Vec v{};
            for (auto& coord : v)
                reader.read_i32_le(coord);
            const i32 ez = i32(u32(base[2]) + dot(m, 2, v));
            const i32 depth = std::max(min_depth, i32(u32(min_depth) + (ez >> 16)));
            auto project = [&](int axis, i32 center) {
                const i32 value = i32(u32(base[axis]) + dot(m, axis, v));
                const i32 q = depth ? value / depth : 0;
                return i32((u32(center) << 8) + u32(q) * (panorama ? 4 : 1));
            };
            vertices.push_back(
                {project(0, camera.screen_center_x), project(1, camera.screen_center_y), depth});
        }
    }
    camera.transformed_vertex_count = i32(vertices.size());
    return true;
}

} // namespace rd::gfx
