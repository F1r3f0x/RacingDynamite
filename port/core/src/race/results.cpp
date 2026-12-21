#include <algorithm>
#include <rd/core/engine.hpp>
#include <rd/core/gfx/menu_panel.hpp>

namespace rd {
bool RaceWorldState::qualified() const {
    auto top = [&](int i) { return racers[i].finish_position > 0 && racers[i].finish_position <= 3; };
    return top(0) || (settings.game_splitscreen && racers.size() > 1 && top(1));
}
bool RaceWorldState::last_track() const {
    return settings.track_index >= std::min(6, 4 + settings.difficulty_tier);
}
int RaceWorldState::points(std::size_t index) const {
    constexpr int award[] = {0, 10, 7, 5, 3, 2, 1};
    int place = racers[index].finish_position;
    return place > 0 && place <= 6 ? award[place] : 0;
}

// The retail viewport advances from exactly zero, including the frame that
// starts the timer. Both split-screen drivers must finish before results.
void RaceWorldState::update_results() {
    results.cinematic =
        timing.finish >= 120 && results.page != 7 && !racers.empty() &&
        racers.front().has_quit_or_finished == 1 &&
        (!settings.game_splitscreen || (racers.size() > 1 && racers[1].has_quit_or_finished == 1));
    if (results.cinematic && results.angle == 3) update_finish_leader();
    if (timing.finish >= 0 && timing.finish < 120) timing.finish += timing.delta;
    if (results.exit != Results::none) {
        results.fade = int(results.fade - timing.delta);
        return;
    }
    if (timing.finish < 120 || racers.empty() || !racers[0].has_quit_or_finished ||
        (settings.game_splitscreen && (racers.size() < 2 || !racers[1].has_quit_or_finished)))
        return;
    if (!results.page) results.page = 1;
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
    if (!results.page || players.empty() || players.front().controller_kind != 0) return false;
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
    const int total = results.scores[driver] + points(driver);
    int place = 1;
    for (std::size_t i = 0; i < racers.size(); ++i) {
        const int other = results.scores[i] + points(i);
        if (other > total || (other == total && i < driver)) ++place;
    }
    return place;
}

void RaceWorldState::finalize_championship() {
    results.leader = 0;
    results.award_tier = settings.difficulty_tier;
    if (settings.game_mode || settings.game_splitscreen || !qualified() || !last_track() ||
        championship_place(0) != 1)
        return;
    auto& tier = settings.difficulty_tier;
    if (tier == 3) {
        settings.menu_setting_player_mode = 1;
    } else {
        ++tier;
        settings.menu_setting_player_count = std::max(settings.menu_setting_player_count, u32(tier));
    }
}

void RaceWorldState::accept_results(int credits) {
    switch (results.page) {
    case 1:
        results.cycle_camera();
        results.page = 3;
        break;
    case 3:
        if (!qualified()) {
            results.page = 7;
            break;
        }
        results.cycle_camera();
        update_standings();
        for (auto& r : racers)
            if (!r.has_quit_or_finished) {
                r.has_quit_or_finished = 1;
                r.finish_position = r.current_standing_rank;
            }
        results.page = 5;
        break;
    case 5:
        if (!last_track())
            results.exit = Results::advance;
        else if (settings.game_splitscreen)
            results.page = 8;
        else {
            finalize_championship();
            results.page = 7;
        }
        break;
    case 7:
        results.exit = (!qualified() && credits > 0 && !results.selection) ? Results::retry : Results::quit;
        break;
    case 8: results.exit = Results::quit; break;
    }
}

bool Engine::draw_results() {
    auto& w = ctx_.world;
    auto& result = w.results;
    auto& pixels = ctx_.primary_surface.pixels;
    auto& renderer = ctx_.renderer_2d;
    if (!renderer.configure(pixels.data(), 320, 320, 200, 8) || !renderer.set_clip(0, 0, 320, 200))
        return false;
    renderer.set_render_lookup(w.raster.panel_lookup.data());
    auto draw = [&](int x, int y, int slot, std::string_view label) {
        int font = w.hud_fonts[slot];
        // Keep long localized award lines inside the 320-pixel viewport.
        if (slot == 8 && ctx_.fonts.get_text_width(label, font) > 320 - std::max(0, x))
            font = w.hud_fonts[7];
        if (label.empty()) return true;
        if (x < 0) x = 160 - ctx_.fonts.get_text_width(label, font) / 2;
        return ctx_.fonts.draw_text(ctx_.sprites, renderer, label, font, x, y) == 1;
    };
    constexpr const char* title[] = {"TRACK RESULTS", "STRECKENERGEBNISSE", "RISULTATI",
                                     "RESULTADO",     "BANRESULTAT",        "RESULTATS DU CIRCUIT"};
    constexpr const char* again[] = {
        "PLAY TRACK AGAIN? (Y/N)",   "NOCHMAL FAHREN? (J/N)",   "VUOI RIGIOCARE SULLA STESSA PISTA? (S/N)",
        "iCOMPETIR OTRA VEZ? (S/N)", "SPELA BANAN IGEN? (J/N)", "RECOMMENCER LE CIRCUIT? (O/N)"};
    auto lang = std::min(5u, w.settings.language_id);
    static constexpr std::string_view prompt[6] = {
        "PRESS RETURN TO CONTINUE",       "ENTER DRhCKEN",
        "PREMI INVIO PER CONTINUARE",     "PULSA INTRO PARA CONTINUAR",
        "TRYCK RETURN FcR ATT FORTSbTTA", "APPUYEZ SUR ENTREE POUR CONTINUER"};
    static constexpr std::string_view totals[] = {"TOTAL SCORE",      "PUNKTE GESAMT", "PUNTEGGIO TOTALE",
                                                  "PUNTUACIeN TOTAL", "TOTAL PObNG",   "SCORE TOTAL"};
    if (result.page == 8) {
        // The original builds both rows on a transparent indexed layer and
        // shades the race image once, after drawing the text and sprites.
        auto& g = ctx_.menu_graphics;
        auto& layer = g.panel_layer;
        std::ranges::fill(layer, 0);
        if (!renderer.configure(layer.data(), 320, 320, 200, 8) || !renderer.set_clip(0, 0, 320, 200))
            return false;
        renderer.set_render_lookup(g.lookup.data());
        auto label = [&](std::string_view text, int x, int y, int width) {
            const int font = g.fonts[1];
            const int size = ctx_.fonts.get_text_width(text, font);
            if (!width) width = size;
            if (x < 0) x = 147 - size / 2;
            const gfx::MenuPanel tile{x, 0, width, y, false};
            return gfx::draw_menu_panels(layer, 320, g.panel_tiles, {&tile, 1}) &&
                   ctx_.fonts.draw_text(ctx_.sprites, renderer, text, font, x + 13 + width / 2 - size / 2,
                                        y + 12) == 1;
        };
        if (!label(totals[lang], -1, 1, 0)) return false;
        constexpr const char* units[] = {" PTS", " PUNKT.", " PTS", " PTS", " PObNG", " POINTS"};
        const int top = w.championship_place(1) < w.championship_place(0) ? 1 : 0;
        for (int row : {0, 1}) {
            const int driver = row ? 1 - top : top;
            const int rank = w.championship_place(driver) - 1;
            const auto& name = w.players[driver].driver_name;
            const auto end = std::find(name.begin(), name.begin() + 3, 0);
            const auto points = std::to_string(result.scores[driver] + w.points(driver)) + units[lang];
            const int y = row ? 132 : 52;
            if (rank < 3) {
                const gfx::SpriteTransform half{.5f, 0};
                renderer.draw_sprite(*w.raster.result_sprites, w.raster.trophies[rank],
                                     {40 * 256, (row ? 150 : 62) * 256}, &half);
            }
            renderer.draw_sprite(*w.raster.result_sprites, w.raster.badges[rank],
                                 {70 * 256, (y + 8) * 256});
            if (!label({name.data(), std::size_t(end - name.begin())}, 100, y, 45) ||
                !label(points, 175, y, 0))
                return false;
        }
        for (std::size_t i = 0; i < pixels.size(); ++i)
            pixels[i] = w.raster.panel_lookup[256 * layer[i] + pixels[i]];
        if (!renderer.configure(pixels.data(), 320, 320, 200, 8) || !renderer.set_clip(0, 0, 320, 200))
            return false;
        renderer.set_render_lookup(w.raster.panel_lookup.data());
        return draw(-1, 190, 7, prompt[lang]);
    }
    if (result.page == 7 && result.award_tier >= 0) {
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
        const int tier = result.award_tier;
        const int place = w.championship_place(0);
        if (place <= 3)
            renderer.draw_sprite(*w.raster.result_sprites, w.raster.trophies[place - 1],
                                 {52 * 256, 80 * 256});
        auto format = [](std::string_view pattern, std::string_view value) {
            return std::string(pattern).replace(pattern.find('%'), 2, value);
        };
        const auto& line = message[lang];
        auto points = std::to_string(result.scores[0] + w.points(0));
        if (!draw(92, 35, 8, line[0]) || !draw(92, 58, 8, line[1]) ||
            !draw(92, 75, 8, format(line[2], leagues[lang][tier])) ||
            (place <= 3 && !draw(92, 95, 8, line[2 + place])) || !draw(92, 115, 8, format(line[6], points)))
            return false;
        if (place == 1) {
            if (tier < 3 && !draw(-1, 155, 8, format(next[lang], leagues[lang][tier + 1]))) return false;
        } else if (!draw(-1, 145, 8, gold[lang][0]) || !draw(-1, 160, 8, gold[lang][1]))
            return false;
        return draw(-1, 190, 7, prompt[lang]);
    }
    for (int y = 8; y < 193; ++y)
        std::fill_n(pixels.begin() + y * 320 + 8, 304, 0);
    if (result.page == 7 && !w.qualified()) {
        if (!draw(-1, 35, 4, "NOT QUALIFIED")) return false;
        if (ctx_.game.championship_credits && !draw(-1, 91, result.selection ? 3 : 4, "RETRY"))
            return false;
        return draw(-1, 116, result.selection || !ctx_.game.championship_credits ? 4 : 3, "QUIT");
    }
    bool total = result.page >= 5;
    if (!draw(-1, 13, 4, total ? totals[lang] : result.page == 3 ? "TRACK SCORE" : title[lang]))
        return false;
    std::vector<std::size_t> order;
    for (std::size_t i = 0; i < w.racers.size(); ++i)
        if (w.racers[i].has_quit_or_finished) order.push_back(i);
    auto score = [&](std::size_t i) { return result.scores[i] + w.points(i); };
    std::stable_sort(order.begin(), order.end(), [&](auto a, auto b) {
        return total ? score(a) > score(b) : w.racers[a].finish_position < w.racers[b].finish_position;
    });
    int row = 0;
    for (auto i : order) {
        auto& r = w.racers[i];
        auto& name = w.players[i].driver_name;
        int place = total ? row + 1 : r.finish_position;
        int y = 42 + (place - 1) * 21;
        std::string value = result.page == 1 ? r.clock_text(r.race_time_snapshot)
                                             : std::to_string(total ? score(i) : w.points(i));
        if (!draw(28, y, 6, std::to_string(place)) ||
            !draw(
                59, y, !i || (i == 1 && w.settings.game_splitscreen) ? 4 : 3,
                {name.data(), std::size_t(std::find(name.begin(), name.begin() + 3, 0) - name.begin())}) ||
            !draw(149, y, 6, value))
            return false;
        ++row;
    }
    std::string_view action = again[lang];
    if (!w.settings.game_mode)
        action =
            result.page == 5 && !w.last_track() ? "PRESS RETURN TO ADVANCE" : "PRESS RETURN TO CONTINUE";
    return draw(-1, 177, 7, action);
}
} // namespace rd
