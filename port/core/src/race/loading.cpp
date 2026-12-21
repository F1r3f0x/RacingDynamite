#include <algorithm>
#include <rd/core/engine.hpp>
#include <rd/core/formats/images.hpp>
#include <rd/core/formats/palette_lut.hpp>
#include <rd/core/gfx/menu_panel.hpp>

namespace rd {
namespace {
constexpr std::string_view titles[] = {"MOOSEJAW FALLS", "GOLD RUSH", "SNAKE ISLAND", "LOST RUINS",
                                       "YODEL PEAKS",    "CAPE THOR", "TOKYO BULLET"};
constexpr std::string_view labels[] = {"LOADING",  "LADE...", "CARICAMENTO",
                                       "CARGANDO", "LADDAR",  "CHARGEMENT"};
} // namespace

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
        !formats::load_pic_image(bytes, picture) || picture.width != 320 || picture.height != 200 ||
        !read("N_SYSGFX.PIC", bytes) || !formats::load_pic_image(bytes, system) || system.width != 256 ||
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
    loading.top.assign(frame.begin(), frame.begin() + 27 * 320);
    auto sprite = [&](int source, int x, int y, int width, int height) {
        for (int row = 0; row < height; ++row)
            for (int col = 0; col < width; ++col) {
                u8 c = system.pixels[source + row * 256 + col];
                auto& dst = frame[(y + row) * 320 + x + col];
                if (c) dst = shade[256 * c + dst];
            }
    };
    for (int i = 0; i < 4; ++i)
        sprite(236 + 20 * 256 * i, (i % 2) * 300, (i / 2) * 180, 20, 20);
    auto& layer = g.panel_layer;
    std::ranges::fill(layer, 0);
    auto& renderer = ctx_.renderer_2d;
    if (!renderer.configure(layer.data(), 320, 320, 200, 8) || !renderer.set_clip(0, 0, 320, 200))
        return false;
    renderer.set_render_lookup(g.lookup.data());
    const auto title = titles[world.track.index];
    const auto label = labels[std::min(5u, world.settings.language_id)];
    int width = ctx_.fonts.get_text_width(title, g.fonts[1]);
    loading.label_width = ctx_.fonts.get_text_width(label, g.fonts[1]);
    const gfx::MenuPanel heading{106, 0, width, 18, false};
    if (!gfx::draw_menu_panels(layer, 320, g.panel_tiles, {&heading, 1}) ||
        ctx_.fonts.draw_text(ctx_.sprites, renderer, title, g.fonts[1], 119, 30) != 1)
        return false;
    for (std::size_t i = 0; i < frame.size(); ++i)
        frame[i] = shade[256 * layer[i] + frame[i]];
    std::ranges::fill(layer, 0);
    for (int offset : {45, 95}) {
        const gfx::MenuPanel rows[] = {{106, 0, loading.label_width, offset, offset == 45},
                                       {106, 1, width, offset, offset == 45}};
        if (!gfx::draw_menu_panels(layer, 320, g.panel_tiles, rows)) return false;
    }
    if (ctx_.fonts.draw_text(ctx_.sprites, renderer, label, g.fonts[3], 119, 57) != 1 ||
        ctx_.fonts.draw_text(ctx_.sprites, renderer, label, g.fonts[1], 119, 107) != 1)
        return false;
    sprite(0xc1e7 - 0x34e, 44, 1, 61, 58);
    ctx_.world.load_error.clear();
    draw_loading(world, 0);
    // The loading screen presents again after its initial progress draw.
    if (auto* video = ctx_.services.video) video->present({320, 200, 320, frame, &s.palette});
    return true;
}

int RaceLoading::split(int progress) const {
    return 320 / 3 + int((label_width + 20) * progress * 0.011899999999999999);
}

void Engine::draw_loading(RaceWorldState& world, int progress) {
    const auto& loading = world.loading;
    if (loading.top.empty()) return;
    auto& s = ctx_.primary_surface;
    auto& frame = s.pixels;
    for (int row = 0; row < 27; ++row)
        std::copy_n(loading.top.begin() + row * 320 + 104, 191, frame.begin() + row * 320 + 104);
    const auto& layer = ctx_.menu_graphics.panel_layer;
    const int split = loading.split(progress);
    for (int y = 0; y < 25; ++y)
        for (int x = 0; x < 320; ++x) {
            auto& dst = frame[(4 + y) * 320 + x];
            const auto src = layer[((x < split ? 50 : 100) + y) * 320 + x];
            dst = world.raster.panel_lookup[256 * src + dst];
        }
    if (auto* video = ctx_.services.video) video->present({320, 200, 320, frame, &s.palette});
}
} // namespace rd
