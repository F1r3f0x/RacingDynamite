#include <iostream>
#include <rd/core/context.hpp>
#include <stdexcept>

namespace {
using namespace rd;
void check(bool ok) {
    if (!ok) throw std::runtime_error("ground query test failed");
}

void dump(bool edges = false) {
    i32 x, y, z, margin, wide, wheel, prior;
    u32 count;
    while (std::cin >> x >> y >> z >> margin >> wide >> wheel >> prior >> count) {
        gfx::LisaSystem lisa;
        GroundQuery q;
        q.result.material = prior;
        q.result.normal_or_offset.fill(0x5a5a5a5a);
        for (auto& v : q.result.vertices)
            v.fill(0x5a5a5a5a);
        q.result.section = q.result.kind = 0x5a5a5a5a;
        std::vector<std::vector<u8>> meshes(count);
        for (u32 i = 0; i < count; ++i) {
            auto& obj = lisa.spatial_objects.emplace_back();
            obj.self = {i};
            lisa.visible_objects.push_back(obj.self);
            for (auto& v : obj.position)
                std::cin >> v;
            i32 tag, section;
            u32 size;
            std::cin >> tag >> section >> size;
            meshes[i].resize(size);
            for (auto& b : meshes[i]) {
                int v;
                check(bool(std::cin >> v));
                b = u8(v);
            }
            obj.binding = {meshes[i], 0, u16(tag), u16(section)};
        }
        if (edges) {
            RacerPhysics p;
            p.raised_terrain = wide;
            check(p.collect_edges(lisa, margin, x, y, z));
            std::cout << p.edges.size();
            for (const auto& e : p.edges)
                std::cout << ' ' << e.x1 << ' ' << e.z1 << ' ' << e.x2 << ' ' << e.z2;
            std::cout << '\n';
            continue;
        }
        check(q.run(lisa, {x, y, z}, wide, margin, wheel));
        auto& r = q.result;
        std::cout << r.material;
        for (auto v : r.normal_or_offset)
            std::cout << ' ' << v;
        for (auto& point : r.vertices)
            for (auto v : point)
                std::cout << ' ' << v;
        std::cout << ' ' << i32(r.object.value) << ' ' << r.section << ' ' << r.kind;
        if (wheel)
            for (auto hit : q.contacts[wheel - 1])
                std::cout << ' ' << hit.object.value << ' ' << hit.face;
        std::cout << '\n';
    }
}

void laps() {
    RaceWorldState w;
    w.track.sequence.resize(40);
    w.racers.resize(1);
    w.wheel_surfaces.resize(1);
    auto& r = w.racers[0];
    w.settings.game_mode = 2;
    auto sample = [&](int section) {
        for (auto& wheel : w.wheel_surfaces[0])
            wheel.hit.section = section;
        w.update_lap(0, 100.);
    };
    sample(39);
    sample(0);
    check(!r.completed_laps);
    for (int lap = 1; lap <= 3; ++lap) {
        sample(-10);
        sample(-30);
        check(r.lap_gate == 1);
        sample(20);
        sample(-30);
        check(r.lap_gate == 3);
        sample(-39);
        r.current_standing_rank = 2;
        r.lap_elapsed = 20. + lap;
        sample(0);
        check(r.completed_laps == lap && r.splits[lap - 1] == 20. + lap && r.lap_gate == 0);
        check(r.has_quit_or_finished == int(lap == 3));
    }
    check(w.timing.finish == 0 && r.finish_position == 2);
    gfx::LisaSystem lisa;
    auto& grid = w.track.surface;
    grid.cell_size_x = grid.cell_size_z = grid.grid_stride_x = grid.grid_stride_z = 1;
    grid.cells.resize(1);
    grid.cells[0].table1_count = 1;
    check(!w.raycast(lisa, 0, 0, 0));
    grid.table1_indices.push_back(0);
    check(!w.raycast(lisa, 0, 0, 0));
    grid.triangles.resize(1);
    check(!w.raycast(lisa, 0, 0, 0));
    grid.cells[0].table1_count = 0;
    check(w.raycast(lisa, 0, 0, 0) && w.ray_result.material == -1);
}

void sequence() {
    gfx::LisaSystem lisa;
    GroundQuery q;
    std::vector<u8> mesh(88);
    BinaryWriter writer(mesh);
    for (auto v : {3, 1, -60, 0, -60, 60, 0, -60, 0, 0, 60, (7 << 16) | 5, 0, 1, 2})
        writer.write_i32_le(v);
    auto& obj = lisa.spatial_objects.emplace_back();
    obj.self = {0};
    lisa.visible_objects.push_back(obj.self);
    obj.binding = {mesh, 0, 0};
    check(q.run(lisa, {}, false, 0, 1) && q.result.material == 7 && q.contacts[0].size() == 1);
    auto normal = q.result.normal_or_offset;
    check(q.run(lisa, {600, 0, 0}, false, 0, 1) && q.result.material == -1 && q.contacts[0].empty());
    check(q.result.normal_or_offset == normal);
    obj.binding.option_a = 301;
    check(q.run(lisa, {}, false, 0) && q.result.material == -1);
    obj.binding.option_a = 0;
    check(q.run(lisa, {}, false, 0) && q.result.material == 7);
    obj.binding.option_a = 301;
    check(q.run(lisa, {}, false, 0) && q.result.material == 301);
    obj.binding.mesh = obj.binding.mesh.first(87);
    check(!q.run(lisa, {}, false, 0));
    obj.binding.mesh = mesh;
    mesh[48] = 3;
    check(!q.run(lisa, {}, false, 0));
}

void baked_srf_and_edges() {
    // 1. Baked SRF raycast parity & mutation fallback
    RaceWorldState w;
    gfx::LisaSystem lisa;
    std::vector<u8> mesh(8 + 3 * 12 + 2 * 44, 0);
    BinaryWriter mw(mesh);
    mw.write_u32_le(3);
    mw.write_u32_le(2);
    // Triangle vertices in local space
    for (i32 v : {0, 10, 0, 100, 10, 0, 0, 10, 100}) mw.write_i32_le(v);
    // Face 0: material 5
    mw.write_u32_le(5u << 16);
    for (u32 vid : {0u, 1u, 2u}) mw.write_u32_le(vid);
    for (int pad = 0; pad < 7; ++pad) mw.write_u32_le(0);
    // Face 1: material 12
    mw.write_u32_le(12u << 16);
    for (u32 vid : {0u, 1u, 2u}) mw.write_u32_le(vid);
    for (int pad = 0; pad < 7; ++pad) mw.write_u32_le(0);

    auto& obj = lisa.spatial_objects.emplace_back();
    obj.self = {0};
    obj.position = {10, 20, 30};
    obj.binding = {mesh, 0, 2, 7};

    auto& grid = w.track.surface;
    grid.cell_size_x = grid.cell_size_z = 200;
    grid.grid_stride_x = grid.grid_stride_z = 1;
    grid.cells.resize(1);
    grid.cells[0].table2_offset = 0;
    grid.cells[0].table2_count = 1;
    grid.table2_indices = {0};
    formats::SrfTriangle tri{};
    tri.x_base = 0;
    tri.z_base = 0;
    tri.slope1 = 0;
    tri.slope2 = 2 << 16;
    tri.flags_dz = 200;
    tri.poly_offset = i16((8 + 3 * 12) / 4);
    tri.v_ptr = 0;
    grid.triangles = {tri};

    check(w.raycast(lisa, 5, 0, 5));
    const auto unbaked = w.ray_result;
    check(unbaked.material == 5 && unbaked.section == 7 && unbaked.kind == 2);

    w.bake_srf_triangles(lisa);
    check(w.baked_srf_valid && w.raycast(lisa, 5, 0, 5));
    check(w.ray_result.material == unbaked.material);
    check(w.ray_result.normal_or_offset == unbaked.normal_or_offset);
    check(w.ray_result.vertices == unbaked.vertices);
    check(w.ray_result.section == unbaked.section && w.ray_result.kind == unbaked.kind);

    // Mutate poly_offset to Face 1: fallback must pick material 12
    grid.triangles[0].poly_offset = i16((8 + 3 * 12 + 44) / 4);
    check(w.raycast(lisa, 5, 0, 5) && w.ray_result.material == 12);

    // Restore poly_offset and mutate object position: fallback must reflect new position
    grid.triangles[0].poly_offset = tri.poly_offset;
    obj.position = {10, 50, 30};
    check(w.raycast(lisa, 5, 0, 5) && w.ray_result.material == 5 &&
          w.ray_result.vertices[0][1] == -40);

    // 2. 64-bucket collect_edges parity vs brute-force O(N^2) reference
    // Include seam across cell boundary (31 vs 32, diff <= 15) and duplicate matching j.
    struct TestTri { i32 x0, z0, x1, z1, x2, z2; };
    const std::vector<TestTri> tris = {
        {0, 0, 32, 0, 0, 32},        // edge (32,0)->(0,32)
        {1, 31, 31, 1, 40, 40},      // reversed edge near cell boundary (31,1)->(1,31)
        {1, 32, 31, 0, 60, 60},      // second reversed match (already-paired j test)
        {-35, -35, -5, -35, -35, -5},
        {-20, -35, -35, -20, -60, -60},
        {100, 100, 120, 100, 110, 120},
    };
    std::vector<u8> edge_mesh(8 + tris.size() * 3 * 12 + tris.size() * 44, 0);
    BinaryWriter ew(edge_mesh);
    ew.write_u32_le(u32(tris.size() * 3));
    ew.write_u32_le(u32(tris.size()));
    for (const auto& t : tris) {
        ew.write_i32_le(t.x0); ew.write_i32_le(0); ew.write_i32_le(t.z0);
        ew.write_i32_le(t.x1); ew.write_i32_le(0); ew.write_i32_le(t.z1);
        ew.write_i32_le(t.x2); ew.write_i32_le(0); ew.write_i32_le(t.z2);
    }
    for (u32 i = 0; i < tris.size(); ++i) {
        ew.write_u32_le(1u << 16);
        ew.write_u32_le(i * 3);
        ew.write_u32_le(i * 3 + 1);
        ew.write_u32_le(i * 3 + 2);
        for (int pad = 0; pad < 7; ++pad) ew.write_u32_le(0);
    }
    gfx::LisaSystem edge_lisa;
    auto& eobj = edge_lisa.spatial_objects.emplace_back();
    eobj.self = {0};
    eobj.position = {0, 0, 0};
    eobj.binding = {edge_mesh, 0, 0, 0};
    edge_lisa.visible_objects.push_back(eobj.self);

    RacerPhysics p;
    check(p.collect_edges(edge_lisa, 0, 0, 0, 0));

    // Brute-force reference matching original ground.cpp loop verbatim
    struct Raw { i32 x1, z1, x2, z2; bool paired; };
    std::vector<Raw> all;
    for (const auto& t : tris) {
        const i32 xs[3] = {t.x0, t.x1, t.x2};
        const i32 zs[3] = {t.z0, t.z1, t.z2};
        for (int i = 0; i < 3; ++i)
            all.push_back({xs[i], zs[i], xs[(i + 1) % 3], zs[(i + 1) % 3], false});
    }
    auto close16 = [](i32 u, i32 v) noexcept {
        return static_cast<u64>(i64(u) - i64(v) + 15) <= 30u;
    };
    std::vector<WallSegment> ref;
    for (std::size_t i = 0; i < all.size(); ++i) {
        if (all[i].paired) continue;
        const auto& a = all[i];
        for (std::size_t j = i + 1; j < all.size(); ++j) {
            const auto& b = all[j];
            if (close16(a.x1, b.x2) && close16(a.z1, b.z2) &&
                close16(a.x2, b.x1) && close16(a.z2, b.z1)) {
                all[i].paired = true;
                all[j].paired = true;
                break;
            }
        }
        if (!all[i].paired) ref.push_back({double(a.x1), double(a.z1), double(a.x2), double(a.z2)});
    }
    check(p.edges.size() == ref.size());
    for (std::size_t i = 0; i < ref.size(); ++i) {
        check(p.edges[i].x1 == ref[i].x1 && p.edges[i].z1 == ref[i].z1 &&
              p.edges[i].x2 == ref[i].x2 && p.edges[i].z2 == ref[i].z2);
    }
}
} // namespace
int main(int argc, char** argv) {
    sequence();
    laps();
    baked_srf_and_edges();
    if (argc == 2 && std::string_view(argv[1]) == "--dump")
        dump();
    else if (argc == 2 && std::string_view(argv[1]) == "--edges")
        dump(true);
}
