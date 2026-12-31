#include "shade_c.h"
#include <algorithm>
#include <rd/core/engine.hpp>
#include <rd/core/formats/images.hpp>
#include <rd/core/formats/palette_lut.hpp>

namespace rd {
bool Engine::prepare_loading(RaceWorldState& world, const std::string& base) {
    auto& g = ctx_.menu_graphics;
    if (!prepare_menu()) return false;
    g.invalidate_overlay_cache();
    auto& fs = *ctx_.services.vfs;
    auto& s = ctx_.primary_surface;
    ctx_.menu_graphics.invalidate_overlay_cache();
    auto& loading = world.loading;
    auto& shade = world.raster.panel_lookup;
    std::vector<u8> bytes;
    auto read = [&](const std::string& file, std::vector<u8>& dest) {
        ctx_.world.load_error = file;
        return fs.read_file(file, dest);
    };
    formats::PicImage picture;
    if (!read(base + ".COL", loading.colors) || !formats::load_col_palette(loading.colors, s.palette) ||
        !read(base + ".PAN", shade) || shade.size() != 65536 || !read(base + ".PIC", bytes) ||
        !formats::load_pic_image(bytes, picture) || picture.width != 320 || picture.height != 200)
        return false;
    loading.top.assign(bytes.begin(), bytes.begin() + formats::kPicHeaderSize + 27 * 320);
    const auto* system = g.system_picture.data() + formats::kPicHeaderSize;
    ctx_.world.load_error = "loading screen";
    world.raster.result_sprites = std::make_unique<gfx::SpriteAtlas>();
    auto result_sprite = [&](int x, int y, int width, int height) {
        const auto* image = system + y * 256 + x;
        gfx::SpriteDesc desc{nullptr, width, height, 0, image, 256};
        return world.raster.result_sprites->handle_op(&desc, 0);
    };
    for (int i = 0; i < 6; ++i) {
        world.raster.badges[i] = result_sprite(227, 80 + 24 * i, 29, 24);
        if (!world.raster.badges[i]) return false;
    }
    for (int i = 0; i < 12; ++i) {
        world.raster.result_cars[i] = result_sprite((i % 4) * 51, (i / 4) * 44, 51, 44);
        if (!world.raster.result_cars[i]) return false;
    }
    world.raster.credit = result_sprite(204, 0, 28, 25);
    world.raster.game_over = result_sprite(0, 190, 153, 50);
    if (!world.raster.credit || !world.raster.game_over) return false;
    auto& frame = s.pixels;
    if (frame.size() != 64000) return false;
    std::ranges::copy(picture.pixels, frame.begin());
    if (!draw_screen_corners(shade)) return false;
    auto& layer = g.panel_layer;
    auto& renderer = ctx_.renderer_2d;
    if (!renderer.configure(layer.data(), 320, 320, 200, 8) || !renderer.set_clip(0, 0, 320, 200))
        return false;
    renderer.set_render_lookup(g.lookup.data());
    const auto language = std::min<u32>(5u, world.settings.language_id);
    auto measure = [](void* context, const char* text, i32 slot) -> i32 {
        auto& fonts = static_cast<EngineContext*>(context)->fonts;
        return fonts.get_text_width(text, fonts.system_fonts[slot]);
    };
    auto draw = [](void* context, const char* text, i32 slot, i32 x, i32 y) -> i32 {
        auto& ctx = *static_cast<EngineContext*>(context);
        return ctx.fonts.draw_text(ctx.sprites, ctx.renderer_2d, text, ctx.fonts.system_fonts[slot], x, y) == 1;
    };
    loading.label_width = rd_loading_layer(frame.data(), layer.data(), shade.data(), g.panel_tiles.data(),
                                           language, world.track.index, &ctx_, measure, draw);
    ++g.panel_generation;
    if (!loading.label_width) return false;
    Race_ShadeBlit(system + 0xc1e7 - 0x34e, 0, 0, 61, 58, frame.data(), 44, 1,
                   shade.data(), 256, 320);
    ctx_.world.load_error.clear();
    draw_loading(world, 0);
    // The loading screen presents again after its initial progress draw.
    if (auto* video = ctx_.services.video) video->present({320, 200, 320, frame, &s.palette});
    return true;
}

extern "C" int rd_load_hud(void*, int (*)(void*, const char*, int), int (*)(void*, const char*, int));

bool Engine::load_race_hud(RaceWorldState& world) {
    struct Request {
        EngineContext& ctx;
        RaceWorldState& world;
        std::vector<u8> bytes;
    } request{ctx_, world, {}};
    auto font = [](void* context, const char* path, int slot) -> int {
        auto& r = *static_cast<Request*>(context);
        auto& fs = *r.ctx.services.vfs;
        if (slot == -1) {
            if (fs.read_file(path, r.bytes) && r.world.raster.bitmap_font.load(r.bytes)) return 1;
        } else {
            auto& handle = r.world.instrument_slot(slot);
            handle = r.ctx.fonts.load(fs, r.ctx.sprites, path);
            if (handle >= 0) return 1;
        }
        r.ctx.world.load_error = path;
        return 0;
    };
    auto picture = [](void* context, const char* path, int slot) -> int {
        auto& r = *static_cast<Request*>(context);
        auto& t = r.world.raster;
        struct Sheet {
            int width, height;
            std::vector<u8>& pixels;
        };
        Sheet sheets[] = {{123, 139, t.small_panel}, {227, 271, t.normal_panel},
                          {256, 256, t.wide_panel}, {256, 320, t.wide_gears},
                          {56, 56, t.signs[0]}, {112, 112, t.signs[1]}, {256, 256, t.signs[2]},
                          {207, 426, r.world.loading.trophy_sheet}};
        auto& target = sheets[slot];
        formats::PicImage sheet;
        if (!r.ctx.services.vfs->read_file(path, r.bytes) || !formats::load_pic_image(r.bytes, sheet) ||
            sheet.width != target.width || sheet.height != target.height) {
            r.ctx.world.load_error = path;
            return 0;
        }
        target.pixels = std::move(sheet.pixels);
        return 1;
    };
    if (rd_load_hud(&request, font, picture)) return true;
    // Only the font handles belong to the shared atlas before the world is published.
    for (auto& group : world.instruments)
        for (auto& handle : group)
            if (handle >= 0) {
                ctx_.fonts.unload(ctx_.sprites, handle);
                handle = -1;
            }
    return false;
}

void Engine::draw_loading(RaceWorldState& world, int progress) {
    const auto& loading = world.loading;
    if (loading.top.empty()) return;
    auto& s = ctx_.primary_surface;
    ctx_.menu_graphics.invalidate_overlay_cache();
    auto& frame = s.pixels;
    Race_DrawLoadingProgress(progress, loading.label_width, 320, loading.top.data(),
                             ctx_.menu_graphics.panel_layer.data(), frame.data(),
                             world.raster.panel_lookup.data());
    if (auto* video = ctx_.services.video) video->present({320, 200, 320, frame, &s.palette});
}
} // namespace rd
