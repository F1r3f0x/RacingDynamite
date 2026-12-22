#include <algorithm>
#include <stdexcept>
#include <array>
#include <bit>
#include <iostream>
#include <rd/core/gfx/image_resources.hpp>
#include <rd/core/gfx/resource_c.h>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <headless_backend.hpp>
#include <rd/core/context.hpp>
#include <rd/core/formats/palette_lut.hpp>
#include <rd/core/foundation/vfs_file.hpp>
#include <string>
#include <vector>

namespace {

using namespace rd;
using namespace rd::gfx;

class CaptureVideoOutput final : public hal::IVideoOutput {
public:
    bool set_mode(u32 width, u32 height) override {
        mode_w = width;
        mode_h = height;
        ++set_mode_count;
        return true;
    }

    void present(const hal::FrameView& frame) override {
        last_w = frame.width;
        last_h = frame.height;
        last_pitch = frame.pitch_bytes;
        pixels.assign(frame.pixels.begin(), frame.pixels.end());
        if (frame.palette != nullptr) {
            palette = *frame.palette;
        }
        ++present_count;
    }

    u32 mode_w = 0, mode_h = 0, last_w = 0, last_h = 0, last_pitch = 0;
    u64 set_mode_count = 0, present_count = 0;
    std::vector<u8> pixels;
    hal::Palette256 palette{};
};

std::filesystem::path find_assets_root() {
    const std::array<std::filesystem::path, 3> candidates = {
        "build/port-assets/data",
        "../build/port-assets/data",
        "../../build/port-assets/data",
    };
    for (const auto& p : candidates) {
        if (std::filesystem::is_directory(p)) {
            return p;
        }
    }
    return {};
}

std::array<u8, 768> palette_to_rgb768(const hal::Palette256& pal) {
    std::array<u8, 768> out{};
    for (std::size_t i = 0; i < 256; ++i) {
        out[i * 3 + 0] = pal[i].r;
        out[i * 3 + 1] = pal[i].g;
        out[i * 3 + 2] = pal[i].b;
    }
    return out;
}

void test_color_state(const std::filesystem::path& data_root) {
    ColorState color{};
    init_table_of_squares(color);
    assert(color.squares_initialized);
    for (i32 d = -299; d <= 299; ++d) {
        assert(color.square(d) == d * d);
    }

    // Transparency table: src==0 preserves dst; src!=0 replaces with src.
    std::vector<u8> trans(65536, 0);
    generate_transparency_table(trans.data());
    for (u32 dst = 0; dst < 256; ++dst) {
        assert(trans[dst] == static_cast<u8>(dst));
        for (u32 src = 1; src < 256; ++src) {
            assert(trans[dst + src * 256u] == static_cast<u8>(src));
        }
    }

    // Scanline steps including safe zero-divisor guard.
    assert(compute_scanline_steps(0, 0) == 0);
    const i32 steps = compute_scanline_steps(0, 65536);
    assert(steps > 0);

    // Load retail MENU.COL.
    headless::PosixCaseInsensitiveVfs vfs(data_root);
    FileService fs(&vfs);
    std::vector<u8> col_bytes;
    assert(fs.load_to_memory("BALTAZAR\\DATA\\MENU.COL", col_bytes));
    hal::Palette256 pal{};
    assert(formats::load_col_palette(col_bytes, pal));
    const auto rgb = palette_to_rgb768(pal);

    // Average/interpolate checks.
    const u8 c0[3] = {10, 20, 30};
    const u8 c1[3] = {50, 80, 110};
    assert(average_rgb(c0) == 20);
    i32 avg[3]{};
    average_rgb_pair(c0, c1, avg);
    assert(avg[0] == 30 && avg[1] == 50 && avg[2] == 70);
    i32 mid[3]{};
    interpolate_rgb(c0, c1, mid, 128);
    assert(mid[0] == 30 && mid[1] == 50 && mid[2] == 70);

    // Classify bands & nearest lookup parity.
    classify_palette_bands(color, rgb.data());
    for (i32 idx : {0, 1, 17, 64, 128, 200, 255}) {
        const i32 target[3] = {rgb[idx * 3 + 0], rgb[idx * 3 + 1], rgb[idx * 3 + 2]};
        const i32 exact = find_nearest_color(color, target, rgb.data());
        const i32 banded = find_nearest_color_banded(color, target, rgb.data());
        assert(exact >= 0 && exact < 256);
        assert(banded >= 0 && banded < 256);
        // Both must match target with zero distance (possibly tying on duplicate RGB).
        const auto dist = [&](i32 k) -> i32 {
            const i32 dr = target[0] - rgb[k * 3 + 0];
            const i32 dg = target[1] - rgb[k * 3 + 1];
            const i32 db = target[2] - rgb[k * 3 + 2];
            return dr * dr + dg * dg + db * db;
        };
        assert(dist(exact) == 0);
        assert(dist(banded) == 0);
    }

    // All-white palette test forces full-row spill across all 4 bands (no UB/OOB!).
    std::array<u8, 768> all_white{};
    all_white.fill(255);
    classify_palette_bands(color, all_white.data());
    std::array<u8, 4> white_table{1, 1, 1, 1};
    build_shading_table_banded(color, all_white.data(), 2, all_white.data(), 2, white_table.data(),
                               all_white.data());
    for (auto index : white_table) assert(index == 0);
    const auto original_tail = color.palette_bands_flat[255];
    ColorState second{};
    second.palette_bands_flat[255] = 99;
    classify_palette_bands(second, rgb.data());
    assert(second.palette_bands_flat[255] == 99);
    assert(color.palette_bands_flat[255] == original_tail);
    const i32 white_target[3] = {255, 255, 255};
    assert(find_nearest_color_banded(color, white_target, all_white.data()) == 0);

    // Blend tables (alpha = 0, 128, 256).
    std::vector<u8> blend(65536, 0);
    build_blend_table(color, rgb.data(), blend.data(), 0);
    build_blend_table(color, rgb.data(), blend.data(), 128);
    build_blend_table(color, rgb.data(), blend.data(), 256);
    for (u32 dst = 0; dst < 256; ++dst) {
        const i32 target[3] = {rgb[dst * 3 + 0], rgb[dst * 3 + 1], rgb[dst * 3 + 2]};
        const i32 got = blend[dst * 256u + dst];
        const i32 dr = target[0] - rgb[got * 3 + 0];
        const i32 dg = target[1] - rgb[got * 3 + 1];
        const i32 db = target[2] - rgb[got * 3 + 2];
        assert(dr * dr + dg * dg + db * db == 0);
    }

    // Exact & banded shading tables (small 16x16 slice for fast ASan runtime).
    // Banded search accepts any in-band color with distance <= 2048, falling back to exact otherwise.
    std::vector<u8> shade_exact(256, 0);
    std::vector<u8> shade_banded(256, 0);
    build_shading_table_exact(color, rgb.data(), 16, rgb.data(), 16, shade_exact.data(), rgb.data());
    build_shading_table_banded(color, rgb.data(), 16, rgb.data(), 16, shade_banded.data(), rgb.data());
    for (i32 col = 0; col < 16; ++col) {
        for (i32 row = 0; row < 16; ++row) {
            const std::size_t idx = static_cast<std::size_t>(col * 16 + row);
            if (shade_exact[idx] != shade_banded[idx]) {
                i32 target[3]{};
                average_rgb_pair(rgb.data() + col * 3, rgb.data() + row * 3, target);
                const u8 b = shade_banded[idx];
                const i32 dr = target[0] - rgb[b * 3 + 0];
                const i32 dg = target[1] - rgb[b * 3 + 1];
                const i32 db = target[2] - rgb[b * 3 + 2];
                assert(dr * dr + dg * dg + db * db <= 2048);
            }
        }
    }

    // Step & blend palette.
    std::array<u8, 768> cur{};
    std::array<u8, 768> dst{};
    step_palette(cur.data(), rgb.data(), dst.data(), 10);
    for (std::size_t i = 0; i < 768; ++i) {
        assert(dst[i] <= rgb[i]);
        assert(dst[i] <= 10);
    }
    blend_palette(cur.data(), rgb.data(), dst.data(), 256);
    assert(dst == rgb);
    blend_palette(cur.data(), rgb.data(), dst.data(), 128);
    for (std::size_t i = 0; i < 768; ++i) {
        assert(dst[i] == static_cast<u8>(rgb[i] / 2));
    }

    // VGA register tables present.
    assert(kVgaRegisterTables.tables[0].writes[0].port == 0x3c2u);
    std::puts("[PASS] ColorState & table builders");
}

void test_surface_system(const std::filesystem::path& data_root) {
    EngineContext ctx{};
    CaptureVideoOutput video{};
    ctx.services.video = &video;

    ctx.surfaces.surface_width = 320;
    ctx.surfaces.surface_height = 200;
    ctx.surfaces.surface_bit_depth = 8;
    ctx.surfaces.backbuffer_count = 1;

    assert(ctx.surfaces.configure(0, 0, 0, 0) == 2);
    assert(ctx.surfaces.configure_surface(0, 0, 0, 0, 0) == 2);
    assert(ctx.surfaces.reserved() == 2);
    assert(ctx.surfaces.open(ctx.primary_surface, &video) == 1);
    assert(video.mode_w == 320 && video.mode_h == 200 && video.set_mode_count == 1);
    assert(ctx.surfaces.primary.active == 1);
    assert(ctx.surfaces.type1[0].active == 1);
    assert(ctx.surfaces.restore() == 1);

    // Lock modes 1/2/3 & unlock.
    auto& back = ctx.surfaces.type1[0];
    assert(ctx.surfaces.lock(back, 1) == 1);
    assert(back.read_pixels != nullptr && back.write_pixels == nullptr);
    assert(ctx.surfaces.lock(back, 1) == 1);
    assert(ctx.surfaces.lock(back, 2) == 1);
    assert(back.read_pixels != nullptr && back.write_pixels != nullptr);
    assert(ctx.surfaces.lock(back, 3) == 1);
    assert(back.read_pixels == nullptr && back.write_pixels != nullptr);
    assert(ctx.surfaces.unlock(back) == 1);
    assert(back.locked == 0);

    // Clear, copy_pixels (with negative-origin clipping), and overlapping blit.
    assert(ctx.surfaces.lock(back, 2) == 1);
    std::memset(back.write_pixels, 0x55, back.storage.size());
    assert(ctx.surfaces.clear(back) == 1);
    assert(back.locked == 1 && back.lock_mode == 2); // old_mode restored
    assert(back.storage[0] == 0 && back.storage.back() == 0);
    assert(ctx.surfaces.unlock(back) == 1);

    std::vector<u8> patch(16 * 16, 42);
    assert(ctx.surfaces.copy_pixels(patch.data(), 16, 0, 0, 16, 16, back, -4, -4) == 1);
    assert(back.storage[0] == 42);
    assert(back.storage[11 * 320 + 11] == 42);
    assert(back.storage[12 * 320 + 11] == 0);

    // Sub-word spans must not touch the alignment bytes on either side.
    assert(ctx.surfaces.copy_pixels(patch.data(), 16, 0, 0, 1, 1, back, 17, 0) == 1);
    assert(!back.storage[16] && back.storage[17] == 42 && !back.storage[18]);
    assert(ctx.surfaces.copy_pixels(patch.data(), 16, 0, 0, 160, 0, back, 0, 0) == 1);

    // Overlapping self-blit downward/rightward.
    assert(ctx.surfaces.blit(back, 0, 0, 12, 12, back, 4, 4) == 1);
    assert(back.storage[15 * 320 + 15] == 42);

    // Load retail palette and present.
    headless::PosixCaseInsensitiveVfs vfs(data_root);
    FileService fs(&vfs);
    std::vector<u8> col_bytes;
    assert(fs.load_to_memory("BALTAZAR\\DATA\\MENU.COL", col_bytes));
    hal::Palette256 pal{};
    assert(formats::load_col_palette(col_bytes, pal));
    const auto rgb = palette_to_rgb768(pal);
    assert(ctx.surfaces.set_palette(ctx.primary_surface, rgb.data()) == 1);

    assert(ctx.surfaces.present(ctx.primary_surface, &video, back) == 1);
    assert(video.present_count == 1);
    assert(video.last_w == 320 && video.last_h == 200);
    assert(video.pixels.size() == 320u * 200u);
    assert(video.pixels[15 * 320 + 15] == 42);
    assert(video.palette[100].r == pal[100].r && video.palette[100].g == pal[100].g && video.palette[100].b == pal[100].b);

    // Only a flip-capable type-1 surface may reach the video backend.
    assert(ctx.surfaces.present(ctx.primary_surface, &video, ctx.surfaces.primary) == 0);
    back.flip_capable = false;
    assert(ctx.surfaces.present(ctx.primary_surface, &video, back) == 0);
    back.flip_capable = true;
    assert(video.present_count == 1);

    // Rebuild to 640x480 and shutdown.
    ctx.surfaces.surface_width = 640;
    ctx.surfaces.surface_height = 480;
    assert(ctx.surfaces.rebuild(ctx.primary_surface, &video) == 1);
    assert(video.mode_w == 640 && video.mode_h == 480);
    assert(ctx.surfaces.type1[0].width == 640 && ctx.surfaces.type1[0].height == 480);
    assert(ctx.surfaces.shutdown() == 1);
    assert(ctx.surfaces.primary.active == 0 && ctx.surfaces.type1[0].active == 0);
    std::puts("[PASS] SurfaceSystem pure-RAM lifecycle & presentation");
}

void test_sprite_atlas(const std::filesystem::path& data_root) {
    SpriteAtlas atlas{};
    atlas.init();
    assert(atlas.free_handle_count() == kSpriteHandleCount);

    // LIFO allocation order + multi-page packing (6 sprites of 200x100 => 3 pages).
    std::vector<u8> buf(200 * 100);
    std::vector<SpriteHandleId> ids;
    for (int i = 0; i < 6; ++i) {
        std::memset(buf.data(), static_cast<u8>(i + 1), buf.size());
        SpriteDesc desc{"test", 200, 100, 0, buf.data(), 200, 10 << 8, 20 << 8};
        const SpriteHandleId h = atlas.handle_op(&desc, 0);
        assert(h == static_cast<SpriteHandleId>(kSpriteHandleCount - static_cast<std::size_t>(i)));
        ids.push_back(h);
        const auto* rec = atlas.get_handle(h);
        assert(rec != nullptr && rec->image_id > 0);
        const auto img = atlas.get_image(rec->image_id);
        assert(img.atlas_page != nullptr);
        const std::size_t off = (static_cast<std::size_t>(img.atlas_v) << 8) + img.atlas_u;
        assert(img.atlas_page[off] == static_cast<u8>(i + 1));
    }
    assert(atlas.page_count() == 3);

    // Update existing handle in place.
    std::vector<u8> upd(32 * 16, 77);
    SpriteDesc upd_desc{"upd", 32, 16, 0, upd.data(), 32, 0, 0};
    assert(atlas.handle_op(&upd_desc, ids[0]) == ids[0]);
    const auto upd_img = atlas.get_image(atlas.get_handle(ids[0])->image_id);
    assert(upd_img.width == 32 && upd_img.height == 16);

    // Release all handles -> zero pages and zero buckets left behind.
    for (SpriteHandleId h : ids) {
        assert(atlas.handle_op(nullptr, h) == 0);
    }
    assert(atlas.page_count() == 0);
    assert(atlas.non_empty_bucket_count() == 0);
    assert(atlas.free_handle_count() == kSpriteHandleCount);

    // Hash & NamePairTable grow/remove/shrink.
    assert(hash_resource_name("") == 0u);
    assert(hash_resource_name("ROAD.TGA") != 0u);
    NamePairTable table{};
    table.init();
    for (i32 i = 1; i <= 40; ++i) {
        const std::string name = "TEX_" + std::to_string(i);
        table.insert(hash_resource_name(name), i);
    }
    // Windows increments the count again on each rehash. See replay_resource_names.py.
    assert(table.capacity() == 256u && table.count() == 105u);
    for (i32 i = 1; i <= 40; ++i) {
        const std::string name = "TEX_" + std::to_string(i);
        assert(table.find(hash_resource_name(name)) == i);
    }
    for (i32 i = 1; i <= 40; ++i) {
        const std::string name = "TEX_" + std::to_string(i);
        table.remove(hash_resource_name(name), i);
    }
    assert(table.count() == 65u && table.capacity() == 256u);
    for (i32 i = 1; i <= 40; ++i)
        assert(table.find_name("TEX_" + std::to_string(i)) == 0);

    // RGB24 -> RGB565.
    const u8 rgb24[6] = {255, 0, 0, 0, 255, 0};
    u8 rgb565[4]{};
    convert_rgb24_to_565(rgb24, 2, 1, 6, rgb565, 4);
    u16 p0 = 0, p1 = 0;
    std::memcpy(&p0, rgb565, 2);
    std::memcpy(&p1, rgb565 + 2, 2);
    assert(p0 == 0xF800u);
    assert(p1 == 0x07E0u);

    // Resource color cube (32,768 bytes) from retail SYS.COL.
    headless::PosixCaseInsensitiveVfs vfs(data_root);
    FileService fs(&vfs);
    std::vector<u8> col_bytes;
    assert(fs.load_to_memory("SYS.COL", col_bytes));
    hal::Palette256 pal{};
    assert(formats::load_col_palette(col_bytes, pal));
    const auto rgb768 = palette_to_rgb768(pal);
    std::vector<u8> cube(32768, 0);
    build_resource_color_cube(rgb768.data(), cube.data());
    assert(cube.size() == 32768);
    // Check black (0,0,0) maps to minimum-luminance palette entry.
    const u8 blk = cube[0];
    const i32 blk_dist = rgb768[blk * 3] * rgb768[blk * 3] +
                         rgb768[blk * 3 + 1] * rgb768[blk * 3 + 1] +
                         rgb768[blk * 3 + 2] * rgb768[blk * 3 + 2];
    for (int idx = 0; idx < 256; ++idx) {
        const i32 d = rgb768[idx * 3] * rgb768[idx * 3] +
                      rgb768[idx * 3 + 1] * rgb768[idx * 3 + 1] +
                      rgb768[idx * 3 + 2] * rgb768[idx * 3 + 2];
        assert(blk_dist <= d);
    }

    atlas.shutdown();
    std::puts("[PASS] SpriteAtlas packing, LIFO handles, hash table & color cube");
}

void test_renderer_2d() {
    constexpr i32 kW = 320;
    constexpr i32 kH = 200;
    std::vector<u8> fb(kW * kH, 7);
    std::vector<u8> trans(65536, 0);
    generate_transparency_table(trans.data());

    SpriteAtlas atlas{};
    atlas.init();
    Renderer2D renderer{};
    assert(renderer.configure(fb.data(), kW, kW, kH, 8) == 1);
    renderer.set_render_lookup(trans.data());
    assert(renderer.set_view_distance(1234) == 1 && renderer.view_distance() == 1234);

    SpriteState st{};
    assert(renderer.get_state(st) == 1);
    assert(st.width == kW && st.height == kH && st.clip_right == kW && st.clip_bottom == kH);

    // Untransformed sprites across widths 1, 3, 5, 6, 16, 64 with transparent index 0.
    for (i32 w : {1, 3, 5, 6, 16, 64}) {
        std::memset(fb.data(), 7, fb.size());
        std::vector<u8> sp(static_cast<std::size_t>(w) * 4u, 0);
        for (i32 r = 0; r < 4; ++r) {
            for (i32 x = 0; x < w; ++x) {
                sp[static_cast<std::size_t>(r * w + x)] = ((x & 1) == 0) ? 0u : 55u;
            }
        }
        SpriteDesc desc{"sp", w, 4, 0, sp.data(), w, 0, 0};
        const SpriteHandleId h = atlas.handle_op(&desc, 0);
        renderer.draw_sprite(atlas, h, Point2i{10 << 8, 20 << 8}, nullptr);
        for (i32 r = 0; r < 4; ++r) {
            for (i32 x = 0; x < w; ++x) {
                const u8 expected = ((x & 1) == 0) ? 7u : 55u;
                assert(fb[static_cast<std::size_t>((20 + r) * kW + (10 + x))] == expected);
            }
        }
        // Clip across all 4 edges.
        renderer.draw_sprite(atlas, h, Point2i{-2 << 8, 20 << 8}, nullptr);
        renderer.draw_sprite(atlas, h, Point2i{10 << 8, -2 << 8}, nullptr);
        renderer.draw_sprite(atlas, h, Point2i{(kW - 1) << 8, 20 << 8}, nullptr);
        renderer.draw_sprite(atlas, h, Point2i{10 << 8, (kH - 1) << 8}, nullptr);
        atlas.handle_op(nullptr, h);
    }

    // Transformed sprites (inside & straddling clip bounds).
    std::vector<u8> box(24 * 24, 99);
    SpriteDesc box_desc{"box", 24, 24, 0, box.data(), 24, 12 << 8, 12 << 8};
    const SpriteHandleId hbox = atlas.handle_op(&box_desc, 0);
    for (f32 scale : {0.5f, 1.0f, 1.5f}) {
        for (f32 angle : {0.0f, 0.5f, 1.5707963f}) {
            std::memset(fb.data(), 0, fb.size());
            const SpriteTransform xform{scale, angle};
            renderer.draw_sprite(atlas, hbox, Point2i{160 << 8, 100 << 8}, &xform);
            int nonzero = 0;
            for (u8 px : fb) {
                if (px != 0) ++nonzero;
            }
            assert(nonzero > 0);
        }
    }
    // Straddling clip edges (clipped triangle path).
    std::memset(fb.data(), 0, fb.size());
    const SpriteTransform xform{1.25f, 0.4f};
    renderer.draw_sprite(atlas, hbox, Point2i{2 << 8, 2 << 8}, &xform);
    renderer.draw_sprite(atlas, hbox, Point2i{(kW - 2) << 8, (kH - 2) << 8}, &xform);
    int clipped_nonzero = 0;
    for (u8 px : fb) {
        if (px != 0) ++clipped_nonzero;
    }
    assert(clipped_nonzero > 0);
    atlas.handle_op(nullptr, hbox);

    // Opaque Workspace A triangle (unclipped & clipped).
    std::vector<u8> tex_page(65536, 123);
    std::memset(fb.data(), 0, fb.size());
    TexturedTrianglePacket tri{};
    tri.x0 = 40 << 8;  tri.y0 = 30 << 8;
    tri.x1 = 120 << 8; tri.y1 = 50 << 8;
    tri.x2 = 70 << 8;  tri.y2 = 110 << 8;
    tri.u0 = 0;        tri.v0 = 0;
    tri.u1 = 64 << 8;  tri.v1 = 0;
    tri.u2 = 0;        tri.v2 = 64 << 8;
    tri.texture_page = tex_page.data();
    renderer.rasterize_opaque_triangle(tri);
    int tri_px = 0;
    for (u8 px : fb) {
        if (px == 123) ++tri_px;
    }
    assert(tri_px > 500);

    std::memset(fb.data(), 0, fb.size());
    tri.x0 = -20 << 8; tri.y0 = -10 << 8;
    tri.x1 = 60 << 8;  tri.y1 = 20 << 8;
    tri.x2 = 20 << 8;  tri.y2 = 80 << 8;
    renderer.rasterize_opaque_clipped_triangle(tri);
    int ctri_px = 0;
    for (u8 px : fb) {
        if (px == 123) ++ctri_px;
    }
    assert(ctri_px > 100);

    atlas.shutdown();
    std::puts("[PASS] Renderer2D sprites & textured/clipped triangles");
}

void test_font_system(const std::filesystem::path& data_root) {
    const std::array<const char*, 19> lft_files = {
        "BALTAZAR\\DATA\\BLUEDARK.LFT",
        "BALTAZAR\\DATA\\BLUEGREY.LFT",
        "BALTAZAR\\DATA\\BLUELITE.LFT",
        "BALTAZAR\\DATA\\RED_DARK.LFT",
        "BALTAZAR\\DATA\\RED_GREY.LFT",
        "BALTAZAR\\DATA\\RED_LITE.LFT",
        "FONTS\\MINI.LFT",
        "FONTS\\POS.LFT",
        "FONTS\\POS_H.LFT",
        "FONTS\\POS_S.LFT",
        "FONTS\\RESULT.LFT",
        "FONTS\\SMALL.LFT",
        "FONTS\\SPEED.LFT",
        "FONTS\\SPEED_H.LFT",
        "FONTS\\SPEED_S.LFT",
        "FONTS\\YELLOW.LFT",
        "FONTS\\YELLOW_H.LFT",
        "FONTS\\YELLOW_S.LFT",
        "SMALL.LFT",
    };

    headless::PosixCaseInsensitiveVfs vfs(data_root);
    EngineContext ctx{};
    CaptureVideoOutput video{};
    ctx.services.video = &video;
    ctx.surfaces.surface_width = 320;
    ctx.surfaces.surface_height = 200;
    ctx.surfaces.backbuffer_count = 1;
    assert(ctx.surfaces.open(ctx.primary_surface, &video) == 1);
    ctx.sprites.init();
    assert(ctx.fonts.init() == 1);
    assert(ctx.fonts.init() == 1010); // already initialized

    // Load all 19 retail .LFT fonts concurrently (19 <= kMaxFonts=30).
    std::array<i32, 19> loaded{};
    for (std::size_t i = 0; i < lft_files.size(); ++i) {
        const i32 slot = ctx.fonts.load(vfs, ctx.sprites, lft_files[i]);
        assert(slot >= 0);
        assert(ctx.fonts.file_error_line == 0);
        loaded[i] = slot;
    }

    // Measure & render left/center/right aligned text with transparency LUT.
    std::vector<u8> trans(65536, 0);
    generate_transparency_table(trans.data());
    auto& back = ctx.surfaces.type1[0];
    assert(ctx.surfaces.clear(back) == 1);
    assert(ctx.surfaces.lock(back, 2) == 1);
    assert(ctx.renderer_2d.configure(back.write_pixels, back.pitch_bytes, 320, 200, 8) == 1);
    ctx.renderer_2d.set_render_lookup(trans.data());

    const i32 menu_font = loaded[0]; // BLUEDARK.LFT
    ctx.fonts.fonts[static_cast<std::size_t>(menu_font)].is_proportional = 1;
    const i32 w_prop = ctx.fonts.get_text_width("LOADING", menu_font);
    assert(w_prop > 0);
    ctx.fonts.fonts[static_cast<std::size_t>(menu_font)].is_proportional = 0;
    const i32 w_fixed = ctx.fonts.get_text_width("LOADING", menu_font);
    assert(w_fixed > 0);

    // High-bit signed-char safety check (0x99 -> negative signed index, no OOB).
    const std::string high_bit = "A\x99" "B";
    assert(ctx.fonts.get_text_width(high_bit, menu_font) == ctx.fonts.get_text_width("AB", menu_font));

    // Absent space proportional scaling check (height=20 => 6 pixels with extended precision).
    const i32 mini_font = loaded[6];
    auto& mini = ctx.fonts.fonts[static_cast<std::size_t>(mini_font)];
    mini.is_proportional = 1;
    mini.glyph_present[0] = 0; // force space absent
    mini.height = 20;
    const i32 sp_w = ctx.fonts.get_text_width(" ", mini_font);
    assert(sp_w == 6);

    // Render left, center, right alignment and verify nonzero pixels.
    for (i32 align = 0; align <= 2; ++align) {
        ctx.fonts.fonts[static_cast<std::size_t>(menu_font)].alignment = align;
        assert(ctx.fonts.draw_text(ctx.sprites, ctx.renderer_2d, "IGNITION", menu_font, 160, 40 + align * 30) == 1);
    }
    assert(ctx.surfaces.unlock(back) == 1);
    assert(ctx.surfaces.present(ctx.primary_surface, &video, back) == 1);
    int font_px = 0;
    for (u8 px : video.pixels) {
        if (px != 0) ++font_px;
    }
    assert(font_px > 50);

    // Error paths: invalid slot draws return 1040 without mutating file_error_line.
    ctx.fonts.file_error_line = 0;
    assert(ctx.fonts.draw_text(ctx.sprites, ctx.renderer_2d, "X", 29, 0, 0) == 1040);
    assert(ctx.fonts.file_error_line == 0);
    assert(ctx.fonts.draw_text(ctx.sprites, ctx.renderer_2d, "X", 99, 0, 0) == 1040);

    // Shutdown releases all 19 fonts & atlas allocations cleanly.
    assert(ctx.fonts.shutdown(ctx.sprites) == 1);
    assert(ctx.fonts.shutdown(ctx.sprites) == 1020);
    assert(ctx.sprites.page_count() == 0);
    assert(ctx.sprites.non_empty_bucket_count() == 0);
    assert(ctx.sprites.free_handle_count() == kSpriteHandleCount);
    assert(ctx.fonts.parse(ctx.sprites, {}) == -1);
    assert(ctx.fonts.file_error_line == 1050);
    std::array<u8, 2124> short_file{'L', 'F', 'T', 0, 100, 0};
    short_file[10] = 8;
    std::memset(short_file.data()+12, 255, 224*4);
    std::memset(short_file.data()+12, 0, 4);
    short_file[1676] = 8;
    assert(ctx.fonts.parse(ctx.sprites, short_file) == 0);
    assert(ctx.fonts.unload(ctx.sprites, 0) == 1);
    assert(ctx.fonts.load(vfs, ctx.sprites, lft_files[0]) == 0);
    assert(ctx.fonts.load(vfs, ctx.sprites, lft_files[1]) == 1);
    assert(ctx.fonts.unload(ctx.sprites, 0) == 1);
    const auto free_before = ctx.sprites.free_handle_count();
    assert(ctx.fonts.unload(ctx.sprites, 0) == 1);
    assert(ctx.sprites.free_handle_count() == free_before);
    assert(ctx.fonts.shutdown(ctx.sprites) == 1);
    assert(ctx.sprites.free_handle_count() == kSpriteHandleCount);
    ctx.sprites.shutdown();
    ctx.surfaces.shutdown();
    std::puts("[PASS] FontSystem (all 19 retail .LFT files, width, alignment & rendering)");
}

// Emit the actual adapter outputs in the order consumed by replay_color.py.
int dump_color() {
    ColorState state{};
    std::array<u8, 768> palette{}, target{}, buffer{};
    if (std::fread(palette.data(), 1, 768, stdin) != 768 ||
        std::fread(target.data(), 1, 768, stdin) != 768) return 1;
    auto send = [](const auto& a) { std::fwrite(a.data(), 1, sizeof(a), stdout); };
    std::array<u8, 65536> table{};
    init_table_of_squares(state);
    std::fwrite(state.table_of_squares_storage.data() + 1, sizeof(i32), 599, stdout);
    ColorState other{};
    for (const auto* colors : {palette.data(), target.data()}) {
        classify_palette_bands(state, colors);
        std::fwrite(state.palette_bands_flat.data(), sizeof(i32), 1024, stdout);
        send(state.chromaticity_green);
        send(state.chromaticity_red);
        // A second context overwrites the shared tables before each search batch.
        classify_palette_bands(other, colors == palette.data() ? target.data() : palette.data());
        for (int i = 0; i < 256; ++i) {
            const auto* a = colors + i * 3;
            const auto* b = colors + (255 - i) * 3;
            send(std::array<i32, 1>{average_rgb(a)});
            std::array<i32, 3> result{};
            average_rgb_pair(a, b, result.data());
            send(result);
            for (int alpha : {-1, 0, 1, 127, 128, 255, 256, 301}) {
                interpolate_rgb(a, b, result.data(), alpha);
                send(result);
            }
            result = {i, (i * 37) & 255, (i * 163) & 255};
            send(std::array<i32, 2>{find_nearest_color(state, result.data(), colors),
                                    find_nearest_color_banded(state, result.data(), colors)});
        }
    }
    generate_transparency_table(table.data());
    send(table);
    build_blend_table(state, palette.data(), table.data(), 128);
    send(table);
    std::array<u8, 16 * 19> shade{};
    build_shading_table_exact(state, palette.data(), 16, target.data(), 19, shade.data(), palette.data());
    send(shade);
    build_shading_table_banded(state, palette.data(), 16, target.data(), 19, shade.data(), palette.data());
    send(shade);
    for (int factor = -1; factor <= 257; ++factor) {
        step_palette(palette.data(), target.data(), buffer.data(), factor);
        send(buffer);
        blend_palette(palette.data(), target.data(), buffer.data(), factor);
        send(buffer);
    }
    for (int divisor : {256, 8192, 32768, 65536, 65537})
        send(std::array<i32, 1>{compute_scanline_steps(320, divisor)});
    return std::ferror(stdout) ? 1 : 0;
}

} // namespace

static int dump_named() {
    RdNamedRegistry registry{};
    if (!rd_named_init(&registry)) return 1;
    auto write = [](const void* p, size_t n) { std::cout.write(static_cast<const char*>(p), n); };
    int requested, present, serial, query;
    std::string name;
    while (std::cin >> requested >> present >> serial >> query >> name) {
        RdNamedDescriptor input{};
        if (!rd_named_copy(&registry, &input, 0)) return 1;
        std::string borrowed = name;
        uint32_t packet[] = {12, 1, uint32_t(serial), 8, 1234, 0};
        input.prefix.name = borrowed.c_str();
        if (serial % 3 == 1) {
            packet[0] = 5;
            packet[1] = 42;
            packet[2] = 0;
        }
        input.prefix.parameters = serial % 3 == 2 ? nullptr : packet;
        input.prefix.opaque4 = serial;
        input.prefix.flag = serial & 255;
        input.opaque_tail[31] = (serial + 1) & 255;
        const auto id = rd_named_op(&registry, present ? &input : nullptr, requested, input.prefix.parameters ? sizeof(packet) : 0);
        rd_named_free(&input);
        borrowed[0] = '!';
        packet[2] = 0;
        packet[0] = 0;
        const auto found = rd_pairs_named(name.data(), name.size(), &registry.names);
        const auto slot = query < 0 ? id : query;
        const auto next = rd_next_named(slot, &registry.table);
        write(&id, 4);
        write(&found, 4);
        write(&next, 4);
        write(&registry.table.cursor, 4);
        write(&registry.table.capacity, 4);
        write(registry.names.opaque_prefix, 8);
        RdNamedDescriptor out{};
        if (!rd_named_copy(&registry, &out, slot)) return 1;
        const auto* src = rd_named_get(&registry, slot);
        if (!src) src = &registry.fallback;
        if (src->prefix.name == out.prefix.name || (src->prefix.parameters && src->prefix.parameters == out.prefix.parameters) ||
            out.prefix.name != out.owned_name || out.prefix.parameters != out.owned_parameters) return 1;
        write(out.prefix.name, std::strlen(out.prefix.name) + 1);
        write(&out.prefix.opaque4, 29);
        write(out.opaque_tail, 32);
        if (const auto* data = out.prefix.parameters)
            write(data, data[0] == 5 ? 9 : data[1] == 1 ? 24 : 16);
        rd_named_free(&out);
    }
    // Incomplete chains must fail before the live record is replaced.
    RdNamedDescriptor bad = registry.fallback;
    uint32_t invalid[] = {12, 1, 2};
    bad.prefix.parameters = invalid;
    if (rd_named_op(&registry, &bad, 1, sizeof(invalid))) return 1;
    invalid[0] = 31;
    if (rd_named_op(&registry, &bad, 1, sizeof(invalid))) return 1;
    rd_named_destroy(&registry);
    return 0;
}

static int dump_tables() {
    RdResourceTable table{1, 0, 0, nullptr};
    rd::gfx::SpriteAtlas atlas;
    const rd::u8 pixel = 42;
    rd::gfx::SpriteDesc desc{"slot", 1, 1, 0, &pixel, 1};
    int present, requested, current;
    while (std::cin >> present >> requested >> current) {
        const auto old_capacity = table.capacity;
        const auto id = rd_image_slot(&table, present, requested);
        if (old_capacity != table.capacity) {
            if (table.capacity != old_capacity + 1000) return 1;
            for (int i = old_capacity; i < table.capacity; ++i)
                if (table.records[i]) return 1;
        }
        // A nonzero address with an empty low word must survive growth on LP64.
        if (id) table.records[id] = present ? (uintptr_t(1) << (sizeof(uintptr_t)*8-1)) + id-1 : 0;
        const auto result = atlas.image_op(present ? &desc : nullptr, requested);
        if (result != (present ? id : 0) || atlas.next_image_id() != int(table.cursor)) return 1;
        if (id && (atlas.get_image(id).width == 1) != bool(present)) return 1;
        std::cout << result << ' ' << table.cursor << ' ' << table.capacity;
        for (auto next : {rd_next_secondary, rd_next_line, rd_next_named, rd_next_image, rd_next_occupied})
            std::cout << ' ' << next(current, &table);
        std::cout << '\n';
    }
    std::free(table.records);
    return 0;
}

static int dump_pairs() {
    RdNamePairs table{};
    std::string op, hex;
    int id;
    while (std::cin >> op >> hex >> id) {
        std::string name;
        if (hex != "-")
            for (size_t i = 0; i < hex.size(); i += 2)
                name.push_back(char(std::stoul(hex.substr(i, 2), nullptr, 16)));
        const auto key = rd::gfx::hash_resource_name(name);
        if (op == "init") {
            std::free(table.storage);
            if (!rd_pairs_init(&table)) return 1;
        } else if (!table.storage) return 1;
        else if (op == "add") rd_pairs_insert(key, id, &table);
        else if (op == "remove") rd_pairs_remove(key, id, &table);
        else if (op == "shrink" && table.limit > 15) rd_pairs_shrink(&table);
        else if (op != "find") return 1;
        uint32_t index = ~0u;
        const auto result = rd_pairs_find(key, &table, &index);
        if (rd_pairs_named(name.data(), name.size(), &table) != result) return 1;
        const uint32_t fields[] = {key, uint32_t(result), table.opaque_prefix[0], table.opaque_prefix[1],
                                   table.limit, index};
        std::cout.write(reinterpret_cast<const char*>(fields), sizeof(fields));
        std::cout.write(reinterpret_cast<const char*>(table.storage), table.opaque_prefix[0] * 8);
    }
    std::free(table.storage);
    return 0;
}

static int dump_resources(const char* root) {
    rd::headless::PosixCaseInsensitiveVfs files(root);
    rd::gfx::ImageResources resources;
    auto write = [](const void* p, size_t bytes) {
        std::cout.write(static_cast<const char*>(p), bytes);
    };
    std::string type, name;
    while (std::cin >> type >> name) {
        const auto hash = rd::gfx::hash_resource_name(name);
        write(&hash, 4);
        const bool tga = type == "tga";
        using Format = rd::gfx::ImageResources::Format;
        const auto id = resources.load(files, "ART\\", name.c_str(), tga ? Format::tga : Format::legacy);
        write(&id, 4);
        if (!id) continue;
        const auto words = resources.packet(id);
        if (words.size() != 4 || resources.find(name) != id) return 1;
        const auto image = resources.image(words[2]);
        if (image.name != name) return 1;
        write(words.data(), 16);
        write(&image.width, 4);
        write(&image.height, 4);
        auto* pixels = image.atlas_page
            ? image.atlas_page + 256 * image.atlas_v + image.atlas_u
            : image.standalone_pixels.data();
        for (int y = 0; y < image.height; ++y)
            write(pixels + y * image.stride, image.width);
    }
    for (auto ids : {resources.named_ids(), resources.image_ids()}) {
        const auto count = rd::u32(ids.size());
        write(&count, 4);
        if (count) write(ids.data(), ids.size_bytes());
    }
    return 0;
}

static int dump_system_assets() {
    std::vector<u8> lookup(65536), picture(106318);
    RdSystemSprite sprites[5];
    rd_system_art(lookup.data(), picture.data(), sprites);
    std::cout.write(reinterpret_cast<const char*>(lookup.data()), lookup.size());
    for (const auto& s : sprites)
        std::cout << s.width << ' ' << s.height << ' ' << (s.pixels - picture.data()) << ' '
                  << s.stride << ' ' << s.field_18 << ' ' << s.field_1c << '\n';
    struct Input { int fail, start, next; } input{};
    while (std::cin >> input.fail >> input.start) {
        input.next = 0;
        FontSystem fonts{};
        auto result = rd_system_fonts(fonts.fonts.data(), fonts.system_fonts.data(),
            [](void* data, RdSystemFile kind, const char* path) -> i32 {
                auto& in = *static_cast<Input*>(data);
                const int n = in.next++;
                std::cout << path << ' ';
                if (kind != RD_SYSTEM_FONT) return n != in.fail;
                return n == in.fail ? -1 : (in.start + (n - 3) * 7) % 30;
            }, &input);
        std::cout << result;
        for (auto id : fonts.system_fonts) std::cout << ' ' << id;
        for (auto& slot : fonts.fonts) std::cout << ' ' << slot.is_proportional << ' ' << slot.extra_spacing;
        std::cout << '\n';
    }
    return 0;
}

static int dump_fonts() {
    struct Capture {
        const u8* data = nullptr;
        u32 serial = 0;
    } capture;
    FontSystem fonts{};
    RdFontRuntime rt{fonts.fonts.data(), &fonts.initialized, &fonts.file_error_line, &capture,
        [](void* context, i32 w, i32 h, i32 stride, const u8* pixels) {
            auto& c = *static_cast<Capture*>(context);
            if (!pixels) std::abort();
            const u32 event[] = {++c.serial, u32(w), u32(h), u32(stride), u32(pixels-c.data)};
            std::fwrite(event, sizeof(event), 1, stdout);
            return c.serial;
        },
        [](void*, u32 id) { std::fwrite(&id, 4, 1, stdout); }};
    u32 op, arg;
    while (std::fread(&op, 4, 1, stdin)) {
        if (!std::fread(&arg, 4, 1, stdin)) return 1;
        int result;
        switch (op) {
        case 0x456180: result = rd_font_init(&rt); break;
        case 0x456210: result = rd_font_shutdown(&rt); break;
        case 0x456470:
            if (arg >= kMaxFonts) return 1;
            result = rd_font_unload(&rt, arg);
            break;
        case 0x456420: {
            std::vector<u8> data(arg);
            if (arg && !std::fread(data.data(), arg, 1, stdin)) return 1;
            capture.data = arg ? data.data() : nullptr;
            result = rd_font_load(&rt, capture.data, arg);
            break;
        }
        default: return 1;
        }
        const i32 state[] = {result, fonts.initialized, fonts.file_error_line};
        std::fwrite(state, sizeof(state), 1, stdout);
        std::fwrite(fonts.fonts.data(), sizeof(FontSlot), kMaxFonts, stdout);
    }
    return 0;
}

static int dump_text() {
    FontSystem fonts{};
    std::array<i32, 5> args{};
    while (std::fread(args.data(), sizeof(args), 1, stdin)) {
        auto [id, x, y, length, live] = args;
        if (id < 0 || id > 1 || length < 0 || length > 1024) return 1;
        if (std::fread(fonts.fonts.data(), sizeof(FontSlot), 2, stdin) != 2) return 1;
        std::vector<char> text(length);
        if (length && !std::fread(text.data(), length, 1, stdin)) return 1;
        fonts.file_error_line = 123;
        i32 width = rd_font_width(fonts.fonts.data(), id, text.data(), text.size(), &fonts.file_error_line);
        struct Capture {
            FontSlot& slot;
            std::vector<char>& text;
            bool live;
            std::vector<u32> events;
        } capture{fonts.fonts[id], text, live != 0, {}};
        i32 result = rd_font_draw(fonts.fonts.data(), id, text.data(), text.size(), x, y, &capture,
            [](void* data, u32 handle, i32 gx, i32 gy) {
                auto& c = *static_cast<Capture*>(data);
                if (c.live && c.events.empty() && c.text.size() >= 4) {
                    c.slot.widths[65-32] = 12;
                    c.slot.extra_spacing = 5;
                    std::memcpy(c.text.data()+1, "AA", 3);
                }
                c.events.insert(c.events.end(), {handle, u32(gx), u32(gy)});
            });
        const auto& events = capture.events;
        const i32 state[] = {width, fonts.file_error_line, result, i32(events.size()/3)};
        std::fwrite(state, sizeof(state), 1, stdout);
        if (!events.empty()) std::fwrite(events.data(), 4, events.size(), stdout);
    }
    return 0;
}

static int dump_resource_colors() {
    RdResourceSquares squares{};
    rd_resource_squares(&squares);
    if (squares.center != squares.span + 299) return 1;
    std::fwrite(squares.span, sizeof(squares.span), 1, stdout);
    squares.center[-299] = 47;
    rd_resource_squares(&squares);
    std::fwrite(squares.span, sizeof(squares.span), 1, stdout);
    std::array<u8, 768> palette{};
    std::array<u8, 32770> cube{};
    for (int i = 0; i < 3; ++i) {
        if (std::fread(palette.data(), palette.size(), 1, stdin) != 1) return 1;
        cube.fill(0xa5);
        build_resource_color_cube(palette.data(), cube.data() + 1);
        std::fwrite(cube.data(), cube.size(), 1, stdout);
        for (int j = 0; j < 256; ++j) {
            const i32 target[] = {j, 255 - j, j ^ 0x55};
            std::putchar(rd_resource_nearest(&squares, target, palette.data()));
        }
    }
    std::vector<u8> pixels(256 * 771 + 2);
    if (std::fread(pixels.data(), pixels.size(), 1, stdin) != 1) return 1;
    for (int width : {256, 17, 0, -1})
        for (int src : {771, -771, 0})
            for (int dst : {515, -515, 0}) {
                std::vector<u8> out(256 * 515 + 2, 0xa5);
                convert_rgb24_to_565(pixels.data() + 1 + (src < 0 ? 255 * 771 : 0), width, 256, src,
                                     out.data() + 1 + (dst < 0 ? 255 * 515 : 0), dst);
                std::fwrite(out.data(), out.size(), 1, stdout);
            }
    return std::ferror(stdout) != 0;
}

static int dump_draw_list() {
    Renderer2D renderer{};
    std::array<u8, 4096> frame{};
    std::array<u8, 65536> page{};
    for (size_t i = 0; i < page.size(); ++i) page[i] = static_cast<u8>(i*17 + (i>>8)*31);
    renderer.configure(frame.data(), 64, 64, 64, 8);
    u32 count;
    while (std::cin.read(reinterpret_cast<char*>(&count), 4)) {
        if (count > 8) return 1;
        std::array<RdTriangle, 8> triangles{};
        for (u32 i = 0; i < count; ++i) {
            auto& triangle = triangles[i];
            if (!std::cin.read(reinterpret_cast<char*>(triangle.point), 36) ||
                !std::cin.read(reinterpret_cast<char*>(triangle.uv), 24)) return 1;
            triangle.page = page.data();
        }
        frame.fill(9);
        const size_t split = count/2;
        const RdDrawBatch batches[]{{triangles.data(), split}, {nullptr, 0},
                                    {triangles.data()+split, count-split}};
        const RdDrawGroup groups[]{{9, batches, 2}, {8, batches+2, 1}};
        if (renderer.draw_list(groups) != 1) return 1;
        std::cout.write(reinterpret_cast<const char*>(frame.data()), frame.size());
    }
    return 0;
}

static int dump_surface_modes() {
    SurfaceSystem banks;
    banks.dispatch = {};
    auto word = [](u32 n) { std::cout.write(reinterpret_cast<const char*>(&n), sizeof(n)); };
    word(banks.install());
    const auto& d = banks.dispatch;
    for (bool ok : {d.configure == &SurfaceSystem::configure, d.open == &SurfaceSystem::open,
                    d.rebuild == &SurfaceSystem::rebuild, d.shutdown == &SurfaceSystem::release_banks,
                    d.configure_surface == &SurfaceSystem::configure_surface, d.blit == &SurfaceSystem::blit,
                    d.copy_pixels == &SurfaceSystem::copy_pixels, d.clear == &SurfaceSystem::clear,
                    d.present == &SurfaceSystem::present, d.reserved == &SurfaceSystem::reserved,
                    d.lock == &SurfaceSystem::lock, d.unlock == &SurfaceSystem::unlock,
                    d.set_palette == &SurfaceSystem::set_palette, d.restore == &SurfaceSystem::restore}) word(ok);
    std::array<GfxSurfaceBuffer*, 26> slots{&banks.primary};
    for (size_t i = 0; i < 5; ++i) slots[i + 1] = &banks.type1[i];
    for (size_t i = 0; i < 20; ++i) slots[i + 6] = &banks.type2[i];
    struct ModeVideo : hal::IVideoOutput {
        u32 calls = 0;
        int reject = 0;
        bool set_mode(u32 w, u32 h) override {
            if (w != 640 || h != 480) throw std::runtime_error("unexpected display size");
            ++calls;
            return !reject;
        }
        void present(const hal::FrameView&) override { throw std::runtime_error("unexpected frame"); }
    };
    int action, mode, count, reject;
    while (std::cin >> action >> mode >> count >> reject) {
        ModeVideo video;
        SurfaceState frame;
        video.reject = reject;
        banks.fullscreen = mode;
        banks.backbuffer_count = count;
        banks.palette_created = true;
        banks.palette.fill({1, 2, 3});
        for (size_t i = 0; i < slots.size(); ++i) {
            slots[i]->allocate_ram(3, 2, 8, i == 0 ? 0 : i < 6 ? 1 : 2);
            if (action == 2 && !(count & (1 << i))) slots[i]->storage.clear();
        }
        if (action == 2) {
            word((banks.*d.shutdown)());
            word(banks.palette_created);
            for (auto* s : slots) {
                word(s->active);
                word(!s->storage.empty());
            }
            continue;
        }
        word((banks.*(action ? d.rebuild : d.open))(frame, &video));
        word(video.calls);
        word(banks.palette_created);
        for (auto* s : slots) {
            for (u32 v : {u32(s->active), s->restore_marker, s->locked, u32(s->lock_mode),
                          u32(s->read_pixels != nullptr), u32(s->write_pixels != nullptr),
                          u32(s->pitch_bytes), s->width, s->height, s->bit_depth, s->storage_kind,
                          u32(!s->storage.empty())}) word(v);
        }
        std::cout.write(reinterpret_cast<const char*>(banks.palette.data()), 768);
    }
    return 0;
}

static int dump_surface_banks() {
    SurfaceSystem banks;
    std::array<GfxSurfaceBuffer*, 26> slots{&banks.primary};
    for (size_t i = 0; i < 5; ++i) slots[i + 1] = &banks.type1[i];
    for (size_t i = 0; i < 20; ++i) slots[i + 6] = &banks.type2[i];
    auto word = [](u32 n) { std::cout.write(reinterpret_cast<const char*>(&n), sizeof(n)); };
    for (auto* s : slots) {
        s->allocate_ram(17, 11, 8, 99);
        banks.lock(*s, 2);
        s->lost = true;
    }
    word(banks.init_records());
    for (auto* s : slots) {
        for (u32 v : {u32(s->active), s->restore_marker, s->locked, u32(s->lock_mode),
                      u32(s->read_pixels != nullptr), u32(s->write_pixels != nullptr),
                      u32(s->pitch_bytes), s->width, s->height, s->bit_depth, s->storage_kind,
                      u32(!s->storage.empty() || s->lost || s->flip_capable)}) word(v);
    }
    u32 active, lost, seed, kind, flip, palette, src, dst, same;
    int x, y, w, h, dx, dy;
    while (std::cin >> active >> lost >> seed >> kind >> flip >> palette >> src >> dst >> same
                    >> x >> y >> w >> h >> dx >> dy) {
        for (size_t i = 0; i < slots.size(); ++i) {
            slots[i]->active = (active >> i) & 1;
            slots[i]->lost = (lost >> i) & 1;
            slots[i]->restore_marker = 0;
        }
        word(banks.restore());
        word(banks.restore());
        for (auto* s : slots) word(s->restore_marker);
        SurfaceState frame;
        CaptureVideoOutput video;
        std::array<u8, 768> rgb{};
        for (size_t i = 0; i < rgb.size(); ++i) rgb[i] = u8(seed + 37 * i);
        banks.palette_created = palette;
        banks.palette = {};
        word(banks.set_palette(frame, rgb.data()));
        std::cout.write(reinterpret_cast<const char*>(frame.palette.data()), 768);
        banks.primary.allocate_ram(17, 11, 8, 0);
        auto& back = banks.type1[0];
        auto& image = same ? back : banks.type2[0];
        image.allocate_ram(17, 11, 8, 2);
        image.active = src;
        back.allocate_ram(17, 11, 8, kind);
        back.active = dst;
        back.flip_capable = flip;
        for (size_t i = 0; i < image.storage.size(); ++i) image.storage[i] = u8(seed + 13 * i);
        word(banks.blit(image, x, y, w, h, back, dx, dy));
        std::cout.write(reinterpret_cast<const char*>(back.storage.data()), back.storage.size());
        word(banks.present(frame, &video, back));
        word(video.present_count);
        if (video.present_count) {
            if (video.pixels != back.storage || banks.primary.storage != back.storage ||
                std::memcmp(video.palette.data(), frame.palette.data(), 768)) return 1;
        }
    }
    return 0;
}

static int dump_surfaces() {
    SurfaceSystem banks;
    auto& back = banks.type1[0];
    alignas(4) std::array<u8, 336 * 10> input{};
    for (size_t i = 0; i < input.size(); ++i) input[i] = u8(19 * i + (i >> 8));
    int active, prior, op, pitch, stride, sx, dx, width;
    while (std::cin >> active >> prior >> op >> pitch >> stride >> sx >> dx >> width) {
        back.allocate_ram(pitch, 9, 8, 1);
        std::ranges::fill(back.storage, 0xd3);
        if (prior) banks.lock(back, prior);
        back.active = active;
        int result;
        if (op == 5) result = banks.unlock(back);
        else if (op == 6) result = banks.copy_pixels(input.data(), stride, sx, 1, width, 6, back, dx, 2);
        else if (op == 7) result = banks.clear(back);
        else result = banks.lock(back, op);
        const u32 state[] = {u32(banks.configure(1, 2, 3, 4)), u32(banks.configure_surface(5, 6, 7, 8, 9)),
            u32(banks.reserved()), u32(result), u32(back.active), back.restore_marker, back.locked,
            u32(back.lock_mode), back.read_pixels == back.storage.data(), back.write_pixels == back.storage.data(),
            u32(back.pitch_bytes)};
        std::cout.write(reinterpret_cast<const char*>(state), sizeof(state));
        std::cout.write(reinterpret_cast<const char*>(back.storage.data()), back.storage.size());
    }
    return 0;
}

static int dump_viewports() {
    RdSpriteTarget target{};
    RdSpriteState in{}, out{};
    u8 pixel;
    int restore, present;
    while (std::cin >> restore >> present >> in.width >> in.height >> in.stride >> in.option
                    >> in.clip_left >> in.clip_top >> in.clip_right >> in.clip_bottom) {
        in.pixels = present ? &pixel : nullptr;
        in.format = 99;
        int result = restore ? rd_set_state(&target, &in) :
            rd_configure(&target, in.pixels, in.stride, in.width, in.height, in.option);
        std::cout << result << ' ';
        if (!restore) std::cout << rd_set_clip(&target, in.clip_left, in.clip_top, in.clip_right, in.clip_bottom) << ' ';
        std::cout << rd_get_state(&target, &out) << ' ';
        for (auto v : {out.width, out.height, i32(out.option), out.clip_left, out.clip_top, out.clip_right,
                       out.clip_bottom, out.stride, out.format, int(out.pixels == &pixel),
                       target.clip_top_fixed, target.clip_bottom_integer, target.clip_top_integer,
                       target.clip_right_integer, target.clip_left_integer, target.clip_bottom_fixed,
                       target.row_stride, target.clip_left_fixed, target.clip_right_fixed,
                       target.left_fixed, target.top_fixed, target.right_fixed, target.bottom_fixed,
                       target.height, int(target.framebuffer == &pixel)})
            std::cout << u32(v) << ' ';
        std::cout << rd_option_dispatch(in.option) << ' ' << rd_reserved_dispatch(in.option) << ' '
                  << rd_reserved_forward(in.option) << ' ' << rd_close_dispatch() << '\n';
    }
    return 0;
}

static int dump_sprites() {
    alignas(65536) static u8 page[65536];
    static u8 lookup[65536];
    for (int i = 0; i < 65536; ++i) {
        page[i] = u8(13 * i + 37 * (i >> 8));
        lookup[i] = u8((i >> 8) * 7 + 3 * i);
    }
    RdSpriteStore store{};
    RdSpriteWords image{};
    uintptr_t records[] = {0, reinterpret_cast<uintptr_t>(&image)};
    store.table = {2, 0, 2, records};
    RdSpriteTarget target{};
    RdSpriteHandle handle{1, 0, 0};
    RdSpritePoint pos{};
    Renderer2D renderer;
    std::array<u8, 71 * 43> pixels{};
    int w, h, u, v, clip, transformed;
    u32 scale, angle;
    while (std::cin >> w >> h >> u >> v >> handle.origin_x >> handle.origin_y
                    >> pos.x >> pos.y >> clip >> transformed >> scale >> angle) {
        for (size_t i = 0; i < pixels.size(); ++i) pixels[i] = u8(i * 47 + 3);
        rd_configure(&target, pixels.data(), 71, 64, 43, 8);
        renderer.configure(pixels.data(), 71, 64, 43, 8);
        if (clip) {
            rd_set_clip(&target, 7, 3, 57, 39);
            renderer.set_clip(7, 3, 57, 39);
        }
        image.words[1] = w;
        image.words[2] = h;
        image.words[4] = reinterpret_cast<uintptr_t>(page + 256*v + u);
        image.words[5] = 256;
        const RdSpriteTransform effect{std::bit_cast<float>(scale), std::bit_cast<float>(angle)};
        RdSpriteDraw draw{&store, &target, lookup, [](void* ctx, const RdSpriteTriangle* tri) {
            if (tri->texture != page || tri->lookup != lookup) throw std::runtime_error("sprite pointers");
            const u32 fields[] = {u32(tri->x0), u32(tri->y0), u32(tri->x1), u32(tri->y1), u32(tri->x2),
                u32(tri->y2), tri->texture_u0, tri->texture_v0, tri->texture_u1, tri->texture_v1,
                tri->texture_u2, tri->texture_v2};
            std::cout.write(reinterpret_cast<const char*>(fields), sizeof(fields));
            static_cast<Renderer2D*>(ctx)->rasterize_textured_triangle({
                tri->x0, tri->y0, tri->x1, tri->y1, tri->x2, tri->y2, tri->texture_u0, tri->texture_v0,
                tri->texture_u1, tri->texture_v1, tri->texture_u2, tri->texture_v2, tri->texture, tri->lookup});
        }, &renderer, 0};
        if (rd_draw_dispatch(&draw, &handle, &pos, transformed ? &effect : nullptr) != 1 || draw.standalone) return 1;
        std::cout.write(reinterpret_cast<const char*>(pixels.data()), pixels.size());
    }
    return 0;
}

static int dump_descriptors() {
    RdSpriteStore store{};
    rd_sprites_init(&store);
    int width, height, pitch, seed, requested;
    while (std::cin >> width >> height >> pitch >> seed >> requested) {
        std::string name = "sprite_" + std::to_string(seed);
        std::vector<u8> pixels(pitch * height);
        for (size_t i = 0; i < pixels.size(); ++i) pixels[i] = u8(i * 39 + seed);
        RdSpriteWords input{{seed % 3 ? reinterpret_cast<uintptr_t>(name.data()) : 0,
                             u32(width), u32(height), u32(seed), reinterpret_cast<uintptr_t>(pixels.data()), u32(pitch)}};
        for (int i = 6; i < 16; ++i) input.words[i] = 0xf0000000u + 16 * seed + i;
        const int id = rd_image_dispatch(&store, &input, 0);
        std::cout << id;
        if (!id) return 1;
        name.front() = 'X';
        std::fill(pixels.begin(), pixels.end(), 0);
        const auto* record = reinterpret_cast<const RdSpriteWords*>(store.table.records[id]);
        auto emit = [&](const RdSpriteWords& data, bool owned) {
            const auto& w = data.words;
            std::cout << ' ' << (w[0] ? reinterpret_cast<const char*>(w[0]) : "-");
            for (int i = 1; i < 16; ++i) {
                if (i == 4) std::cout << ' ' << (owned ? !!w[i] : w[i] & 65535);
                else if (owned && (i == 6 || i == 7))
                    std::cout << ' ' << (w[i] == w[i == 6 ? 0 : 4]);
                else std::cout << ' ' << w[i];
            }
            u32 checksum = 0;
            for (uintptr_t y = 0; y < w[2]; ++y)
                for (uintptr_t x = 0; x < w[1]; ++x)
                    checksum = checksum * 31 + reinterpret_cast<const u8*>(w[4])[y*w[5]+x];
            std::cout << ' ' << checksum;
        };
        emit(*record, false);
        RdSpriteWords borrowed, owned;
        std::cout << ' ' << rd_sprite_copy(&store, &borrowed, requested);
        emit(borrowed, false);
        std::cout << ' ' << rd_copy_dispatch(&store, &borrowed, requested);
        emit(borrowed, false);
        std::cout << ' ' << rd_create_dispatch(&store, &owned, requested);
        if (requested == id && (borrowed.words[4] != record->words[4] ||
            borrowed.words[0] != record->words[0] || owned.words[4] == borrowed.words[4] ||
            (owned.words[0] && owned.words[0] == borrowed.words[0]))) return 2;
        // Source storage must be disposable before the owned copy is read.
        std::cout << ' ' << rd_image_dispatch(&store, nullptr, id);
        emit(owned, true);
        owned.words[0] = input.words[0];
        owned.words[4] = input.words[4];
        std::cout << ' ' << rd_free_dispatch(&owned) << '\n';
    }
    rd_sprites_destroy(&store);
    return 0;
}

static int dump_handles() {
    SpriteAtlas atlas;
    atlas.init();
    int id, width, height, x, y, seed;
    std::array<u8, 256 * 256> pixels{};
    while (std::cin >> id >> width >> height >> x >> y >> seed) {
        std::fill_n(pixels.begin(), width * height, u8(seed));
        SpriteDesc desc{"discard", width, height, u32(seed), pixels.data(), width, x, y};
        auto out = atlas.handle_op(width ? &desc : nullptr, id);
        std::cout << out << ' ' << atlas.free_handle_count() << ' ' << atlas.next_image_id()
                  << ' ' << atlas.page_count();
        if (auto* record = atlas.get_handle(out ? out : id)) {
            std::cout << ' ' << record->image_id << ' ' << record->origin_x << ' ' << record->origin_y;
            if (record->image_id) {
                const auto img = atlas.get_image(record->image_id);
                if (!img.name.empty() || img.stride != 256 || !img.atlas_page) return 1;
                const int offset = img.atlas_v * 256 + img.atlas_u;
                std::cout << ' ' << img.width << ' ' << img.height << ' ' << img.flags << ' '
                          << offset << ' ' << int(img.atlas_page[offset]);
            }
        }
        std::cout << '\n';
    }
    return 0;
}

static int dump_packing() {
    RdPacking packing{};
    RdPackingNode occupied{};
    RdPackingBucket bucket{};
    packing.pages = &occupied;
    packing.empty.pixels = reinterpret_cast<u8*>(&occupied);
    for (auto& b : packing.buckets) b = &bucket;
    if (rd_packing_init(&packing) || packing.pages || packing.empty.pixels) return 1;
    for (auto* b : packing.buckets) if (b) return 1;
    for (int invalid : {-1, 0, 257}) {
        for (auto img : {RdPackingImage{invalid, 2, 1, 19}, RdPackingImage{3, invalid, 1, 19}}) {
            if (!rd_packing_assign(&packing, &img) || img.pixels != 1 || img.stride != 19) return 1;
            rd_packing_release(&packing, &img);
            if (packing.pages) return 1;
        }
    }
    std::array<RdPackingImage, 128> slots{};
    std::array<u8, 288 * 256> source{};
    int id, width, height, pitch, seed;
    while (std::cin >> id >> width >> height >> pitch >> seed) {
        auto& image = slots.at(id);
        if (image.pixels) {
            rd_packing_release(&packing, &image);
            image = {};
        }
        if (width) {
            for (std::size_t i = 0; i < source.size(); ++i)
                source[i] = u8(37 * i + (i >> 8) + seed);
            auto* start = source.data() + (pitch < 0 ? (1 - height) * pitch : 0);
            image = {width, height, reinterpret_cast<uintptr_t>(start), pitch};
            if (!rd_packing_assign(&packing, &image) || image.stride != 256) return 2;
            for (int y = 0; y < height; ++y)
                if (std::memcmp(reinterpret_cast<const void*>(image.pixels + 256 * y),
                                start + y * pitch, width)) return 3;
        }
        // Normalize all addresses by page order and byte offset.
        auto location = [&](uintptr_t ptr) {
            int index = 0;
            for (auto* page = packing.pages; page; page = page->next, ++index)
                if (ptr - reinterpret_cast<uintptr_t>(page->pixels) < 65536)
                    return index * 65536 + int(ptr & 65535);
            throw std::runtime_error("unowned pixels");
        };
        RdPackingNode* previous_page = nullptr;
        for (auto* page = packing.pages; page; page = page->next) {
            if (page->previous != previous_page || (reinterpret_cast<uintptr_t>(page->pixels) & 65535)) return 4;
            previous_page = page;
            std::cout << "P";
            RdPackingNode* previous_strip = nullptr;
            for (auto* strip = page->children; strip; strip = strip->next) {
                if (strip->previous != previous_strip || strip->pixels != page->pixels + strip->range_start * 256) return 5;
                previous_strip = strip;
                std::cout << "S" << strip->range_start << ',' << strip->range_end;
                RdPackingNode* previous_leaf = nullptr;
                for (auto* leaf = strip->children; leaf; leaf = leaf->next) {
                    if (leaf->previous != previous_leaf || leaf->pixels != strip->pixels + leaf->range_start) return 6;
                    previous_leaf = leaf;
                    std::cout << "L" << leaf->range_start << ',' << leaf->range_end;
                }
            }
        }
        for (int h = 0; h <= 256; ++h)
            for (auto* b = packing.buckets[h]; b; b = b->next)
                std::cout << "B" << h << ',' << location(reinterpret_cast<uintptr_t>(b->node->pixels));
        for (auto& slot : slots)
            if (slot.pixels) std::cout << "I" << location(slot.pixels);
        std::cout << '\n';
    }
    rd_packing_dispose(&packing);
    return 0;
}

int main(int argc, char** argv) {
    if (argc == 2 && std::string_view(argv[1]) == "--surface-modes") return dump_surface_modes();
    if (argc == 2 && std::string_view(argv[1]) == "--surface-banks") return dump_surface_banks();
    if (argc == 2 && std::string_view(argv[1]) == "--surfaces") return dump_surfaces();
    if (argc == 2 && std::string_view(argv[1]) == "--viewports") return dump_viewports();
    if (argc == 2 && std::string_view(argv[1]) == "--sprites") return dump_sprites();
    if (argc == 2 && std::string_view(argv[1]) == "--descriptors") return dump_descriptors();
    if (argc == 2 && std::string_view(argv[1]) == "--handles") return dump_handles();
    if (argc == 2 && std::string_view(argv[1]) == "--packing") return dump_packing();
    if (argc == 2 && std::string_view(argv[1]) == "--draw-list") return dump_draw_list();
    if (argc == 2 && std::string_view(argv[1]) == "--resource-colors") return dump_resource_colors();
    if (argc == 2 && std::string_view(argv[1]) == "--text") return dump_text();
    if (argc == 2 && std::string_view(argv[1]) == "--system-assets") return dump_system_assets();
    if (argc == 2 && std::string_view(argv[1]) == "--fonts") return dump_fonts();
    if (argc == 2 && std::string_view(argv[1]) == "--named") return dump_named();
    if (argc == 2 && std::string_view(argv[1]) == "--tables") return dump_tables();
    if (argc == 2 && std::string_view(argv[1]) == "--pairs") return dump_pairs();
    if (argc == 3 && std::string_view(argv[1]) == "--resources") return dump_resources(argv[2]);
    if (argc == 2 && std::string_view(argv[1]) == "--color") return dump_color();
    const auto data_root = find_assets_root();
    assert(!data_root.empty() && "build/port-assets/data not found");
    test_color_state(data_root);
    test_surface_system(data_root);
    test_sprite_atlas(data_root);
    test_renderer_2d();
    test_font_system(data_root);
    std::puts("ALL PHASE 5A TESTS PASSED.");
    return 0;
}
