#include <rd/core/context.hpp>

namespace rd {
namespace {
using Point = std::array<i32, 3>;
using Triangle = std::array<Point, 3>;

// The Windows query wraps each intermediate before signed comparisons/divisions.
i32 add(i32 a, i32 b) { return i32(u32(a) + u32(b)); }
i32 sub(i32 a, i32 b) { return i32(u32(a) - u32(b)); }
i32 mul(i32 a, i32 b) { return i32(u32(a) * u32(b)); }
i32 magnitude(i32 n) { return n < 0 ? sub(0, n) : n; }

bool contains(const Triangle& v, i32 x, i32 z) {
    bool inside = false;
    for (int i = 0, j = 2; i < 3; j = i++) {
        const auto& a = v[i];
        const auto& b = v[j];
        if ((a[2] <= z) == (b[2] <= z)) continue;
        const auto num = mul(sub(b[0], a[0]), sub(z, a[2]));
        const auto crossing = add(a[0], i32(i64(num) / sub(b[2], a[2])));
        if (x < crossing) inside = !inside;
    }
    return inside;
}

Point plane_normal(const Triangle& v) {
    Point a{}, c{};
    for (int i = 0; i < 3; ++i) {
        a[i] = sub(v[0][i], v[1][i]);
        c[i] = sub(v[2][i], v[1][i]);
    }
    return {sub(mul(c[2], a[1]), mul(c[1], a[2])), sub(mul(a[2], c[0]), mul(c[2], a[0])),
            sub(mul(c[1], a[0]), mul(a[1], c[0]))};
}
} // namespace

bool GroundQuery::run(const gfx::LisaSystem& lisa, Point point, bool wide, i32 margin, int wheel) {
    if (wheel < 0 || wheel > int(contacts.size())) return false;
    auto* hits = wheel ? &contacts[wheel - 1] : nullptr;
    if (hits) hits->clear();
    bool special = false;
    i32 nearest = 1000000;
    GroundResult best;
    for (auto handle : lisa.visible_objects) {
        if (handle.value >= lisa.spatial_objects.size()) return false;
        const auto& obj = lisa.spatial_objects[handle.value];
        const auto& binding = obj.binding;
        const i32 kind = i16(binding.option_a);
        const bool trigger = kind >= 300 && kind < 350;
        if (kind >= 100 && !(trigger && result.material >= 0 && result.material < 350)) continue;
        const auto& offset = obj.position;
        const auto x = sub(point[0], offset[0]), z = sub(point[2], offset[2]);
        const int radius = wide ? 900 : 600;
        if (magnitude(x) >= radius || magnitude(z) >= radius ||
            (trigger && magnitude(sub(point[1], offset[1])) >= 190))
            continue;
        auto bytes = binding.mesh;
        BinaryReader reader(bytes);
        u32 vertices, faces;
        if (!reader.read_u32_le(vertices) || !reader.read_u32_le(faces) ||
            vertices > reader.remaining() / 12 || !reader.skip(vertices * 12) ||
            faces > reader.remaining() / 44)
            return false;
        for (u32 f = 0; f < faces; ++f) {
            u32 header;
            reader.read_u32_le(header);
            const i32 material = header >> 16;
            Triangle v{};
            for (auto& vertex : v) {
                u32 index;
                if (!reader.read_u32_le(index) || index >= vertices) return false;
                BinaryReader coords(bytes.subspan(8 + 12 * index, 12));
                for (auto& value : vertex)
                    coords.read_i32_le(value);
            }
            reader.skip(28);
            auto sum = [&](int axis) { return add(add(v[0][axis], v[1][axis]), v[2][axis]); };
            if (!trigger && ((material >= 40 && material <= 79) || magnitude(sub(sum(0) / 3, x)) >= 200 ||
                             magnitude(sub(sum(2) / 3, z)) >= 200))
                continue;
            if (!contains(v, x, z)) continue;
            if (trigger) {
                result = {kind, offset, v, obj.self, i16(binding.option_b), kind};
                special = true;
                break;
            }
            if (hits) hits->push_back({handle, f});
            const auto distance = add(add(point[1], margin), sub(sum(1), mul(3, offset[1])) / 3);
            if (distance < 0 || distance >= nearest) continue;
            const auto normal = plane_normal(v);
            if (!normal[1]) continue;
            nearest = distance;
            for (auto& p : v) {
                p[0] = add(p[0], offset[0]);
                p[1] = sub(p[1], offset[1]);
                p[2] = add(p[2], offset[2]);
            }
            best = {material, normal, v, obj.self, i16(binding.option_b), kind};
        }
    }
    if (!special) {
        if (nearest < 1000000)
            result = best;
        else
            result.material = -1; // Other fields survive a miss.
    }
    return true;
}
} // namespace rd
