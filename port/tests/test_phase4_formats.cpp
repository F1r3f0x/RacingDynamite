#include <rd/core/gfx/resource_projection.h>
#include <rd/core/gfx/lisa/lisa_scene.h>
#include <rd/core/hal/game_time.h>
#include <rd/core/engine.hpp>
#include "headless_backend.hpp"

#include <array>
#include <bit>
#include <cassert>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <limits>
#include <rd/core/context.hpp>
#include <rd/core/gfx/resource_c.h>
#include <rd/core/gfx/image_resources.hpp>
#include <rd/core/formats/audio_formats.hpp>
#include <rd/core/formats/cdp_video.hpp>
#include <rd/core/formats/fonts.hpp>
#include <rd/core/formats/images.hpp>
#include <rd/core/formats/menu_3d_formats.hpp>
#include <rd/core/formats/palette_lut.hpp>
#include <rd/core/formats/persistence_formats.hpp>
#include <rd/core/formats/track_formats.hpp>
#include <rd/core/foundation/chunk_reader.hpp>
#include <rd/core/foundation/log.hpp>
#include <rd/core/foundation/memory_pool.hpp>
#include <rd/core/foundation/random.hpp>
#include <rd/core/foundation/vfs_file.hpp>
#include <rd/core/math/lightmap.hpp>
#include <rd/core/math/scalar_math.hpp>
#include <rd/core/math/vec3.hpp>
#include <string>
#include <vector>

namespace {

constexpr std::array<const char*, 7> kTracks = {
    "AUSTRIA", "BRAZIL", "CANADA", "CARIB", "ICELAND", "JAPAN", "USA"
};
constexpr std::array<const char*, 11> kCars = {
    "COOPER", "COP", "DODGE", "JEEP", "MUSTANG", "NASCAR",
    "PORSCHE", "SCHOOL", "TRUCK", "VAN", "VW"
};

void test_foundation() {
    // MSVCRT rand() sequence for seed 1.
    rd::RandomState rng{};
    rd::crt_seed_random(rng, 1u);
    assert(rd::crt_random(rng) == 41);
    assert(rd::crt_random(rng) == 18467);
    assert(rd::crt_random(rng) == 6334);
    assert(rd::crt_random(rng) == 26500);
    assert(rd::crt_random(rng) == 19169);
    bool bad = true;
    const rd::f32 u = rd::random_unit_float(rng, &bad);
    assert(!bad && u >= 0.0f && u <= 1.0f);

    // Alternate two callers and check both their output and seed after every draw.
    std::array<rd::u32, 2> seeds{0xffffffffu, 0};
    auto expected = seeds;
    for (int n = 0; n < 4096; ++n) {
        auto& next = expected[n % 2];
        next = next * 214013u + 2531011u;
        const auto draw = rd::random_unit_float(seeds[n % 2], &bad);
        assert(!bad && draw == ((next >> 16) & 16383) / 16384.f && seeds == expected);
    }

    // Memory pools & shutdown handles.
    rd::MemoryPoolSystem mem;
    assert(mem.create_pool(0, "test"));
    void* p = mem.alloc_zeroed(0, 128);
    assert(p != nullptr && mem.pool_bytes(0) == 128);
    assert(mem.free_ptr(0, p) && mem.pool_bytes(0) == 0);
    bool called = false;
    const rd::i16 hid = mem.next_handle_id();
    assert(mem.register_handle(static_cast<rd::u32>(hid), "unit", [&](rd::u32 param) {
        assert(param == 77u);
        called = true;
    }, 77u));
    mem.close_handle_id(static_cast<rd::u32>(hid));
    assert(called);

    // Path normalization & nested ChunkStream.
    std::string norm;
    assert(rd::normalize_vfs_path("CARS\\\\CARS.TEX", norm) && norm == "CARS/CARS.TEX");
    assert(rd::normalize_vfs_path("levels\\japan\\japan.col", norm) && norm == "levels/japan/japan.col");
    assert(!rd::normalize_vfs_path("../escape", norm));
    assert(!rd::normalize_vfs_path("/abs", norm));

    std::vector<rd::u8> stream_bytes(16, 0);
    rd::BinaryWriter bw(stream_bytes);
    bw.write_u16_le(0x4D4Du);
    bw.write_u32_le(14u);
    bw.write_u16_le(0x1234u);
    bw.write_u32_le(8u);
    rd::ChunkStream cs(stream_bytes);
    rd::u16 id = 0;
    assert(cs.enter(id) && id == 0x4D4Du && cs.has_remaining());
    rd::u16 sub = 0;
    assert(cs.enter(sub) && sub == 0x1234u);
    assert(cs.leave() && cs.cursor() == 14u);
    assert(!cs.has_remaining() && cs.leave());

    // ChunkStream hardening: len < 6 rejected, child end clamped to parent, depth > 64 rejected.
    {
        std::vector<rd::u8> bad_len(6, 0);
        rd::BinaryWriter w(bad_len);
        w.write_u16_le(0x1111u);
        w.write_u32_le(5u);
        rd::ChunkStream bad_cs(bad_len);
        rd::u16 cid = 0;
        assert(!bad_cs.enter(cid));

        // Parent claims 12 bytes, child inside claims 20 bytes -> child end clamped to parent (12).
        std::vector<rd::u8> clamp_bytes(24, 0xAA);
        rd::BinaryWriter cw(clamp_bytes);
        cw.write_u16_le(0x4D4Du);
        cw.write_u32_le(12u);
        cw.write_u16_le(0x2222u);
        cw.write_u32_le(20u);
        rd::ChunkStream clamp_cs(clamp_bytes);
        assert(clamp_cs.enter(cid) && cid == 0x4D4Du);
        assert(clamp_cs.enter(cid) && cid == 0x2222u);
        assert(!clamp_cs.has_remaining());
        assert(clamp_cs.leave() && clamp_cs.cursor() == 12u);
        assert(clamp_cs.leave());

        // Deep nesting > 64 must fail cleanly.
        constexpr std::size_t kLevels = 66;
        std::vector<rd::u8> deep_bytes(kLevels * 6, 0);
        rd::BinaryWriter dw(deep_bytes);
        for (std::size_t lvl = 0; lvl < kLevels; ++lvl) {
            dw.write_u16_le(0x1000u);
            dw.write_u32_le(static_cast<rd::u32>((kLevels - lvl) * 6));
        }
        rd::ChunkStream deep_cs(deep_bytes);
        std::size_t entered = 0;
        while (deep_cs.enter(cid)) ++entered;
        assert(entered == 64);
    }

    // parse_3ds_mesh_f4 rejects out-of-bounds face vertex index (>= vcount).
    {
        auto push_chunk = [](std::vector<rd::u8>& buf, rd::u16 id, const std::vector<rd::u8>& body) {
            const rd::u32 len = static_cast<rd::u32>(6 + body.size());
            const std::size_t off = buf.size();
            buf.resize(off + 6 + body.size());
            rd::BinaryWriter w(std::span<rd::u8>(buf).subspan(off, 6));
            w.write_u16_le(id);
            w.write_u32_le(len);
            if (!body.empty()) std::memcpy(buf.data() + off + 6, body.data(), body.size());
        };
        std::vector<rd::u8> vbody(2 + 3 * 12, 0);
        rd::BinaryWriter vw(vbody);
        vw.write_u16_le(3u);
        std::vector<rd::u8> fbody(2 + 8, 0);
        rd::BinaryWriter fw(fbody);
        fw.write_u16_le(1u);
        fw.write_u16_le(0u);
        fw.write_u16_le(1u);
        fw.write_u16_le(9u); // OOB (>= 3)
        fw.write_u16_le(0u);
        std::vector<rd::u8> mesh_inner;
        push_chunk(mesh_inner, 0x4110u, vbody);
        push_chunk(mesh_inner, 0x4120u, fbody);
        std::vector<rd::u8> obj_inner = {'M', '\0'};
        push_chunk(obj_inner, 0x4100u, mesh_inner);
        std::vector<rd::u8> edit_inner;
        push_chunk(edit_inner, 0x4000u, obj_inner);
        std::vector<rd::u8> root_bytes;
        push_chunk(root_bytes, 0x3D3Du, edit_inner);
        std::vector<rd::u8> file_bytes;
        push_chunk(file_bytes, 0x4D4Du, root_bytes);
        std::vector<rd::formats::ImportedMesh> parsed;
        assert(rd::formats::parse_3ds_mesh_f4(file_bytes, parsed));
        assert(parsed.size() == 1 && parsed[0].faces.empty());
    }

    // load_lft_font marks glyph whose offset/pixels exceed pixel_base as present == false.
    {
        std::vector<rd::u8> lft(rd::formats::kLftHeaderSize + 8u, 0);
        std::memcpy(lft.data(), "LFT\0", 4);
        rd::BinaryWriter lw(std::span<rd::u8>(lft).subspan(4));
        lw.write_u16_le(100u); // version
        lw.write_u16_le(0u);   // field_06
        lw.write_u16_le(2u);   // height
        lw.write_u16_le(2u);   // spacing
        // Glyph 0: offset 0, Glyph 1: offset 100 (OOB), rest: -1.
        lw.write_i32_le(0);
        lw.write_i32_le(100);
        for (std::size_t i = 2; i < rd::formats::kLftGlyphCount; ++i) {
            lw.write_i32_le(-1);
        }
        rd::BinaryWriter ww(std::span<rd::u8>(lft).subspan(1676));
        ww.write_u16_le(2u); // width of glyph 0 (2x2 = 4 bytes <= 8)
        ww.write_u16_le(2u); // width of glyph 1 (offset 100 > 8 -> not present)
        rd::formats::LftFont font{};
        assert(rd::formats::load_lft_font(lft, font));
        assert(font.glyphs[0].present);
        assert(!font.glyphs[1].present);
    }

    rd::LogService log;
    std::string captured;
    log.set_echo_sink([&](std::string_view s) { captured.append(s); });
    log.set_echo_enabled(true);
    assert(log.init(nullptr));
    assert(log.printf("hello %d", 42));
    assert(captured == "hello 42");
    assert(log.shutdown());
}

void dump_math() {
    rd::Vec3d a, b, c, out;
    rd::i32 integer;
    rd::f32 scale;
    std::cout << std::setprecision(17);
    while (std::cin >> integer >> scale >> a.x >> a.y >> a.z >> b.x >> b.y >> b.z >> c.x >> c.y >> c.z) {
        std::cout << rd::sign_int(integer) << ' ' << rd::sign_double(a.x) << ' '
                  << rd::normalize_angle_degrees(a.x) << ' ' << rd::normalize_angle_radians(a.x) << ' '
                  << rd::wrap_range(a.x, std::abs(scale)) << ' ' << rd::vec3_dot(a, b) << ' '
                  << rd::vec3_distance_sq(a, b) << ' ' << rd::vec3_distance(a, b) << ' '
                  << rd::vec3_length(a) << ' ' << rd::vec3_normalized_diff_dot(a, b, c);
        auto emit = [&] { std::cout << ' ' << out.x << ' ' << out.y << ' ' << out.z; };
        rd::vec3_cross(a, b, out);
        emit();
        rd::vec3_compute_normal(a, b, c, out);
        emit();
        rd::vec3_normalize(out = a);
        emit();
        rd::vec3_scale_div(out = a, scale);
        emit();
        rd::vec3_scale_mul(out = a, scale);
        emit();
        rd::vec3_sub(out = a, b);
        emit();
        const auto& returned = rd::vec3_add(out = a, b);
        emit();
        std::cout << ' ' << (&returned == &b) << '\n';
    }
}

void test_math() {
    assert(rd::sign_double(5.0) == 1.0);
    assert(rd::sign_double(0.0) == 0.0);
    assert(rd::sign_double(-3.0) == -1.0);
    assert(rd::sign_double(std::numeric_limits<rd::f64>::quiet_NaN()) == 1.0);
    assert(rd::sign_int(-9) == -1 && rd::sign_int(0) == 0 && rd::sign_int(7) == 1);
    assert(std::abs(rd::normalize_angle_degrees(-30.0) - 330.0) < 1e-12);
    assert(std::abs(rd::normalize_angle_radians(-0.5) - (rd::kRadiansPeriod - 0.5)) < 1e-12);
    assert(std::abs(rd::wrap_range(12.5, 5.0) - 2.5) < 1e-12);

    rd::SineTable st;
    st.init();
    assert(st.table[0] == 0);
    assert(st.table[1024] > 2147400000);
    assert(st.cosine_fixed(0) == st.table[1024]);

    rd::Vec3d a{1.0, 2.0, 3.0}, b{4.0, -5.0, 6.0}, c{};
    assert(std::abs(rd::vec3_dot(a, b) - 12.0) < 1e-12);
    rd::vec3_cross(a, b, c);
    assert(std::abs(rd::vec3_dot(a, c)) < 1e-12);
    rd::Vec3d n{3.0, 4.0, 0.0};
    rd::vec3_normalize(n);
    assert(std::abs(rd::vec3_length(n) - 1.0) < 1e-6);

    std::array<rd::u8, 12> rgb{};
    rd::clear_rgb(rgb.data(), 2, 2, 6);
    for (rd::u8 v : rgb) assert(v == 12);
    // Rule #5: width/height 0 must safely return without division by zero.
    rd::TextureSurfaceView tex{};
    rd::TextureUvTri uv{};
    rd::modulate_texture_lightmap(rgb.data(), 0, 0, 1, 1, 6, rgb.data(), 0, 0, 6, uv, tex);
}

void test_synthetic_formats() {
    // Legacy PIC signed-byte dimension quirk (RVA 0x63250).
    assert(rd::formats::decode_legacy_pic_dim(0xFFu, 0x01u) == 255);
    assert(rd::formats::decode_legacy_pic_dim(0xFFu, 0x00u) == -1);

    // Zero divisor safe reciprocal.
    assert(rd::formats::compute_reciprocal_32(0u) == 0u);
    assert(rd::formats::compute_reciprocal_32(2u) == 0x80000000u);

    // BTZ 1,431-byte round-trip with odd-offset doubles at 0x1D3 under UBSan.
    rd::formats::BtzSettings btz{};
    btz.difficulty_tier = 2;
    btz.unknown_4bf598 = 1;
    btz.unknown_4bf69b_69f = {2, 2};
    btz.track_records[3][1].names[4] = {'T', 'S', 'T', '\0'};
    btz.track_records[3][1].times[4] = 123.456789;
    btz.language_id = 4u;
    const auto btz_raw = rd::formats::save_btz_settings(btz);
    assert(btz_raw.size() == rd::formats::kBtzFileSize);
    rd::formats::BtzSettings btz2{};
    assert(rd::formats::load_btz_settings(btz_raw, btz2));
    assert(btz2.difficulty_tier == 2);
    assert(btz2.unknown_4bf598 == 1);
    assert(btz2.unknown_4bf69b_69f[0] == 2 && btz2.unknown_4bf69b_69f[1] == 2);
    assert(std::abs(btz2.track_records[3][1].times[4] - 123.456789) < 1e-12);
    assert(btz2.language_id == 4u);

    // GST 302,412-byte round-trip.
    rd::formats::GstGhost gst{};
    gst.car = 3;
    gst.track = 0;
    gst.centiseconds = 15898;
    gst.name = {'P', 'L', '1', '\0'};
    gst.records.resize(rd::formats::kGstRecordCount);
    gst.records[123] = {-100, 200, 300, 10, -20, 30, 55};
    const auto gst_raw = rd::formats::save_gst_ghost(gst);
    assert(gst_raw.size() == rd::formats::kGstFileSize);
    rd::formats::GstGhost gst2{};
    assert(rd::formats::load_gst_ghost(gst_raw, gst2));
    assert(gst2.car == 3 && gst2.centiseconds == 15898 && gst2.records[123].progress == 55);

    // Text mesh & 3DS container parsing (including partial vertex line reusing previous z).
    rd::formats::ImportedMesh tm{};
    assert(rd::formats::parse_text_mesh("header\n3\n0 0 0.5\n1 0 0.25\n1.5 2.0\n3 0 1 2\n", 2.0f, tm));
    assert(tm.vertices.size() == 3 && tm.vertices[1].x == 2.0f && tm.faces.size() == 1);
    assert(tm.vertices[2].x == 3.0f && tm.vertices[2].y == 4.0f && tm.vertices[2].z == 0.5f);
    assert(tm.faces[0].i0 == 0 && tm.faces[0].i1 == 1 && tm.faces[0].i2 == 2);

    // Format 3 legacy binary mesh (1 vertex, 0 faces).
    std::vector<rd::u8> f3(32, 0);
    rd::BinaryWriter f3w(f3);
    f3w.write_i32_le(1);
    f3w.write_i32_le(1);
    f3w.write_i32_le(0);
    f3w.write_i32_le(10); f3w.write_i32_le(20); f3w.write_i32_le(30);
    f3w.write_f32_le(0.5f); f3w.write_f32_le(0.25f);
    std::vector<rd::formats::ImportedMesh> f3m;
    assert(rd::formats::parse_legacy_binary_mesh_f3(f3, f3m));
    assert(f3m.size() == 1 && f3m[0].vertices.size() == 1);

    assert(f3m[0].vertices[0].x == 10 && f3m[0].vertices[0].u == 32767.f / 65536.f);
    for (std::size_t i = 0; i < f3.size(); ++i)
        assert(!rd::formats::parse_legacy_binary_mesh_f3(std::span(f3).first(i), f3m));

    // Minimal .3DS with 0xA300 texture rewrite to .TGA.
    std::vector<rd::u8> ds;
    auto push_chunk = [&](rd::u16 id, const std::vector<rd::u8>& payload) {
        const std::size_t base = ds.size();
        ds.resize(base + 6u + payload.size());
        rd::BinaryWriter w(std::span<rd::u8>(ds).subspan(base));
        w.write_u16_le(id);
        w.write_u32_le(static_cast<rd::u32>(6u + payload.size()));
        std::copy(payload.begin(), payload.end(), ds.begin() + static_cast<std::ptrdiff_t>(base + 6u));
    };
    std::vector<rd::u8> tex_name = {'w', 'a', 'l', 'l', '.', 'p', 'c', 'x', '\0'};
    std::vector<rd::u8> a300(6u + tex_name.size());
    {
        rd::BinaryWriter w(a300);
        w.write_u16_le(0xA300u);
        w.write_u32_le(static_cast<rd::u32>(a300.size()));
        std::copy(tex_name.begin(), tex_name.end(), a300.begin() + 6);
    }
    std::vector<rd::u8> obj_payload = {'b', 'o', 'x', '\0'};
    std::vector<rd::u8> mat_wrap(6u + a300.size());
    {
        rd::BinaryWriter w(mat_wrap);
        w.write_u16_le(0xAFFFu);
        w.write_u32_le(static_cast<rd::u32>(mat_wrap.size()));
        std::copy(a300.begin(), a300.end(), mat_wrap.begin() + 6);
    }
    std::vector<rd::u8> obj_chunk(6u + obj_payload.size());
    {
        rd::BinaryWriter w(obj_chunk);
        w.write_u16_le(0x4000u);
        w.write_u32_le(static_cast<rd::u32>(obj_chunk.size()));
        std::copy(obj_payload.begin(), obj_payload.end(), obj_chunk.begin() + 6);
    }
    std::vector<rd::u8> ed_payload = obj_chunk;
    ed_payload.insert(ed_payload.end(), mat_wrap.begin(), mat_wrap.end());
    std::vector<rd::u8> ed_chunk(6u + ed_payload.size());
    {
        rd::BinaryWriter w(ed_chunk);
        w.write_u16_le(0x3D3Du);
        w.write_u32_le(static_cast<rd::u32>(ed_chunk.size()));
        std::copy(ed_payload.begin(), ed_payload.end(), ed_chunk.begin() + 6);
    }
    push_chunk(0x4D4Du, ed_chunk);
    std::vector<rd::formats::ImportedMesh> m3ds;
    assert(rd::formats::parse_3ds_mesh_f4(ds, m3ds));
    assert(m3ds.size() == 1 && m3ds[0].name == "box");
    assert(m3ds[0].texture_files.size() == 1 && m3ds[0].texture_files[0] == "wall.TGA");

    // Screenshot TGA round-trip.
    rd::hal::Palette256 pal{};
    pal[1] = {10, 20, 30};
    std::array<rd::u8, 4> pix = {0, 1, 1, 0};
    const auto tga = rd::formats::encode_tga_screenshot(2, 2, pal, pix);
    assert(tga.size() == 0x312u + 4u);
    assert(tga[0x11] == 0x20u && tga[0x12 + 3] == 30 && tga[0x12 + 4] == 20 && tga[0x12 + 5] == 10);
    rd::formats::TgaIndexedImage tga_in{};
    assert(rd::formats::load_tga_indexed(tga, tga_in) && tga_in.width == 2 && tga_in.pixels[1] == 1);

    // Seven 15-bit entries occupy 13 bytes in the Windows image loader.
    std::vector<rd::u8> packed(18 + 13 + 1);
    packed[1] = packed[12] = packed[14] = 1;
    packed[5] = 7;
    packed[7] = 15;
    packed[16] = 8;
    packed.back() = 42;
    assert(rd::formats::load_tga_indexed(packed, tga_in) && tga_in.pixels[0] == 42);
    packed.pop_back();
    assert(!rd::formats::load_tga_indexed(packed, tga_in));

    // Wire packet sizes.
    assert(rd::formats::packet_wire_size(5) == 198);
    assert(rd::formats::packet_wire_size(6) == 244);
    assert(rd::formats::packet_wire_size(7) == 27);
}

void test_retail_assets() {
    const std::filesystem::path data_root = "build/port-assets/data";
    if (!std::filesystem::is_directory(data_root)) {
        std::cout << "Skipping retail asset suite (build/port-assets/data absent)\n";
        return;
    }

    rd::headless::PosixCaseInsensitiveVfs vfs(data_root);
    rd::FileService fs(&vfs);
    assert(fs.check_readable("levels\\japan\\japan.col") == 1);
    assert(fs.check_readable("CARS\\\\CARS.PLC") == 1);
    assert(fs.check_readable("missing.bin") == 2031);

    std::vector<rd::u8> buf;

    // 1. All 9 .COL palettes.
    auto check_col = [&](const char* path) {
        rd::hal::Palette256 pal{};
        assert(fs.load_to_memory(path, buf));
        assert(rd::formats::load_col_palette(buf, pal));
    };
    check_col("SYS.COL");
    check_col("BALTAZAR\\DATA\\MENU.COL");
    for (const char* t : kTracks) {
        check_col((std::string("LEVELS\\") + t + "\\" + t + ".COL").c_str());
    }

    // 2. All 31 .PIC images.
    std::size_t pic_count = 0;
    for (const auto& entry : std::filesystem::recursive_directory_iterator(data_root)) {
        if (!entry.is_regular_file()) continue;
        std::string ext = entry.path().extension().string();
        for (char& ch : ext) ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
        if (ext == ".PIC") {
            const auto rel = std::filesystem::relative(entry.path(), data_root).string();
            assert(vfs.read_file(rel, buf));
            rd::formats::PicImage img{};
            assert(rd::formats::load_pic_image(buf, img));
            assert(img.width > 0 && img.height > 0);
            ++pic_count;
        }
    }
    assert(pic_count == 31);

    // 3. VIELOGO.TGA.
    assert(fs.load_to_memory("VIELOGO.TGA", buf));
    rd::formats::TgaRgb555Image logo{};
    assert(rd::formats::load_tga_rgb555(buf, logo));
    assert(logo.width == 320 && logo.height == 79 && logo.descriptor == 0);

    // 4. All 19 .LFT fonts + IGNITION.FNT.
    std::size_t lft_count = 0;
    for (const auto& entry : std::filesystem::recursive_directory_iterator(data_root)) {
        if (!entry.is_regular_file()) continue;
        std::string ext = entry.path().extension().string();
        for (char& ch : ext) ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
        if (ext == ".LFT") {
            const auto rel = std::filesystem::relative(entry.path(), data_root).string();
            assert(vfs.read_file(rel, buf));
            rd::formats::LftFont font{};
            assert(rd::formats::load_lft_font(buf, font));
            ++lft_count;
        }
    }
    assert(lft_count == 19);

    assert(fs.load_to_memory("FONTS\\IGNITION.FNT", buf));
    rd::formats::HudBitmapFont hud_font{};
    assert(hud_font.load(buf));
    assert(hud_font.height == 10 && hud_font.spacing == -1);
    assert(hud_font.glyph_index(static_cast<rd::i8>('a')) == -1);
    std::vector<rd::u8> fb(320 * 20, 0);
    const rd::i32 end_x = rd::formats::draw_hud_text(hud_font, fb, 320, 10, 2, 100, "IGNITION");
    assert(end_x > 10);

    // 5. All 6 .CDP clips (522 frames total).
    const std::array<std::pair<const char*, rd::u16>, 6> cdp_clips = {{
        {"IGN1.CDP", 150}, {"IGN2.CDP", 129}, {"IGN3_0.CDP", 97},
        {"IGN3_1.CDP", 60}, {"IGN3_2.CDP", 40}, {"IGN3_3.CDP", 46},
    }};
    rd::u32 total_cdp_frames = 0;
    for (const auto& [name, expected_frames] : cdp_clips) {
        assert(fs.load_to_memory(std::string("BALTAZAR\\DATA\\") + name, buf));
        rd::formats::CdpDecoder dec;
        assert(dec.open(buf));
        assert(dec.frame_count() == expected_frames && dec.loop_flag() == 0);
        assert(dec.width() == 320 && dec.height() == 200);
        std::vector<rd::u8> pix(320 * 200, 0);
        for (rd::u16 f = 0; f < expected_frames; ++f) {
            const rd::i32 r = dec.decode_next_frame(pix);
            assert(r == (f + 1 == expected_frames ? 0 : 1));
        }
        assert(dec.current_frame() == 0 && dec.cursor() == rd::formats::kCdpHeaderSize);
        assert(dec.open(std::span(buf).first(rd::formats::kCdpHeaderSize + 1)));
        assert(dec.decode_next_frame(pix) == -1 && !dec.is_open());
        total_cdp_frames += expected_frames;
    }
    assert(total_cdp_frames == 522);

    // 6. All retail sound banks (WAV / PAT / XI) + all 11 ENGINE.INF files.
    std::size_t total_samples = 0;
    std::vector<rd::formats::SoundBankGroup> bank;
    for (const char* bdir : {"GENERAL\\SOUND", "BALTAZAR\\DATA\\SOUND"}) {
        assert(rd::formats::load_sample_bank(vfs, bdir, bank));
        for (const auto& g : bank) total_samples += g.samples.size();
    }
    std::vector<rd::formats::SoundGroupEntry> grp;
    for (const char* t : kTracks) {
        assert(rd::formats::load_sample_group(vfs, std::string("LEVELS\\") + t + "\\SOUND", grp));
        total_samples += grp.size();
    }
    for (const char* c : kCars) {
        assert(rd::formats::load_sample_group(vfs, std::string("CARS\\") + c + "\\SOUND", grp));
        total_samples += grp.size();
        assert(fs.load_to_memory(std::string("CARS\\") + c + "\\SOUND\\ENGINE.INF", buf));
        rd::formats::EngineInfCurves inf{};
        assert(rd::formats::load_engine_inf(buf, inf));
        if (std::string_view(c) == "COOPER") {
            assert(inf.curves[0][0] == 32 && inf.curves[1][0] == 100);
            const auto ev = rd::formats::evaluate_engine_voice(inf, 0.0);
            assert(ev.index == 1 && ev.amp0 == 100);
        }
    }
    assert(total_samples >= 120);

    // 7. All 9 .PLC, 7 .TRI, 7 .SRF, 7 .POS (73 streams, 22,447 frames) & .MSH submeshes.
    const std::array<std::pair<const char*, rd::u32>, 9> plc_expected = {{
        {"BALTAZAR\\DATA\\MENUCAR.PLC", 11}, {"CARS\\CARS.PLC", 55},
        {"LEVELS\\AUSTRIA\\AUSTRIA.PLC", 321}, {"LEVELS\\BRAZIL\\BRAZIL.PLC", 315},
        {"LEVELS\\CANADA\\CANADA.PLC", 282}, {"LEVELS\\CARIB\\CARIB.PLC", 343},
        {"LEVELS\\ICELAND\\ICELAND.PLC", 247}, {"LEVELS\\JAPAN\\JAPAN.PLC", 451},
        {"LEVELS\\USA\\USA.PLC", 223},
    }};
    for (const auto& [path, cnt] : plc_expected) {
        assert(fs.load_to_memory(path, buf));
        rd::formats::PlcFile plc{};
        assert(rd::formats::load_plc_file(buf, plc) && plc.object_count == cnt);
        const auto segs = rd::formats::unpack_plc_segments(plc);
        assert(segs.size() == cnt);
    }

    std::size_t pos_streams = 0, pos_frames = 0;
    for (const char* t : kTracks) {
        const std::string base = std::string("LEVELS\\") + t + "\\" + t;
        assert(fs.load_to_memory(base + ".PLC", buf));
        rd::formats::PlcFile plc{};
        assert(rd::formats::load_plc_file(buf, plc));

        assert(fs.load_to_memory(base + ".TRI", buf));
        rd::formats::TriFile tri{};
        assert(rd::formats::load_tri_file(buf, tri));
        if (std::string_view(t) == "ICELAND") assert(tri.chunks.size() == 233);

        assert(fs.load_to_memory(base + ".MSH", buf));
        rd::formats::MshSubmesh sub{};
        assert(rd::formats::parse_msh_submesh(buf, static_cast<rd::u32>(plc.objects[0].submesh_offset), sub));
        assert(!sub.vertices.empty() && !sub.polygons.empty());

        assert(fs.load_to_memory(base + ".SRF", buf));
        rd::formats::SrfFile srf{};
        assert(rd::formats::load_srf_file(buf, srf));
        assert(srf.cells.size() == 10201);

        assert(fs.load_to_memory(base + ".POS", buf));
        rd::formats::PosFile pos{};
        assert(rd::formats::load_pos_file(buf, plc.object_count, pos));
        for (auto& trk : pos.tracks) {
            pos_streams += 1;
            pos_frames += trk.frames.size();
            rd::formats::prepare_pos_cyclic_deltas(trk);
        }

        // Track .TAB, .SHD, .PAN, .TEX.
        for (const char* ext : {".TAB", ".SHD", ".PAN"}) {
            assert(fs.load_to_memory(base + ext, buf));
            rd::formats::Lut64K lut{};
            assert(lut.load(buf));
        }
        assert(fs.load_to_memory(base + ".TEX", buf));
        rd::formats::TexPageBank tex{};
        assert(tex.load(buf) && tex.full_pages() >= 15);
    }
    assert(pos_streams == 73 && pos_frames == 22447);

    // 8. MENUBKG.DAT, DEFAULT.PSQ, TEST.PFM, CARS/TEST.AIS.
    assert(fs.load_to_memory("MENUBKG.DAT", buf));
    rd::formats::MenuBkgAtlas bkg{};
    assert(rd::formats::load_menubkg_atlas(buf, bkg));
    assert(bkg.fill_colors[0] == 0xFB && bkg.fill_colors[23] == 0x05);

    assert(fs.load_to_memory("BALTAZAR\\DATA\\DEFAULT.PSQ", buf));
    std::vector<rd::formats::PsqSequence> psq;
    assert(rd::formats::load_psq_file(buf, psq) && psq.size() == 24);

    assert(fs.load_to_memory("BALTAZAR\\DATA\\TEST.PFM", buf));
    rd::formats::PfmChunkSummary pfm{};
    assert(rd::formats::scan_pfm_file(buf, pfm));
    assert(pfm.li01_count == 1124 && pfm.li00_count == 1124 &&
           pfm.li02_records == 1597 && pfm.li03_records == 59 && pfm.lixx_count == 1);

    assert(fs.load_to_memory("CARS\\TEST.AIS", buf));
    std::vector<rd::formats::AisCarTuning> ais;
    assert(rd::formats::parse_ais_text(
        std::string_view(reinterpret_cast<const char*>(buf.data()), buf.size()), ais));
    assert(ais.size() == 7 && std::abs(ais[0].acc - 0.95) < 1e-12 && ais[0].sight == 6);

    std::cout << "Retail asset suite passed (" << pic_count << " PIC, " << lft_count << " LFT, "
              << total_cdp_frames << " CDP frames, " << total_samples << " audio samples, "
              << pos_streams << " POS streams / " << pos_frames << " frames).\n";
}

void dump_cdp_oracle(const char* path) {
    std::ifstream ifs(path, std::ios::binary | std::ios::ate);
    assert(ifs);
    const std::streamsize sz = ifs.tellg();
    std::vector<rd::u8> buf(static_cast<std::size_t>(sz));
    ifs.seekg(0);
    ifs.read(reinterpret_cast<char*>(buf.data()), sz);
    rd::formats::CdpDecoder dec;
    assert(dec.open(buf));
    std::vector<rd::u8> pix(static_cast<std::size_t>(dec.width()) * dec.height(), 0);
    // Print FNV-1a 64-bit hash of each frame + return + cursor for Python comparison.
    for (rd::u16 i = 0; i < dec.frame_count(); ++i) {
        const rd::i32 ret = dec.decode_next_frame(pix);
        rd::u64 h = 14695981039346656037ull;
        for (rd::u8 b : pix) {
            h ^= b;
            h *= 1099511628211ull;
        }
        std::cout << i << ' ' << ret << ' ' << dec.current_frame() << ' ' << dec.cursor() << ' ' << h << '\n';
    }
}

} // namespace

static void dump_bytes(const void *ptr, std::size_t bytes) {
    if (bytes) std::cout.write(static_cast<const char*>(ptr), bytes);
}

static int dump_primitives() {
    for (unsigned bytes : {0u, 1u, 36u, 65536u}) {
        auto* memory = rd_primitive_alloc(bytes);
        if (bool(memory) != bool(bytes)) return 1;
        if (bytes) std::memset(memory, 0xcc, bytes);
        rd_primitive_free(memory);
    }
    for (int id : {-1, 0, 1, 2, 3, 4, 5, 6, 7, 8}) {
        for (bool owned : {true, false}) {
            RdPrimitive d{};
            if (!rd_primitive_default(&d, id) || d.name || d.owned_name || !d.parameters ||
                d.owned_parameters != d.parameters) return 1;
            dump_bytes(&d.scalar_bits, 4);
            dump_bytes(&d.flags, 4);
            dump_bytes(&d.kind, 4);
            auto* p = static_cast<unsigned char*>(d.parameters);
            if (d.kind == 1) {
                auto& m = *static_cast<RdMeshParameters*>(d.parameters);
                void* buffers[] = {m.storage4, m.storage8, m.storage16, m.storage20, m.storage24, m.storage28};
                for (int i = 0; i < 6; ++i)
                    if (d.owned_auxiliary[i] != buffers[i] || bool(buffers[i]) != bool(m.count0)) return 1;
                if (m.opaque32) return 1;
                dump_bytes(&m.count0, 4);
                dump_bytes(&m.count12, 4);
                dump_bytes(m.storage16, 16 * m.count12);
                dump_bytes(m.storage28, 4 * m.count12);
            } else if (d.kind == 2) {
                dump_bytes(p, 16);
                dump_bytes(p + 20, 36);
                if (static_cast<RdPrimitiveTwo*>(d.parameters)->links56) return 1;
            } else if (d.kind == 3) {
                dump_bytes(p, 20);
                dump_bytes(p + 28, 4);
                if (static_cast<RdPrimitiveThree*>(d.parameters)->links) return 1;
            } else if (d.kind == 4) {
                auto& f = *static_cast<RdPrimitiveFour*>(d.parameters);
                dump_bytes(f.words, 36);
                dump_bytes(&f.flag36, 1);
                dump_bytes(&f.opaque37, 4);
                if (f.opaque41) return 1;
            } else {
                auto& f = *static_cast<RdPrimitiveFive*>(d.parameters);
                dump_bytes(f.words, 12);
                if (f.owned || f.current || d.owned_auxiliary[0]) return 1;
            }
            (owned ? d.owned_name : d.name) = rd_primitive_alloc(4);
            if (d.kind == 5) {
                auto& f = *static_cast<RdPrimitiveFive*>(d.parameters);
                (owned ? d.owned_auxiliary[0] : f.current) = rd_primitive_alloc(4);
            }
            if (owned) rd_primitive_free_owned(&d);
            else rd_primitive_free_current(&d);
        }
    }
    return 0;
}

static int dump_meshes() {
    const std::vector<rd::u8> bytes(std::istreambuf_iterator<char>{std::cin}, {});
    std::vector<rd::formats::ImportedMesh> meshes;
    if (!rd::formats::parse_legacy_binary_mesh_f3(bytes, meshes)) return 2;
    for (const auto& mesh : meshes) {
        const rd::u32 sizes[] = {rd::u32(mesh.vertices.size()), rd::u32(mesh.faces.size())};
        dump_bytes(sizes, sizeof(sizes));
        for (const auto& v : mesh.vertices) {
            const float point[] = {v.x, v.y, v.z};
            dump_bytes(point, sizeof(point));
        }
        for (const auto& f : mesh.faces) {
            const rd::u32 indices[] = {3, f.i0, f.i1, f.i2};
            const float texture[] = {f.u0, f.v0, f.u1, f.v1, f.u2, f.v2};
            dump_bytes(indices, sizeof(indices));
            dump_bytes(texture, sizeof(texture));
            dump_bytes(f.material.c_str(), f.material.size() + 1);
        }
    }
    return 0;
}

static int dump_registered_meshes(const char* root) {
    rd::headless::PosixCaseInsensitiveVfs files(root);
    rd::gfx::ImageResources resources;
    rd::formats::LegacyMeshImport context{resources, files, "ART\\"};
    const rd::formats::MeshPlacement placement{{-15.25, 300, 17.125}, {0xfffffffdu, 2, 900}};
    context.placement = &placement;
    const std::vector<rd::u8> bytes(std::istreambuf_iterator<char>{std::cin}, {});
    std::vector<rd::formats::ImportedMesh> meshes;
    if (!rd::formats::parse_legacy_binary_mesh_f3(bytes, meshes, &context)) return 2;
    if (resources.instance_ids().size() != meshes.size()) return 1;
    const rd::formats::MeshPlacement shift{{0.5, -20.5, 0.25}, {7, 0xfffffffeu, 3500}};
    for (int step = 0; step < 3; ++step) {
        if (step && !resources.transform_instances(resources.instance_ids(), shift.position.data(),
                                                     shift.rotation.data())) return 1;
        for (const auto& mesh : meshes) {
            const auto instance = resources.instance(mesh.instance_id);
            if (int(instance.primitive_id) != mesh.primitive_id) return 1;
            dump_bytes(&mesh.instance_id, 4);
            dump_bytes(&instance, 44);
            if (mesh.instance_id % 37 == 0) {
                RdInstance camera{{12.25, -13, 170.75}, {0x34812345, 0x78123abc, 0xe9012345}, 1, 0};
                std::vector<rd::u32> points;
                if (!resources.project_instance(mesh.instance_id, camera, points) ||
                    points.size() != mesh.vertices.size()*3) return 1;
                dump_bytes(points.data(), points.size()*4);
            }
        }
    }
    std::vector<RdTriangle> triangles;
    const RdInstance view{{0, 0, -10000}, {}, 1, 0};
    if (!resources.scene_triangles(view, triangles) || triangles.empty()) return 1;
    std::vector<rd::u8> frame(640*480, 255);
    rd::gfx::Renderer2D renderer{};
    renderer.configure(frame.data(), 640, 640, 480, 8);
    if (!resources.draw_scene(view, renderer)) return 1;
    size_t painted = 0;
    for (auto pixel : frame) painted += pixel != 255;
    if (painted < 500) return 1;
    for (const auto& tri : triangles)
        if (!tri.page || tri.point[0].z <= 0 || tri.point[1].z <= 0 || tri.point[2].z <= 0) return 1;
    for (const auto ids : {resources.named_ids(), resources.mesh_ids(), resources.image_ids()}) {
        dump_bytes(ids.data(), ids.size_bytes());
        const rd::u32 end = 0;
        dump_bytes(&end, 4);
    }
    if (meshes.size() != resources.mesh_ids().size()) return 1;
    RdResourceTable lines{};
    rd_line_init(&lines);
    for (auto id : resources.named_ids()) {
        const auto packet = resources.packet(id);
        if (packet.size() != 4 || resources.image(packet[2]).width <= 0) return 1;
        dump_bytes(packet.data(), packet.size_bytes());
    }
    for (std::size_t i = 0; i < meshes.size(); ++i) {
        const auto& mesh = meshes[i];
        if (mesh.primitive_id != int(resources.mesh_ids()[i])) return 1;
        for (int pass = 0; pass < 2; ++pass) {
            RdPrimitive d{};
            if (!resources.copy_mesh(mesh.primitive_id, d)) return 1;
            const auto& m = *static_cast<const RdMeshParameters*>(d.parameters);
            if (m.count0 != mesh.vertices.size() || m.count12 != mesh.faces.size() ||
                m.storage8 || m.storage24 || m.opaque32) return 1;
            auto* materials = static_cast<rd::u32*>(m.storage28);
            for (std::size_t j = 0; j < m.count12; ++j)
                if (int(materials[j]) != mesh.faces[j].material_id) return 1;
            if (pass) {
                if (rd_line_op(&lines, &d, 0) != mesh.primitive_id) return 1;
                dump_bytes(&m.count0, 4);
                dump_bytes(&m.count12, 4);
                dump_bytes(m.storage4, 12*m.count0);
                dump_bytes(m.storage16, 16*m.count12);
                dump_bytes(m.storage20, 24*m.count12);
                dump_bytes(m.storage28, 4*m.count12);
            } else {
                if (m.count0) std::memset(m.storage4, 0xff, 12*m.count0);
                if (m.count12) materials[0] = 0;
            }
            rd_primitive_free_owned(&d);
        }
    }
    RdPrimitive unused{};
    if (!rd_primitive_default(&unused, 5)) return 1;
    // The untouched preset advertises 100 faces but only 66 fit in the UV allocation.
    if (rd_line_op(&lines, &unused, 8)) return 1;
    rd_primitive_free_owned(&unused);
    if (!meshes.empty()) {
        RdPrimitive source{};
        if (!resources.copy_mesh(meshes.front().primitive_id, source)) return 1;
        for (int op : {-8, -9, -8, 0, 10, 0, -10, 0}) {
            const auto result = rd_line_op(&lines, op < 0 ? nullptr : &source, std::abs(op));
            dump_bytes(&result, 4);
            dump_bytes(&lines.cursor, 4);
            dump_bytes(&lines.capacity, 4);
            for (int id = rd_next_line(7, &lines); id > 0; id = rd_next_line(id, &lines))
                dump_bytes(&id, 4);
        }
        rd_primitive_free_owned(&source);
    }
    rd_line_destroy(&lines);
    return 0;
}

static int dump_parameter_copies() {
    using rd::u8;
    RdResourceTable lines{};
    rd_line_init(&lines);
    auto read = [](void* ptr, std::size_t size) {
        return bool(std::cin.read(static_cast<char*>(ptr), size));
    };
    u8 kind, count;
    while (read(&kind, 1)) {
        if (!read(&count, 1) || kind > 4) return 1;
        std::vector<RdParameterNode> nodes(count);
        std::vector<std::vector<u8>> data(count);
        for (unsigned i = 0; i < count; ++i) {
            u8 size;
            if (!read(&size, 1)) return 1;
            data[i].resize(size);
            if (!read(data[i].data(), size)) return 1;
            nodes[i] = {data[i].data(), size, i+1 < count ? &nodes[i+1] : nullptr};
        }
        auto* head = count ? nodes.data() : nullptr;
        if (!kind) {
            std::vector<void*> slots(2*count+1, &lines);
            if (!rd_copy_parameter_slots(head, slots.data(), slots.size())) return 1;
            for (unsigned i = 0; i < count; ++i) {
                if (slots[2*i+1] != &lines || slots[2*i] == nodes[i].data) return 1;
                dump_bytes(slots[2*i], nodes[i].bytes);
            }
            if (slots.back()) return 1;
            rd_free_parameter_slots(slots.data());
            if (count && rd_copy_parameter_slots(head, slots.data(), 2*count)) return 1;
            continue;
        }
        RdPrimitive d{};
        if (!rd_primitive_default(&d, kind-1)) return 1;
        if (kind == 1) {
            static_cast<RdMeshParameters*>(d.parameters)->opaque32 = head;
        } else if (kind == 2) {
            if (!read(d.parameters, 56)) return 1;
            static_cast<RdPrimitiveTwo*>(d.parameters)->links56 = head;
        } else if (kind == 3) {
            if (!read(d.parameters, 32)) return 1;
            static_cast<RdPrimitiveThree*>(d.parameters)->links = head;
        } else {
            auto& q = *static_cast<RdPrimitiveFour*>(d.parameters);
            if (!read(q.words, 36) || !read(&q.flag36, 1) || !read(&q.opaque37, 4)) return 1;
            q.opaque41 = head;
        }
        if (rd_line_op(&lines, &d, 0) != 8) return 1;
        if (head) {
            nodes.back().next = head;
            if (rd_line_op(&lines, &d, 8)) return 1;
            nodes.back().next = nullptr;
        }
        rd_primitive_free_owned(&d);
        for (auto& bytes : data) std::fill(bytes.begin(), bytes.end(), 0xdd);
        auto* record = reinterpret_cast<RdPrimitive*>(lines.records[8]);
        for (int pass = 0; pass < 2; ++pass) {
            auto* original = record->parameters;
            RdPrimitive copy{};
            if (!rd_line_copy(&lines, &copy, 8) || copy.parameters == record->parameters ||
                copy.parameters != copy.owned_parameters) return 1;
            std::cout.put(copy.parameters == original);
            std::cout.put(record->parameters != original);
            const RdParameterNode* node;
            if (kind == 1) {
                node = static_cast<RdMeshParameters*>(copy.parameters)->opaque32;
            } else if (kind == 2) {
                dump_bytes(copy.parameters, 56);
                node = static_cast<RdPrimitiveTwo*>(copy.parameters)->links56;
            } else if (kind == 3) {
                dump_bytes(copy.parameters, 32);
                node = static_cast<RdPrimitiveThree*>(copy.parameters)->links;
            } else {
                auto& q = *static_cast<RdPrimitiveFour*>(copy.parameters);
                dump_bytes(q.words, 36);
                dump_bytes(&q.flag36, 1);
                dump_bytes(&q.opaque37, 4);
                node = q.opaque41;
            }
            for (unsigned i = 0; i < count; ++i) {
                if (!node || node->data != copy.chain.slots[2*i] || node->bytes != nodes[i].bytes) return 1;
                dump_bytes(node->data, node->bytes);
                node = node->next;
            }
            if (node || (count && copy.chain.slots[2*count])) return 1;
            rd_primitive_free_owned(&copy);
        }
        rd_line_op(&lines, nullptr, 8);
    }
    rd_line_destroy(&lines);
    return 0;
}

static int dump_instances() {
    RdInstanceRegistry registry{};
    rd_instances_init(&registry);
    auto& table = registry.table;
    void* list = nullptr;
    rd::i32 count = 0;
    const rd::u32 rotation[] = {0, 0, 0};
    const double position[] = {0, 0, 0};
    if (!rd_instances_transform(&registry, nullptr, 0, nullptr, 0, nullptr, nullptr, &list, &count) ||
        list || count) return 1;
    if (!rd_instances_transform(&registry, nullptr, 0, nullptr, 0, position, rotation, &list, &count) ||
        !list || count || *static_cast<rd::u32*>(list)) return 1;
    std::free(list);
    rd::i32 request[4];
    while (std::cin.read(reinterpret_cast<char*>(request), sizeof(request))) {
        const auto [op, id, query, scan] = request;
        RdInstance descriptor{};
        rd::i32 result = 0;
        if (op == 1) {
            if (!std::cin.read(reinterpret_cast<char*>(&descriptor), 44)) return 1;
            result = rd_instance_op(&registry, &descriptor, id);
        } else if (op == 2) {
            result = rd_instance_op(&registry, nullptr, id);
        } else if (op == 3) {
            table.high_water = id;
            if (!rd_instance_clear(&registry, scan)) return 1;
        }
        rd_instance_copy(&registry, &descriptor, query);
        const rd::i32 state[] = {result, int(table.cursor), int(table.high_water), table.capacity,
                                 rd_next_secondary(scan, &table)};
        dump_bytes(state, sizeof(state));
        dump_bytes(&descriptor, 44);
    }
    // Exercise safe growth when the scan reaches the end. Windows drops
    // the replacement pointer, so only Linux executes the subsequent write.
    table.high_water = table.capacity;
    const auto end = table.capacity;
    if (!rd_instance_clear(&registry, 1) || table.capacity != end + 1000) return 1;
    RdInstance extra{{1, 2, 3}, {4, 5, 6}, 7, 8}, check{};
    if (rd_instance_op(&registry, &extra, end) != end) return 1;
    rd_instance_copy(&registry, &check, end);
    if (std::memcmp(&extra, &check, 44)) return 1;
    rd_instances_destroy(&registry);
    return 0;
}

static int dump_queue() {
    RdTriangle packets[64]{}, ordered[64]{};
    rd::u32 links[64]{};
    RdDrawQueue queue{};
    queue.packets = packets;
    queue.next = links;
    queue.capacity = 64;
    std::vector<rd::u8> pages(131072);
    for (size_t i = 0; i < pages.size(); ++i)
        pages[i] = static_cast<rd::u8>(17*i + 31*(i>>8) + 43*(i>>16));
    std::array<rd::u8, 4096> frame{};
    rd::gfx::Renderer2D renderer{};
    renderer.configure(frame.data(), 64, 64, 64, 8);
    rd::u32 count;
    while (std::cin.read(reinterpret_cast<char*>(&count), 4)) {
        rd_queue_reset(&queue);
        for (rd::u32 i = 0; i < count; ++i) {
            RdScreenPoint points[3];
            float uv[6];
            rd::u32 id;
            if (!std::cin.read(reinterpret_cast<char*>(points), sizeof(points)) ||
                !std::cin.read(reinterpret_cast<char*>(uv), sizeof(uv)) ||
                !std::cin.read(reinterpret_cast<char*>(&id), 4)) return 1;
            const RdTexture texture{64, 48, 0x54, 0x76, pages.data() + 65536*(id & 1)};
            if (!rd_queue_face(&queue, points, uv, id ? &texture : nullptr)) return 1;
        }
        rd_queue_flush(&queue, ordered);
        dump_bytes(&queue.count, 4);
        for (rd::u32 i = 0; i < queue.count; ++i) {
            const rd::u32 page = ordered[i].page == pages.data() ? 0x90800000 : 0x90810000;
            dump_bytes(ordered[i].point, 36);
            dump_bytes(&page, 4);
            dump_bytes(ordered[i].uv, 24);
        }
        frame.fill(9);
        const RdDrawBatch batch{ordered, queue.count};
        const RdDrawGroup group{1, &batch, 1};
        if (queue.count && !renderer.draw_list({&group, 1})) return 1;
        dump_bytes(frame.data(), frame.size());
    }
    return 0;
}

static int dump_projection() {
    rd::SineTable sine;
    sine.init();
    dump_bytes(sine.table.data(), sizeof(sine.table));
    rd::u32 a[6];
    while (std::cin.read(reinterpret_cast<char*>(a), sizeof(a))) {
        const rd::i32 samples[]{sine.sine_fixed(a[0]), sine.cosine_fixed(a[0])};
        dump_bytes(samples, sizeof(samples));
        RdRotation r{};
        rd_rotation(sine.table.data(), &r, a[0], a[1], a[2]);
        dump_bytes(&r, sizeof(r));
        rd_combined_rotation(sine.table.data(), &r, a[0], a[1], a[2], a[3], a[4], a[5]);
        dump_bytes(&r, sizeof(r));
        RdProjectionVector point{}, offset{}, result{};
        float xyz[12];
        RdPrimitiveTwo lens{};
        if (!std::cin.read(reinterpret_cast<char*>(&point), 24) ||
            !std::cin.read(reinterpret_cast<char*>(&offset), 24) ||
            !std::cin.read(reinterpret_cast<char*>(xyz), sizeof(xyz)) ||
            !std::cin.read(reinterpret_cast<char*>(&lens)+40, 16)) return 1;
        rd_project_point(&point, &r, &result, &offset);
        dump_bytes(&result, sizeof(result));
        RdMeshParameters mesh{};
        mesh.count0 = mesh.vertex_capacity = 4;
        mesh.storage4 = xyz;
        rd::u32 points[12]{};
        rd_project_vertices(&mesh, &lens, &r, points, 0, 0, 0);
        dump_bytes(points, sizeof(points));
    }
    return 0;
}

static int bitmap_frames() {
    int kind, pitch;
    while (std::cin >> kind >> pitch) {
        if (pitch <= 0 || pitch > 1024 || std::cin.get() != '\n') return 1;
        std::array<rd::u8, 5400> bytes{};
        rd::formats::HudBitmapFont font;
        if (!std::cin.read(reinterpret_cast<char*>(bytes.data()), bytes.size()) || !font.load(bytes)) return 1;
        std::vector<rd::u8> pixels(pitch * 96, 85);
        const RdBitmapHud hud{pixels.data(), pixels.size(), pitch, font.raw.data(), font.raw.size()};
        if (kind == 0) {
            int x, y, color, length;
            if (!(std::cin >> x >> y >> color >> length) || length < 0 || length > 512 ||
                std::cin.get() != '\n') return 1;
            std::string text(length, '\0');
            if (!std::cin.read(text.data(), length)) return 1;
            rd::formats::draw_hud_text(font, pixels, pitch, x, y, rd::u8(color), text);
        } else if (kind == 1) {
            RdDebugCoords c{};
            if (!(std::cin >> c.enabled >> c.x >> c.y >> c.z >> c.angle_x >> c.angle_y)) return 1;
            rd_debug_coords(&hud, &c);
        } else if (kind == 2) {
            RdTelemetry t{};
            if (!(std::cin >> t.show_fps >> t.fps >> t.recording >> t.confirm >> t.flags >> t.road
                  >> t.squashed >> t.type1 >> t.type2 >> t.old_ground_y >> t.ground_y >> t.speed)) return 1;
            rd_telemetry(&hud, &t);
        } else return 1;
        dump_bytes(pixels.data(), pixels.size());
    }
    return std::cin.eof() ? 0 : 1;
}

int main(int argc, char** argv) {
    if (argc == 2 && std::string_view(argv[1]) == "--bitmap") return bitmap_frames();
    if (argc == 2 && std::string_view(argv[1]) == "--queue") return dump_queue();
    if (argc == 2 && std::string_view(argv[1]) == "--projection") return dump_projection();
    if (argc == 2 && std::string_view(argv[1]) == "--instances") return dump_instances();
    if (argc == 2 && std::string_view(argv[1]) == "--parameter-copies") return dump_parameter_copies();
    if (argc == 3 && std::string_view(argv[1]) == "--registered-meshes") return dump_registered_meshes(argv[2]);
    if (argc == 2 && std::string_view(argv[1]) == "--primitives") return dump_primitives();
    if (argc == 2 && std::string_view(argv[1]) == "--meshes") return dump_meshes();
    if (argc == 2 && std::string_view(argv[1]) == "--cdp-stream") {
        const std::vector<rd::u8> bytes(std::istreambuf_iterator<char>{std::cin}, {});
        rd::formats::CdpDecoder dec;
        std::vector<rd::u8> pix(65536, 0xa5);
        const auto opened = dec.open(bytes);
        std::cout << opened << ' ' << dec.frame_count() << ' ' << dec.loop_flag() << ' '
                  << dec.width() << ' ' << dec.height() << '\n';
        if (opened) std::cout.write(reinterpret_cast<const char*>(dec.palette().data()), 768);
        for (int i = 0; i < 3; ++i) {
            const auto result = dec.decode_next_frame(pix);
            std::cout << result << ' ' << dec.current_frame() << ' ' << dec.cursor() << ' '
                      << dec.is_open() << '\n';
            std::cout.write(reinterpret_cast<const char*>(pix.data()), pix.size());
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--lightmap") {
        std::string op;
        while (std::cin >> op) {
            std::array<rd::u8, 65536> data;
            for (size_t i = 0; i < data.size(); ++i)
                data[i] = rd::u8(i * 73 + i / 251);
            auto* src = data.data() + 4096;
            auto* dst = data.data() + 16384;
            auto* table = data.data() + 32768;
            if (op == "quad") {
                rd::Vec3d base{1.25, -2.5, 10};
                std::array<float, 9> xyz;
                for (auto& x : xyz) std::cin >> x;
                const rd::i32 indices[] = {0, 0, 0, 0, 0, 2, 0, 1};
                const float uv[] = {0, 0, 0, 0, 0, 0, 0.25f, 0, 1, -0.5f, 0, 1};
                rd::LightmapQuadState result;
                rd::setup_triangle_lightmap_quad(base, {xyz, indices, uv}, 1, result);
                std::cout.write(reinterpret_cast<const char*>(result.triangle.data()), 60);
                std::cout.write(reinterpret_cast<const char*>(result.quad.data()), 80);
                continue;
            }
            if (op == "apply") {
                rd::LightSource light;
                rd::LightingParams params;
                rd::Vec3d pos;
                std::cin >> pos.x >> pos.y >> pos.z >> light.intensity >> light.color_r
                         >> light.color_g >> light.color_b >> params.intensity_scale;
                rd::apply_light(19, 9, dst, {}, {19, 0, 0}, {0, 9, 0}, {19, 9, 0},
                                {0, 0, 1}, pos, light, params);
            } else if (op == "modulate") {
                rd::TextureUvTri uv;
                int stride;
                std::cin >> uv.u0 >> uv.v0 >> uv.u1 >> uv.v1 >> uv.u2 >> uv.v2 >> stride;
                if (!std::cin || (stride != 40 && stride != -40)) return 1;
                rd::modulate_texture_lightmap(src, 32768, 65536, 9, 6, stride, dst, 13, 7, 47,
                                              uv, {8, 5, 11, table});
            } else {
                int w, h, from, to, offset;
                std::cin >> w >> h >> from >> to >> offset;
                if (!std::cin || w > 256 || h > 4 || from < -781 || from > 781 ||
                    to < -781 || to > 781 || offset < -12287 || offset > 16385) return 1;
                dst += offset;
                if (op == "clear") rd::clear_rgb(dst, w, h, to);
                else if (op == "expand") rd::expand_palette_to_rgb(src, w, h, from, dst, to, table);
                else if (op == "quantize") rd::quantize_rgb_to_palette(src, w, h, from, dst, to, table);
                else return 1;
            }
            std::cout.write(reinterpret_cast<const char*>(data.data()), data.size());
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--unit-random") {
        rd::RaceWorldState world;
        rd::u32 seed;
        while (std::cin >> seed) {
            world.ai_random = seed;
            auto crt_seed = seed;
            const auto value = rd::crt_random(crt_seed);
            bool warned = true;
            const auto unit = rd::random_unit_float(seed, &warned);
            if (warned || crt_seed != seed || world.random_unit() != unit || world.ai_random != seed) return 1;
            std::cout << value << ' ' << seed << ' ' << std::bit_cast<rd::u32>(unit) << '\n';
        }
        return std::cin.eof() ? 0 : 1;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--chunk-readers") {
        rd::u32 size = 0;
        while (std::cin.read(reinterpret_cast<char*>(&size), sizeof(size))) {
            std::vector<rd::u8> data(size);
            if (size && !std::cin.read(reinterpret_cast<char*>(data.data()), size)) return 1;
            rd::ChunkStream cs(data);
            rd::u32 ops = 0;
            if (!std::cin.read(reinterpret_cast<char*>(&ops), sizeof(ops))) return 1;
            for (rd::u32 i = 0; i < ops; ++i) {
                char op = 0;
                if (!std::cin.get(op)) return 1;
                rd::u32 val = 0;
                rd::u8 ok = 0;
                if (op == 'E') {
                    rd::u16 id = 0;
                    ok = cs.enter(id);
                    val = id;
                } else if (op == 'L') {
                    ok = cs.leave();
                } else if (op == 'R') {
                    ok = cs.has_remaining();
                    val = ok;
                } else if (op == 'B') {
                    rd::u8 b = 0;
                    ok = cs.read_u8(b);
                    val = b;
                } else if (op == 'W') {
                    rd::u16 w = 0;
                    ok = cs.read_u16(w);
                    val = w;
                } else if (op == 'D') {
                    ok = cs.read_u32(val);
                } else if (op == 'F') {
                    float f = 0;
                    ok = cs.read_f32(f);
                    std::memcpy(&val, &f, 4);
                } else return 1;
                const rd::u32 cur = cs.cursor();
                std::cout.put(char(ok));
                std::cout.write(reinterpret_cast<const char*>(&val), 4);
                std::cout.write(reinterpret_cast<const char*>(&cur), 4);
            }
        }
        return std::cin.eof() ? 0 : 1;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--audio-formats") {
        char op = 0;
        while (std::cin.get(op)) {
            if (op == 'R') {
                rd::u32 div = 0;
                if (!std::cin.read(reinterpret_cast<char*>(&div), 4)) return 1;
                const rd::u32 res = rd::formats::compute_reciprocal_32(div);
                std::cout.write(reinterpret_cast<const char*>(&res), 4);
            } else if (op == 'W' || op == 'P' || op == 'X' || op == '8') {
                rd::u32 size = 0;
                if (!std::cin.read(reinterpret_cast<char*>(&size), 4)) return 1;
                std::vector<rd::u8> raw(size);
                if (size && !std::cin.read(reinterpret_cast<char*>(raw.data()), size)) return 1;
                rd::formats::SoundSampleData sample{};
                bool ok = false;
                if (op == 'W') ok = rd::formats::decode_wav_sample(raw, sample);
                else if (op == 'P') ok = rd::formats::decode_pat_sample(raw, sample);
                else if (op == 'X') ok = rd::formats::decode_xi_sample(raw, sample);
                else ok = rd::formats::decode_rw8_sample(raw, sample);
                std::cout.put(char(ok ? 1 : 0));
                std::cout.write(reinterpret_cast<const char*>(&sample.length), 4);
                std::cout.write(reinterpret_cast<const char*>(&sample.loop_start), 4);
                std::cout.write(reinterpret_cast<const char*>(&sample.loop_length), 4);
                std::cout.write(reinterpret_cast<const char*>(&sample.bits_per_sample), 4);
                std::cout.write(reinterpret_cast<const char*>(&sample.sample_rate), 4);
                std::cout.write(reinterpret_cast<const char*>(&sample.chunk_reciprocal), 4);
                std::cout.write(reinterpret_cast<const char*>(&sample.envelope_shift), 4);
                std::cout.write(reinterpret_cast<const char*>(sample.envelope.data()), 64);
                const rd::u32 pcm_bytes = ok ? rd::u32(sample.pcm.size()) : 0;
                std::cout.write(reinterpret_cast<const char*>(&pcm_bytes), 4);
                if (pcm_bytes) std::cout.write(reinterpret_cast<const char*>(sample.pcm.data()), pcm_bytes);
            } else {
                return 1;
            }
        }
        return std::cin.eof() ? 0 : 1;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--lisa-version") {
        return Lisa_PrintVersion();
    }
    if (argc == 2 && std::string_view(argv[1]) == "--fatal-oom") {
        rd::fatal_out_of_memory(stderr);
    }
    if ((argc == 2 || argc == 3) && std::string_view(argv[1]) == "--cd-prompt") {
        // Output layout (line1, line2, loading, x, y1, y2, y_loading) for all 6 languages at 320x200 & 640x480.
        for (rd::i32 res : {0, 1}) {
            const rd::i32 w = res == 0 ? 320 : 640;
            const rd::i32 h = res == 0 ? 200 : 480;
            for (rd::i32 lang = 0; lang < 6; ++lang) {
                RdCdPromptLayout layout{};
                rd_cd_prompt_layout(lang, w, h, &layout);
                std::cout << lang << ' ' << w << ' ' << h << ' ' << layout.x << ' ' << layout.y1 << ' '
                          << layout.y2 << ' ' << layout.y_loading << '|' << layout.line1 << '|'
                          << layout.line2 << '|' << layout.loading << '\n';
            }
        }
        // Drive live Engine::tick() CD prompt transitions + Menu_DestroyPool + Audio_CloseCD.
        rd::headless::HeadlessInputSource input;
        rd::headless::HeadlessVideoOutput video;
        struct SpyCd final : rd::hal::ICdAudio {
            bool present = false, closed = false;
            bool media_present() const noexcept override { return present; }
            bool probe_media() override { return present; }
            rd::i32 track_count() const noexcept override { return present ? 2 : 0; }
            rd::i32 total_length_frames() const noexcept override { return present ? 350 : 0; }
            bool query_track(rd::i32 idx, rd::hal::CdTrackInfo& out) const noexcept override {
                if (!present || idx < 1 || idx > 2) return false;
                out = {idx, idx == 1, rd::hal::CdMsf::from_frames(idx == 1 ? 150 : 250), idx == 1 ? 150 : 250, 100};
                return true;
            }
            rd::i32 current_frame() const noexcept override { return present ? 150 : 0; }
            rd::i32 current_track() const noexcept override { return present ? 1 : 0; }
            bool is_playing() const noexcept override { return false; }
            bool set_audio_enabled(bool) override { return true; }
            bool seek_frame(rd::i32) override { return present; }
            bool play_range(rd::i32, rd::i32) override { return present; }
            bool resume() override { return false; }
            void mix_into(std::span<rd::i16>, rd::u32) override {}
            void stop() override {}
            bool close() override { closed = true; return true; }
        } cd;
        const std::filesystem::path data_root = argc == 3 ? std::filesystem::path(argv[2]) : std::filesystem::path("build/port-assets/data");
        rd::headless::PosixCaseInsensitiveVfs vfs(data_root);
        rd::EngineContext ctx;
        ctx.services.vfs = &vfs;
        ctx.services.video = &video;
        ctx.services.input = &input;
        ctx.services.cd_audio = &cd;
        rd::Engine engine(ctx);
        bool saw_prompt = false, saw_destroy_pool = false, saw_close_cd = false;
        engine.on_entry = [&](std::string_view name, rd::u32) {
            if (name == "Game_ProcessCDPrompt") saw_prompt = true;
            if (name == "Menu_DestroyPool") saw_destroy_pool = true;
            if (name == "Audio_CloseCD") saw_close_cd = true;
        };
        assert(engine.init());
        // Game_InitState() unconditionally sets main_state=1, state_flag=1.
        // Force the CD prompt state (main_state=2, state_flag=0) to exercise Game_ProcessCDPrompt.
        ctx.game.main_state = 2;
        ctx.game.state_flag = 0;
        // 1. Idle (no CD, no key)
        assert(engine.tick());
        std::cout << "STATE idle " << ctx.platform.native_stage << ' ' << ctx.game.main_state << ' '
                  << ctx.game.state_flag << ' ' << video.present_count() << '\n';
        // 2. Return pressed with no CD -> Game_InitState sets main_state=1, state_flag=1 -> LOADING draw (2 presents)
        input.push_key({0x1C, true});
        const auto p2 = video.present_count();
        assert(engine.tick());
        std::cout << "STATE ret_nocd " << ctx.platform.native_stage << ' ' << ctx.game.main_state << ' '
                  << ctx.game.state_flag << ' ' << (video.present_count() - p2) << '\n';
        // 3. Re-enter CD prompt with CD inserted, Return pressed -> LOADING + main_state=1, state_flag=1 (2 presents)
        ctx.game.main_state = 2;
        ctx.game.state_flag = 0;
        cd.present = true;
        const auto p3 = video.present_count();
        assert(engine.tick());
        std::cout << "STATE ret_cd " << ctx.platform.native_stage << ' ' << ctx.game.main_state << ' '
                  << ctx.game.state_flag << ' ' << (video.present_count() - p3) << '\n';
        input.push_key({0x1C, false});
        // 4. Advance once more -> enters menu, creates memory pool 0
        assert(engine.tick());
        assert(ctx.game.menu_state == 1 && ctx.memory_pools.pool_exists(0));
        void* p = ctx.memory_pools.alloc(0, 128);
        assert(p != nullptr && ctx.memory_pools.pool_bytes(0) == 128);
        // 5. Escape from CD prompt on fresh state -> native_stage=2, main_state=0, state_flag=0
        ctx.game.menu_state = 0;
        ctx.game.main_state = 2;
        ctx.game.state_flag = 1;
        input.push_key({0x01, true});
        const auto p5 = video.present_count();
        assert(!engine.tick());
        std::cout << "STATE escape " << ctx.platform.native_stage << ' ' << ctx.game.main_state << ' '
                  << ctx.game.state_flag << ' ' << (video.present_count() - p5) << ' ' << int(saw_prompt) << '\n';
        // 6. Shutdown destroys menu memory pool and closes CD
        engine.shutdown();
        assert(saw_destroy_pool && !ctx.memory_pools.pool_exists(0) && ctx.memory_pools.pool_bytes(0) == 0);
        assert(saw_close_cd && cd.closed);
        std::cout << "POOL_CD_OK\n";
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--text-next-line") {
        rd::u32 size = 0;
        while (std::cin.read(reinterpret_cast<char*>(&size), sizeof(size))) {
            std::string text(size, '\0');
            if (size && !std::cin.read(text.data(), size)) return 1;
            const std::size_t off = rd::formats::text_mesh_next_line(text, 0);
            const rd::u32 out_off = (off == std::string_view::npos) ? 0xffffffffu : rd::u32(off);
            std::cout.write(reinterpret_cast<const char*>(&out_off), 4);
        }
        return std::cin.eof() ? 0 : 1;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--text-mesh") {
        rd::u32 size = 0;
        while (std::cin.read(reinterpret_cast<char*>(&size), sizeof(size))) {
            std::string text(size, '\0');
            if (size && !std::cin.read(text.data(), size)) return 1;
            rd::formats::ImportedMesh mesh{};
            const rd::u8 ok = rd::formats::parse_text_mesh(text, 1000.0f, mesh);
            const rd::u32 vc = ok ? rd::u32(mesh.vertices.size()) : 0;
            const rd::u32 fc = ok ? rd::u32(mesh.faces.size()) : 0;
            std::cout.put(char(ok));
            std::cout.write(reinterpret_cast<const char*>(&vc), 4);
            std::cout.write(reinterpret_cast<const char*>(&fc), 4);
            for (const auto& v : mesh.vertices) {
                std::cout.write(reinterpret_cast<const char*>(&v.x), 4);
                std::cout.write(reinterpret_cast<const char*>(&v.y), 4);
                std::cout.write(reinterpret_cast<const char*>(&v.z), 4);
            }
            for (const auto& f : mesh.faces) {
                std::cout.write(reinterpret_cast<const char*>(&f.i0), 4);
                std::cout.write(reinterpret_cast<const char*>(&f.i1), 4);
                std::cout.write(reinterpret_cast<const char*>(&f.i2), 4);
            }
        }
        return std::cin.eof() ? 0 : 1;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--math") {
        dump_math();
        return std::cin.eof() ? 0 : 1;
    }
    if (argc == 3 && std::string_view(argv[1]) == "--dump-cdp") {
        dump_cdp_oracle(argv[2]);
        return 0;
    }
    test_foundation();
    test_math();
    test_synthetic_formats();
    test_retail_assets();
    std::cout << "All rd_phase4_tests passed.\n";
    return 0;
}
