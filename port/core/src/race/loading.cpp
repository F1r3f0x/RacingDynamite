#include "shade_c.h"
#include <algorithm>
#include <rd/core/engine.hpp>
#include <rd/core/formats/images.hpp>
#include <rd/core/formats/palette_lut.hpp>

namespace rd {
bool Engine::prepare_loading(RaceWorldState& world, const std::string& base) {
    auto& g = ctx_.menu_graphics;
    if (!prepare_menu()) return false;
    auto& fs = *ctx_.services.vfs;
    auto& s = ctx_.primary_surface;
    auto& loading = world.loading;
    auto& shade = world.raster.panel_lookup;
    std::vector<u8> bytes;
    auto read = [&](const std::string& file, std::vector<u8>& dest) {
        ctx_.world.load_error = file;
        return fs.read_file(file, dest);
    };
    formats::PicImage picture, system;
    if (!read(base + ".COL", loading.colors) || !formats::load_col_palette(loading.colors, s.palette) ||
        !read(base + ".PAN", shade) || shade.size() != 65536 || !read(base + ".PIC", bytes) ||
        !formats::load_pic_image(bytes, picture) || picture.width != 320 || picture.height != 200)
        return false;
    loading.top.assign(bytes.begin(), bytes.begin() + formats::kPicHeaderSize + 27 * 320);
    if (!read("N_SYSGFX.PIC", bytes) || !formats::load_pic_image(bytes, system) || system.width != 256 ||
        system.height < 248)
        return false;
    ctx_.world.load_error = "loading screen";
    world.raster.result_sprites = std::make_unique<gfx::SpriteAtlas>();
    auto result_sprite = [&](int x, int y, int width, int height) {
        const auto* image = system.pixels.data() + y * 256 + x;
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
    const auto language = std::min(5u, world.settings.language_id);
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
    if (!loading.label_width) return false;
    Race_ShadeBlit(system.pixels.data() + 0xc1e7 - 0x34e, 0, 0, 61, 58, frame.data(), 44, 1,
                   shade.data(), 256, 320);
    ctx_.world.load_error.clear();
    draw_loading(world, 0);
    // The loading screen presents again after its initial progress draw.
    if (auto* video = ctx_.services.video) video->present({320, 200, 320, frame, &s.palette});
    return true;
}

void Engine::draw_loading(RaceWorldState& world, int progress) {
    const auto& loading = world.loading;
    if (loading.top.empty()) return;
    auto& s = ctx_.primary_surface;
    auto& frame = s.pixels;
    Race_DrawLoadingProgress(progress, loading.label_width, 320, loading.top.data(),
                             ctx_.menu_graphics.panel_layer.data(), frame.data(),
                             world.raster.panel_lookup.data());
    if (auto* video = ctx_.services.video) video->present({320, 200, 320, frame, &s.palette});
}
} // namespace rd
