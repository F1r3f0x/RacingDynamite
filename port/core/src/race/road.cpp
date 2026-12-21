#include <cmath>
#include <rd/core/context.hpp>

namespace rd {
namespace {
using Placement = formats::PlcObject;
constexpr i32 limit = 1500;

i32 difference(i32 x, i32 y) { return static_cast<i32>(static_cast<u32>(x) - static_cast<u32>(y)); }
i32 add(i32 x, i32 y) { return static_cast<i32>(static_cast<u32>(x) + static_cast<u32>(y)); }

// Race_BuildRoadSequence weights each triangle corner, including repeated vertices.
// Mutate the shared mesh stream in placement order, as later objects can reuse it.
bool recenter(Placement& p, std::vector<u8>& bytes) {
    formats::MshSubmesh mesh;
    if (p.submesh_offset < 0 || !formats::parse_msh_submesh(bytes, p.submesh_offset, mesh) ||
        mesh.polygons.empty())
        return false;
    for (auto& v : mesh.vertices) {
        v.x = add(v.x, p.pos_x);
        v.y = difference(v.y, p.pos_y);
        v.z = add(v.z, p.pos_z);
    }
    i32 x = 0, y = 0, z = 0;
    i64 count = 0;
    for (int tier = 0; tier < 3 && !count; ++tier) {
        for (const auto& face : mesh.polygons) {
            const auto material = face.header >> 16;
            if (tier < 2 && material >= 40) continue;
            if (tier == 0 && material % 10 >= 5 && material % 10 != 6) continue;
            for (auto index : {face.vi0, face.vi1, face.vi2}) {
                if (index >= mesh.vertices.size()) return false;
                const auto& v = mesh.vertices[index];
                x = add(x, v.x);
                y = add(y, v.y);
                z = add(z, v.z);
                ++count;
            }
        }
    }
    if (!count) return false;
    p.pos_x = static_cast<i32>(x / count);
    p.pos_y = static_cast<i32>(y / count);
    p.pos_z = static_cast<i32>(z / count);
    auto* dst = bytes.data() + 4 * std::size_t(p.submesh_offset) + 8;
    for (auto v : mesh.vertices) {
        detail::write_le_raw(dst, difference(v.x, p.pos_x));
        detail::write_le_raw(dst + 4, add(v.y, p.pos_y));
        detail::write_le_raw(dst + 8, difference(v.z, p.pos_z));
        dst += 12;
    }
    return true;
}

f64 heading(const Placement& a, const Placement& b) {
    constexpr f64 turn = 6.2831853071796;
    auto angle = -std::atan2(f64(difference(a.pos_x, b.pos_x)), f64(difference(a.pos_z, b.pos_z)));
    if (angle < 0) angle += turn;
    if (angle >= turn) angle -= turn;
    return angle;
}
} // namespace

bool TrackData::build_road_sequence() {
    auto& objects = placements.objects;
    if (objects.size() > limit || !sequence.empty() || !lookup.empty()) return false;
    // Recenter in place only on a fresh track. Discard it on any validation failure.
    i32 start = -1, current = -1;
    road_candidates = 0;
    for (i32 i = 0; i < static_cast<i32>(objects.size()); ++i) {
        auto& p = objects[i];
        if (p.model_type > 50) continue;
        if (!recenter(p, meshes)) return false;
        if (p.model_type < 50 && p.model_type != 8) ++road_candidates;
        if (p.model_type == 0 && start < 0) start = i;
        if (p.model_type == 1 && current < 0) current = i;
    }
    if (start < 0 || current < 0) return false;
    lookup.resize(objects.size());
    std::array<bool, limit> visited{};
    auto nearest = [&](auto accepts) {
        f64 best = 99999999.;
        i32 next = -1;
        const auto& a = objects[current];
        for (i32 i = 0; i < static_cast<i32>(objects.size()); ++i) {
            const auto& b = objects[i];
            if (i == current || visited[i] || !accepts(b.model_type)) continue;
            const f64 x = difference(a.pos_x, b.pos_x), z = difference(a.pos_z, b.pos_z);
            const auto dy = difference(a.pos_y, b.pos_y);
            const f64 y = add(dy, dy);
            const auto distance = std::sqrt(x * x + y * y + z * z);
            if (distance < best) {
                best = distance;
                next = i;
            }
        }
        return next;
    };
    i32 out = 0;
    enum class Rail { main, primary, alternate };
    auto emit = [&](i32 from, i32 to, Rail rail = Rail::main) {
        if (out >= limit || to < 0) return false;
        const auto angle = heading(objects[from], objects[to]);
        visited[from] = true;
        const bool alternate = rail == Rail::alternate;
        lookup[from] = {alternate ? -out : out, angle};
        if (sequence.size() <= std::size_t(out)) sequence.resize(out + 1);
        auto& row = sequence[out++];
        if (alternate)
            row.alternate = {from, angle};
        else
            row = {{from, angle}, rail == Rail::primary ? RoadLink{-2, -2} : RoadLink{}};
        return true;
    };
    if (!emit(start, current)) return false;
    for (i32 step = 0; step < road_candidates - 3; ++step) {
        auto next = nearest([](i32 t) { return t == 2 || t == 3 || t == 7 || t == 9; });
        // A paired jump consumes two placements in one step. Windows retains
        // the previous destination once the ordinary candidates run out.
        if (next < 0) next = current;
        if (!emit(current, next)) return false;
        current = next;
        if (objects[current].model_type == 3) {
            const auto fork = current, first = out;
            auto rail = [&](bool alternate) {
                for (;;) {
                    const auto dest = nearest([&](i32 t) { return t == (alternate ? 5 : 4) || t == 6; });
                    if (!emit(current, dest, alternate ? Rail::alternate : Rail::primary)) return false;
                    current = dest;
                    if (objects[current].model_type == 6) return true;
                    ++step;
                }
            };
            if (!rail(false)) return false;
            const auto resume = out;
            out = first;
            current = fork;
            if (!rail(true)) return false;
            out = resume;
        }
        if (objects[current].model_type == 7) {
            next = nearest([](i32 t) { return t == 7; });
            if (next < 0) next = current;
            if (!emit(current, next)) return false;
            current = next;
        }
    }
    if (!emit(current, start)) return false;
    sequence.resize(out);
    return true;
}
} // namespace rd
