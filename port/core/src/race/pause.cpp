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
    std::ranges::fill(ctx_.primary_surface.pixels, 0);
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
        if (enter) w.accept_results(ctx_.game.championship_credits);
        if (result.page == 7 && (held(200) || held(208)) && edge(held(200) ? 200 : 208))
            result.selection ^= 1;
    }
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
                // The portable TOC includes the first data track.
                auto& mode = w.settings.cd_track_mode;
                int count = ctx_.cd.track_count - 1;
                if (count > 0) {
                    mode = std::clamp(mode + direction, -1, count);
                    constexpr int tracks[] = {2, 3, 4, 5, 6, 6, 7};
                    int track = mode;
                    if (mode == 0) track = std::min(count, tracks[w.track.index]);
                    if (mode == -1) {
                        w.ai_random = w.ai_random * 214013u + 2531011u;
                        track = 1 + int((w.ai_random >> 16) & 0x3fff) * count / 16384;
                    }
                    play_cd_track(track + 1);
                }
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
    if (!renderer.configure(pixels.data(), 320, 320, 200, 8) || !renderer.set_clip(0, 0, 320, 200))
        return false;
    renderer.set_render_lookup(w.raster.panel_lookup.data());
    const auto lang = std::min(5u, w.settings.language_id);
    const auto& text = labels[lang];
    auto draw = [&](int x, int y, int font, std::string_view s) {
        return ctx_.fonts.draw_text(ctx_.sprites, renderer, s, w.hud_fonts[font], x, y) == 1;
    };
    for (int y = 54; y < 146; ++y)
        std::fill_n(pixels.begin() + 320 * y + 48, 232, 0);
    if (p.prompt) return draw(70, 90, 4, text[p.selection]) && draw(204, 90, 6, answers[lang]);
    for (int i = 0; i < 4; ++i) {
        int font = p.selection == i ? 4 : 3;
        if (i == 1 && !ctx_.game.championship_credits) font = 5;
        if (!draw(70, 62 + 19 * i, font, text[i])) return false;
    }
    if (!w.settings.game_mode && !draw(222, 81, 6, std::to_string(ctx_.game.championship_credits)))
        return false;
    int mode = w.settings.cd_track_mode;
    return draw(174, 119, 6, mode > 0 ? std::to_string(mode) : text[mode < 0 ? 5 : 4]);
}
} // namespace rd
