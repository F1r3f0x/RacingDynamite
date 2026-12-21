#include <rd/core/gfx/image_resources.hpp>
#include "labels.hpp"
#include "../race/shade_c.h"
#include <algorithm>
#include <cmath>
#include <rd/core/engine.hpp>
#include <rd/core/formats/images.hpp>
#include <rd/core/formats/palette_lut.hpp>
#include <rd/core/gfx/menu_panel.hpp>
#include <rd/core/gfx/transition.hpp>

namespace rd {
namespace {
constexpr const char* courses[] = {"MOOSEJAW F.", "GOLD RUSH", "SNAKE ISLAND", "LOST RUINS",
                                   "YODEL PEAKS", "CAPE THOR", "TOKYO BULLET"};

bool load_menu(EngineContext& ctx) {
    auto& g = ctx.menu_graphics;
    auto& fs = *ctx.services.vfs;
    std::vector<u8> data;
    auto read = [&](std::string name) {
        ctx.world.load_error = "BALTAZAR/DATA/" + name;
        return gfx::read_resource(fs, "BALTAZAR/DATA/", name.c_str(), data);
    };
    auto pic = [&](const char* name, int width, int height, std::vector<u8>& target) {
        formats::PicImage image;
        if (!read(name) || !formats::load_pic_image(data, image) || image.width != width ||
            image.height != height)
            return false;
        target = std::move(image.pixels);
        return true;
    };
    if (!pic("FLAGGOR.PIC", 61, 636, g.flags) || !pic("IGN_LOGO.PIC", 173, 57, g.logo) ||
        !pic("BILAR.PIC", 186, 671, g.cars) || !pic("TRK_SPR.PIC", 115, 693, g.tracks) ||
        !read("MENU.COL") || !formats::load_col_palette(data, g.palette) ||
        !pic("CAR_SEL.PIC", 255, 74, g.selection))
        return false;
    if (!read("MENU.TAB") || data.size() != 65536) return false;
    g.shade = std::move(data);
    ctx.world.load_error = "MENUBKG.DAT";
    if (!fs.read_file(ctx.world.load_error, g.panel_tiles) || g.panel_tiles.size() != 37720) return false;
    g.panel_layer.resize(320 * 200);
    // The system font lookup maps each row to its foreground index.
    g.lookup.resize(65536);
    for (int row = 0; row < 256; ++row)
        std::fill_n(g.lookup.begin() + 256 * row, 256, u8(row));
    constexpr const char* paths[] = {"BALTAZAR/DATA/RED_DARK.LFT", "BALTAZAR/DATA/RED_LITE.LFT",
                                     "BALTAZAR/DATA/BLUEDARK.LFT", "BALTAZAR/DATA/BLUELITE.LFT",
                                     "BALTAZAR/DATA/RED_GREY.LFT", "BALTAZAR/DATA/BLUEGREY.LFT",
                                     "FONTS/MINI.LFT", "FONTS/SMALL.LFT"};
    static_assert(std::size(paths) == std::tuple_size_v<decltype(ctx.fonts.system_fonts)>);
    for (std::size_t i = 0; i < std::size(paths); ++i) {
        ctx.world.load_error = paths[i];
        ctx.fonts.system_fonts[i] = ctx.fonts.load(fs, ctx.sprites, paths[i]);
        if (ctx.fonts.system_fonts[i] < 0) return false;
    }
    // Menu_InitMenuData also configures the two still-empty slots that
    // Race_LoadHudFonts later fills with YELLOW_S and POS_S.
    rd_font_menu(ctx.fonts.fonts.data());
    // Game_InitResources takes four vertical tiles from the system picture.
    formats::PicImage system;
    ctx.world.load_error = "N_SYSGFX.PIC";
    if (!fs.read_file(ctx.world.load_error, data) || !formats::load_pic_image(data, system) ||
        system.width != 256 || system.height < 80)
        return false;
    for (std::size_t i = 0; i < g.corners.size(); ++i) {
        gfx::SpriteDesc tile{nullptr, 20, 20, 0, system.pixels.data() + i * 20 * 256 + 236, 256};
        g.corners[i] = ctx.sprites.handle_op(&tile, 0);
        if (!g.corners[i]) return false;
    }
    ctx.world.load_error.clear();
    g.ready = true;
    return true;
}

std::string_view choice(std::string_view values, int index) {
    while (index-- > 0) {
        auto next = values.find('|');
        if (next == values.npos) return {};
        values.remove_prefix(next + 1);
    }
    return values.substr(0, values.find('|'));
}
} // namespace

bool Engine::prepare_menu() {
    return ctx_.menu_graphics.ready || (ctx_.services.vfs && load_menu(ctx_));
}

bool Engine::draw_screen_corners(std::span<const u8> lookup) {
    auto& surface = ctx_.primary_surface;
    auto& renderer = ctx_.renderer_2d;
    const auto width = surface.width, height = surface.height;
    if (lookup.size() != 65536 || !renderer.configure(surface.pixels.data(), width, width, height, 8) ||
        !renderer.set_clip(0, 0, width, height))
        return false;
    renderer.set_render_lookup(lookup.data());
    for (int i = 0; i < 4; ++i) {
        const int x = i & 1 ? width - 20 : 0;
        const int y = i & 2 ? height - 20 : 0;
        renderer.draw_sprite(ctx_.sprites, ctx_.menu_graphics.corners[i], {x * 256, y * 256});
    }
    return true;
}

bool Engine::draw_menu(double delta) {
    auto& g = ctx_.menu_graphics;
    if (!prepare_menu()) return false;
    auto& m = ctx_.menu;
    auto page = m.active_page;
    auto& surface = ctx_.primary_surface;
    surface.palette = g.palette;
    auto& pixels = surface.pixels;
    if (page == 24) {
        std::ranges::fill(pixels, 0);
    } else {
        ctx_.world.load_error = "menu backdrop";
        if (!g.backdrop) {
            auto backdrop = std::make_unique<gfx::MenuBackdrop>();
            if (!backdrop->load(*ctx_.services.vfs)) return false;
            g.backdrop = std::move(backdrop);
        }
        if (!g.backdrop->advance(delta, g.shade)) return false;
        std::ranges::copy(g.backdrop->pixels(), pixels.begin());
    }
    auto& renderer = ctx_.renderer_2d;
    ctx_.world.load_error = "menu drawing";
    if (!renderer.configure(pixels.data(), 320, 320, 200, 8) || !renderer.set_clip(0, 0, 320, 200))
        return false;
    // Page sprites and captions drawn directly onto the frame use MENU.TAB.
    renderer.set_render_lookup(g.shade.data());
    auto blit = [&](const std::vector<u8>& sheet, int width, int height, int slot, int x, int y) {
        Race_ShadeBlit(sheet.data() + slot * width * height, 0, 0, width, height,
                       pixels.data(), x, y, g.shade.data(), width, 320);
    };
    auto preview = [&](int slot) {
        const bool track = page == 15;
        const int width = track ? 115 : 186, height = track ? 99 : 61;
        const int image = track ? slot + 11 : slot;
        if (g.preview_image != image) {
            const auto& sheet = track ? g.tracks : g.cars;
            gfx::SpriteDesc desc{nullptr, width, height, 0, sheet.data() + slot * width * height,
                                 width, track ? 0x3980 : 0x5d00, track ? 0x3980 : 0x1e80};
            g.preview = ctx_.sprites.handle_op(&desc, g.preview);
            if (!g.preview) return false;
            g.preview_image = image;
        }
        const double factor = track ? .005 : .00625;
        gfx::SpriteTransform transform{float(std::min(1., std::abs(1. - m.preview_timer * factor))), 0};
        g.preview_scale = transform.scale;
        renderer.set_render_lookup(g.shade.data());
        renderer.draw_sprite(ctx_.sprites, g.preview, {(track ? 251 : 160) * 256, (track ? 136 : 90) * 256},
                             m.preview_timer ? &transform : nullptr);
        return true;
    };
    struct Caption {
        int x, y, id;
        std::string text;
    };
    std::vector<Caption> captions;
    std::vector<gfx::MenuPanel> panels;
    auto draw = [&](int x, int y, int font, std::string_view text) {
        if (text.empty()) return true;
        int id = ctx_.fonts.system_fonts[font];
        int width = ctx_.fonts.get_text_width(text, id);
        if (x < 0) x = 160 - width / 2;
        if (font == 6) return ctx_.fonts.draw_text(ctx_.sprites, renderer, text, id, x, y) == 1;
        if (page != 21 || y < 77) panels.push_back({x - 13, y / 19, width, y % 19 - 12, font >= 2});
        captions.push_back({x, y, id, std::string(text)});
        return true;
    };
    const int lang = m.values[24][0];
    const auto& messages = menu_data::messages[lang];
    if (page != 24 && page != 7 && page != 8 && page != 21 && page != 14)
        blit(g.logo, 173, 57, 0, 75, 2);
    // Menu_DrawPageFrame uses half-open rectangles, including empty layer pixels.
    int left = 0, top = 0, right = 319, bottom = 0;
    const auto& settings = m.saved_settings();
    if (page == 24) {
        int x = 26;
        for (int i : {0, 2, 3, 4}) {
            blit(g.flags, 61, 53, i + (i == lang ? 6 : 0), x, 74);
            x += 69;
        }
        if (!draw(-1, 191, 6, "SELECT YOUR LANGUAGE")) return false;
    } else if (page == 16 || page == 17) {
        if (!preview(m.car_map.at(m.preview_timer ? m.preview_slot : m.values[page][0]))) return false;
        blit(g.selection, 255, 74, 0, 32, 122);
        if (!draw_menu_models(delta)) return false;
        if (m.selections[23] == 1 && !m.selections[20] &&
            !draw(-1, 192, 6, messages.cars[17 - page]))
            return false;
    } else if (page == 15) {
        for (int i = 0; i < m.course_count(); ++i)
            if (!draw(34, 63 + i * 19, i == m.selected_item, i ? courses[i] : "MOOSEJAW FALLS"))
                return false;
    } else if (page == 19) {
        if (!draw(65, 72, m.selected_item == 0, "HOST") || !draw(65, 91, m.selected_item == 1, "JOIN"))
            return false;
    } else if (page == 14) {
        if (!draw(-1, 90, 3, "NETWORK GAME")) return false;
    } else if (page >= 3 && page <= 6) {
        auto lines = page < 5 ? messages.joystick : messages.pedals;
        for (int i = 0; i < (page < 5 ? 4 : 5); ++i)
            if (!draw(-1, 70 + i * 19, 3, lines[i])) return false;
    } else {
        int id = page <= 2 ? 0 : page == 8 || page == 13 ? page - 1 : page;
        auto& pages = menu_data::labels[lang];
        auto layout = std::ranges::find(pages, id, &menu_data::PageLabels::page);
        if (layout == std::end(pages)) return false;
        if (page <= 2) {
            if (!draw(-1, 70, 3, messages.questions[page])) return false;
        }
        top = 100 + layout->rows[0].y - 4;
        int i = 0;
        for (auto& row : layout->rows) {
            if (row.text.empty()) break;
            int font = i == m.selected_item, y = 100 + row.y;
            if (!draw(160 + row.x, y, font, row.text)) return false;
            if (!row.choices.empty()) {
                int offset = m.values[page][i] + (page == 11 && i == 2);
                if (!draw(160 + row.value_x, y, 2 + font, choice(row.choices, offset))) return false;
            } else if (id == 7) {
                const auto label = m.binding_key && i == m.selected_item
                    ? "|" : menu_data::key_names[settings.key_bindings[page - 7][i]];
                if (!draw(176, y, 2 + font, label)) return false;
            } else if (id == 12 && i == 0) {
                const auto& saved = page == 12 ? settings.player1_custom_name : settings.player2_custom_name;
                const auto& name = m.editing_name ? m.draft_name : saved;
                std::string label(name.begin(), std::ranges::find(name, 0));
                if (m.editing_name) label += '|';
                if (!draw(174, y, 2 + font, label)) return false;
            } else if (id == 21 && i == 0) {
                if (!draw(133, y, 2 + font, courses[m.values[page][0]])) return false;
            }
            ++i;
        }
        bottom = top + i * 19 + 5;
    }
    if (m.key_conflict) {
        // The conflict replaces the whole bindings page until its timer clears.
        captions.clear();
        panels.clear();
        if (!draw(-1, 90, 1, messages.conflict)) return false;
    }
    if (page == 21) {
        const auto& scores = settings.track_records[m.values[21][0]][m.values[21][1]];
        for (int i = 0; i < 5; ++i) {
            const auto& name = scores.names[i];
            const double seconds = scores.times[i];
            auto time = seconds >= 0 && seconds < 6000 ? RacerState::clock_text(seconds) : "--:--:--";
            const int y = 77 + i * 19;
            for (auto [x, width] : {std::pair{39, 15}, {81, 45}, {153, 102}})
                panels.push_back({x, y / 19, width, y % 19 - 12, true});
            auto centered = [&](int x, std::string_view text) {
                return draw(x - ctx_.fonts.get_text_width(text, ctx_.fonts.system_fonts[2]) / 2, y, 2, text);
            };
            if (!centered(59, std::to_string(i + 1)) ||
                !centered(116, {name.data(), std::size_t(std::find(name.begin(), name.begin() + 3, 0) -
                                                         name.begin())}) ||
                !centered(217, time))
                return false;
        }
    }
    if (!captions.empty()) {
        auto& layer = g.panel_layer;
        std::ranges::fill(layer, 0);
        if (!gfx::draw_menu_panels(layer, 320, g.panel_tiles, panels) ||
            !renderer.configure(layer.data(), 320, 320, 200, 8) || !renderer.set_clip(0, 0, 320, 200))
            return false;
        renderer.set_render_lookup(g.lookup.data());
        for (const auto& line : captions)
            if (ctx_.fonts.draw_text(ctx_.sprites, renderer, line.text, line.id, line.x, line.y) != 1)
                return false;
        if (page == 21) {
            left = 8;
            top = 0;
            bottom = 180;
        } else if (page == 14) {
            left = 10;
            bottom = 199;
        } else if (page <= 2) {
            top = 64;
            bottom = 159;
        } else if (page <= 6) {
            top = 65;
            right = 320;
            bottom = page <= 4 ? 168 : 188;
        } else if (page == 15 || page == 19) {
            top = captions.front().y - 4;
            bottom = top + int(captions.size()) * 19 + 5;
        }
        if (top < 0 || bottom > 200 || bottom <= top) return false;
        Race_ShadeBlit(layer.data(), left, top, right, bottom, pixels.data(), left, top,
                       g.shade.data(), 320, 320);
    }
    if (page == 15) {
        constexpr int order[] = {1, 2, 3, 6, 4, 0, 5};
        if (!renderer.configure(pixels.data(), 320, 320, 200, 8) || !renderer.set_clip(0, 0, 320, 200) ||
            !preview(order[m.preview_timer ? m.preview_slot : m.selected_item]))
            return false;
    }
    if (page != 24 && !draw_screen_corners(g.shade)) return false;
    if (m.pending_callback) {
        const double progress = std::max(0., (28.8 - m.transition_timers[m.pending_callback - 1]) * 1.7361111111111112 - 10.);
        if (!gfx::draw_wave(pixels, 320, 200, g.shade, gfx::Wave::menu, progress)) return false;
    }
    // Menu_Tick draws notifications over the completed transition wave.
    struct NoticeTarget {
        EngineContext& ctx;
        bool ok = true;
    } target{ctx_};
    rd_menu_notices(&m.notices, delta, ctx_.fonts.system_fonts[0],
                    [](void* data, const char* text, int font, int x, int y) {
                        auto& out = *static_cast<NoticeTarget*>(data);
                        auto& ctx = out.ctx;
                        if (ctx.fonts.draw_text(ctx.sprites, ctx.renderer_2d, text, font, x, y) != 1)
                            out.ok = false;
                    }, &target);
    if (!target.ok) return false;
    ctx_.world.load_error.clear();
    return true;
}
} // namespace rd
