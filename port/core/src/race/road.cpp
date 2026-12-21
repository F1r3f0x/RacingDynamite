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

namespace rd {
const SplineNode* TrackData::find_spline(i32 section, int rail, int direction) const {
    const auto count = i32(splines.size());
    if (rail < 0 || rail > 1 || (direction != 1 && direction != -1)) return nullptr;
    // A missing rail switches sides. A marker advances without switching.
    for (int attempts = 0; attempts < count * 2; ++attempts, section += direction) {
        section = ((section % count) + count) % count;
        const auto& row = splines[section];
        if (row[rail].kind == SplineNode::Kind::missing) rail ^= 1;
        if (row[rail].kind != SplineNode::Kind::road) continue;
        if (section && row[1].kind == SplineNode::Kind::missing &&
            splines[section - 1][1].kind != SplineNode::Kind::missing)
            continue;
        if (index == 0 && section >= 171 && section <= 173) continue;
        return &row[rail];
    }
    return nullptr;
}

bool TrackData::build_splines() {
    if (sequence.empty() || sequence.size() > limit) return false;
    splines.assign(sequence.size(), {});
    for (std::size_t i = 0; i < sequence.size(); ++i) {
        auto& row = splines[i];
        for (int rail = 0; rail < 2; ++rail) {
            const auto p = (rail ? sequence[i].alternate : sequence[i].forward).placement;
            auto& node = row[rail];
            if (p == -2) {
                node.kind = SplineNode::Kind::marker;
                continue;
            }
            if (p < 0 && rail) continue;
            if (std::size_t(p) >= placements.objects.size() || std::size_t(p) >= road.chunks.size())
                return false;
            const auto& placement = placements.objects[p];
            const auto& tri = road.chunks[p];
            formats::MshSubmesh mesh;
            if (!formats::parse_msh_submesh(meshes, placement.submesh_offset, mesh) ||
                std::size_t(tri.rail0_vertex) >= mesh.vertices.size() ||
                std::size_t(tri.rail1_vertex) >= mesh.vertices.size())
                return false;
            auto world = [&](int vertex) {
                const auto& v = mesh.vertices[vertex];
                return std::array<i32, 3>{add(add(v.x, placement.pos_x), 25600), add(v.y, placement.pos_y),
                                          add(add(v.z, placement.pos_z), 25600)};
            };
            node.kind = SplineNode::Kind::road;
            node.tag = tri.tag;
            node.split = tri.split;
            node.start = world(tri.rail0_vertex);
            node.end = world(tri.rail1_vertex);
            if (!rail && (node.split == 1 || node.split == 2)) {
                row[1] = node;
                for (int k = 0; k < 3; ++k) {
                    auto mid = add(node.start[k], difference(node.end[k], node.start[k]) / 2);
                    if (node.split == 1)
                        node.start[k] = row[1].end[k] = mid;
                    else
                        node.end[k] = row[1].start[k] = mid;
                }
                break;
            }
        }
    }
    for (std::size_t i = 0; i < splines.size(); ++i)
        for (int rail = 0; rail < 2; ++rail) {
            auto& n = splines[i][rail];
            if (n.kind != SplineNode::Kind::road) continue;
            const auto* next = find_spline(i32(i) + 1, rail, 1);
            if (!next) return false;
            auto angle = [](i32 y, i32 x) { return f32(std::atan2(double(y), double(x))); };
            auto& h = n.heading;
            for (int axis : {2, 1}) {
                const int j = axis == 2 ? 0 : 3;
                auto middle = [&](int k) {
                    return add(difference(next->start[k], n.start[k]),
                               add(difference(n.start[k], n.end[k]) / 2,
                                   difference(next->end[k], next->start[k]) / 2));
                };
                h[j] = angle(difference(next->start[axis], n.start[axis]),
                             difference(next->start[0], n.start[0]));
                h[j + 1] = angle(middle(axis), middle(0));
                h[j + 2] =
                    angle(difference(next->end[axis], n.end[axis]), difference(next->end[0], n.end[0]));
            }
            h[6] = angle(difference(n.end[2], n.start[2]), difference(n.end[0], n.start[0]));
            h[7] = angle(difference(n.start[2], n.end[2]), difference(n.start[0], n.end[0]));
            for (int j = 0; j < 2; ++j) {
                const auto& point = j ? n.end : n.start;
                const double a = h[6 + j];
                n.inset[2 * j] = i32(point[0] + 18 * std::cos(a));
                n.inset[2 * j + 1] = i32(point[2] + 18 * std::sin(a));
            }
        }
    return true;
}
} // namespace rd
