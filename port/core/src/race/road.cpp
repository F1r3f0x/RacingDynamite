#include "spline_c.h"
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
const SplineNode* TrackData::find_spline(i32 section, int rail, int direction,
                                         std::array<i16, 3>* location) const {
    if (splines.empty() || splines.size() > limit || rail < 0 || rail > 1 ||
        (direction != 1 && direction != -1)) return nullptr;
    auto read = [](const void* rows, int i, int r) {
        const auto* data = static_cast<const std::array<SplineNode, 2>*>(rows);
        return int(data[i][r].kind);
    };
    const auto count = i32(splines.size());
    i16 result[2];
    if (!rd_find_spline(splines.data(), read, count, index, i16(section % count), i16(rail),
                        i16(direction), result)) return nullptr;
    if (location) {
        if (sequence.size() != splines.size()) return nullptr;
        const auto& row = sequence[result[0]];
        *location = {result[0], result[1], i16((result[1] ? row.alternate : row.forward).placement)};
    }
    return &splines[result[0]][result[1]];
}

bool TrackData::build_splines() {
    if (sequence.empty() || sequence.size() > limit) return false;
    splines.assign(sequence.size(), {});
    std::vector<SplineNode*> markers;
    for (std::size_t i = 0; i < sequence.size(); ++i) {
        auto& row = splines[i];
        for (int rail = 0; rail < 2; ++rail) {
            const auto p = (rail ? sequence[i].alternate : sequence[i].forward).placement;
            auto& node = row[rail];
            if (p == -2) {
                node.kind = SplineNode::Kind::marker;
                markers.push_back(&node);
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
            static_assert(sizeof(formats::MshVertex) == 12 && sizeof(formats::MshPolygon) == 44 &&
                          offsetof(formats::MshPolygon, vi0) == 4 && offsetof(formats::MshPolygon, vi2) == 12);
            const i32 origin[] = {placement.pos_x, placement.pos_y, placement.pos_z};
            rd_track_centroid(mesh.vertices.data(), i32(mesh.vertices.size()), mesh.polygons.data(),
                              i32(mesh.polygons.size()), origin, node.centroid.data());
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
    // Windows packs one byte per marker in a zeroed buffer. The AI slope
    // calculation reads four bytes at offset six even for a marker (0x413d6c).
    // Model those bytes explicitly without reading past any native node.
    for (std::size_t i = 0; i < markers.size(); ++i)
        for (int byte = 0; byte < 4; ++byte)
            if (i + 6 + byte < markers.size()) markers[i]->start[1] |= 1 << (byte * 8);
    for (std::size_t i = 0; i < splines.size(); ++i)
        for (int rail = 0; rail < 2; ++rail) {
            auto& n = splines[i][rail];
            if (n.kind != SplineNode::Kind::road) continue;
            const auto* next = find_spline(i32(i) + 1, rail, 1);
            if (!next) return false;
            rd_spline_directions(n.start.data(), n.end.data(), next->start.data(), next->end.data(),
                                 n.heading.data(), n.inset.data());
        }
    return true;
}
} // namespace rd
