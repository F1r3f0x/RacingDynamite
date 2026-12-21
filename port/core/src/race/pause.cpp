#include <rd/core/gfx/menu_panel.hpp>
#include <algorithm>
#include <rd/core/engine.hpp>

namespace rd {
namespace {
constexpr int yes[] = {21, 36, 31, 31, 36, 24};
constexpr const char* labels[6][6] = {
    {"CONTINUE", "RESTART", "QUIT", "CD TRACK", "DEFAULT", "RANDOM"},
    {"WEITER", "NEUSTART", "BEENDEN", "CD-TITEL", "NORMAL", "ZUFbLLIG"},
    {"CONTINUA", "RIAVVIA", "ESCI", "BRANO CD", "PREDEF.", "A CASO"},
    {"CONTINUAR", "REINICIAR", "SALIR", "PISTA CD", "POR DEF.", "ALEATORIO"},
    {"FORTSbTT", "STARTA OM", "AVSLUTA", "CD-SPaR", "STANDARD", "SLUMP"},
    {"CONTINUER", "REDEMARRER", "QUITTER", "PISTE CD", "DEFAUT", "ALEATOIRE"}};
constexpr const char* answers[] = {"Y/N", "J/N", "S/N", "S/N", "J/N", "O/N"};
} // namespace

bool Engine::leave_race(bool restart, bool advance) {
    auto& w = ctx_.world;
    auto settings = w.settings;
    auto scores = w.results.scores;
    if (advance) {
        ++settings.track_index;
        for (std::size_t i = 0; i < w.racers.size(); ++i) {
            scores[i] += w.points(i);
            settings.driver_order[i] = 6 - w.racers[i].finish_position;
        }
    }
    auto opponent = std::move(w.replay.opponent);
    const int credits = ctx_.game.championship_credits - (restart && !advance && settings.game_mode == 0);
    for (auto font : w.hud_fonts)
        if (font >= 0) ctx_.fonts.unload(ctx_.sprites, font);
    ctx_.lisa.free_engine_memory();
    ctx_.platform.race_paused = 0;
    ctx_.game.in_race = 0;
    ctx_.game.num_racers = 0;
    ctx_.menu.values[11][2] = settings.cd_track_mode;
    ctx_.primary_surface.resize(320, 200);
    if (!ctx_.mixer.configure(ctx_.mixer.sample_rate(), 2)) return false;
    if (restart) {
        if (!start_race(settings)) return false;
        ctx_.game.championship_credits = credits;
        ctx_.world.results.scores = scores;
        const auto& saved = ctx_.world.replay.opponent;
        if (saved.records.empty() ||
            (!opponent.records.empty() && opponent.centiseconds < saved.centiseconds))
            ctx_.world.replay.opponent = std::move(opponent);
    } else {
        w = {};
        ctx_.game.main_state = 1;
        ctx_.game.state_flag = 1;
        ctx_.input = input::InputState(ctx_.platform.last_frame_time_ms);
    }
    return true;
}

// Local branch of Input_ProcessRaceHotkeys. Held keys share a single latch.
bool Engine::process_pause() {
    auto& w = ctx_.world;
    auto& p = w.pause;
    auto& paused = ctx_.platform.race_paused;
    auto& result = w.results;
    using Results = RaceWorldState::Results;
    if (result.exit != Results::none) return true;
    const auto language = std::min(5u, w.settings.language_id);
    if (result.page && !paused && w.settings.game_mode != 0) {
        if (ctx_.input.key(yes[language]).held)
            result.exit = Results::retry;
        else if (ctx_.input.key(49).held || ctx_.input.key(1).held)
            result.exit = Results::quit;
        if (result.exit != Results::none) return true;
    }
    auto held = [&](int key) { return ctx_.input.key(key).held; };
    bool saw = false;
    auto edge = [&](int key) {
        saw = true;
        if (p.last == key) return false;
        p.last = key;
        return true;
    };
    auto toggle = [&] {
        paused ^= 1;
        p.selection = p.prompt = 0;
    };
    if (held(25) && edge(25)) toggle();
    if (held(1)) {
        bool first = edge(1);
        if (p.prompt)
            p.prompt = 0;
        else if (first)
            toggle();
    }
    bool enter = (held(28) || held(156)) && edge(28);
    if (!paused && result.page && !w.settings.game_mode) {
        if (enter) {
            const bool final = result.page == 5 && w.last_track() && !w.settings.game_splitscreen;
            w.accept_results(ctx_.game.championship_credits);
            if (final) {
                ctx_.menu.sync_unlocks(w.settings);
                if (ctx_.services.automatic_music && w.settings.cd_music_enabled) play_cd_track(8);
            }
        }
        if (result.page == 7 && (held(200) || held(208)) && edge(held(200) ? 200 : 208))
            result.selection ^= 1;
    }
    if (held(15) && edge(15) && !w.timing.trial_limit) result.cycle_camera();
    if (held(41) && edge(41)) result.visible = !result.visible;
    if (enter && paused) {
        if (!p.selection) paused = 0;
        if (p.selection == 1 && ctx_.game.championship_credits > 0) p.prompt = 2;
        if (p.selection == 2) p.prompt = 1;
    }
    if (paused && !p.prompt) {
        if (held(200) || held(208)) {
            int direction = held(200) ? -1 : 1;
            if (edge(direction < 0 ? 200 : 208)) {
                p.selection = (p.selection + direction + 4) % 4;
                if (p.selection == 1 && ctx_.game.championship_credits < 1) p.selection += direction;
            }
        } else if (held(203) || held(205)) {
            int direction = held(203) ? -1 : 1;
            if (edge(direction < 0 ? 203 : 205) && p.selection == 3 && check_cd_media_present() &&
                init_cd_tracks()) {
                auto& mode = w.settings.cd_track_mode;
                mode = std::clamp(mode + direction, -1, ctx_.cd.track_count);
                select_race_music();
                start_race_music();
            }
        }
    }
    if (p.prompt && held(yes[language])) return leave_race(p.prompt == 2);
    if (p.prompt && held(49)) p.prompt = 0;
    if (!saw) p.last = 0;
    if (!paused) {
        if (!p.backdrop.empty()) {
            std::ranges::copy(p.backdrop, ctx_.primary_surface.pixels.begin());
            p.backdrop.clear();
        }
        return true;
    }
    if (p.backdrop.empty()) p.backdrop = ctx_.primary_surface.pixels;
    if (draw_pause()) return true;
    w.load_error = "pause overlay";
    return false;
}

bool Engine::draw_pause() {
    auto& w = ctx_.world;
    const auto& p = w.pause;
    auto& pixels = ctx_.primary_surface.pixels;
    std::ranges::copy(p.backdrop, pixels.begin());
    auto& renderer = ctx_.renderer_2d;
    const int width_px = ctx_.primary_surface.width, height_px = ctx_.primary_surface.height;
    renderer.set_render_lookup(w.raster.panel_lookup.data());
    const auto lang = std::min(5u, w.settings.language_id);
    const auto& text = labels[lang];
    auto draw = [&](int x, int y, int font, std::string_view s) {
        return ctx_.fonts.draw_text(ctx_.sprites, renderer, s, w.hud_fonts[font], x, y) == 1;
    };
    auto& g = ctx_.menu_graphics;
    auto& layer = g.panel_layer;
    std::ranges::fill(layer, 0);
    if (!renderer.configure(layer.data(), 320, 320, 200, 8) || !renderer.set_clip(0, 0, 320, 200))
        return false;
    renderer.set_render_lookup(g.lookup.data());
    gfx::MenuPanel rows[4];
    const int mode = w.settings.cd_track_mode;
    const std::string value = mode > 0 ? std::to_string(mode) : text[mode < 0 ? 5 : 4];
    if (p.prompt) {
        const auto width = ctx_.fonts.get_text_width(text[p.selection], w.hud_fonts[4]);
        const auto answer = ctx_.fonts.get_text_width(answers[lang], w.hud_fonts[6]);
        int x = (320 - width - answer - 30) / 2;
        rows[0] = {x - 13, 0, width, 28, false};
        rows[1] = {x + width + 17, 0, answer, 28, true};
        if (!gfx::draw_menu_panels(layer, 320, g.panel_tiles, {rows, 2}) ||
            !draw(x, 40, 4, text[p.selection]) || !draw(x + width + 30, 40, 6, answers[lang]))
            return false;
    } else {
        for (int i = 0; i < 4; ++i)
            rows[i] = {57, i, ctx_.fonts.get_text_width(text[i], w.hud_fonts[4]), 0, false};
        const int width = ctx_.fonts.get_text_width(mode > 0 ? "00" : value, w.hud_fonts[6]);
        const gfx::MenuPanel cd{rows[3].width + 87, 3, width, 0, true};
        if (!gfx::draw_menu_panels(layer, 320, g.panel_tiles, rows) ||
            !gfx::draw_menu_panels(layer, 320, g.panel_tiles, {&cd, 1}))
            return false;
        for (int i = 0; i < 4; ++i) {
            int font = p.selection == i ? 4 : 3;
            if (i == 1 && !ctx_.game.championship_credits) font = 5;
            if (!draw(70, 12 + 19 * i, font, text[i])) return false;
        }
        int x = cd.x + 13 + width / 2 - ctx_.fonts.get_text_width(value, w.hud_fonts[6]) / 2;
        if (!draw(x, 69, 6, value)) return false;
        if (!w.settings.game_mode)
            for (int i = 0; i < ctx_.game.championship_credits; ++i)
                renderer.draw_sprite(*w.raster.result_sprites, w.raster.credit,
                                     {(rows[1].width + 103 + 26 * i) * 256, 27 * 256});
    }
    for (int i = 0; i < 320 * 100; ++i) {
        auto& dst = pixels[(height_px / 2 - 50 + i / 320) * width_px + width_px / 2 - 160 + i % 320];
        dst = w.raster.panel_lookup[layer[i] * 256 + dst];
    }
    renderer.set_render_lookup(w.raster.panel_lookup.data());
    return renderer.configure(pixels.data(), width_px, width_px, height_px, 8) &&
           renderer.set_clip(0, 0, width_px, height_px);
}
} // namespace rd
