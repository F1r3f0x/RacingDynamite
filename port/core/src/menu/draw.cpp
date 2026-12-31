#include <rd/core/gfx/menu_records.h>
#include <rd/core/gfx/menu_widgets.h>
#include <rd/core/gfx/image_resources.hpp>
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
const std::array<u8, 65536>& identity_menu_lookup() {
    static const auto table = [] {
        std::array<u8, 65536> lut{};
        for (u32 s = 0; s < 256; ++s) {
            for (u32 d = 0; d < 256; ++d) {
                lut[(s << 8) | d] = static_cast<u8>(s ? s : d);
            }
        }
        return lut;
    }();
    return table;
}

void dispatch(EngineContext& ctx, RdMenuSprite sprite) {
    const gfx::SpriteTransform transform{sprite.scale, sprite.angle};
    ctx.renderer_2d.draw_sprite(ctx.sprites, sprite.handle, {sprite.x, sprite.y},
                                sprite.transformed ? &transform : nullptr);
}

bool load_system(EngineContext& ctx) {
    auto& g = ctx.menu_graphics;
    ctx.world.load_error.clear();
    auto load = [](void* context, RdSystemFile kind, const char* name) -> i32 {
        auto& c = *static_cast<EngineContext*>(context);
        auto& fs = *c.services.vfs;
        auto& graphics = c.menu_graphics;
        std::string path(name);
        for (auto& ch : path) {
            if (ch == '\\') ch = '/';
            if (ch >= 'a' && ch <= 'z') ch -= 'a' - 'A';
        }
        if (kind == RD_SYSTEM_FONT) {
            const auto id = c.fonts.load(fs, c.sprites, path);
            // Game_InitFonts attempts all eight loads before checking the IDs.
            if (id < 0 && c.world.load_error.empty()) c.world.load_error = path;
            return id;
        }
        std::vector<u8> bytes;
        formats::PicImage pic;
        bool ok = fs.read_file(path, bytes);
        if (kind == RD_SYSTEM_PALETTE) {
            ok = ok && formats::load_col_palette(bytes, c.primary_surface.palette);
        } else {
            ok = ok && formats::load_pic_image(bytes, pic);
            if (kind == RD_SYSTEM_SHEET) {
                ok = ok && pic.width == 256 && pic.height >= 412 && bytes.size() >= 0x1354e + 106 * 256;
                if (ok) graphics.system_picture = std::move(bytes);
            } else {
                ok = ok && pic.width == 242 && pic.height == 172;
                if (ok) graphics.podium_pixels = std::move(pic.pixels);
            }
        }
        if (!ok) c.world.load_error = path;
        return ok;
    };
    if (rd_system_fonts(ctx.fonts.fonts.data(), ctx.fonts.system_fonts.data(), load, &ctx) != 1)
        return false;
    g.lookup.resize(65536);
    RdSystemSprite sprites[5];
    rd_system_art(g.lookup.data(), g.system_picture.data(), sprites);
    for (std::size_t i = 0; i < std::size(sprites); ++i) {
        const auto& s = sprites[i];
        gfx::SpriteDesc desc{nullptr, s.width, s.height, 0, s.pixels, s.stride, s.field_18, s.field_1c};
        auto& handle = i == g.corners.size() ? g.cursor : g.corners[i];
        handle = ctx.sprites.handle_op(&desc, 0);
        if (!handle) {
            ctx.world.load_error = "N_SYSGFX.PIC";
            return false;
        }
    }
    return true;
}

bool load_menu(EngineContext& ctx) {
    if (!load_system(ctx)) return false;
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
    auto sprites = [&](const char* name, int width, int height, std::span<gfx::SpriteHandleId> handles) {
        std::vector<u8> pixels;
        if (!pic(name, width, height * int(handles.size()), pixels)) return false;
        gfx::SpriteDesc desc{nullptr, width, height, 0, pixels.data(), width};
        for (auto& handle : handles) {
            handle = ctx.sprites.handle_op(&desc, 0);
            if (!handle) return false;
            desc.pixels += width * height;
        }
        return true;
    };
    if (!sprites("FLAGGOR.PIC", 61, 53, g.flags) || !sprites("IGN_LOGO.PIC", 173, 57, {&g.logo, 1}) ||
        !pic("BILAR.PIC", 186, 671, g.cars) || !pic("TRK_SPR.PIC", 115, 693, g.tracks) ||
        !read("MENU.COL") || !formats::load_col_palette(data, g.palette) ||
        !sprites("CAR_SEL.PIC", 255, 74, {&g.selection, 1}))
        return false;
    if (!read("MENU.TAB") || data.size() != 65536) return false;
    g.shade = std::move(data);
    ctx.world.load_error = "MENUBKG.DAT";
    if (!fs.read_file(ctx.world.load_error, g.panel_tiles)) return false;
    // The original reads one fixed-size record into zero-initialized storage.
    g.panel_tiles.resize(37720, 0);
    g.panel_layer.resize(320 * 200);
    ++g.panel_generation;
    g.invalidate_overlay_cache();
    // Menu_InitMenuData also configures the two still-empty slots that
    // Race_LoadHudFonts later fills with YELLOW_S and POS_S.
    rd_font_menu(ctx.fonts.fonts.data());
    const auto* picture = g.system_picture.data();
    for (std::size_t i = 0; i < g.lobby_cars.size(); ++i) {
        const auto offset = 0x34e + i / 4 * 0x2c00 + i % 4 * 51;
        gfx::SpriteDesc car{nullptr, 51, 44, 0, picture + offset, 256, 0x1900, 0x1600};
        g.lobby_cars[i] = ctx.sprites.handle_op(&car, 0);
        if (!g.lobby_cars[i]) return false;
    }
    const gfx::SpriteDesc logos[] = {
        {nullptr, 253, 58, 0, picture + 0xfb4e, 256, 0x7e80, 0x1d00},
        {nullptr, 126, 106, 0, picture + 0x1354e, 256, 0x3f00, 0x3500}};
    for (std::size_t i = 0; i < g.credit_logos.size(); ++i) {
        g.credit_logos[i] = ctx.sprites.handle_op(&logos[i], 0);
        if (!g.credit_logos[i]) return false;
    }
    ctx.world.load_error.clear();
    g.ready = true;
    return true;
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
        dispatch(ctx_, rd_menu_sprite(ctx_.menu_graphics.corners[i], x, y));
    }
    return true;
}

// Menu_InitMenuData and Menu_ProcessPageKey both flip the loading label
// before doing more work. Keep the intermediate frame out of the tick clock.
bool Engine::ensure_system_resources() {
    if (ctx_.fonts.system_fonts[6] >= 0 && !ctx_.menu_graphics.lookup.empty()) return true;
    return load_system(ctx_);
}

bool Engine::present_menu_loading() {
    auto* video = ctx_.services.video;
    if (!video || !ctx_.services.vfs) return true;
    if (!prepare_menu()) return false;
    ctx_.menu_graphics.invalidate_overlay_cache();
    auto& screen = ctx_.primary_surface;
    auto& renderer = ctx_.renderer_2d;
    const auto language = ctx_.menu.values[24][0];
    if (unsigned(language) >= 6 || screen.width != 320 || screen.height != 200) return false;
    screen.palette = ctx_.menu_graphics.palette;
    std::ranges::fill(screen.pixels, 0);
    if (!renderer.configure(screen.pixels.data(), 320, 320, 200, 8) || !renderer.set_clip(0, 0, 320, 200))
        return false;
    renderer.set_render_lookup(ctx_.menu_graphics.shade.data());
    // The legacy language table starts 184 bytes into the 32-bit message table.
    const auto* label = rd_menu_message(language, 46);
    const int font = ctx_.fonts.system_fonts[7];
    const int width = ctx_.fonts.get_text_width(label, font);
    if (ctx_.fonts.draw_text(ctx_.sprites, renderer, label, font, 160 - width / 2, 94) != 1)
        return false;
    return flip_menu();
}

bool Engine::draw_menu(double delta) {
    auto& m = ctx_.menu;
    const auto page = m.active_page;
    rd_menu_confirm_defaults(page, m.selections.data());
    const auto intro = ctx_.intro.elapsed;
    auto& g = ctx_.menu_graphics;
    g.gpu_menu_active = false;
    const auto layers = rd_menu_layers(page, intro);
    const bool redraw = m.motion.redraw || g.panel_page != page;
    m.motion.redraw = 0;
    if (redraw) rd_menu_update_audio(&menu_io_);
    if (!layers) {
        if (redraw) {
            std::ranges::fill(g.panel_layer, 0);
            ++g.panel_generation;
            g.panel_page = page;
        }
        rd_menu_update_audio(&menu_io_);
        return true;
    }
    if (!prepare_menu()) return false;
    m.prepare_names();
    auto& surface = ctx_.primary_surface;
    if (!intro) surface.palette = g.palette;
    auto& pixels = surface.pixels;
    const bool skip_menu_3d =
        ctx_.services.skip_software_menu_3d && !intro && !(layers & RD_MENU_BLACK);
    const std::span<const u8> screen_shade =
        skip_menu_3d ? std::span<const u8>(identity_menu_lookup()) : std::span<const u8>(g.shade);
    if (layers & RD_MENU_BLACK) {
        std::ranges::fill(pixels, 0);
        g.invalidate_overlay_cache();
    } else {
        if (!prepare_menu_scene()) return false;
        ctx_.world.load_error = "menu backdrop";
        if (!g.backdrop->advance(delta, g.shade, &menu_io_, skip_menu_3d)) return false;
        if (skip_menu_3d) {
            g.gpu_menu_active = true;
        } else {
            std::ranges::copy(g.backdrop->pixels(), pixels.begin());
            g.invalidate_overlay_cache();
        }
    }
    auto& renderer = ctx_.renderer_2d;
    ctx_.world.load_error = "menu drawing";
    if (!skip_menu_3d) {
        if (!renderer.configure(pixels.data(), 320, 320, 200, 8) || !renderer.set_clip(0, 0, 320, 200))
            return false;
        // Page sprites and captions drawn directly onto the frame use MENU.TAB
        // (or identity lookup when skip_menu_3d lets the GPU composite MENU.TAB).
        renderer.set_render_lookup(screen_shade.data());
        if (layers & RD_MENU_LOGO) dispatch(ctx_, rd_menu_sprite(g.logo, 75, 2));
    }
    const int lang = m.values[24][0];
    auto [left, top, right, bottom] = rd_menu_bounds(
        page, lang, m.idle_time, i32(ctx_.platform.last_frame_time_ms), intro);
    auto preview = [&](int slot) {
        const bool track = page == 15;
        const auto art = rd_menu_image(track, slot);
        const auto& sheet = track ? g.tracks : g.cars;
        if (!art.width || art.offset + art.stride * art.height > sheet.size()) return false;
        const int image = track ? int(art.offset / (art.stride * art.height)) + 11 : slot;
        if (g.preview_image != image) {
            gfx::SpriteDesc desc{nullptr, art.width, art.height, 0, sheet.data() + art.offset,
                                 art.stride, art.origin_x, art.origin_y};
            g.preview = ctx_.sprites.handle_op(&desc, g.preview);
            if (!g.preview) return false;
            g.preview_image = image;
        }
        const auto request = rd_menu_preview_sprite(g.preview, track, m.preview_timer());
        g.preview_scale = request.scale;
        renderer.set_render_lookup(screen_shade.data());
        dispatch(ctx_, request);
        return true;
    };
    // Windows refreshes the banner after input, including keys on the
    // exact frame that crosses the image swap threshold.
    if (page == 15 && m.motion.track_dirty) {
        m.preview_slot = m.selected_item;
        m.motion.track_dirty = 0;
    } else if ((page == 16 || page == 17) && m.motion.car_dirty) {
        m.preview_slot = m.values[page][0];
        m.motion.car_dirty = 0;
    }
    struct Caption {
        int x, y, id;
        std::string text;
        const u8* lookup = nullptr;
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
    RdCredits credits{};
    const bool idle = rd_menu_credits(&credits, m.idle_time, lang);
    const auto& settings = m.saved_settings();
    if (!skip_menu_3d && idle && credits.sprite)
        dispatch(ctx_, rd_menu_sprite(g.credit_logos[credits.sprite - 1], 160, 125));
    rd_menu_update_audio(&menu_io_);
    if (idle && redraw) {
        if (credits.heading) draw(24, 74, 1, credits.heading);
        for (int i = 0; i < 3; ++i) {
            if (auto name = credits.names[i]) {
                int width = ctx_.fonts.get_text_width(name, ctx_.fonts.system_fonts[3]);
                panels.push_back({283 - width, (123 + i*19)/19, width, 123%19 - 12, 1});
                captions.push_back({296 - width, 123 + i*19, ctx_.fonts.system_fonts[3], name});
            }
        }
        int id = ctx_.fonts.system_fonts[6];
        captions.push_back({160 - ctx_.fonts.get_text_width(credits.prompt, id)/2, 191, id, credits.prompt});
    } else if (!idle && page == 24) {
        if (!skip_menu_3d) {
            RdMenuSprite flags[4];
            rd_menu_flags(flags, g.flags.data(), lang);
            for (const auto& flag : flags) dispatch(ctx_, flag);
            if (!draw(-1, 191, 6, "SELECT YOUR LANGUAGE")) return false;
        }
    } else if (!idle && (page == 16 || page == 17)) {
        if (!skip_menu_3d) {
            if (!preview(m.car_map.at(m.motion.car ? m.preview_slot : m.values[page][0]))) return false;
            dispatch(ctx_, rd_menu_sprite(g.selection, 32, 122));
            if (!draw_menu_models(delta)) return false;
            if (m.selections[23] == 1 && !m.selections[20] &&
                !draw(-1, 192, 6, rd_menu_message(lang, 5 + 17 - page)))
                return false;
        }
    } else if (redraw && !intro && page == 19) {
        if (!draw(65, 72, m.selected_item == 0, "HOST") || !draw(65, 91, m.selected_item == 1, "JOIN"))
            return false;
    } else if (page == 14) {
        const auto* label = rd_menu_message(lang, 8);
        const auto label_width = ctx_.fonts.get_text_width(label, ctx_.fonts.system_fonts[1]);
        draw(-1, 10, 1, rd_menu_message(lang, 7));
        draw(24, 29, 0, label);
        draw(label_width + 51, 29, 2, rd_lobby_track(settings.track_index));
        const auto& session = m.session;
        if (!session.stage)
            draw(-1, 174, 1, rd_menu_message(lang, session.mode == 4 ? 11 : session.peers ? 10 : 12));
        else if (session.stage == 1 && session.mode == 4)
            draw(-1, 174, 1, rd_menu_message(lang, 12));
    } else if (redraw && !intro && page >= 3 && page <= 6) {
        const int first = page < 5 ? 30 : 40;
        for (int i = 0; i < (page < 5 ? 4 : 5); ++i)
            if (!draw(-1, 70 + i * 19, 3, rd_menu_message(lang, first + i))) return false;
    } else if (redraw && !intro) {
        // Menu_DrawPageBackground suppresses widgets while the movie fades.
        RdWidgetPage input{};
        input.fonts = ctx_.fonts.system_fonts.data();
        input.lookup = g.lookup.data();
        input.language = lang;
        input.page = page;
        input.selected = m.selected_item;
        input.courses = m.course_count();
        input.championship = m.championship_enabled;
        input.width = surface.width;
        input.height = surface.height;
        input.center = 1;
        input.time = i32(ctx_.platform.last_frame_time_ms);
        input.editing = m.editing_name ? 1 : m.binding_key ? 3 : 0;
        std::ranges::copy(m.values[page], input.values);
        if (page == 7 || page == 8)
            std::ranges::copy(settings.key_bindings[page - 7], input.keys);
        if (page == 12 || page == 13) {
            std::ranges::copy(page == 12 ? settings.player1_custom_name : settings.player2_custom_name,
                              input.name);
            std::ranges::copy(m.draft_name, input.draft);
        }
        RdWidgetLayer widgets{};
        if (!rd_menu_widgets(&input, &widgets)) return false;
        const u32 locked_mask = m.locked_rows(page);
        int widget_row = -1;
        for (int i = 0; i < widgets.count; ++i) {
            const auto& line = widgets.captions[i];
            if (!line.secondary) ++widget_row;
            const bool locked = (locked_mask != 0 && widget_row >= 0 &&
                                 ((locked_mask & (1u << widget_row)) != 0));
            const int font_id = locked ? ctx_.fonts.system_fonts[line.secondary ? 5 : 4] : line.font;
            const int panel_font = locked ? (line.secondary ? 5 : 4) : line.panel_font;
            int width = ctx_.fonts.get_text_width(line.panel_text, ctx_.fonts.system_fonts[panel_font]);
            panels.push_back({line.x - 13, line.y / 19, width, line.y % 19 - 12, line.secondary});
            captions.push_back({line.x, line.y, font_id, line.text, line.lookup});
        }
        if (page <= 2 && !draw(-1, 70, 3, rd_menu_message(lang, 47 + page))) return false;
    }
    if (redraw && !intro && !idle && m.motion.conflict) {
        // The conflict replaces the whole bindings page until its timer clears.
        captions.clear();
        panels.clear();
        if (!draw(-1, 90, 1, rd_menu_message(lang, 0))) return false;
    }
    // Menu_DrawPageFrame composites the previous lobby layer, then draws
    // the current roster into that layer for the following frame.
    const bool lobby = page == 14 && !idle;
    if (redraw) {
        std::ranges::fill(g.panel_layer, 0);
        ++g.panel_generation;
    }
    if (lobby && !skip_menu_3d)
        Race_ShadeBlit(g.panel_layer.data(), left, top, right, bottom, pixels.data(), left, top,
                       g.shade.data(), 320, 320);
    if (!captions.empty() || (redraw && intro && page == 21)) {
        auto& layer = g.panel_layer;
        if (lobby) std::ranges::fill(layer, 0);
        ++g.panel_generation;
        if (!gfx::draw_menu_panels(layer, 320, g.panel_tiles, panels) ||
            !renderer.configure(layer.data(), 320, 320, 200, 8) || !renderer.set_clip(0, 0, 320, 200))
            return false;
        for (const auto& line : captions) {
            renderer.set_render_lookup(line.lookup ? line.lookup : g.lookup.data());
            if (ctx_.fonts.draw_text(ctx_.sprites, renderer, line.text, line.id, line.x, line.y) != 1)
                return false;
        }
        renderer.set_render_lookup(g.lookup.data());
        if (!idle && page == 14) {
            const auto drivers = std::span(settings.driver_types).first(std::clamp<i32>(settings.num_racers, 0, 8));
            auto human = [](int type) { return type == 0 || type == 2; };
            const int count = int(std::ranges::count_if(drivers, human));
            int slot = 0;
            const auto id = ctx_.fonts.system_fonts[7];
            for (std::size_t i = 0; i < drivers.size(); ++i) {
                if (!human(drivers[i])) continue;
                const auto car = unsigned(settings.player_car_ids[i]);
                if (car >= g.lobby_cars.size()) return false;
                int x, y;
                rd_lobby_position(count, slot++, &x, &y);
                dispatch(ctx_, rd_menu_sprite(g.lobby_cars[car], x, y));
                const auto& name = i ? settings.driver_names[i-1] : settings.player1_custom_name;
                ctx_.fonts.fonts[id].alignment = 1;
                auto result = ctx_.fonts.draw_text(ctx_.sprites, renderer,
                    std::string_view(name.data(), std::ranges::find(name, char{}) - name.begin()), id, x, y + 22);
                ctx_.fonts.fonts[id].alignment = 0;
                if (result != 1) return false;
            }
        } else if (!idle && page == 21) {
            const auto& scores = settings.track_records[m.values[21][0]][m.values[21][1]];
            RdRecordLayer records{};
            static_assert(sizeof(scores.names) == 20);
            rd_record_layer(&records, reinterpret_cast<const char*>(&scores.names), scores.times.data());
            if (!gfx::draw_menu_panels(layer, 320, g.panel_tiles, records.panels)) return false;
            const int id = ctx_.fonts.system_fonts[2];
            auto& font = ctx_.fonts.fonts.at(id);
            font.alignment = 1;
            for (const auto& line : records.captions) {
                if (ctx_.fonts.draw_text(ctx_.sprites, renderer, line.text, id, line.x, line.y) != 1) {
                    font.alignment = 0;
                    return false;
                }
            }
            font.alignment = 0;
        }
    }
    g.panel_page = page;
    if (!intro && !idle && page == 19) {
        // The local session selector has no Windows visual table.
        right = 319;
        top = 72 - 4;
        bottom = top + 2 * 19 + 5;
    }
    if (top < 0 || bottom > 200 || bottom < top) return false;
    g.panel_rect = (bottom > top) ? std::array<i32, 4>{left, top, right, bottom}
                                  : std::array<i32, 4>{0, 0, 0, 0};
    // The shade rectangle can change on a cached frame (blinking prompt).
    // Even a zero source index remaps some backdrop colors in MENU.TAB.
    if (!lobby && bottom > top && !skip_menu_3d)
        Race_ShadeBlit(g.panel_layer.data(), left, top, right, bottom, pixels.data(), left, top,
                       g.shade.data(), 320, 320);
    const i32 preview_slot_eff =
        (page == 15) ? (m.motion.track ? m.preview_slot : m.selected_item)
                     : ((page == 16 || page == 17)
                            ? m.car_map.at(m.motion.car ? m.preview_slot : m.values[page][0])
                            : -1);
    const MenuGraphics::OverlayCacheKey overlay_key{
        page,
        lang,
        idle ? 1 : 0,
        idle ? credits.sprite : 0,
        preview_slot_eff,
        (page == 15 || page == 16 || page == 17) ? m.preview_timer() : 0,
        m.selections[23],
        m.selections[20],
        i32(layers),
        g.panel_generation,
    };
    const bool cacheable = skip_menu_3d && !intro && page != 24 && !m.opening_timer &&
                           !m.pending_callback && !(layers & RD_MENU_BLACK);
    const bool overlay_hit = cacheable && g.overlay_cache_valid && g.overlay_cache == overlay_key;
    if (skip_menu_3d) {
        if (!overlay_hit) {
            std::ranges::fill(pixels, 0);
            if (!renderer.configure(pixels.data(), 320, 320, 200, 8) ||
                !renderer.set_clip(0, 0, 320, 200))
                return false;
            renderer.set_render_lookup(screen_shade.data());
            if (layers & RD_MENU_LOGO) dispatch(ctx_, rd_menu_sprite(g.logo, 75, 2));
            if (idle && credits.sprite)
                dispatch(ctx_, rd_menu_sprite(g.credit_logos[credits.sprite - 1], 160, 125));
            if (!idle && page == 24) {
                RdMenuSprite flags[4];
                rd_menu_flags(flags, g.flags.data(), lang);
                for (const auto& flag : flags) dispatch(ctx_, flag);
                if (!draw(-1, 191, 6, "SELECT YOUR LANGUAGE")) return false;
            } else if (!idle && (page == 16 || page == 17)) {
                if (!preview(preview_slot_eff)) return false;
                dispatch(ctx_, rd_menu_sprite(g.selection, 32, 122));
                if (m.selections[23] == 1 && !m.selections[20] &&
                    !draw(-1, 192, 6, rd_menu_message(lang, 5 + 17 - page)))
                    return false;
            } else if (!idle && page == 15) {
                if (!preview(preview_slot_eff)) return false;
            }
            if ((layers & RD_MENU_CORNERS) && !draw_screen_corners(screen_shade)) return false;
            ++g.overlay_generation;
        }
        if (!idle && (page == 16 || page == 17)) {
            if (!draw_menu_models(delta)) return false;
        }
    } else {
        if (!idle && page == 15) {
            if (!renderer.configure(pixels.data(), 320, 320, 200, 8) || !renderer.set_clip(0, 0, 320, 200) ||
                !preview(m.motion.track ? m.preview_slot : m.selected_item))
                return false;
        }
        if ((layers & RD_MENU_CORNERS) && !draw_screen_corners(screen_shade)) return false;
    }
    if (m.opening_timer) rd_menu_update_audio(&menu_io_);
    if (m.opening_timer && !skip_menu_3d &&
        !gfx::draw_wave(pixels, 320, 200, g.shade, gfx::Wave::menu,
                        rd_menu_opening_progress(m.opening_timer)))
        return false;
    if (m.pending_callback) {
        rd_menu_update_audio(&menu_io_);
        const double progress = std::max(0., (28.8 - m.transition_timers[m.pending_callback - 1]) * 1.7361111111111112 - 10.);
        if (!skip_menu_3d && !gfx::draw_wave(pixels, 320, 200, g.shade, gfx::Wave::menu, progress))
            return false;
    }
    // Menu_Tick draws notifications over the completed transition wave.
    if (skip_menu_3d && overlay_hit) {
        if (!renderer.configure(pixels.data(), 320, 320, 200, 8) || !renderer.set_clip(0, 0, 320, 200))
            return false;
        renderer.set_render_lookup(screen_shade.data());
    }
    struct NoticeTarget {
        EngineContext& ctx;
        bool ok = true;
        bool drew = false;
    } target{ctx_};
    rd_menu_notices(&m.notices, delta, ctx_.fonts.system_fonts[0],
                    [](void* data, const char* text, int font, int x, int y) {
                        auto& out = *static_cast<NoticeTarget*>(data);
                        auto& ctx = out.ctx;
                        out.drew = true;
                        if (ctx.fonts.draw_text(ctx.sprites, ctx.renderer_2d, text, font, x, y) != 1)
                            out.ok = false;
                    }, &target);
    if (!target.ok) return false;
    if (skip_menu_3d) {
        if (target.drew) {
            ++g.overlay_generation;
            g.overlay_cache_valid = false;
        } else if (cacheable) {
            g.overlay_cache_valid = true;
            g.overlay_cache = overlay_key;
        } else {
            g.overlay_cache_valid = false;
        }
    }
    ctx_.world.load_error.clear();
    return true;
}
} // namespace rd
