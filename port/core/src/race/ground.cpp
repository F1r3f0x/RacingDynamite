#include "weather_c.h"
#include <cmath>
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
    i32 best = 1000000000, best_kind = 79;
    bool found = false;
    GroundResult selected;
    auto scan = [&](const std::vector<i32>& indices, i32 offset, i32 count, bool positive) {
        if (!count) return true;
        if (offset < 0 || offset % 4 || count < 0 || std::size_t(offset / 4) + count > indices.size())
            return false;
        for (int i = 0; i < count; ++i) {
            const auto id = std::size_t(indices[offset / 4 + i]);
            if (id >= grid.triangles.size()) return false;
            const auto& t = grid.triangles[id];
            const auto end = add(t.z_base, t.flags_dz);
            if (positive ? (z < t.z_base || z > end) : (z > t.z_base || z < end)) continue;
            const auto dz = sub(z, t.z_base);
            if (x < add(t.x_base, mul(dz, t.slope1) >> 16) || x > add(t.x_base, mul(dz, t.slope2) >> 16))
                continue;
            const auto owner = std::size_t(t.object_index());
            if (t.v_ptr < 0 || t.v_ptr % 42 || owner >= lisa.spatial_objects.size()) return false;
            const auto& obj = lisa.spatial_objects[owner];
            auto bytes = obj.binding.mesh;
            BinaryReader head(bytes);
            u32 vertices, faces;
            if (!head.read_u32_le(vertices) || !head.read_u32_le(faces) || vertices > head.remaining() / 12)
                return false;
            const u32 face = u16(t.poly_offset) * 4u, start = 8 + vertices * 12;
            if (face < start || (face - start) % 44 || (face - start) / 44 >= faces ||
                face + 44 > bytes.size())
                return false;
            BinaryReader reader(bytes.subspan(face));
            i32 header;
            reader.read_i32_le(header);
            const auto kind = header >> 16;
            Triangle v{};
            for (auto& point : v) {
                u32 vertex;
                if (!reader.read_u32_le(vertex) || vertex >= vertices) return false;
                BinaryReader coords(bytes.subspan(8 + 12 * vertex, 12));
                for (auto& value : point)
                    coords.read_i32_le(value);
            }
            const auto& pos = obj.position;
            const auto height = add(pos[1], add(add(v[0][1], v[1][1]), v[2][1]) / -3);
            const auto delta = sub(height, y);
            const auto score = delta < 0 ? sub(0, delta) : mul(delta, delta);
            auto low = [](i32 material) { return material >= 40 && material <= 79; };
            const bool choose =
                low(kind) ? (score < best && low(best_kind)) : (score < best || low(best_kind));
            if (choose) {
                best = score;
                best_kind = kind;
            } else if (found)
                continue;
            found = true;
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

// Race_FindGroundTriangle tests the horizontal footprint of special
// scenery at its current animated position, ignoring the object's angles.
int RaceWorldState::terrain_event(const gfx::LisaSystem& lisa, std::size_t index) {
    const auto& r = racers[index];
    const int radius = physics[index].raised_terrain ? 900 : 600;
    int event = 0;
    if (scene.weather.lightning_active) {
        // Use the shared result and current visible list, as in the first
        // wheel pass. A previous miss disables special hits for this query.
        if (!ground.run(lisa, {i32(r.pos_x), i32(r.pos_y), i32(r.pos_z)},
                        physics[index].raised_terrain, 50))
            return -1;
        if (ground.result.material == 301) event = 1;
    }
    for (const auto& source : scene.particles) {
        if (source.kind < 300 || source.kind > 305) continue;
        const auto& obj = scene.placements.at(source.placement);
        if (!obj.runtime_state) continue;
        const auto& pos = obj.position;
        // Iceland tests the moving object's centre before the triangle query.
        if (track.index == 5 && source.kind == 300 && std::abs(r.pos_x - pos[0]) < 30 &&
            std::abs(r.pos_y - pos[1]) < 30 && std::abs(r.pos_z - pos[2]) < 30)
            return 300;
        const int x = i32(r.pos_x) - pos[0], z = i32(r.pos_z) - pos[2];
        if (magnitude(x) >= radius || magnitude(z) >= radius ||
            magnitude(i32(r.pos_y) - pos[1]) >= 190) continue;
        const auto mesh = lisa.spatial_objects.at(obj.object.value).binding.mesh;
        BinaryReader reader(mesh);
        u32 vertices, faces;
        if (!reader.read_u32_le(vertices) || !reader.read_u32_le(faces) ||
            vertices > reader.remaining() / 12 || !reader.skip(vertices * 12) ||
            faces > reader.remaining() / 44) return -1;
        for (u32 face = 0; face < faces; ++face) {
            reader.skip(4);
            Triangle tri{};
            for (auto& vertex : tri) {
                u32 id;
                if (!reader.read_u32_le(id) || id >= vertices) return -1;
                BinaryReader coords(mesh.subspan(8 + 12 * id, 12));
                for (auto& v : vertex) coords.read_i32_le(v);
            }
            reader.skip(28);
            if (!contains(tri, x, z)) continue;
            // Keep a destructive impact distinct from the no-event value.
            if (source.kind == 300 || source.kind == 304) return source.kind;
            event = source.kind - 300;
            if (source.kind == 305)
                event = source.phase && std::abs(r.pos_x - pos[0]) < 80 &&
                        std::abs(r.pos_z - pos[2]) < 80 ? 1 : 0;
            break;
        }
    }
    return event;
}

bool RaceWorldState::sample_wheels(const gfx::LisaSystem& lisa, std::size_t index, bool half, bool remote) {
    const auto& r = racers.at(index);
    const auto& bounds = models.at(players.at(index).car_model_id).bounds;
    const auto c = std::cos(r.yaw), s = std::sin(r.yaw);
    const double scale = (r.speed_metric * 0.004545454545454545 + 1.) * (half ? .5 : 1.);
    wheel_surfaces.resize(racers.size());
    for (int i = 0; i < 4; ++i) {
        const double lx = bounds[i >= 2] * 1.1, lz = bounds[(i == 0 || i == 3) ? 2 : 3] * 1.1;
        const double x = (lx * c - lz * s) * scale + r.pos_x, z = (lz * c + lx * s) * scale + r.pos_z;
        if (!raycast(lisa, i32(x), i32(r.pos_y + 50), i32(z))) return false;
        auto& wheel = wheel_surfaces[index][i];
        if (!half) wheel.previous_material = wheel.hit.material;
        wheel.hit = ray_result;
        if (!half) wheel.outer_material = ray_result.material;
        const auto& v = wheel.hit.vertices;
        const auto [nx, ny, nz] = wheel.hit.normal_or_offset;
        auto delta = [&](int axis) { return double(sub(v[1][axis], v[0][axis])); };
        double n = nz * (delta(2) - (z - v[0][2])) + nx * (delta(0) - (x - v[0][0])) + delta(1) * ny;
        if (ny) n /= ny;
        wheel.height = n + v[0][1];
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
    if (index <= std::size_t(settings.game_splitscreen))
        scene.weather.update_bounds(index, r.road_section_index);
}
} // namespace rd

namespace rd {
// Race_CollectClearanceEdges removes reversed edges shared by adjacent
// triangles. Preserve visible-object and polygon order for near-coincident seams.
bool RacerPhysics::collect_edges(const gfx::LisaSystem& lisa, i32 track, i32 x, i32 y, i32 z) {
    constexpr i32 limits[] = {350, 350, 200, 450, 350, 350, 125};
    if (track < 0 || track >= 7) return false;
    const int horizontal = raised_terrain ? 700 : 600, vertical = raised_terrain ? 2500 : limits[track];
    std::vector<WallSegment> all;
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
        if (!mesh.read_u32_le(vertices) || !mesh.read_u32_le(faces) || vertices > mesh.remaining() / 12 ||
            !mesh.skip(vertices * 12) || faces > mesh.remaining() / 44)
            return false;
        for (u32 f = 0; f < faces; ++f) {
            u32 header;
            mesh.read_u32_le(header);
            const auto m = header >> 16;
            if (m >= 40 && m != 100 && m != 101 && !(raised_terrain && m >= 110 && m <= 131)) {
                mesh.skip(40);
                continue;
            }
            Triangle v{};
            for (auto& point : v) {
                u32 index;
                if (!mesh.read_u32_le(index) || index >= vertices) return false;
                BinaryReader reader(bytes.subspan(8 + 12 * index, 12));
                for (auto& n : point)
                    reader.read_i32_le(n);
            }
            mesh.skip(28);
            for (int i = 0; i < 3; ++i) {
                const auto& a = v[i];
                const auto& b = v[(i + 1) % 3];
                all.push_back({double(add(ox, a[0])), double(add(oz, a[2])), double(add(ox, b[0])),
                               double(add(oz, b[2]))});
            }
        }
    }
    edges.clear();
    std::vector<bool> paired(all.size());
    for (std::size_t i = 0; i < all.size(); ++i) {
        if (paired[i]) continue;
        const auto& a = all[i];
        for (std::size_t j = i + 1; j < all.size(); ++j) {
            const auto& b = all[j];
            if (std::abs(a.x1 - b.x2) < 16 && std::abs(a.z1 - b.z2) < 16 && std::abs(a.x2 - b.x1) < 16 &&
                std::abs(a.z2 - b.z1) < 16) {
                paired[i] = paired[j] = true;
                break;
            }
        }
        if (!paired[i]) edges.push_back(a);
    }
    return true;
}
} // namespace rd
