#include "viewport.h"
#include "shade_c.h"
#include "race_display.h"
#include <rd/core/results_c.h>
#include <algorithm>
#include <cmath>
#include <rd/core/championship.h>
#include <rd/core/engine.hpp>
#include <rd/core/gfx/menu_panel.hpp>

namespace rd {
bool RaceWorldState::qualified() const {
    auto top = [&](int i) { return racers[i].finish_position > 0 && racers[i].finish_position <= 3; };
    return top(0) || (settings.game_splitscreen && racers.size() > 1 && top(1));
}
bool RaceWorldState::last_track() const {
    return settings.track_index >= std::min<i32>(6, 4 + settings.difficulty_tier);
}
int RaceWorldState::points(std::size_t index) const {
    return rd_finish_points(racers[index].finish_position);
}

// The retail viewport advances from exactly zero, including the frame that
// starts the timer. Both split-screen drivers must finish before results.
void RaceWorldState::update_results() {
    const int first = racers.empty() ? 0 : racers[0].has_quit_or_finished;
    const int second = racers.size() < 2 ? 0 : racers[1].has_quit_or_finished;
    results.cinematic = rd_viewport_cinematic(settings.game_splitscreen, first, second, timing.finish, results.page);
    if (results.cinematic && results.angle == 3) update_finish_leader();
    rd_finish_advance(&finish_hud, timing.finish, timing.delta,
                      !racers.empty() && racers[0].has_quit_or_finished == 1,
                      racers.size() > 1 && racers[1].has_quit_or_finished == 1);
    if (timing.finish >= 0 && timing.finish < 120) timing.finish += timing.delta;
    if (results_fading()) {
        results.fade = int(results.fade - timing.delta);
        return;
    }
    if (!rd_viewport_results(settings.game_splitscreen, first, second,
                             timing.finish, timing.trial_limit, debug_camera))
        return;
    if (!results.page) results.page = 1;
}

void RaceWorldState::advance_results_animation() {
    if (results.page == 7 && results.reject_phase < 1.57) results.reject_phase += .1;
    const int first = racers.empty() ? 0 : racers[0].has_quit_or_finished;
    const int second = racers.size() < 2 ? 0 : racers[1].has_quit_or_finished;
    // Race_UpdateVehicleVisualEffects runs before the viewport advances the
    // finish timer. The first results draw can still have zero reveal width.
    if (!rd_viewport_results(settings.game_splitscreen, first, second,
                             timing.finish, timing.trial_limit, 0))
        return;
    const int finished = std::ranges::count_if(racers, [](const auto& r) {
        return r.has_quit_or_finished == 1;
    });
    const bool pursue = settings.game_mode == 3;
    int position = pursue ? 5 - results.revealed : results.revealed;
    const auto& ghost = replay.opponent;
    rd_results_step(&position, &results.reveal_width, settings.game_mode, finished,
                    ghost.records.empty() ? 3000000 : ghost.centiseconds, timing.seconds);
    results.revealed = pursue ? 5 - position : position;
}

namespace {
// A short name leaves the bytes beyond its terminator untouched in the packed file.
void copy_name(std::array<char, 4>& dst, const auto& src) {
    std::size_t i = 0;
    while (i + 1 < dst.size() && src[i]) {
        dst[i] = src[i];
        ++i;
    }
    dst[i] = 0;
}

void insert_time(formats::TrackRecordEntry& table, f64 time, const auto& name) {
    if (time >= table.times.back()) return;
    table.times.back() = time;
    copy_name(table.names.back(), name);
    for (auto i = table.times.size() - 1; i > 0; --i) {
        if (table.times[i] >= table.times[i - 1]) continue;
        std::swap(table.times[i], table.times[i - 1]);
        const auto previous = table.names[i - 1];
        copy_name(table.names[i - 1], table.names[i]);
        copy_name(table.names[i], previous);
    }
}
} // namespace

bool RaceWorldState::publish_records() {
    // The original viewport skips the results UI once the exit fade starts.
    if (!results.page || results_fading() || players.empty() || players.front().controller_kind != 0)
        return false;
    for (std::size_t i = 0; i < std::min(players.size(), racers.size()); ++i)
        if (!players[i].controller_kind && !racers[i].has_quit_or_finished) return false;
    auto& records = settings.track_records.at(track.index);
    bool changed = false;
    for (std::size_t i = 0; i < racers.size() && i < results.published.size(); ++i) {
        const auto& car = racers[i];
        if (results.published[i] || car.has_quit_or_finished != 1 || (i && !settings.game_splitscreen))
            continue;
        results.published[i] = true;
        const auto& name = i ? settings.driver_names[0] : settings.player1_custom_name;
        insert_time(records[0], car.race_time_snapshot, name);
        for (auto split : car.splits)
            insert_time(records[1], split, name);
        changed = true;
    }
    return changed;
}

int RaceWorldState::championship_place(std::size_t driver) const {
    auto totals = results.scores;
    if (racers.size() > totals.size()) return 0;
    for (std::size_t i = 0; i < racers.size(); ++i)
        totals[i] += points(i);
    return rd_results_rank(int(driver), int(racers.size()), totals.data());
}

void RaceWorldState::finalize_championship() {
    results.leader = 0;
    results.award_tier = settings.difficulty_tier;
    if (settings.game_mode || settings.game_splitscreen || !qualified() || !last_track() ||
        championship_place(0) != 1)
        return;
    rd_results_promote(settings.track_index, &settings.difficulty_tier,
                       &settings.menu_setting_player_count, &settings.menu_setting_player_mode);
}

bool RaceWorldState::results_fading() const {
    return results.exit != Results::none &&
           (results.exit != Results::retry || !timing.trial_ticks || timing.trial_limit);
}

void RaceWorldState::accept_results(i32& credits, int prompt) {
    const int current = results.page;
    RdResultsKeys input{
        .page = current, .limit = timing.trial_limit, .mode = settings.game_mode, .prompt = prompt,
        .credits = credits, .offer = (current == 5 && !last_track()) || (current == 7 && !qualified()),
        .selection = results.selection, .request = results.exit == Results::retry,
        .retry_ticks = timing.trial_ticks, .split = settings.game_splitscreen, .camera = results.angle,
        .cleared = 0, .revealed = results.revealed, .width = results.reveal_width,
        .active = 0, .count = int(racers.size()), .settle = 0, .paused = 0, .last = 0, .saw = 0,
    };
    rd_results_enter(&input, racers[0].finish_position, racers.size() > 1 ? racers[1].finish_position : 8);
    credits = input.credits;
    timing.trial_ticks = input.retry_ticks;
    timing.trial_limit = input.limit;
    results.angle = input.camera;
    results.revealed = input.revealed;
    results.reveal_width = input.width;
    if (input.settle) {
        update_standings();
        for (auto& r : racers) {
            if (r.has_quit_or_finished) continue;
            r.has_quit_or_finished = 1;
            r.finish_position = r.current_standing_rank;
        }
    }

    // Windows requests the even page in the input pass and draws the
    // following odd page in the same frame.
    switch (input.page) {
    case 2: results.page = 3; break;
    case 4: results.page = 5; break;
    case 6:
    case 8:
        if (input.page == current) break;
        if (qualified()) {
            results.leader = 0;
            racers[0].follow_finished = true;
            if (settings.game_splitscreen && racers.size() > 1) racers[1].follow_finished = true;
            finish_hud.frames[0] = finish_hud.frames[1] = 0;
            for (int i = 0; i < 6; ++i)
                finish_hud.timers[i] = finish_hud.timers[i + 10] = 100;
        }
        if (input.page == 8)
            results.page = 8;
        else {
            if (qualified()) finalize_championship();
            results.page = 7;
        }
        break;
    }

    if (input.limit)
        results.exit = input.request ? (current == 5 ? Results::advance : Results::retry) : Results::quit;
    else if (input.retry_ticks && input.request)
        results.exit = Results::retry;
}

std::vector<RaceWorldState::AwardLine> RaceWorldState::award_lines(int pitch, int screen_height) const {
    const int tier = results.award_tier;
    if (tier < 0 || tier > 3) return {};
    static constexpr std::string_view leagues[6][4] = {
        {"NOVICE", "AMATEUR", "PRO", "MIRROR MODE"},
        {"ANFbNGER", "FORTGESCHRITTENER", "PROFI", "SPIEGELMODUS"},
        {"PRINCIPIANTI", "DILETTANTI", "PRO", "SPECCHIO"},
        {"NOVATO", "AMATEUR", "PRO", "MODO ESPEJO"},
        {"NYBcRJAR", "AMATcR", "PRO", "SPEGEL"},
        {"DEBUTANT", "AMATEUR", "PRO", "MODE MIRROIR"}};
    static constexpr std::string_view message[6][7] = {
        {"CONGRATULATIONS!", "YOU HAVE COMPLETED THE", "%s CHAMPIONSHIP", "AT FIRST PLACE WITH",
         "AT SECOND PLACE WITH", "AT THIRD PLACE WITH", "A SCORE OF %d PTS."},
        {"SUPER!", "SIE HABEN DIE", "%s MEISTERSCHAFT", "AUF DEM ERSTEN PLATZ", "AUF DEM ZWEITEN PLATZ",
         "AUF DEM DRITTEN PLATZ", "MIT %d PUNKTEN GESCHAFFT!"},
        {"CONGRATULAZIONI!", "HAI COMPLETATO IL", "CAMPIONATO %s", "PRIMO CLASSIFICATO CON",
         "SECONDO CLASSIFICATO CON", "TERZO CLASSIFICATO CON", "UN PUNTEGGIO DI %d PUNTI"},
        {"jFELICIDADES!", "HAS COMPLETADO EL", "CAMPEONATO %s", "EN PRIMERA POSICION CON",
         "EN SEGUNDA POSICION CON", "EN TERCERA POSICION CON", "UNA PUNTUACION DE %d PTS."},
        {"GRATTIS!", "DU HAR KLARAT", "%s-NIVaN", "Pa FcRSTA PLATS", "Pa ANDRA PLATS",
         "Pa TREDJE PLATS", "MED %d PObNG."},
        {"FELICITATIONS !", "VOUS AVEZ TERMINE LE", "CHAMPIONNAT %s", "A LA PREMIERE PLACE AVEC",
         "A LA SECONDE PLACE AVEC", "A LA TROISIEME PLACE AVEC", "UN SCORE DE %d POINTS."}};
    static constexpr std::string_view next[6] = {
        "NOW TRY THE %s LEAGUE!",   "VERSUCHEN SIE JETZT DIE %s STUFE!", "ORA PROVA IL CAMPIONATO %s!",
        "AHORA PRUEBA LA LIGA %s!", "NU KAN DU PROVA %s-NIVaN!",         "ESSAYEZ LE CHAMPIONNAT %s!"};
    static constexpr std::string_view gold[6][2] = {
        {"YOU MUST ACHIEVE THE", "GOLD STATUE TO ADVANCE."},
        {"SIE MhSSEN DEN GOLD-POKAL GEWINNEN", "UM ZUR NbCHSTEN STUFE ZU GELANGEN."},
        {"PER POTER AVANZARE DEVI", "OTTENERE LA STATUA D'ORO."},
        {"DEBES OBTENER LA ESTATUA", "DE ORO PARA AVANZAR."},
        {"DU MaSTE Fa GULDSTATYETTEN", "FcR ATT FORTSbTTA."},
        {"VOUS DEVEZ ATTEINDRE LA", "STATUE D'OR POUR AVANCER."}};
    auto format = [](std::string_view pattern, std::string_view value) {
        return std::string(pattern).replace(pattern.find('%'), 2, value);
    };
    const auto lang = std::min<u32>(5u, settings.language_id);
    const int place = championship_place(0);
    const auto& line = message[lang];
    const auto score = std::to_string(results.scores[0] + points(0));
    const int x = pitch / 2 - 68, y = int(screen_height * .4);
    std::vector<AwardLine> out;
    out.reserve(7);
    out.push_back({x, y - 45, 8, std::string(line[0])});
    out.push_back({x, y - 22, 8, std::string(line[1])});
    out.push_back({x, y - 5, 8, format(line[2], leagues[lang][tier])});
    if (place >= 1 && place <= 3) out.push_back({x, y + 15, 8, std::string(line[2 + place])});
    out.push_back({x, y + 35, 8, format(line[6], score)});
    if (place == 1) {
        if (tier < 3) out.push_back({-1, y + 75, 8, format(next[lang], leagues[lang][tier + 1])});
    } else {
        out.push_back({-1, y + 65, 8, std::string(gold[lang][0])});
        out.push_back({-1, y + 80, 8, std::string(gold[lang][1])});
    }
    return out;
}

bool Engine::draw_results(const u8* screen_lookup) {
    auto& w = ctx_.world;
    auto& result = w.results;
    auto& pixels = ctx_.primary_surface.pixels;
    auto& renderer = ctx_.renderer_2d;
    const u8* const screen_lut = screen_lookup ? screen_lookup : w.raster.panel_lookup.data();
    const int pitch = ctx_.primary_surface.width;
    const int screen_height = ctx_.primary_surface.height;
    const bool high = pitch != 320;
    auto restore = [&] {
        return renderer.configure(pixels.data(), pitch, pitch, screen_height, 8) &&
               renderer.set_clip(0, 0, pitch, screen_height);
    };
    if (!restore()) return false;
    renderer.set_render_lookup(screen_lut);
    auto draw = [&](int x, int y, int slot, std::string_view label, int span = 0) {
        if (!span) span = pitch;
        const int font = w.hud_fonts[slot];
        if (label.empty()) return true;
        auto& alignment = ctx_.fonts.fonts[font].alignment;
        alignment = x < 0;
        const bool ok = ctx_.fonts.draw_text(ctx_.sprites, renderer, label, font,
                                             x < 0 ? span / 2 : x, y) == 1;
        alignment = 0;
        return ok;
    };
    const auto lang = std::min<u32>(5u, w.settings.language_id);
    const auto labels = rd_board_text(lang, result.page, w.settings.game_mode, w.settings.multiplayer_mode,
                                      result.page == 5 && w.qualified(), w.last_track());
    if (result.page == 8) {
        // The original builds both rows on a transparent indexed layer and
        // shades the race image once, after drawing the text and sprites.
        auto& g = ctx_.menu_graphics;
        auto& layer = w.raster.result_layer;
        layer.assign(320 * screen_height, 0);
        if (!renderer.configure(layer.data(), 320, 320, screen_height, 8) ||
            !renderer.set_clip(0, 0, 320, screen_height))
            return false;
        renderer.set_render_lookup(g.lookup.data());
        auto label = [&](std::string_view text, int x, int y, int width) {
            const int font = w.hud_fonts[4];
            const int size = ctx_.fonts.get_text_width(text, font);
            if (!width) width = size;
            if (x < 0) x = 147 - size / 2;
            const gfx::MenuPanel tile{x, 0, width, y, false};
            return gfx::draw_menu_panels(layer, 320, g.panel_tiles, {&tile, 1}) &&
                   ctx_.fonts.draw_text(ctx_.sprites, renderer, text, font, x + 13 + width / 2 - size / 2,
                                        y + 12) == 1;
        };
        if (!label(labels.title, -1, 1, 0)) return false;
        constexpr const char* units[] = {" PTS", " PUNKT.", " PTS", " PTS", " PObNG", " POINTS"};
        const int top = w.championship_place(1) < w.championship_place(0) ? 1 : 0;
        for (int row : {0, 1}) {
            const int driver = row ? 1 - top : top;
            const int rank = w.championship_place(driver) - 1;
            const auto& name = w.players[driver].driver_name;
            const auto end = std::find(name.begin(), name.begin() + 3, 0);
            const auto points = std::to_string(result.scores[driver] + w.points(driver)) + units[lang];
            const int mid = screen_height / 2 + (row ? 1 : -1) * (screen_height / 8);
            const int y = mid + (row ? 7 : -23);
            if (rank < 3) {
                const gfx::SpriteTransform scale{high ? 1.f : .5f, 0};
                renderer.draw_sprite(*w.raster.result_sprites, w.raster.trophies[rank],
                                     {40 * 256, (mid + (row ? 25 : -13)) * 256}, &scale);
            }
            renderer.draw_sprite(*w.raster.result_sprites, w.raster.badges[rank],
                                 {70 * 256, (y + 8) * 256});
            if (!label({name.data(), std::size_t(end - name.begin())}, 100, y, 45) ||
                !label(points, 175, y, 0))
                return false;
        }
        Race_ShadeBlit(layer.data(), 0, 0, 320, screen_height, pixels.data(), pitch / 2 - 160, 0,
                       screen_lut, 320, pitch);
        if (!restore()) return false;
        renderer.set_render_lookup(screen_lut);
        return draw(-1, screen_height - (high ? 16 : 10), high ? 8 : 7, labels.prompt);
    }
    if (result.page == 7 && result.award_tier >= 0) {
        const int place = w.championship_place(0);
        if (place <= 3)
            renderer.draw_sprite(*w.raster.result_sprites, w.raster.trophies[place - 1],
                                 {(pitch / 2 - 108) * 256, int(screen_height * 102.4)});
        for (const auto& l : w.award_lines(pitch, screen_height))
            if (!draw(l.x, l.y, l.slot, l.text)) return false;
        return draw(-1, screen_height - (high ? 20 : 10), high ? 8 : 7, labels.prompt);
    }
    if (result.page == 7 && !w.qualified()) {
        const int credits = ctx_.game.championship_credits;
        auto& atlas = *w.raster.result_sprites;
        // A confirmed retry spends the credit immediately. Keep the
        // prompt visible during the retry countdown.
        if (credits <= 0 && result.exit == RaceWorldState::Results::none && !w.timing.trial_limit) {
            const int y = int((std::sin(result.reject_phase) * screen_height * .6 - 51) * 256);
            renderer.draw_sprite(atlas, w.raster.game_over, {(pitch / 2 - 76) * 256, y});
            return true;
        }
        static constexpr std::string_view reason[6][2] = {
            {"SORRY, YOU MUST REACH THIRD", "PLACE OR BETTER TO PROCEED."},
            {"SIE MhSSEN MINDESTENS DEN DRITTEN", "PLATZ ERREICHEN UM WEITERZUKOMMEN."},
            {"CI DISPIACE, DEVI ARRIVARE ALMENO", "TERZO PER POTER CONTINUARE."},
            {"LO SIENTO, DEBES OBTENER LA TERCERA", "PLAZA O UNA MEJOR PARA CONTINUAR"},
            {"TYVbRR, DU MaSTE Na TREDJE PLATS", "ELLER BbTTRE FcR ATT Fa FORTSbTTA"},
            {"DESOLE, VOUS DEVEZ ARRIVER AU", "MOINS TROISIEME POUR CONTINUER"}};
        static constexpr std::string_view choices[6][2] = {
            {"RETRY", "QUIT"},       {"NOCHMAL", "BEENDEN"},     {"RIPROVA", "ESCI"},
            {"REINTENTAR", "SALIR"}, {"NYTT FcRScK", "AVSLUTA"}, {"REESSAYER", "QUITTER"}};
        auto& g = ctx_.menu_graphics;
        auto& layer = g.panel_layer;
        std::ranges::fill(layer, 0);
        ++g.panel_generation;
        if (!renderer.configure(layer.data(), 320, 320, 200, 8) || !renderer.set_clip(0, 0, 320, 200))
            return false;
        renderer.set_render_lookup(g.lookup.data());
        gfx::MenuPanel panels[2];
        for (int i : {0, 1}) {
            if (!draw(-1, 40 + 15 * i, 8, reason[lang][i], 320)) return false;
            panels[i] = {50, i, ctx_.fonts.get_text_width(choices[lang][i], w.hud_fonts[4]), 80, false};
        }
        if (!gfx::draw_menu_panels(layer, 320, g.panel_tiles, panels)) return false;
        for (int i : {0, 1})
            if (!draw(64, 92 + i * 19, i == result.selection ? 4 : 3, choices[lang][i])) return false;
        for (int i = 0; i < credits; ++i)
            renderer.draw_sprite(atlas, w.raster.credit, {(panels[0].width + 90 + 25 * i) * 256, 88 * 256});
        Race_ShadeBlit(layer.data(), 0, 30, 319, 140, pixels.data(), pitch / 2 - 160, screen_height / 2 - 70,
                       screen_lut, 320, pitch);
        if (!restore()) return false;
        renderer.set_render_lookup(screen_lut);
        return true;
    }
    if (!result.visible) return true;
    const bool points = result.page != 1, total = result.page == 5, pursue = w.settings.game_mode == 3;
    auto& g = ctx_.menu_graphics;
    auto& layer = w.raster.result_layer;
    layer.assign(320 * 480, 0);
    if (!renderer.configure(layer.data(), 320, 320, 480, 8) || !renderer.set_clip(0, 0, 320, 480))
        return false;
    renderer.set_render_lookup(g.lookup.data());
    auto panel = [&](int x, int y, int width) {
        const gfx::MenuPanel tile{x, 0, width, y, false};
        return gfx::draw_menu_panels(layer, 320, g.panel_tiles, {&tile, 1});
    };
    auto center = [&](std::string_view text, int x, int y, int slot = 4) {
        const int font = w.hud_fonts[slot];
        auto& alignment = ctx_.fonts.fonts[font].alignment;
        alignment = 1;
        bool ok = text.empty() || ctx_.fonts.draw_text(ctx_.sprites, renderer, text, font, x, y) == 1;
        alignment = 0;
        return ok;
    };
    const std::string_view heading = labels.title, action = labels.prompt;
    const int width = ctx_.fonts.get_text_width(heading, w.hud_fonts[4]);
    if (!panel(147 - width / 2, 1, width) || !center(heading, 160, 13)) return false;
    // Windows writes both prompt sizes into different regions of one scratch layer.
    if (!center(action, 160, 412, 7) || !renderer.configure(layer.data(), 640, 640, 240, 8) ||
        !renderer.set_clip(0, 0, 640, 240) || !center(action, 320, 211, 8) ||
        !renderer.configure(layer.data(), 320, 320, 480, 8) || !renderer.set_clip(0, 0, 320, 480))
        return false;

    unsigned row_mask = 0;
    const auto& ghost = w.replay.opponent;
    const bool rival = w.racers.size() == 1 && !ghost.records.empty();
    const double best = ghost.centiseconds * .01;
    // Windows builds every rank panel before the individual drivers finish.
    // Only the occupied ranks participate in the animated shade pass.
    const auto layout = rd_board_layout(points, pursue);
    auto& atlas = *w.raster.result_sprites;
    const int slots = int(w.racers.size()) + int(rival);
    if (slots > 6) return false;
    for (int rank = 0; rank < slots; ++rank) {
        const int y = 40 + rank * 60;
        renderer.draw_sprite(atlas, w.raster.badges[rank], {layout.badge * 256, (y + 8) * 256});
        if (!panel(layout.name_x, y, layout.name_width) ||
            (layout.score_width && !panel(layout.score_x, y, layout.score_width)))
            return false;
    }
    auto row = [&](int rank, int car, const auto& name, std::string value) {
        if (rank < 0 || rank >= 6 || car < 0 || car >= 12) return false;
        const int y = 40 + rank * 60;
        const int left = pursue ? 59 : points ? 34 : 1;
        const int right = pursue ? 211 : points ? 235 : 269;
        renderer.draw_sprite(atlas, w.raster.result_cars[car],
                             {(rank % 2 ? right : left) * 256, (y - 3) * 256});
        const auto end = std::find(name.begin(), name.begin() + 3, 0);
        if (!center({name.data(), std::size_t(end - name.begin())},
                    pursue   ? 173
                    : points ? 147
                             : 113,
                    y + 12) ||
            (!pursue && !center(value, points ? 207 : 206, y + 12)))
            return false;
        row_mask |= 1u << rank;
        return true;
    };
    RdBoardTotals scores{};
    if (total) {
        std::array<i32, 6> places{};
        for (std::size_t i = 0; i < w.racers.size(); ++i)
            places[i] = w.racers[i].finish_position;
        rd_board_totals(&scores, int(w.racers.size()), places.data(), result.scores.data());
    }
    for (std::size_t i = 0; i < w.racers.size(); ++i) {
        const auto& r = w.racers[i];
        if (!r.has_quit_or_finished || r.finish_position <= 0) continue;
        int rank = r.finish_position - 1;
        if (total) {
            if (rank >= int(w.racers.size())) return false;
            const auto& player = w.players[scores.ranked_players[rank]];
            if (!row(rank, player.car_model_id, player.driver_name, std::to_string(scores.score_work[rank + 1])))
                return false;
            continue;
        }
        if (rival) {
            rank = best <= r.race_time_snapshot;
            if (!row(1 - rank, 11, ghost.name, RacerState::clock_text(best)))
                return false;
        }
        auto value = points ? std::to_string(w.points(i))
                            : RacerState::clock_text(r.race_time_snapshot);
        if (!row(rank, w.players[i].car_model_id, w.players[i].driver_name, value)) return false;
    }
    if (rival) row_mask &= rd_ghost_rows(ghost.centiseconds, w.timing.seconds);
    rd_results_blit(layer.data(), pixels.data(), screen_lut, pitch, screen_height,
                    result.page, w.settings.game_mode, row_mask,
                    pursue ? 5 - result.revealed : result.revealed, result.reveal_width);
    if (!restore()) return false;
    renderer.set_render_lookup(screen_lut);
    return true;
}
} // namespace rd
