#include "weather_c.h"
#include <cmath>
#include <limits>
#include <rd/core/context.hpp>
#include <rd/core/race/spatial_query.h>

namespace rd {
namespace {
using Point = std::array<i32, 3>;
using Triangle = std::array<Point, 3>;

// The Windows query wraps each intermediate before signed comparisons/divisions.
i32 add(i32 a, i32 b) { return i32(u32(a) + u32(b)); }
i32 sub(i32 a, i32 b) { return i32(u32(a) - u32(b)); }
i32 mul(i32 a, i32 b) { return i32(u32(a) * u32(b)); }
i32 magnitude(i32 n) { return n < 0 ? sub(0, n) : n; }

inline Point read_vertex(const u8* mesh_base, u32 index) noexcept {
    const u8* p = mesh_base + 8u + std::size_t(index) * 12u;
    return {detail::read_le_raw<i32>(p),
            detail::read_le_raw<i32>(p + 4u),
            detail::read_le_raw<i32>(p + 8u)};
}

bool contains(const Triangle& v, i32 x, i32 z) {
    bool inside = false;
    for (int i = 0, j = 2; i < 3; j = i++) {
        const auto& a = v[i];
        const auto& b = v[j];
        if ((a[2] <= z) == (b[2] <= z)) continue;
        const auto num = mul(sub(b[0], a[0]), sub(z, a[2]));
        const i32 den = sub(b[2], a[2]);
        const i32 q = (num == std::numeric_limits<i32>::min() && den == -1)
                          ? std::numeric_limits<i32>::min()
                          : (num / den);
        const auto crossing = add(a[0], q);
        if (x < crossing) inside = !inside;
    }
    return inside;
}

// The original ground query advances 44 bytes even on the 20-byte faces
// of the bolt at 00493cf0. Decode the ten complete records in bounds.
// The remaining indices and external points are fixed values from
// the adjacent Windows tables. Never rely on native linker placement.
const Triangle* lightning_hit(i32 x, i32 z) {
    static const auto triangles = [] {
        std::array<Triangle, 22> out{};
        std::span<const u8> mesh(rd_lightning_mesh(), 652);
        auto vertex = [mesh](u32 id) -> Point {
            switch (id) {
            case 54: case 66: return {0, 10, 0};
            case 67: return {0, 0, 10};
            case 69: return {10, 0, 0};
            case 76: return {};
            case 77: return {0, 0, 4};
            case 83: return {48, 49, 52};
            case 84: return {54, 56, 58};
            case 251: return {87, 86, 86};
            }
            if (id >= 53) return {};
            BinaryReader reader(mesh.subspan(8 + 12 * id, 12));
            Point point{};
            for (auto& v : point) reader.read_i32_le(v);
            return point;
        };
        constexpr u32 tail[][3] = {
            {0,10,0}, {0,0,10}, {0,0,0}, {10,0,0}, {0,10,0}, {0,0,10}, {0,0,0},
            {23,26,28}, {49,52,54}, {66,67,69}, {76,77,77}, {83,83,84}};
        for (int i = 0; i < 10; ++i) {
            BinaryReader reader(mesh.subspan(216 + 44 * i, 12));
            for (auto& point : out[i]) {
                u32 id = 0;
                reader.read_u32_le(id);
                point = vertex(id);
            }
        }
        for (std::size_t i = 0; i < std::size(tail); ++i)
            for (int j = 0; j < 3; ++j) out[i + 10][j] = vertex(tail[i][j]);
        return out;
    }();
    for (const auto& triangle : triangles)
        if (contains(triangle, x, z)) return &triangle;
    return nullptr;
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
        if (kind == 301 && binding.mesh.data() == rd_lightning_mesh()) {
            if (auto hit = lightning_hit(x, z)) {
                result = {kind, offset, *hit, obj.self, i16(binding.option_b), kind};
                special = true;
            }
            continue;
        }
        auto bytes = binding.mesh;
        BinaryReader reader(bytes);
        u32 vertices, faces;
        if (!reader.read_u32_le(vertices) || !reader.read_u32_le(faces) ||
            static_cast<u64>(vertices) * 12u > reader.remaining() || !reader.skip(vertices * 12u) ||
            static_cast<u64>(faces) * 44u > reader.remaining())
            return false;
        const u8* mesh_base = bytes.data();
        for (u32 f = 0; f < faces; ++f) {
            u32 header = 0;
            reader.read_u32_le(header);
            const i32 material = header >> 16;
            Triangle v{};
            for (auto& vertex : v) {
                u32 index = 0;
                if (!reader.read_u32_le(index) || index >= vertices) return false;
                vertex = read_vertex(mesh_base, index);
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

void RaceWorldState::bake_srf_triangles(const gfx::LisaSystem& lisa) {
    const auto& grid = track.surface;
    baked_srf_triangles.assign(grid.triangles.size(), {});
    for (std::size_t id = 0; id < grid.triangles.size(); ++id) {
        const auto& t = grid.triangles[id];
        if (t.v_ptr < 0 || (t.v_ptr % 42) != 0) continue;
        const auto owner = std::size_t(t.object_index());
        if (owner >= lisa.spatial_objects.size()) continue;
        const auto& obj = lisa.spatial_objects[owner];
        auto bytes = obj.binding.mesh;
        BinaryReader head(bytes);
        u32 vertices = 0, faces = 0;
        if (!head.read_u32_le(vertices) || !head.read_u32_le(faces) ||
            static_cast<u64>(vertices) * 12u > head.remaining())
            continue;
        const u32 face = u16(t.poly_offset) * 4u, start = 8u + vertices * 12u;
        if (face < start || ((face - start) % 44u) != 0u || (face - start) / 44u >= faces ||
            std::size_t(face) + 44u > bytes.size())
            continue;
        BinaryReader reader(bytes.subspan(face));
        i32 header = 0;
        reader.read_i32_le(header);
        u32 vid[3]{};
        bool ok = true;
        for (auto& vertex : vid) {
            if (!reader.read_u32_le(vertex) || vertex >= vertices) {
                ok = false;
                break;
            }
        }
        if (!ok) continue;
        const u8* base = bytes.data();
        const auto& pos = obj.position;
        Triangle v{read_vertex(base, vid[0]), read_vertex(base, vid[1]), read_vertex(base, vid[2])};
        const i32 height = rd_spatial_height(pos[1], v[0][1], v[1][1], v[2][1]);
        const auto normal = plane_normal(v);
        for (auto& point : v) {
            point[0] = add(point[0], pos[0]);
            point[1] = sub(point[1], pos[1]);
            point[2] = add(point[2], pos[2]);
        }
        baked_srf_triangles[id] = {
            header >> 16,
            i16(obj.binding.option_a),
            i16(obj.binding.option_b),
            height,
            t.poly_offset,
            u32(owner),
            pos,
            normal,
            v,
            obj.self,
            bytes.data(),
            bytes.size(),
            true,
        };
    }
    baked_srf_valid = true;
}

// Menu_RaycastSpatialGrid uses SRF byte offsets into the two direction tables.
// The mesh owner is a Lisa slot, independent of the original PLC placement number.
bool RaceWorldState::raycast(const gfx::LisaSystem& lisa, i32 x, i32 y, i32 z) {
    const auto& grid = track.surface;
    if (grid.cell_size_x <= 0 || grid.cell_size_z <= 0) return false;
    auto col = x / grid.cell_size_x, row = z / grid.cell_size_z;
    if (col < 0 || row < 0 || col >= grid.grid_stride_x || row >= grid.grid_stride_z) return false;
    const auto index = std::size_t(row) * grid.grid_stride_x + col;
    if (index >= grid.cells.size()) return false;
    const auto& cell = grid.cells[index];
    RdSpatialRank rank{1000000000, 79};
    bool found = false;
    GroundResult selected;
    const bool use_baked = baked_srf_valid && baked_srf_triangles.size() == grid.triangles.size();
    auto scan = [&](const std::vector<i32>& indices, i32 offset, i32 count, bool positive) {
        if (!count) return true;
        if (offset < 0 || offset % 4 || count < 0 || std::size_t(offset / 4) + count > indices.size())
            return false;
        for (int i = 0; i < count; ++i) {
            const auto id = std::size_t(indices[offset / 4 + i]);
            if (id >= grid.triangles.size()) return false;
            const auto& t = grid.triangles[id];
            const RdSpatialSpan span{t.x_base, t.z_base, t.slope1, t.slope2, t.flags_dz};
            if (!rd_spatial_contains(&span, positive, x, z)) continue;
            const auto owner = std::size_t(t.object_index());
            if (t.v_ptr < 0 || t.v_ptr % 42 || owner >= lisa.spatial_objects.size()) return false;
            const auto& obj = lisa.spatial_objects[owner];
            if (use_baked) {
                const auto& b = baked_srf_triangles[id];
                if (b.valid && b.owner_index == owner && b.poly_offset == t.poly_offset &&
                    b.owner_pos == obj.position && b.mesh_ptr == obj.binding.mesh.data() &&
                    b.mesh_size == obj.binding.mesh.size() && b.object.value == obj.self.value &&
                    b.option_a == i16(obj.binding.option_a) &&
                    b.option_b == i16(obj.binding.option_b)) {
                    if (!rd_spatial_choose(&rank, b.material, b.height, y) && found) continue;
                    found = true;
                    selected = {b.material, b.normal, b.vertices, b.object, b.option_b, b.option_a};
                    continue;
                }
            }
            auto bytes = obj.binding.mesh;
            BinaryReader head(bytes);
            u32 vertices, faces;
            if (!head.read_u32_le(vertices) || !head.read_u32_le(faces) ||
                static_cast<u64>(vertices) * 12u > head.remaining())
                return false;
            const u32 face = u16(t.poly_offset) * 4u, start = 8 + vertices * 12;
            if (face < start || (face - start) % 44 || (face - start) / 44 >= faces ||
                face + 44 > bytes.size())
                return false;
            BinaryReader reader(bytes.subspan(face));
            i32 header = 0;
            reader.read_i32_le(header);
            const auto kind = header >> 16;
            u32 vid[3]{};
            for (auto& vertex : vid) {
                if (!reader.read_u32_le(vertex) || vertex >= vertices) return false;
            }
            const u8* base = bytes.data();
            const i32 y0 = detail::read_le_raw<i32>(base + 8u + std::size_t(vid[0]) * 12u + 4u);
            const i32 y1 = detail::read_le_raw<i32>(base + 8u + std::size_t(vid[1]) * 12u + 4u);
            const i32 y2 = detail::read_le_raw<i32>(base + 8u + std::size_t(vid[2]) * 12u + 4u);
            const auto& pos = obj.position;
            const auto height = rd_spatial_height(pos[1], y0, y1, y2);
            // Windows defaults to the first hit even when no score beats the initial limit.
            if (!rd_spatial_choose(&rank, kind, height, y) && found) continue;
            found = true;
            Triangle v{read_vertex(base, vid[0]), read_vertex(base, vid[1]), read_vertex(base, vid[2])};
            const auto normal = plane_normal(v);
            for (auto& point : v) {
                point[0] = add(point[0], pos[0]);
                point[1] = sub(point[1], pos[1]);
                point[2] = add(point[2], pos[2]);
            }
            selected = {kind, normal, v, obj.self, i16(obj.binding.option_b), i16(obj.binding.option_a)};
        }
        return true;
    };
    if (!scan(grid.table2_indices, cell.table2_offset, cell.table2_count, true) ||
        !scan(grid.table1_indices, cell.table1_offset, cell.table1_count, false))
        return false;
    if (found)
        ray_result = selected;
    else
        ray_result.material = -1;
    return true;
}

// The local physics tick calls Race_FindGroundTriangle after the first
// qualifying source. The leaf traverses the renderer's ordered visible list.
int RaceWorldState::terrain_event(gfx::LisaSystem& lisa, std::size_t index) {
    const auto& r = racers[index];
    const auto wide = physics[index].raised_terrain;
    const int radius = wide ? 900 : 600;
    const Point point{i32(r.pos_x), i32(r.pos_y), i32(r.pos_z)};
    int event = 0;
    if (scene.weather.lightning_active) {
        if (!ground.run(lisa, point, wide, 50)) return -1;
        if (ground.result.material == 301) event = 1;
    }
    bool query = false;
    for (const auto& source : scene.particles) {
        const auto& obj = scene.placements.at(source.placement);
        if (!obj.runtime_state) continue;
        const auto& pos = obj.position;
        const double dx = r.pos_x - pos[0], dz = r.pos_z - pos[2];
        if (dx >= 200 || dz >= 200) continue;
        if (track.index == 5 && source.kind == 300) {
            if (std::abs(dx) < 30 && std::abs(r.pos_y - pos[1]) < 30 && std::abs(dz) < 30)
                event = 300;
            continue;
        }
        query = true;
        break;
    }
    if (!query) return event;

    lisa.camera.position = {r.pos_x, r.pos_y + 500, r.pos_z};
    lisa.camera.rotation = {850, 0, 0};
    lisa.collect_orthographic_visible_objects();
    bool near_height = false;
    int hit = -1;
    for (auto handle : lisa.visible_objects) {
        const auto& obj = lisa.spatial_objects.at(handle.value);
        const int kind = i16(obj.binding.option_a);
        if (kind < 300 || kind >= 350) continue;
        const auto& pos = obj.position;
        const auto x = sub(point[0], pos[0]), z = sub(point[2], pos[2]);
        // A visible object's qualifying height stays set for later objects,
        // even when the first object is outside the horizontal query radius.
        near_height |= magnitude(sub(point[1], pos[1])) < 190;
        if (magnitude(x) >= radius || magnitude(z) >= radius || !near_height) continue;
        const auto mesh = obj.binding.mesh;
        if (kind == 301 && mesh.data() == rd_lightning_mesh()) {
            if (lightning_hit(x, z)) hit = kind;
            continue;
        }
        BinaryReader reader(mesh);
        u32 vertices, faces;
        if (!reader.read_u32_le(vertices) || !reader.read_u32_le(faces) ||
            static_cast<u64>(vertices) * 12u > reader.remaining() || !reader.skip(vertices * 12u) ||
            static_cast<u64>(faces) * 44u > reader.remaining()) return -1;
        const u8* mesh_base = mesh.data();
        for (u32 face = 0; face < faces; ++face) {
            reader.skip(4);
            Triangle tri{};
            for (auto& vertex : tri) {
                u32 id = 0;
                if (!reader.read_u32_le(id) || id >= vertices) return -1;
                vertex = read_vertex(mesh_base, id);
            }
            reader.skip(28);
            if (!contains(tri, x, z)) continue;
            hit = kind;
            break;
        }
    }
    if (hit == 300 || hit == 304) return hit;
    if (event == 300) return event;
    if (hit >= 301 && hit <= 303) return hit - 300;
    if (hit == 305) {
        for (const auto& source : scene.particles) {
            const auto& pos = scene.placements.at(source.placement).position;
            if (std::abs(r.pos_x - pos[0]) < 80 && std::abs(r.pos_z - pos[2]) < 80 && source.phase > 0)
                return 1;
        }
    }
    return event;
}

f64 footprint_scale(f64 speed_metric) {
    // Race_UpdatePhysicsAndCollisions multiplies the binary64 speed metric and
    // scale constant in extended precision before storing racer+0x5cc.
    return static_cast<f64>(
        RD_EXT80(speed_metric) * RD_EXT80(0.004545454545454545) + RD_EXT80(1.0));
}

namespace {
inline WheelSamplePoint project_wheel_point_sc(f64 pos_x, f64 pos_z,
                                               rd_ext80_t c, rd_ext80_t s,
                                               f64 scale, f64 lx, f64 lz) {
    // The stored ray origin is binary64. The grid lookup truncates X
    // after its store and Z directly from the extended register.
    const double x = (lx * c - lz * s) * scale + pos_x;
    const rd_ext80_t ray_z = (lz * c + lx * s) * scale + pos_z;
    const double z = ray_z;
    return {x, ray_z, z};
}
} // namespace

WheelSamplePoint project_wheel_point(f64 pos_x, f64 pos_z, f64 yaw, f64 scale, f64 lx, f64 lz) {
    const rd_ext80_t heading = yaw;
    const rd_ext80_t c = rd_x87_cos(heading), s = rd_x87_sin(heading);
    return project_wheel_point_sc(pos_x, pos_z, c, s, scale, lx, lz);
}

f64 wheel_plane_height(f64 x, f64 z, const GroundResult& hit, bool half, bool remote) {
    const auto& v = hit.vertices;
    const auto [nx, ny, nz] = hit.normal_or_offset;
    auto delta = [&](int axis) { return RD_EXT80(sub(v[1][axis], v[0][axis])); };
    const rd_ext80_t px = RD_EXT80(x) - v[0][0];
    const rd_ext80_t pz = RD_EXT80(z) - v[0][2];
    rd_ext80_t n = nz * (delta(2) - pz) + nx * (delta(0) - px) + delta(1) * ny;
    // The inner query stores the numerator before division. Both local
    // queries store the quotient before adding the plane's base height.
    if (half) n = static_cast<double>(n);
    if (ny) n /= ny;
    if (!remote) n = static_cast<double>(n);
    return n + v[0][1];
}

bool RaceWorldState::sample_wheels(const gfx::LisaSystem& lisa, std::size_t index, bool half, bool remote) {
    const auto& r = racers.at(index);
    const auto& bounds = models.at(players.at(index).car_model_id).bounds;
    const double scale = footprint_scale(r.speed_metric) * (half ? .5 : 1.);
    const rd_ext80_t heading = r.yaw;
    const rd_ext80_t c = rd_x87_cos(heading), s = rd_x87_sin(heading);
    const i32 ray_y = i32(RD_EXT80(r.pos_y) + 50);
    wheel_surfaces.resize(racers.size());
    for (int i = 0; i < 4; ++i) {
        const double lx = bounds[i >= 2] * 1.1, lz = bounds[(i == 0 || i == 3) ? 2 : 3] * 1.1;
        const auto point = project_wheel_point_sc(r.pos_x, r.pos_z, c, s, scale, lx, lz);
        if (!raycast(lisa, i32(point.x), ray_y, i32(point.ray_z)))
            return false;
        auto& wheel = wheel_surfaces[index][i];
        if (!half) wheel.previous_material = wheel.hit.material;
        wheel.hit = ray_result;
        if (!half) wheel.outer_material = ray_result.material;
        wheel.height = wheel_plane_height(point.x, point.z, wheel.hit, half, remote);
        if (!remote && track.index == 6 && r.road_section_index > 193 && r.road_section_index < 201 &&
            std::abs(wheel.height + r.ground_y) >= 5)
            wheel.height = -r.ground_y;
    }
    return true;
}

// Race_UpdateVehiclePhysics checks each wheel for the finish crossing before
// it promotes a shared section and advances the three quarter-track gates.
void RaceWorldState::update_lap(std::size_t index, f64 seconds) {
    auto& r = racers.at(index);
    const auto& wheels = wheel_surfaces.at(index);
    const auto count = i32(track.sequence.size());
    if (count < 4) return;
    for (auto& wheel : wheels) {
        const auto section = wheel.hit.section;
        if (r.lap_gate == 3 && !section && magnitude(r.last_wheel_section) == count - 1 &&
            !r.follow_finished) {
            ++r.completed_laps;
            r.lap_gate = 0;
            if (r.completed_laps >= 3 && settings.game_mode != 3) {
                r.has_quit_or_finished = 1;
                r.finish_position = r.current_standing_rank;
                if (index == 0 || (index == 1 && settings.game_splitscreen)) {
                    begin_finish();
                    finish_hud.age[index] = 0;
                }
            }
            r.lap_best = r.lap_elapsed;
            if (r.completed_laps <= 3) r.splits[r.completed_laps - 1] = r.lap_elapsed;
            r.lap_start = seconds;
            check_records(index);
        }
        if (section != 10000) r.last_wheel_section = section;
    }
    const auto& first = wheels[0].hit;
    const auto old = r.road_section_index;
    if (r.airborne != 1 && !r.landing_impact && !r.reset_to_road && wheels[3].hit.material != -1 &&
        first.section == wheels[1].hit.section && first.material < 100 && first.section != 10000) {
        r.road_section_index = first.section;
        r.road_mode = first.kind;
    }
    if (old != r.road_section_index) {
        r.previous_section = old;
        r.section_ticks = 0;
    } else if (r.section_ticks < 29)
        ++r.section_ticks;
    const auto q = count / 4, position = magnitude(r.road_section_index);
    if (r.lap_gate < 3 && position >= (r.lap_gate + 1) * q && position < (r.lap_gate + 2) * q) ++r.lap_gate;
}
} // namespace rd

namespace rd {
// Race_CollectClearanceEdges removes reversed edges shared by adjacent
// triangles. Preserve visible-object and polygon order for near-coincident seams.
bool RacerPhysics::collect_edges(const gfx::LisaSystem& lisa, i32 track, i32 x, i32 y, i32 z) {
    constexpr i32 limits[] = {350, 350, 200, 450, 350, 350, 125};
    if (track < 0 || track >= 7) return false;
    const int horizontal = raised_terrain ? 700 : 600, vertical = raised_terrain ? 2500 : limits[track];
    struct RawEdge {
        i32 x1, z1, x2, z2;
        bool paired;
    };
    std::vector<RawEdge> all;
    all.reserve(256);
    for (auto h : lisa.visible_objects) {
        if (h.value >= lisa.spatial_objects.size()) return false;
        const auto& obj = lisa.spatial_objects[h.value];
        const auto [ox, oy, oz] = obj.position;
        if (i16(obj.binding.option_a) >= 100 || magnitude(sub(x, ox)) >= horizontal ||
            magnitude(add(y, oy)) >= vertical || magnitude(sub(z, oz)) >= horizontal)
            continue;
        const auto bytes = obj.binding.mesh;
        BinaryReader mesh(bytes);
        u32 vertices, faces;
        if (!mesh.read_u32_le(vertices) || !mesh.read_u32_le(faces) ||
            static_cast<u64>(vertices) * 12u > mesh.remaining() || !mesh.skip(vertices * 12u) ||
            static_cast<u64>(faces) * 44u > mesh.remaining())
            return false;
        const u8* mesh_base = bytes.data();
        for (u32 f = 0; f < faces; ++f) {
            u32 header = 0;
            mesh.read_u32_le(header);
            const auto m = header >> 16;
            if (m >= 40 && m != 100 && m != 101 && !(raised_terrain && m >= 110 && m <= 131)) {
                mesh.skip(40);
                continue;
            }
            Triangle v{};
            for (auto& point : v) {
                u32 index = 0;
                if (!mesh.read_u32_le(index) || index >= vertices) return false;
                point = read_vertex(mesh_base, index);
            }
            mesh.skip(28);
            for (int i = 0; i < 3; ++i) {
                const auto& a = v[i];
                const auto& b = v[(i + 1) % 3];
                all.push_back({add(ox, a[0]), add(oz, a[2]), add(ox, b[0]), add(oz, b[2]), false});
            }
        }
    }
    auto close16 = [](i32 u, i32 v) noexcept {
        return static_cast<u64>(i64(u) - i64(v) + 15) <= 30u;
    };
    auto hash_cell = [](i32 cx, i32 cz) noexcept -> u32 {
        return ((u32(cx) * 73856093u) ^ (u32(cz) * 19349663u)) & 63u;
    };
    edges.clear();
    const std::size_t n = all.size();
    if (n == 0) return true;
    std::array<i32, 64> heads;
    heads.fill(-1);
    std::vector<i32> next(n, -1);
    for (std::size_t rev = n; rev > 0; --rev) {
        const std::size_t idx = rev - 1;
        const auto& b = all[idx];
        const u32 bucket = hash_cell(i32(i64(b.x2) >> 5), i32(i64(b.z2) >> 5));
        next[idx] = heads[bucket];
        heads[bucket] = i32(idx);
    }
    for (std::size_t i = 0; i < n; ++i) {
        if (all[i].paired) continue;
        const auto& a = all[i];
        const i32 cx0 = i32((i64(a.x1) - 15) >> 5);
        const i32 cx1 = i32((i64(a.x1) + 15) >> 5);
        const i32 cz0 = i32((i64(a.z1) - 15) >> 5);
        const i32 cz1 = i32((i64(a.z1) + 15) >> 5);
        std::array<u32, 4> buckets{};
        std::size_t bucket_count = 0;
        auto add_bucket = [&](i32 cx, i32 cz) {
            const u32 bk = hash_cell(cx, cz);
            for (std::size_t k = 0; k < bucket_count; ++k)
                if (buckets[k] == bk) return;
            buckets[bucket_count++] = bk;
        };
        add_bucket(cx0, cz0);
        if (cx1 != cx0) add_bucket(cx1, cz0);
        if (cz1 != cz0) add_bucket(cx0, cz1);
        if (cx1 != cx0 && cz1 != cz0) add_bucket(cx1, cz1);
        i32 best_j = -1;
        for (std::size_t k = 0; k < bucket_count; ++k) {
            const u32 bk = buckets[k];
            while (heads[bk] >= 0 && std::size_t(heads[bk]) <= i) heads[bk] = next[heads[bk]];
            for (i32 j = heads[bk]; j >= 0; j = next[j]) {
                if (best_j >= 0 && j >= best_j) break;
                const auto& b = all[std::size_t(j)];
                if (close16(a.x1, b.x2) && close16(a.z1, b.z2) && close16(a.x2, b.x1) &&
                    close16(a.z2, b.z1)) {
                    best_j = j;
                    break;
                }
            }
        }
        if (best_j >= 0) {
            all[i].paired = true;
            all[std::size_t(best_j)].paired = true;
        } else {
            edges.push_back({double(a.x1), double(a.z1), double(a.x2), double(a.z2)});
        }
    }
    return true;
}
} // namespace rd
