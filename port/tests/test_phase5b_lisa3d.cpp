#include "headless_backend.hpp"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <rd/core/context.hpp>
#include <rd/core/formats/palette_lut.hpp>
#include <rd/core/formats/track_formats.hpp>
#include <rd/core/foundation/vfs_file.hpp>
#include <rd/core/gfx/color.hpp>
#include <rd/core/gfx/lisa/object_matrix.h>
#include <rd/core/gfx/lisa/lisa_scene.h>
#include <stdexcept>
#include <string_view>

extern "C" {
int32_t Lisa_ConvertPaletteRGB24ToRGB32(const volatile uint8_t* source, volatile uint8_t* destination);
void Lisa_SelectTextureFilter(const uint8_t* source, uint8_t* destination, int32_t width, int32_t height,
                              int32_t stride, const uint8_t* palette, const uint8_t* lookup,
                              int32_t distance);
}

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
    b.position[0] = 513;
    CHECK(!s.update_object_spatial_grid(b) && s.spatial_objects[1].position[0] == 256);
    b.position[0] = 512; // inclusive world limit, next linear row
    CHECK(s.update_object_spatial_grid(b) && s.spatial_objects[1].position[0] == 512);
    CHECK(!s.return_dynamic_object_slot(c));
    CHECK(s.remove_object_from_cell(c) && s.spatial_objects[2].spatial_link == a.object);
    CHECK(s.return_dynamic_object_slot(c) && !s.return_dynamic_object_slot(c));
    CHECK(c.object.value == 2 && s.spatial_objects[2].self == c.object);
    CHECK(s.spatial_objects[2].spatial_link == a.object);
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

void transform_cases() {
    // IDs 0/1 use the unrotated loop, 2/3 use the Euler matrix. Expected
    // coordinates from the two TransformVerticesCore paths in lisa3d.c.
    constexpr i32 expected[][9] = {{63006, 21612, 1682, 35382, 13158, 1601, 44473, 104465, 1953},
                                   {85052, 16024, 1682, 29804, -4272, 1601, 47988, 214952, 1953},
                                   {62983, -34, 1214, 34312, 12948, 1583, 143380, 37106, 2343},
                                   {85004, -35944, 1214, 27664, -4776, 1583, 245800, 53224, 2343}};
    LisaSystem s;
    s.init_engine_memory();
    CHECK(s.init_spatial_grid(1024, 1024, 1));
    auto& c = s.camera;
    c.position = {80.625, -3.8125, 218.125};
    c.rotation = {114, 217, -53};
    c.zoom = 1.25;
    std::array<u8, 44> mesh{};
    BinaryWriter writer(mesh);
    for (i32 v : {3, 0, -83, 27, 98, 50, -25, 34, -93, 789, 11})
        CHECK(writer.write_i32_le(v));
    LisaObjectDescriptor d;
    d.position = {200, -10, 512};
    CHECK(s.create_dynamic_object(d, {.mesh = mesh}));
    s.visible_objects = {d.object};
    for (int i = 0; i < 4; ++i) {
        c.projection_scale_x = i % 2 ? 506 : 253;
        c.projection_scale_y = i % 2 ? 497 : 207;
        if (i >= 2) d.parameter = {-4300, 7200, 7650};
        CHECK(s.update_object_spatial_grid(d));
        CHECK(s.transform_vertices() && c.transformed_vertex_count == 3);
        int j = 0;
        for (auto v : s.vertices) {
            CHECK(v.x == expected[i][j++]);
            CHECK(v.y == expected[i][j++]);
            CHECK(v.depth == expected[i][j++]);
        }
    }
    CHECK((s.spatial_objects[0].parameter == std::array<u16, 3>{2900, 3600, 450}));
    CHECK(s.set_dynamic_object_mesh(d, {.mesh = std::span(mesh).first(43)}));
    CHECK(!s.transform_vertices() && s.vertices.empty() && s.visible_submeshes.empty());
}

void panorama_coefficient_precision() {
    LisaSystem s;
    s.init_engine_memory();
    CHECK(s.init_spatial_grid(32768, 32768, 1));
    auto& c = s.camera;
    c.position = {19968.47603795479, -1151.578177133407, 30466.624644466814};
    c.rotation = {525.3107964169018, 1286.914109974452, 0};
    c.projection_scale_x = c.projection_scale_y = 550;
    c.depth_bias = 10;
    c.screen_center_x = 200;
    c.screen_center_y = 300;

    std::array<u8, 20> mesh{};
    BinaryWriter writer(mesh);
    for (i32 value : {1, 0, -19, -12, 8})
        CHECK(writer.write_i32_le(value));
    LisaObjectDescriptor wheel;
    wheel.position = {19983, -1606, 30454};
    wheel.parameter = {0, 3213, 0};
    CHECK(s.create_dynamic_object(wheel, {.mesh = mesh}));
    s.visible_objects = {wheel.object};
    CHECK(s.transform_vertices() && s.vertices.size() == 1);
    const auto& v = s.vertices.front();
    // The original x87 coefficient is just below 85653 on this Caribbean wheel.
    CHECK(v.x == 54016 && v.y == 181628 && v.depth == 1445);
}

void procedural_packets() {
    LisaSystem s;
    CHECK(s.init_spatial_grid(512, 512, 1));
    std::array<u8, 512> bytes{};
    BinaryWriter writer(bytes);
    auto append = [&](std::initializer_list<i32> words) {
        for (auto n : words)
            CHECK(writer.write_i32_le(n));
    };
    append({3, 14, 0, 0, 0, 1, 0, 0, 0, 1, 0});
    append({1, 0, 42, 2, 0, 19});
    append({7, 0, 0, 0, 64, 32, 0, 1000, 2000});
    append({8, 0, 0, 0, 64, 32, 0, 1000, 2000});
    append({11, 0, 1, 33, 12, 0, 1, 34, 13, 0, 1, 61, 62, 35});
    append({15, 0, 1, 2, 55, 16, 0, 1, 2, 56, 20, 0, 1, 2, 57});
    for (i32 op : {17, 0x4d0012, 21, 22})
        append({op, 0, 1, 2, 0, 0, 0, 256, 256, 0, 0});
    auto mesh = std::span(bytes).first(writer.tell());
    LisaObjectDescriptor d;
    CHECK(s.create_dynamic_object(d, {.mesh = mesh}));
    s.visible_objects = {d.object};
    CHECK(s.transform_vertices());
    s.vertices = {{257, 257, 3000}, {257, 3000, 3200}, {3000, 257, 3400}};
    s.camera.render_pass_options[0] = s.camera.render_pass_options[1] = s.camera.render_pass_options[2] = 0;
    std::vector<u8> pixels(65536, 21);
    CHECK(s.textures.generate_mipmaps(0, pixels, 0));
    constexpr LisaViewport viewport{0, 0, 319, 199};
    CHECK(s.render_scene(viewport));
    const auto& p = s.raster_packet_storage;
    CHECK(p.size() == 14 && s.draw_commands.size() == 14);
    CHECK(p[0].payload == 42 && p[1].lookup == LisaLookup::active_shade);
    CHECK(p[2].half_u == 32 && p[2].half_v == 16 && p[2].height == 2);
    CHECK(p[3].vertices[0].x == 256 && p[3].width == 818 && p[3].lookup == LisaLookup::shade);
    CHECK(p[4].bucket == 587 && p[5].payload == 34);
    CHECK(p[6].line_attributes[0] == 61 && p[6].line_attributes[1] == 62 && p[6].payload == 35);
    CHECK(p[7].opcode == 15 && p[8].opcode == 16 && p[9].opcode == 19 && p[9].payload == 57);
    CHECK(p[7].payload == 55 && p[8].payload == 56 && p[9].lookup == LisaLookup::active_shade);
    CHECK(p[2].lookup == LisaLookup::active_shade && p[2].width == 1);
    CHECK(p[10].opcode == 20 && p[10].vertices[0].depth == 3100 && p[10].vertices[2].depth == 3300);
    CHECK(p[11].opcode == 18 && p[12].bucket == 520 && p[13].opcode == 21);
    CHECK(p[11].lookup == LisaLookup::transparency && p[13].lookup == LisaLookup::transparency);
    CHECK(p[11].uv == p[13].uv && p[11].uv[3] == 256 && p[13].uv[4] == 256);
    CHECK(p[13].vertices[0].depth == 3100 && p[13].vertices[2].depth == 3300);
    CHECK(s.draw_commands.front() == 11); // last entry at depth 600
    s.spatial_objects[0].binding.option_a = 210;
    CHECK(s.render_scene(viewport));
    CHECK(p[9].bucket == 524 && p[10].bucket == 516 && p[10].opcode == 17 && p[13].bucket == 428);
    s.spatial_objects[0].binding.option_a = 0;
    s.camera.render_pass_options[8] = 0;
    CHECK(s.render_scene(viewport) && p[10].opcode == 17 && p[13].opcode == 18);
    // Replace the two final records with an adaptive 21 -> 17 run.
    auto tail = mesh.last(88);
    BinaryWriter pair(tail);
    for (i32 op : {21, 17})
        for (i32 word : {op, 0, 1, 2, 16384, 16384, 16384, 16640, 16640, 16384, 0})
            CHECK(pair.write_i32_le(word));
    std::array<u8, 768> palette{};
    s.textures.load_or_create_shading_table(palette);
    CHECK(s.textures.generate_mipmaps(0, pixels, 4, 64, 64, true));
    CHECK(s.render_scene(viewport));
    CHECK(p[10].opcode == 22 && p[10].expanded_slot == 0);
    CHECK(p[12].opcode == 20 && p[13].bucket == 520 && p[13].opcode == 20);
    CHECK(p[13].uv[3] == 1024 && p[13].expanded_slot == 4 && p[13].page_offset == 65536);
    CHECK(s.texture_page(p[13]).size() == 65536);
    s.camera.render_pass_options[8] = 1;
    s.vertices[0].depth = 200;
    CHECK(s.render_scene(viewport) && p.size() == 10 && p.front().opcode == 11);
    CHECK(s.set_dynamic_object_mesh(d, {.mesh = mesh.first(mesh.size() - 1)}));
    CHECK(!s.render_scene(viewport) && p.empty() && s.draw_commands.empty());
    CHECK(s.set_dynamic_object_mesh(d, {.mesh = mesh}));
    mesh[48] = 3; // index one past the end
    CHECK(!s.render_scene(viewport) && p.empty());
}

void mixed_sheet_batches() {
    LisaSystem s;
    CHECK(s.init_spatial_grid(512, 512, 2));
    std::array<u8, 176> mesh{};
    BinaryWriter writer(mesh);
    for (i32 n : {3, 3, 0, 0, 0, 0, 1, 0, 1, 0, 0})
        CHECK(writer.write_i32_le(n));
    // At 10x10 pixels the weighted screen area is 150. The first triangle's
    // UV area is 3600, so it selects level 2 or 3 depending on the handler.
    for (i32 op : {17, 21, 17}) {
        const i32 extent = writer.tell() == 44 ? 60 * 256 : 256;
        for (i32 n : {op, 0, 1, 2, 0, 0, 0, extent, extent, 0, 0})
            CHECK(writer.write_i32_le(n));
    }
    std::vector<u8> pixels(65536, 42);
    std::array<u8, 768> palette{};
    s.textures.load_or_create_shading_table(palette);
    CHECK(s.textures.generate_mipmaps(0, pixels, 4, 64, 64, true));
    CHECK(s.textures.generate_mipmaps(1, pixels, 0));
    for (u32 sheet : {0u, 1u}) {
        LisaObjectDescriptor d;
        CHECK(s.create_dynamic_object(d, {.mesh = mesh, .texture_sheet = sheet}));
        s.visible_submeshes.push_back({d.object, 3 * sheet, 3, 3});
        const i32 x = 256 + 4096 * sheet;
        s.vertices.insert(s.vertices.end(), {{x, 256, 3200}, {x, 2816, 3200}, {x + 2560, 256, 3200}});
    }
    auto& pass = s.camera.render_pass_options;
    pass[0] = pass[1] = pass[2] = 0;
    const auto& packets = s.raster_packet_storage;
    std::vector<u8> frame(32 * 16);
    LisaRasterContext ctx{frame, {0, 0, 31, 15}};
    CHECK(s.init_rasterizer_tables(32, 16));
    for (bool adaptive : {false, true}) {
        s.textures.expansion_enabled = adaptive;
        for (int perspective : {0, 1}) {
            pass[8] = perspective;
            CHECK(s.render_scene(ctx.clip) && packets.size() == 6);
            for (int i : {0, 3}) {
                CHECK(packets[i].mip == (adaptive ? 3u : 2u));
                CHECK(packets[i].opcode == (perspective ? 20u : 17u));
                CHECK(packets[i + 1].bucket == 520);
                CHECK(packets[i + 2].bucket == (adaptive ? 520 : 600));
                for (int j : {i + 1, i + 2}) {
                    CHECK(packets[j].opcode == ((adaptive || perspective) ? 20u : 17u));
                    CHECK(packets[j].expanded_slot == ((adaptive && i == 0) ? 0 : -1));
                }
            }
            CHECK(s.texture_page(packets[3]).data() == s.textures.sheets[1].mip_level(0).data());
            std::fill(frame.begin(), frame.end(), 0);
            CHECK(s.execute_raster_commands(ctx));
            CHECK(frame[2 * 32 + 18] == 42);
        }
    }
    // A culled slot 21 still consumes the next slot 17 under the adaptive handler.
    mesh[44 + 44 + 8] = 2;
    CHECK(s.render_scene(ctx.clip) && packets.size() == 4);
    CHECK(packets[1].bucket == 520 && packets[3].bucket == 520);
    s.free_engine_memory();
    CHECK(!s.textures.mip_batches() && !s.textures.adaptive_batches());
}

void billboard_and_shadow_pixels() {
    LisaSystem s;
    CHECK(s.init_spatial_grid(512, 512, 1));
    std::array<u8, 160> mesh{};
    BinaryWriter writer(mesh);
    auto append = [&](std::initializer_list<i32> words) {
        for (auto n : words)
            CHECK(writer.write_i32_le(n));
    };
    append({5, 3});
    for (int i = 0; i < 5; ++i)
        append({0, 0, 0});
    append({7, 0, 0, 0, 2048, 2048, 0, 16777216, 16777216});
    append({8, 1, 0, 0, 2048, 2048, 0, 80100, 65700});
    append({20, 2, 3, 4, 57});
    LisaObjectDescriptor d;
    CHECK(s.create_dynamic_object(d, {.mesh = mesh}));
    s.visible_submeshes = {{d.object, 0, 5, 3}};
    s.vertices = {{6 * 256, 6 * 256, 1024},
                  {18 * 256 + 240, 6 * 256 + 240, 1024},
                  {24 * 256, 256, 1024},
                  {24 * 256, 11 * 256, 1024},
                  {34 * 256, 256, 1024}};
    auto& pass = s.camera.render_pass_options;
    pass[0] = pass[1] = pass[2] = 0;
    std::vector<u8> frame(36 * 12, 5), active(65536), shade(65536), texture(65536, 42);
    active[42 * 256 + 5] = 61;
    shade[42 * 256 + 5] = 62;
    active[57 * 256 + 5] = 63;
    CHECK(s.textures.generate_mipmaps(0, texture, 0));
    LisaRasterContext ctx{frame, {0, 0, 35, 11}, {}, active, shade};
    CHECK(s.init_rasterizer_tables(36, 12));
    CHECK(s.render_scene(ctx.clip));
    CHECK((s.draw_commands == std::vector<u32>{2, 1, 0}));
    CHECK(s.execute_raster_commands(ctx));
    CHECK(frame[6 * 36 + 6] == 61 && frame[6 * 36 + 18] == 62 && frame[2 * 36 + 25] == 63);
    CHECK(frame[0] == 5 && frame.back() == 5);
}

struct TableCache final : hal::IFileSystem {
    std::string name;
    std::vector<u8> bytes;
    int writes = 0;
    bool exists(std::string_view path) const override { return path == name; }
    bool read_file(std::string_view path, std::vector<u8>& out) const override {
        if (!exists(path)) return false;
        out = bytes;
        return true;
    }
    bool write_user_file(std::string_view path, std::span<const u8> data) override {
        name = path;
        bytes.assign(data.begin(), data.end());
        ++writes;
        return true;
    }
    std::vector<std::string> list_dir(std::string_view) const override { return {}; }
};

void texture_cache() {
    LisaTextures t;
    TableCache cache;
    std::array<u8, 768> palette{};
    std::array<u8, 512> pixels{};
    CHECK(!t.generate_mipmaps(0, pixels, 2));
    CHECK(t.generate_mipmaps(0, pixels, 0));
    CHECK(t.sheets[0].mip_level(4).data() == t.sheets[0].expanded_plane(0).data());
    CHECK(t.sheets[0].expanded_plane(1).empty());
    cache.name = "levels\\0conv.tab";
    cache.bytes.assign(262143, 42);
    t.load_or_create_shading_table(palette, &cache);
    CHECK(cache.writes == 1 && cache.name == "levels\\0conv.tab" && cache.bytes.size() == 262144);
    CHECK(cache.bytes.back() == 0); // duplicate RGB triples select the first index
    cache.bytes.back() = 17;
    t.load_or_create_shading_table(palette, &cache);
    CHECK(cache.writes == 1 && t.rgb_lookup().back() == 17);
    CHECK(!t.generate_mipmaps(0, pixels, 2, 0, 2));
    CHECK(!t.generate_mipmaps(0, pixels, 2, 2, 0));
    CHECK(t.generate_mipmaps(0, pixels, 2, 64, 2, true));
    CHECK(t.sheets[0].mip_level(1).data() == t.sheets[0].mip_level(4).data());
    CHECK(t.sheets[0].expanded_plane(0).data() == t.sheets[0].expanded_plane(3).data());
    CHECK(t.sheets[0].expanded_plane(16).empty());
}

void retail_textures(FileService& fs) {
    std::vector<u8> col, tex;
    CHECK(fs.load_to_memory("LEVELS/AUSTRIA/AUSTRIA.COL", col) && col.size() == 776);
    CHECK(fs.load_to_memory("LEVELS/AUSTRIA/AUSTRIA.TEX", tex) && tex.size() >= 65536);
    LisaTextures t;
    TableCache cache;
    t.load_or_create_shading_table(LisaPalette(col.data() + 8, 768), &cache);
    CHECK(cache.name == "levels\\52a7conv.tab");
    CHECK(t.generate_mipmaps(0, std::span(tex).first(65536), 5, 64, 64, true));
    // First retail page, compared bytewise with the C filters and span builder
    // in decomp/src/lisa3d.c using host allocations for the four output planes.
    auto checksum = [](std::span<const u8> bytes) {
        u32 result = 0;
        for (u8 value : bytes)
            result = result * 31 + value;
        return result;
    };
    CHECK(checksum(t.rgb_lookup()) == 2281223054u);
    constexpr u32 mips[] = {2359865589u, 2816097994u, 15865485u, 888049036u};
    constexpr u32 strips[] = {272347811u, 3475684859u, 4237208381u, 4084698263u};
    for (u32 i = 0; i < 4; ++i) {
        CHECK(checksum(t.sheets[0].mip_level(i + 1)) == mips[i]);
        CHECK(checksum(t.sheets[0].expanded_plane(i * 4)) == strips[i]);
    }
}

struct TrackVideo final : hal::IVideoOutput {
    hal::Palette256 expected{};
    u32 frames = 0, indexed = 0, rgb = 0;
    bool set_mode(u32 width, u32 height) override { return width == 320 && height == 200; }
    void present(const hal::FrameView& frame) override {
        CHECK(frame.width == 320 && frame.height == 200 && frame.pitch_bytes == 320);
        CHECK(frame.pixels.size() == 64000 && frame.palette);
        for (std::size_t i = 0; i < expected.size(); ++i) {
            const auto actual = (*frame.palette)[i];
            CHECK(actual.r == expected[i].r && actual.g == expected[i].g && actual.b == expected[i].b);
        }
        indexed = rgb = 0;
        for (auto pixel : frame.pixels) {
            indexed = indexed * 31 + pixel;
            const auto color = (*frame.palette)[pixel];
            for (auto component : {color.r, color.g, color.b})
                rgb = rgb * 31 + component;
        }
        ++frames;
    }
};

// Optional input for the original Windows rasterizer replay. Emit logical
// packet fields in draw order, never host pointers or padded structs.
void export_packets(std::ostream& out, const LisaSystem& s) {
    for (auto index : s.draw_commands) {
        const auto& p = s.raster_packet_storage.at(index);
        CHECK(p.sheet == 0 && p.mip == 0 && p.expanded_slot == -1);
        out << p.opcode << ' ' << p.page_offset << ' ' << int(p.lookup);
        for (auto v : p.vertices)
            out << ' ' << v.x << ' ' << v.y << ' ' << v.depth;
        for (auto coord : p.uv)
            out << ' ' << coord;
        out << '\n';
    }
}

void export_frame(std::ostream& out, const LisaSystem& s, const SurfaceState& surface, const char* track,
                  u32 pass) {
    out << track << ' ' << pass << ' ' << s.draw_commands.size() << '\n';
    export_packets(out, s);
    for (auto c : surface.palette)
        out << c.r << c.g << c.b;
    for (auto pixel : surface.pixels)
        out << pixel;
    CHECK(out.good());
}

u32 load_placements(FileService& fs, const std::string& base, std::vector<u8>& bytes,
                    formats::PlcFile& plc, LisaSystem& s) {
    CHECK(fs.load_to_memory(base + ".PLC", bytes) && formats::load_plc_file(bytes, plc));
    CHECK(fs.load_to_memory(base + ".MSH", bytes));
    CHECK(s.init_spatial_grid(51200, 51200, 1500));
    s.camera.position = {25600, 0, 25600};
    u32 total = 0;
    for (auto& p : plc.objects) {
        LisaObjectDescriptor d;
        d.position = {25600 + p.pos_x, p.pos_y, 25600 + p.pos_z};
        auto start = std::size_t(p.submesh_offset) * 4;
        CHECK(start < bytes.size());
        CHECK(s.create_dynamic_object(d, {.mesh = std::span(bytes).subspan(start), .radius = 0xffff,
                                          .option_c = u16((u32(p.model_type) >> 12) & 15)}));
        CHECK(s.move_dynamic_object(d));
        total += s.spatial_objects[d.object.value].binding.radius;
    }
    return total;
}

void track_frames() {
    headless::PosixCaseInsensitiveVfs vfs("build/port-assets/data");
    FileService fs(&vfs);
    std::string name;
    CHECK(std::cin >> name);
    const auto base = "LEVELS/" + name + "/" + name;
    std::vector<u8> bytes, texture, shade, table, transparent(65536), pixels(64000);
    formats::PlcFile plc;
    EngineContext engine;
    auto& s = engine.lisa;
    load_placements(fs, base, bytes, plc, s);
    CHECK(fs.load_to_memory(base + ".TEX", texture));
    CHECK(s.textures.generate_mipmaps(0, texture, 0));
    CHECK(fs.load_to_memory(base + ".SHD", shade));
    CHECK(fs.load_to_memory(base + ".TAB", table));
    generate_transparency_table(transparent.data());
    CHECK(s.init_rasterizer_tables(320, 200));
    s.set_camera_viewport(320, 200);
    LisaRasterContext ctx{pixels, {0, 0, 319, 199}, table, shade, shade, transparent};
    auto& c = s.camera;
    auto& w = engine.world;
    w.cameras.resize(2);
    w.settings.resolution_mode = 0;
    w.raster.width = 320;
    w.raster.height = 200;
    int size, view, region;
    while (std::cin >> c.position[0] >> c.position[1] >> c.position[2] >> c.rotation[0] >>
           c.rotation[1] >> c.rotation[2] >> c.zoom >> c.projection_mode >> c.render_pass_options[8] >>
           size >> view >> region >> w.timing.finish) {
        if (size < 0) {
            c.render_pass_options[0] = 0;
            std::fill(pixels.begin(), pixels.end(), 0);
        } else {
            CHECK(size < 4 && (view == 0 || view == 1));
            w.raster.set_viewports(size, true);
            w.cameras[view].region = region;
            w.configure_viewport(s, view);
            ctx.clip = w.raster.viewports[view];
            if (!view) std::fill(pixels.begin(), pixels.end(), 85);
        }
        CHECK(s.render_scene(ctx.clip) && s.execute_raster_commands(ctx));
        std::cout << c.candidate_count << ' ' << s.draw_commands.size();
        for (auto h : s.visible_objects)
            std::cout << ' ' << h.value;
        std::cout << '\n';
        export_packets(std::cout, s);
        std::cout.write(reinterpret_cast<const char*>(pixels.data()), pixels.size());
    }
    CHECK(std::cin.eof() && std::cout.good());
}

void retail_tracks(std::ofstream& replay) {
    const std::filesystem::path root = "build/port-assets/data";
    if (!std::filesystem::is_directory(root)) {
        CHECK(!replay.is_open());
        std::cout << "Skipping retail tracks (assets absent)\n";
        return;
    }
    headless::PosixCaseInsensitiveVfs vfs(root);
    FileService fs(&vfs);
    retail_textures(fs);
    // Independent integer lengths and row traversal using the original
    // g_lisaVisibilityRowTemplate at pitch/yaw zero, all placements enabled.
    struct Track {
        const char* name;
        u32 radii, count, order, projected, packets, sorted;
        std::array<u32, 2> frames, rgb;
    };
    constexpr Track tracks[] = {{"AUSTRIA",
                                 284059,
                                 60,
                                 1729195684u,
                                 225217701u,
                                 995,
                                 4247966512u,
                                 {2735120388u, 4282623873u},
                                 {1942663014u, 4143396063u}},
                                {"BRAZIL",
                                 316812,
                                 13,
                                 1410915427u,
                                 3686587649u,
                                 557,
                                 3308596273u,
                                 {1166205444u, 3840834649u},
                                 {2847361052u, 3915415798u}},
                                {"CANADA",
                                 219754,
                                 63,
                                 464455692u,
                                 3069573183u,
                                 434,
                                 4161441447u,
                                 {4050636520u, 2578578997u},
                                 {82538279u, 3548501613u}},
                                {"CARIB",
                                 346780,
                                 60,
                                 29796845u,
                                 2047952187u,
                                 1949,
                                 2143235609u,
                                 {1528262020u, 2418767428u},
                                 {314205770u, 3670115219u}},
                                {"ICELAND",
                                 256447,
                                 39,
                                 2606231391u,
                                 2860479597u,
                                 123,
                                 4122830591u,
                                 {1767012948u, 3681565997u},
                                 {3400493350u, 899957432u}},
                                {"JAPAN",
                                 216061,
                                 113,
                                 1939709273u,
                                 3626466094u,
                                 653,
                                 1794642435u,
                                 {3868290447u, 1014512438u},
                                 {966671108u, 4033036280u}},
                                {"USA",
                                 174437,
                                 59,
                                 4016812854u,
                                 3448319374u,
                                 92,
                                 2158610440u,
                                 {301896669u, 3139010094u},
                                 {2407117360u, 893234723u}}};
    for (auto track : tracks) {
        const auto base = std::string("LEVELS/") + track.name + "/" + track.name;
        std::vector<u8> bytes;
        formats::PlcFile plc;
        EngineContext engine;
        auto& s = engine.lisa;
        const auto total = load_placements(fs, base, bytes, plc, s);
        CHECK(total == track.radii);
        s.collect_orthographic_visible_objects();
        u32 order = 0;
        for (auto h : s.visible_objects)
            order = order * 31 + h.value + 1;
        CHECK(s.visible_objects.size() == track.count && order == track.order);

        // Exercise every placement in PLC order, independently of the grid.
        // The fixed camera sits behind and above the first placement. Expected
        // checksums use integer projection and a descending (depth,index) sort.
        std::vector<u8> texture;
        CHECK(fs.load_to_memory(base + ".TEX", texture));
        CHECK(s.textures.generate_mipmaps(0, texture, 0));
        s.visible_objects.clear();
        for (u32 i = 0; i < plc.object_count; ++i)
            s.visible_objects.push_back(LisaHandle{i});
        s.camera.render_pass_options[0] = s.camera.render_pass_options[1] = 0;
        const auto& first = plc.objects.front();
        s.camera.position = {25600. + first.pos_x, first.pos_y + 64., 25600. + first.pos_z - 512};
        CHECK(s.render_scene({0, 0, 319, 199}));
        u32 projected = 0, sorted = 0;
        for (auto v : s.vertices)
            for (auto n : {v.x, v.y, v.depth})
                projected = projected * 31 + n;
        CHECK(projected == track.projected);
        CHECK(s.draw_commands.size() == track.packets);
        for (auto index : s.draw_commands) {
            const auto& packet = s.raster_packet_storage.at(index);
            CHECK(!s.texture_page(packet).empty());
            for (u32 n : {u32(packet.bucket), index, packet.opcode, packet.page_offset,
                          u32(packet.vertices[0].x), u32(packet.vertices[1].y), u32(packet.uv[4])})
                sorted = sorted * 31 + n;
        }
        CHECK(sorted == track.sorted);
        // Replay the same placements with perspective enabled and disabled.
        // replay_lisa.py checks these frames against the original Windows handlers.
        CHECK(s.init_rasterizer_tables(320, 200));
        TrackVideo video;
        std::vector<u8> col;
        CHECK(fs.load_to_memory(base + ".COL", col) && formats::load_col_palette(col, video.expected));
        auto& surfaces = engine.surfaces;
        surfaces.surface_width = 320;
        surfaces.surface_height = 200;
        CHECK(surfaces.open(engine.primary_surface, &video) == 1);
        CHECK(surfaces.set_palette(engine.primary_surface, col.data() + 8) == 1);
        auto& back = surfaces.type1[0];
        std::vector<u8> shade, table, transparent(65536);
        CHECK(fs.load_to_memory(base + ".SHD", shade));
        CHECK(fs.load_to_memory(base + ".TAB", table));
        generate_transparency_table(transparent.data());
        for (u32 pass = 0; pass < 2; ++pass) {
            CHECK(surfaces.clear(back) == 1 && surfaces.lock(back, 2) == 1);
            LisaRasterContext ctx{{back.write_pixels, back.storage.size()},
                                  {0, 0, 319, 199},
                                  table,
                                  shade,
                                  shade,
                                  transparent};
            if (pass) {
                s.camera.render_pass_options[8] = 0;
                CHECK(s.render_scene(ctx.clip));
            }
            CHECK(s.execute_raster_commands(ctx));
            CHECK(surfaces.unlock(back) == 1);
            CHECK(surfaces.present(engine.primary_surface, &video, back) == 1);
            CHECK(video.frames == pass + 1 && video.indexed == track.frames[pass]);
            CHECK(video.rgb == track.rgb[pass]);
            if (replay.is_open()) export_frame(replay, s, engine.primary_surface, track.name, pass);
        }
        s.flatten_depth_buckets();
        CHECK(s.draw_commands.empty());
    }
    std::cout << "Checked all seven retail track grids, command lists and 14 framebuffers\n";
}
} // namespace

static void replay_capacity() {
    LisaSystem s;
    int width, height, count;
    while (std::cin >> width >> height >> count) {
        CHECK(s.init_spatial_grid(width, height, count));
        CHECK(s.spatial_objects.size() == u32(count) && s.free_object_slots.size() == u32(count));
        for (int i = 0; i <= count; ++i) {
            LisaObjectDescriptor d;
            const bool created = s.create_dynamic_object(d, {});
            CHECK(created == (i < count));
            std::cout << i32(d.object.value) << ' ';
        }
        std::cout << '\n';
    }
}

// Exchange slot numbers in place of the Windows object's 32-bit pointers.
static void replay_grid() {
    LisaSystem s;
    std::array<LisaObjectDescriptor, 5> descriptors{};
    std::array<std::array<u8, 257>, 5> streams{};
    int op, index;
    while (std::cin >> op >> index) {
        if (op == 0) {
            int height;
            CHECK(std::cin >> height);
            CHECK(s.init_spatial_grid(index, height, 4));
            descriptors = {};
            s.camera.position = {768, 0, 768};
            s.camera.rotation[0] = 900;
            continue;
        }
        auto& d = descriptors.at(index);
        for (auto& v : d.position) CHECK(std::cin >> v);
        for (auto& v : d.parameter) CHECK(std::cin >> v);
        bool ok = false;
        if (op == 1 || op == 2) {
            LisaMeshBinding b;
            int n;
            CHECK(std::cin >> b.texture_sheet >> b.option_a >> b.option_b >> b.radius >> b.option_c >> n);
            auto mesh = std::span(streams[index]).subspan(1);
            BinaryWriter out(mesh);
            CHECK(out.write_i32_le(n) && out.write_i32_le(0));
            for (int i = 0; i < n * 3; ++i) {
                i32 v;
                CHECK(std::cin >> v && out.write_i32_le(v));
            }
            b.mesh = mesh.first(out.tell());
            ok = op == 1 ? s.create_dynamic_object(d, b) : s.set_dynamic_object_mesh(d, b);
        } else if (op == 3) ok = s.move_dynamic_object(d);
        else if (op == 4) ok = s.update_object_spatial_grid(d);
        else if (op == 5) ok = s.remove_object_from_cell(d);
        else if (op == 6) ok = s.return_dynamic_object_slot(d);
        else CHECK(false);
        std::cout << ok << ' ' << i32(d.object.value) << ' ' << d.runtime_state;
        for (const auto& obj : s.spatial_objects) {
            std::cout << ' ' << i32(obj.self.value);
            if (!obj.self) continue;
            const auto& b = obj.binding;
            int mesh = -1;
            for (int i = 0; i < int(streams.size()); ++i)
                if (b.mesh.data() == streams[i].data() + 1) mesh = i;
            std::cout << ' ' << mesh << ' ' << b.texture_sheet;
            for (auto v : obj.position) std::cout << ' ' << v;
            for (auto v : obj.parameter) std::cout << ' ' << v;
            std::cout << ' ' << b.option_a << ' ' << b.option_b << ' ' << b.radius << ' ' << b.option_c
                      << ' ' << i32(obj.spatial_link.value);
        }
        s.collect_orthographic_visible_objects();
        for (auto h : s.visible_objects) std::cout << ' ' << h.value;
        std::cout << '\n';
    }
    CHECK(std::cin.eof() && std::cout.good());
}

int main(int argc, char** argv) {
    if (argc == 2 && std::string_view(argv[1]) == "--capacity") {
        replay_capacity();
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--grid") {
        replay_grid();
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--stops") {
        int opcode, prefix;
        while (std::cin >> opcode >> prefix) {
            LisaSystem s;
            CHECK(s.init_spatial_grid(512, 512, 2));
            std::array<std::array<u8, 256>, 2> meshes{};
            for (int j = 0; j < 2; ++j) {
                BinaryWriter out(meshes[j]);
                const int n = j ? 1 : prefix + 2;
                for (int v : {1, n, 0, 0, 0}) CHECK(out.write_i32_le(v));
                for (int k = 0; k < n; ++k) {
                    if (!j && k == prefix) {
                        CHECK(out.write_i32_le(opcode));
                    } else {
                        for (int v : {1, 0, j * 100 + k + 1}) CHECK(out.write_i32_le(v));
                    }
                }
                LisaObjectDescriptor d;
                CHECK(s.create_dynamic_object(d, {.mesh = meshes[j]}));
                s.visible_submeshes.push_back({d.object, u32(j), 1, u32(n)});
                s.vertices.push_back({257, 257, 3000});
            }
            s.camera.render_pass_options.fill(0);
            s.camera.render_pass_options[6] = 1;
            CHECK(s.render_scene({0, 0, 319, 199}));
            std::cout << s.camera.depth_command_count;
            s.camera.render_pass_options[6] = 0;
            s.camera.render_pass_options[7] = 1;
            CHECK(s.render_scene({0, 0, 319, 199}));
            for (auto index : s.draw_commands) std::cout << ' ' << s.raster_packet_storage[index].payload;
            std::cout << '\n';
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--scene-tail") {
        u32 seed;
        while (std::cin >> seed) {
            LisaSystem s;
            s.init_engine_memory();
            s.camera.render_pass_options.fill(0);
            for (int i = 0; i < 210; ++i) {
                if (i == 105) {
                    // New planes restart the sampler even after it went idle.
                    TableCache cache;
                    cache.name = "levels\\0conv.tab";
                    cache.bytes.resize(262144);
                    std::array<u8, 768> palette{};
                    s.textures.load_or_create_shading_table(palette, &cache);
                    std::vector<u8> pixels(65536);
                    CHECK(s.textures.generate_mipmaps(0, pixels, 3));
                }
                CHECK(s.render_scene({-1, 2, 318, 197}, &seed));
                std::cout << seed << ' ' << s.textures.touch_iteration << ' ' << s.touch_checksum
                          << ' ' << s.raster_clip_left_fixed << ' ' << s.raster_clip_top_bound
                          << ' ' << s.raster_clip_right_bound << ' ' << s.raster_clip_bottom_bound << '\n';
            }
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--buckets") {
        u32 count;
        while (std::cin >> count) {
            std::array<u32, 6000> heads{};
            std::vector<u32> links(count), output(count);
            for (u32 i = 0; i < count; ++i) {
                u32 bucket;
                CHECK(std::cin >> bucket && bucket < heads.size());
                links[i] = heads[bucket];
                heads[bucket] = i + 1;
            }
            rd_flatten_buckets(heads.data(), links.data(), output.data());
            CHECK(std::all_of(heads.begin(), heads.end(), [](u32 v) { return !v; }));
            for (auto index : output) std::cout << index << ' ';
            std::cout << '\n';
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--scan") {
        LisaSystem s;
        CHECK(s.init_spatial_grid(40 * 256, 40 * 256, 3200));
        for (int i = 0; i < 3200; ++i) {
            LisaObjectDescriptor d;
            d.position = {(i / 2 % 40) * 256, i % 101 - 50, (i / 80) * 256};
            CHECK(s.create_dynamic_object(d, {.radius = u16(i % 89), .option_c = u16(i % 3)}));
            CHECK(s.move_dynamic_object(d));
            if (i % 37 == 0) s.spatial_objects[i].self = {};
        }
        s.set_camera_viewport(320, 200);
        s.raster_clip_right_bound = 320 << 8;
        s.raster_clip_bottom_bound = 200 << 8;
        auto& c = s.camera;
        c.position = {5120, 0, 5120};
        int mode;
        while (std::cin >> c.rotation[0] >> c.rotation[1] >> mode >> s.visibility_region) {
            c.projection_mode = std::max(0, mode);
            if (mode < 0) s.collect_orthographic_visible_objects();
            else s.collect_visible_objects();
            std::cout << c.candidate_count;
            for (auto h : s.visible_objects) std::cout << ' ' << h.value;
            std::cout << '\n';
        }
        CHECK(std::cin.eof() && std::cout.good());
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--camera") {
        LisaSystem s;
        auto& c = s.camera;
        i32 w, h;
        while (std::cin >> w >> h >> c.position[0] >> c.position[1] >> c.position[2]
                        >> c.target_position[0] >> c.target_position[1] >> c.target_position[2]
                        >> c.target_roll >> c.rotation[1]) {
            s.set_camera_viewport(w, h);
            s.update_camera_orientation();
            std::cout << c.projection_scale_x << ' ' << c.projection_scale_y << ' ' << c.depth_bias
                      << ' ' << c.screen_center_x << ' ' << c.screen_center_y;
            for (auto angle : c.rotation) std::cout << ' ' << i32(angle);
            std::cout << '\n';
        }
        CHECK(std::cin.eof() && std::cout.good());
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--visibility-matrix") {
        double rotation[3];
        i32 matrix[9];
        while (std::cin >> rotation[0] >> rotation[1] >> rotation[2]) {
            rd_visibility_matrix(rotation, matrix);
            std::cout.write(reinterpret_cast<const char*>(matrix), sizeof(matrix));
        }
        CHECK(std::cin.eof() && std::cout.good());
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--track-frames") {
        track_frames();
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--projection") {
        LisaSystem s;
        s.init_engine_memory();
        CHECK(s.init_spatial_grid(2000, 2000, 2));
        std::array<u8, 8 + 32 * 12> mesh{};
        CHECK(std::cin.read(reinterpret_cast<char*>(mesh.data()), mesh.size()));
        LisaObjectDescriptor d;
        d.position = {1000, 1000, 1000};
        CHECK(s.create_dynamic_object(d, {.mesh = mesh}));
        LisaObjectDescriptor other;
        other.position = {1092, 925, 520};
        CHECK(s.create_dynamic_object(other, {.mesh = mesh}));
        s.visible_objects = {d.object, other.object};
        auto& c = s.camera;
        c.visible_object_count = 2;
        c.position = {980.25, 1010.5, 700.75};
        while (std::cin >> c.projection_scale_x >> c.projection_scale_y >> c.zoom >>
               c.rotation[0] >> c.rotation[1] >> c.rotation[2] >>
               d.parameter[0] >> d.parameter[1] >> d.parameter[2]) {
            CHECK(s.update_object_spatial_grid(d) && s.transform_vertices());
            CHECK(s.vertices.size() == 64 && c.transformed_vertex_count == 64);
            CHECK(s.visible_submeshes.size() == 2 && s.visible_submeshes[0].first_vertex == 0 &&
                  s.visible_submeshes[1].first_vertex == 32);
            const auto& angles = s.spatial_objects.at(d.object.value).parameter;
            std::cout.write(reinterpret_cast<const char*>(s.camera_matrix.data()), 36);
            std::cout.write(reinterpret_cast<const char*>(angles.data()), 6);
            for (auto v : s.vertices) {
                const i32 xyz[] = {v.x, v.y, v.depth};
                std::cout.write(reinterpret_cast<const char*>(xyz), sizeof(xyz));
            }
        }
        return 0;
    }
    if (argc == 3 && std::string_view(argv[1]) == "--cache") {
        headless::PosixCaseInsensitiveVfs cache(argv[2]);
        std::array<u8, 768> palette{};
        CHECK(std::cin.read(reinterpret_cast<char*>(palette.data()), palette.size()));
        LisaTextures textures;
        textures.load_or_create_shading_table(palette, &cache);
        const auto bytes = textures.rgb_lookup();
        std::cout.write(reinterpret_cast<const char*>(bytes.data()), bytes.size());
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--mips") {
        std::array<u8, 768> palette{};
        std::array<u32, 5> args{};
        auto emit = [](std::span<const u8> bytes) {
            std::cout.write(reinterpret_cast<const char*>(bytes.data()), bytes.size());
        };
        while (std::cin.read(reinterpret_cast<char*>(args.data()), sizeof(args))) {
            const auto [size, levels, width, height, expand] = args;
            std::vector<u8> pixels(size);
            CHECK(std::cin.read(reinterpret_cast<char*>(palette.data()), palette.size()));
            CHECK(std::cin.read(reinterpret_cast<char*>(pixels.data()), pixels.size()));
            LisaTextures textures;
            textures.load_or_create_shading_table(palette);
            CHECK(textures.generate_mipmaps(0, pixels, levels, width, height, expand));
            emit(textures.rgb_lookup());
            const auto& sheet = textures.sheets[0];
            std::cout.put(textures.mip_batches());
            for (u32 i = 0; i < 5; ++i) emit(sheet.mip_level(i));
            for (u32 i = 0; i < 16; ++i) {
                const auto plane = sheet.expanded_plane(i);
                if (i % 4 && !plane.empty()) CHECK(plane.data() == sheet.expanded_plane(i - i % 4).data());
                if (i % 4 == 0) emit(plane);
                else if (!sheet.expanded()) CHECK(plane.empty());
            }
        }
        CHECK(std::cin.eof() && !std::cin.gcount());
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--palette-filters") {
        std::array<u32, 2> header{};
        while (std::cin.read(reinterpret_cast<char*>(header.data()), sizeof(header))) {
            const auto [mode, distance] = header;
            if (mode == 0) {
                // Palette conversion: 1024-byte shared buffer, src_off, dst_off.
                std::array<u8, 1024> buf{};
                const u32 src_off = distance & 0xffffu;
                const u32 dst_off = (distance >> 16) & 0xffffu;
                CHECK(src_off + 768 <= buf.size() && dst_off + 1024 <= buf.size());
                CHECK(std::cin.read(reinterpret_cast<char*>(buf.data()), buf.size()));
                const i32 rc = Lisa_ConvertPaletteRGB24ToRGB32(buf.data() + src_off, buf.data() + dst_off);
                CHECK(rc == 0);
                std::cout.write(reinterpret_cast<const char*>(buf.data()), buf.size());
            } else {
                // Filter dispatch: 256*64 tile + 768 palette + 262144 lookup.
                std::array<i32, 3> dims{};
                CHECK(std::cin.read(reinterpret_cast<char*>(dims.data()), sizeof(dims)));
                const auto [w, h, stride] = dims;
                std::vector<u8> src(u32(stride) * u32(h));
                std::vector<u8> dst(src.size(), 0x5a);
                std::array<u8, 768> rgb{};
                std::array<u8, 1024> rgba{};
                std::vector<u8> lookup(262144);
                CHECK(std::cin.read(reinterpret_cast<char*>(src.data()), src.size()));
                CHECK(std::cin.read(reinterpret_cast<char*>(rgb.data()), rgb.size()));
                CHECK(std::cin.read(reinterpret_cast<char*>(lookup.data()), lookup.size()));
                Lisa_ConvertPaletteRGB24ToRGB32(rgb.data(), rgba.data());
                Lisa_SelectTextureFilter(src.data(), dst.data(), w, h, stride, rgba.data(), lookup.data(),
                                         i32(distance));
                std::cout.write(reinterpret_cast<const char*>(dst.data()), dst.size());
            }
        }
        CHECK(std::cin.eof() && !std::cin.gcount());
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--rgb-cubes") {
        std::array<u8, 768> palette{};
        while (std::cin.read(reinterpret_cast<char*>(palette.data()), palette.size())) {
            LisaTextures textures;
            TableCache cache;
            textures.load_or_create_shading_table(palette, &cache);
            CHECK(cache.writes == 1 && cache.bytes.size() == 262144);
            std::cout << cache.name << '\n';
            std::cout.write(reinterpret_cast<const char*>(cache.bytes.data()), cache.bytes.size());
        }
        CHECK(std::cin.eof() && !std::cin.gcount());
        return 0;
    }
    std::ofstream replay;
    if (argc != 1) {
        CHECK(argc == 3 && std::string_view(argv[1]) == "--export-replay");
        replay.open(argv[2], std::ios::binary);
        CHECK(replay.is_open());
    }
    lifecycle();
    camera_and_culling();
    transform_cases();
    panorama_coefficient_precision();
    procedural_packets();
    mixed_sheet_batches();
    billboard_and_shadow_pixels();
    texture_cache();
    retail_tracks(replay);
    if (replay.is_open()) {
        replay.close();
        CHECK(replay.good());
    }
}
