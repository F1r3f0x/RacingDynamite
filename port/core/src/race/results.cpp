#include <algorithm>
#include <cmath>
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
    if (results.page == 7 && results.reject_phase < 1.57) results.reject_phase += .1;
    if (results.page >= 6 || timing.trial_limit) return;
    results.reveal_width += 10;
    if (results.reveal_width > 319) {
        results.reveal_width = 319;
        int count =
            std::ranges::count_if(racers, [](const auto& r) { return r.has_quit_or_finished == 1; });
        if (!replay.opponent.records.empty() && timing.seconds > replay.opponent.centiseconds / 100)
            ++count;
        if (results.revealed + 1 < count) {
            ++results.revealed;
            results.reveal_width = 0;
        }
    }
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
        results.revealed = int(racers.size()) - 1;
        results.reveal_width = 319;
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
    auto& surface = ctx_.primary_surface;
    if (surface.width == 320) return draw_results_layer();
    // The results artwork is authored in a centered 320 by 200 rectangle.
    std::vector<u8> background(320 * 200);
    const int origin = (surface.height / 2 - 100) * surface.width + surface.width / 2 - 160;
    for (int y = 0; y < 200; ++y)
        std::copy_n(surface.pixels.data() + origin + y * surface.width, 320, background.data() + y * 320);
    surface.pixels.swap(background);
    const bool ok = draw_results_layer();
    surface.pixels.swap(background);
    for (int y = 0; y < 200; ++y)
        std::copy_n(background.data() + y * 320, 320, surface.pixels.data() + origin + y * surface.width);
    return ok && ctx_.renderer_2d.configure(surface.pixels.data(), surface.width, surface.width,
                                            surface.height, 8);
}

bool Engine::draw_results_layer() {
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
    if (result.page == 7 && !w.qualified()) {
        const int credits = ctx_.game.championship_credits;
        auto& atlas = *w.raster.result_sprites;
        if (credits <= 0) {
            const int y = int((std::sin(result.reject_phase) * 120 - 51) * 256);
            renderer.draw_sprite(atlas, w.raster.game_over, {84 * 256, y});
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
        if (!renderer.configure(layer.data(), 320, 320, 200, 8) || !renderer.set_clip(0, 0, 320, 200))
            return false;
        renderer.set_render_lookup(g.lookup.data());
        gfx::MenuPanel panels[2];
        for (int i : {0, 1}) {
            if (!draw(-1, 40 + 15 * i, 8, reason[lang][i])) return false;
            panels[i] = {50, i, ctx_.fonts.get_text_width(choices[lang][i], g.fonts[1]), 80, false};
        }
        if (!gfx::draw_menu_panels(layer, 320, g.panel_tiles, panels)) return false;
        for (int i : {0, 1})
            if (!draw(64, 92 + i * 19, i == result.selection ? 4 : 3, choices[lang][i])) return false;
        for (int i = 0; i < credits; ++i)
            renderer.draw_sprite(atlas, w.raster.credit, {(panels[0].width + 90 + 25 * i) * 256, 88 * 256});
        for (int y = 30; y < 140; ++y)
            for (int x = 0; x < 319; ++x) {
                const auto i = 320 * y + x;
                pixels[i] = w.raster.panel_lookup[256 * layer[i] + pixels[i]];
            }
        if (!renderer.configure(pixels.data(), 320, 320, 200, 8) || !renderer.set_clip(0, 0, 320, 200))
            return false;
        renderer.set_render_lookup(w.raster.panel_lookup.data());
        return true;
    }
    if (!result.visible) return true;
    static constexpr std::string_view trackscore[] = {
        "TRACK SCORE", "STRECKENERGEBNIS", "PUNTEGGIO", "PUNTUACION", "BANPObNG", "SCORE DU CIRCUIT"};
    static constexpr std::string_view completed[] = {
        "YOU HAVE COMPLETED THIS DIFFICULTY LEVEL! PRESS RETURN",
        "SEHR GUT! SIE HABEN DIESEN SCHWIERIGKEITSGRAD GEMEISTERT!",
        "BRAVO! HAI COMPLETATO QUESTO DIFFICILE LIVELLO!",
        "jBIEN HECHO HAS COMPLETADO ESTE DIFICIL NIVEL! PULSA INTRO",
        "DU HAR KLARAT DENNA NIVa! TRYCK RETURN",
        "VOUS AVEZ TERMINE CE NIVEAU DE DIFFICULTE! APPUYEZ SUR ENTREE"};
    static constexpr std::string_view advance[] = {
        "WELL DONE! PRESS RETURN TO ADVANCE TO NEXT TRACK",
        "MIT ENTER GEHT\264S ZUR NbCHSTEN STRECKE",
        "PREMI INVIO PER ACCEDERE ALLA PISTA SUCCESSIVA",
        "PULSA INTRO PARA AVANZAR A LA SIGUIENTE PISTA",
        "BRA GJORT! TRYCK RETURN FcR ATT KOMMA TILL NbSTA BANA",
        "APPUYEZ SUR ENTREE POUR AVANCER JUSQU'AU CIRCUIT SUIVANT"};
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
    auto center = [&](std::string_view text, int x, int y, int slot = 1) {
        const auto font = g.fonts[slot];
        return text.empty() || ctx_.fonts.draw_text(ctx_.sprites, renderer, text, font,
                                                    x - ctx_.fonts.get_text_width(text, font) / 2, y) == 1;
    };
    const auto heading = total ? totals[lang] : points ? trackscore[lang] : std::string_view(title[lang]);
    const int width = ctx_.fonts.get_text_width(heading, g.fonts[1]);
    std::string_view action = w.settings.game_mode ? again[lang] : prompt[lang];
    if (total && w.qualified()) action = w.last_track() ? completed[lang] : advance[lang];
    if (!panel(147 - width / 2, 1, width) || !center(heading, 160, 13) || !center(action, 160, 412, 4))
        return false;

    // The scoreboard keeps rows 60 pixels apart so the tall alternating
    // car portraits can overlap vertically on the 25-pixel display grid.
    auto blit = [&](int x, int end, int y, int height, int dest) {
        for (int row = 0; row < height; ++row)
            for (int col = x; col < end; ++col) {
                auto& bg = pixels[(dest + row) * 320 + col];
                bg = w.raster.panel_lookup[layer[(y + row) * 320 + col] * 256 + bg];
            }
    };
    blit(0, 320, 8, 29, 0);
    blit(0, 320, 412, 8, 192);
    const auto& ghost = w.replay.opponent;
    const bool rival = w.racers.size() == 1 && !ghost.records.empty();
    const double best = ghost.centiseconds * .01;
    auto row = [&](int rank, int car, const auto& name, std::string value) {
        if (rank < 0 || rank >= 6 || car < 0 || car >= 12) return false;
        const int y = 40 + rank * 60, dest = 19 + rank * 25;
        const int badge = pursue ? 112 : points ? 86 : 52;
        const int left = pursue ? 59 : points ? 34 : 1;
        const int right = pursue ? 211 : points ? 235 : 269;
        auto& atlas = *w.raster.result_sprites;
        renderer.draw_sprite(atlas, w.raster.badges[rank], {badge * 256, (y + 8) * 256});
        if (!panel(pursue   ? 139
                   : points ? 115
                            : 79,
                   y, 40) ||
            (!pursue && !panel(points ? 183 : 146, y, points ? 22 : 95)))
            return false;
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
        const int step = pursue ? 5 - rank : rank;
        if (step == result.revealed) blit(0, result.reveal_width, y - 7, 54, dest);
        if (step < result.revealed) {
            if (rank % 2)
                blit(pursue ? 205 : points ? 237 : 270, pursue ? 265 : points ? 290 : 320, y - 7, 54, dest);
            else
                blit(pursue ? 55 : points ? 30 : 0, pursue ? 115 : points ? 80 : 50, y - 7, 54, dest);
            blit(pursue ? 105 : points ? 80 : 50, pursue ? 215 : points ? 237 : 270, y + 8, 24, dest + 15);
        }
        return true;
    };
    for (std::size_t i = 0; i < w.racers.size(); ++i) {
        const auto& r = w.racers[i];
        if (!r.has_quit_or_finished || r.finish_position <= 0) continue;
        int rank = total ? w.championship_place(i) - 1 : r.finish_position - 1;
        if (rival) {
            rank = best <= r.race_time_snapshot;
            if ((rank || w.timing.seconds >= ghost.centiseconds / 100) &&
                !row(1 - rank, 11, ghost.name, RacerState::clock_text(best)))
                return false;
        }
        auto value = points ? std::to_string((total ? result.scores[i] : 0) + w.points(i))
                            : RacerState::clock_text(r.race_time_snapshot);
        if (!row(rank, w.players[i].car_model_id, w.players[i].driver_name, value)) return false;
    }
    if (!renderer.configure(pixels.data(), 320, 320, 200, 8) || !renderer.set_clip(0, 0, 320, 200))
        return false;
    renderer.set_render_lookup(w.raster.panel_lookup.data());
    return true;
}
} // namespace rd
