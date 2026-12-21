#include <algorithm>
#include <rd/core/engine.hpp>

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
    results.cinematic = timing.finish >= 120 && results.page != 7 && !racers.empty() &&
                        racers.front().has_quit_or_finished == 1 &&
                        (!settings.game_splitscreen ||
                         (racers.size() > 1 && racers[1].has_quit_or_finished == 1));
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
        else
            results.page = 7;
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
    for (int y = 8; y < 193; ++y)
        std::fill_n(pixels.begin() + y * 320 + 8, 304, 0);
    if (result.page == 7 && !w.qualified()) {
        if (!draw(-1, 35, 4, "NOT QUALIFIED")) return false;
        if (ctx_.game.championship_credits && !draw(-1, 91, result.selection ? 3 : 4, "RETRY"))
            return false;
        return draw(-1, 116, result.selection || !ctx_.game.championship_credits ? 4 : 3, "QUIT");
    }
    bool total = result.page >= 5;
    if (!draw(-1, 13, 4, total ? "TOTAL SCORE" : result.page == 3 ? "TRACK SCORE" : title[lang]))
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
    std::string_view prompt = again[lang];
    if (!w.settings.game_mode)
        prompt =
            result.page == 5 && !w.last_track() ? "PRESS RETURN TO ADVANCE" : "PRESS RETURN TO CONTINUE";
    return draw(-1, 177, 7, prompt);
}
} // namespace rd
