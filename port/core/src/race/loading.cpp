#include "shade_c.h"
#include <algorithm>
#include <rd/core/engine.hpp>
#include <rd/core/formats/images.hpp>
#include <rd/core/formats/palette_lut.hpp>
#include <rd/core/gfx/menu_panel.hpp>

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
    if (!read(base + ".COL", bytes) || !formats::load_col_palette(bytes, s.palette) ||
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
    std::ranges::fill(layer, 0);
    auto& renderer = ctx_.renderer_2d;
    if (!renderer.configure(layer.data(), 320, 320, 200, 8) || !renderer.set_clip(0, 0, 320, 200))
        return false;
    renderer.set_render_lookup(g.lookup.data());
    const auto language = std::min(5u, world.settings.language_id);
    const auto title = g_raceLocalizedTrackNames[language][world.track.index];
    const auto label = g_raceLocalizedLoadingLabels[language];
    int width = ctx_.fonts.get_text_width(title, ctx_.fonts.system_fonts[1]);
    loading.label_width = ctx_.fonts.get_text_width(label, ctx_.fonts.system_fonts[1]);
    // The 100% split must fit inside the 320-pixel source.
    if (loading.label_width <= 0 || loading.label_width > 159) return false;
    const gfx::MenuPanel heading{106, 0, width, 18, false};
    if (!gfx::draw_menu_panels(layer, 320, g.panel_tiles, {&heading, 1}) ||
        ctx_.fonts.draw_text(ctx_.sprites, renderer, title, ctx_.fonts.system_fonts[1], 119, 30) != 1)
        return false;
    Race_ShadeBlit(layer.data(), 0, 0, 320, 200, frame.data(), 0, 0, shade.data(), 320, 320);
    std::ranges::fill(layer, 0);
    for (int offset : {45, 95}) {
        const gfx::MenuPanel rows[] = {{106, 0, loading.label_width, offset, offset == 45},
                                       {106, 1, width, offset, offset == 45}};
        if (!gfx::draw_menu_panels(layer, 320, g.panel_tiles, rows)) return false;
    }
    if (ctx_.fonts.draw_text(ctx_.sprites, renderer, label, ctx_.fonts.system_fonts[3], 119, 57) != 1 ||
        ctx_.fonts.draw_text(ctx_.sprites, renderer, label, ctx_.fonts.system_fonts[1], 119, 107) != 1)
        return false;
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
