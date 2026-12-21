#include "headless_backend.hpp"
#include <cmath>
#include <filesystem>
#include <iostream>
#include <rd/core/context.hpp>
#include <rd/core/formats/track_formats.hpp>
#include <rd/core/foundation/vfs_file.hpp>
#include <stdexcept>

namespace {
using namespace rd;
using namespace rd::gfx;
#define CHECK(expr)                                                                                        \
    do {                                                                                                   \
        if (!(expr)) throw std::runtime_error(#expr);                                                      \
    } while (false)

void lifecycle() {
    EngineContext ctx;
    auto& s = ctx.lisa;
    s.init_engine_memory();
    CHECK(s.sine.size() == 8100 && s.sine[1800] == 0 && s.sine[2700] == 1);
    CHECK(s.init_spatial_grid(512, 513, 3));
    std::array<u8, 33> data{};
    auto mesh = std::span(data).subspan(1);
    BinaryWriter writer(mesh);
    for (i32 v : {2, 0, 3, -4, 0, 0, 5, 12})
        CHECK(writer.write_i32_le(v));
    LisaObjectDescriptor a, b, c, d;
    a.parameter = {-1, 65537, 0};
    CHECK(!s.create_dynamic_object(a, {.mesh = mesh.first(31), .radius = 0xffff}));
    CHECK(s.create_dynamic_object(a, {.mesh = mesh, .radius = 0xffff}));
    CHECK(a.object.value == 0 && s.spatial_objects[0].binding.radius == 13);
    CHECK(s.spatial_objects[0].parameter[0] == 65535 && s.spatial_objects[0].parameter[1] == 1);
    CHECK(s.create_dynamic_object(b, {.option_c = 9}));
    CHECK(s.create_dynamic_object(c, {.option_c = 65535}));
    CHECK(!s.create_dynamic_object(d, {}));
    auto copy = a;
    CHECK(s.move_dynamic_object(a) && s.move_dynamic_object(b) && s.move_dynamic_object(c));
    CHECK(!s.move_dynamic_object(copy) && !s.return_dynamic_object_slot(copy));
    s.camera.rotation[0] = 900;
    s.visibility_region = -1;
    s.collect_orthographic_visible_objects();
    CHECK(s.visible_objects == std::vector<LisaHandle>({c.object, a.object}));
    s.visibility_region = 0;
    b.position = {256, 1, 0};
    CHECK(s.move_dynamic_object(b) && s.spatial_objects[1].position[0] == 0);
    CHECK(s.update_object_spatial_grid(b));
    s.collect_orthographic_visible_objects();
    CHECK(s.visible_objects == std::vector<LisaHandle>({c.object, a.object, b.object}));
    b.position[0] = 512;
    CHECK(!s.update_object_spatial_grid(b) && s.spatial_objects[1].position[0] == 256);
    CHECK(!s.return_dynamic_object_slot(c));
    CHECK(s.remove_object_from_cell(c) && s.spatial_objects[2].spatial_link == a.object);
    CHECK(s.return_dynamic_object_slot(c) && !s.return_dynamic_object_slot(c));
    CHECK(s.create_dynamic_object(d, {}) && d.object.value == 2);
    CHECK(s.set_dynamic_object_mesh(d, {.mesh = mesh, .radius = 0xffff}));
    CHECK(s.spatial_objects[2].binding.radius == 13);
    s.free_engine_memory();
    CHECK(s.sine.empty() && s.spatial_objects.empty() && !s.move_dynamic_object(a));
}

void camera_and_culling() {
    LisaSystem s;
    s.set_camera_viewport(640, 480);
    auto& c = s.camera;
    CHECK(c.projection_scale_x == 506 && c.projection_scale_y == 497 && c.depth_bias == 53);
    c.target_position = {100, 0, 0};
    c.target_roll = 5;
    s.update_camera_orientation();
    CHECK(c.rotation[1] == 900 && c.rotation[2] == 5);
    c.target_position = {0, -10, 0};
    s.update_camera_orientation();
    CHECK(c.rotation[0] == 900 && c.rotation[1] == 900);
    c = {};
    c.position = {2048, 0, 2048};
    c.projection_mode = 10;
    s.raster_clip_right_bound = 319 << 8;
    s.raster_clip_bottom_bound = 199 << 8;
    CHECK(s.init_spatial_grid(4096, 4096, 4));
    auto insert = [&](i32 x, i32 y, i32 z) {
        LisaObjectDescriptor d;
        d.position = {2048 + x, y, 2048 + z};
        CHECK(s.create_dynamic_object(d, {.radius = 1}) && s.move_dynamic_object(d));
        return d.object;
    };
    auto front = insert(0, 0, 256);
    auto side = insert(768, 0, 256);
    insert(0, 768, 256);
    insert(0, 0, -256);
    s.collect_visible_objects();
    CHECK(c.candidate_count == 4 && c.visible_object_count == 2);
    CHECK(s.visible_objects == std::vector<LisaHandle>({front, side}));
    s.cull_objects();
    CHECK(c.candidate_count == 4 && s.visible_objects == std::vector<LisaHandle>({front}));
    c.rotation = {900, 900, 0};
    s.cull_objects();
    CHECK(std::abs(s.camera_matrix[2] - 1) < 1e-6);
    s.set_camera_viewport(0, 0);
    s.cull_objects();
    CHECK(s.visible_objects.empty());
}

void retail_tracks() {
    const std::filesystem::path root = "build/port-assets/data";
    if (!std::filesystem::is_directory(root)) {
        std::cout << "Skipping retail tracks (assets absent)\n";
        return;
    }
    headless::PosixCaseInsensitiveVfs vfs(root);
    FileService fs(&vfs);
    // Independent integer lengths and row traversal using the original
    // g_lisaVisibilityRowTemplate at pitch/yaw zero, all placements enabled.
    struct Track {
        const char* name;
        u32 radii, count, order;
    };
    constexpr Track tracks[] = {{"AUSTRIA", 284059, 60, 1729195684u}, {"BRAZIL", 316812, 13, 1410915427u},
                                {"CANADA", 219754, 63, 464455692u},   {"CARIB", 346780, 60, 29796845u},
                                {"ICELAND", 256447, 39, 2606231391u}, {"JAPAN", 216061, 113, 1939709273u},
                                {"USA", 174437, 59, 4016812854u}};
    for (auto track : tracks) {
        const auto base = std::string("LEVELS/") + track.name + "/" + track.name;
        std::vector<u8> bytes;
        formats::PlcFile plc;
        CHECK(fs.load_to_memory(base + ".PLC", bytes) && formats::load_plc_file(bytes, plc));
        CHECK(fs.load_to_memory(base + ".MSH", bytes));
        LisaSystem s;
        CHECK(s.init_spatial_grid(51200, 51200, 1500));
        s.camera.position = {25600, 0, 25600};
        u32 total = 0;
        for (auto& p : plc.objects) {
            LisaObjectDescriptor d;
            d.position = {25600 + p.pos_x, p.pos_y, 25600 + p.pos_z};
            auto start = std::size_t(p.submesh_offset) * 4;
            CHECK(start < bytes.size());
            CHECK(s.create_dynamic_object(d, {.mesh = std::span(bytes).subspan(start), .radius = 0xffff}));
            CHECK(s.move_dynamic_object(d));
            total += s.spatial_objects[d.object.value].binding.radius;
        }
        CHECK(total == track.radii);
        s.collect_orthographic_visible_objects();
        u32 order = 0;
        for (auto h : s.visible_objects)
            order = order * 31 + h.value + 1;
        CHECK(s.visible_objects.size() == track.count && order == track.order);
    }
    std::cout << "Checked all seven retail track grids\n";
}
} // namespace

int main() {
    lifecycle();
    camera_and_culling();
    retail_tracks();
}
