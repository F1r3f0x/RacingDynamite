#include "lisa_numeric.hpp"
#include <rd/core/gfx/lisa/object_matrix.h>
#include <rd/core/gfx/lisa/lisa_grid.hpp>

#include <algorithm>

namespace rd::gfx {
namespace {
using Vec = std::array<i32, 3>;
using Matrix = std::array<i32, 9>;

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
    rd_camera_matrix(camera.rotation.data(), camera.zoom, camera.projection_scale_x,
                     camera.projection_scale_y, panorama, camera_matrix.data());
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
            rd_object_matrix(obj.parameter.data(), sine.data(), camera_matrix.data(), panorama, m.data());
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
