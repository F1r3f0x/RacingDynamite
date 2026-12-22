#include <algorithm>
#include <rd/core/context.hpp>
#include <rd/core/hal/game_time.h>

namespace rd {
f64 RaceTiming::sample(PlatformState& p, i32 mode) {
    RdRaceClock clock{p.timer_frame_delta_accumulator, seconds, p.timer_frame_rate_estimate,
                      rate_sum, samples, origin_ms};
    const auto delta = rd_timer_delta(&clock, p.last_frame_time_ms, p.race_paused, mode == 3 || mode == 4 ? mode : 2);
    p.timer_frame_delta_accumulator = clock.accumulator;
    p.timer_frame_rate_estimate = clock.rate;
    rate_sum = clock.sum;
    samples = clock.count;
    origin_ms = clock.origin;
    seconds = clock.seconds;
    return delta;
}

void RaceWorldState::reset_racer_timing(u32 now) {
    timing.origin_ms = now;
    if (racers.empty()) return;
    timing.track_best = settings.track_records.at(track.index)[1].times[0];
    for (auto& r : racers) {
        r.race_time_snapshot = 0;
        r.lap_best = 0;
        r.splits.fill(0);
    }
}

void RaceWorldState::begin_countdown(PlatformState& p) {
    notifications = {};
    timing = {};
    rd_finish_reset(&finish_hud);
    timing.sample(p, settings.multiplayer_mode);
    reset_racer_timing(p.last_frame_time_ms);
    timing.active = true;
}

bool RaceWorldState::advance_clock(PlatformState& p, hal::Palette256& palette) {
    const auto delta = timing.sample(p, settings.multiplayer_mode);
    const bool network = settings.multiplayer_mode == 3 || settings.multiplayer_mode == 4;
    if ((p.race_paused && !network) || delta < 1.) return false;
    timing.delta = delta;
    timing.elapsed += delta;
    std::array<RdLapClock, 8> rows;
    if (racers.size() > rows.size()) return false;
    for (std::size_t i = 0; i < racers.size(); ++i) {
        auto& r = racers[i];
        rows[i] = {r.completed_laps, r.has_quit_or_finished, r.lap_start,
                   &r.race_time_snapshot, &r.lap_elapsed};
    }
    RdCountdown state{timing.countdown, timing.finish, delta, timing.origin_ms, timing.updates,
                      timing.skip, timing.trial_ticks, timing.trial_limit, timing.merged_view,
                      racers.empty() ? 0 : racers.front().start_signal};
    struct Restart {
        RaceWorldState& world;
        PlatformState& platform;
    } context{*this, p};
    auto restart = [](void* data) {
        auto& [world, platform] = *static_cast<Restart*>(data);
        world.timing.sample(platform, world.settings.multiplayer_mode);
        world.reset_racer_timing(platform.last_frame_time_ms);
        return world.timing.seconds;
    };
    rd_countdown(&state, p.last_frame_time_ms, settings.game_splitscreen, settings.game_mode,
                 int(racers.size()), rows.data(), timing.seconds, restart, &context);
    timing.countdown = state.countdown;
    timing.origin_ms = state.origin;
    timing.updates = state.updates;
    timing.skip = state.skip;
    timing.trial_ticks = state.trials;
    timing.trial_limit = state.limit;
    if (state.merged && !timing.merged_view) {
        scene.weather.restore_resolution_palette(palette, settings.game_splitscreen);
        raster.display_dirty = true;
    }
    timing.merged_view = state.merged;
    if (!racers.empty()) racers.front().start_signal = state.signal;
    return true;
}
} // namespace rd

namespace rd {
// Race_RecalculateStandings (0x440c90). Score arithmetic wraps before
// comparison as signed 32-bit values. Ties keep the original racer order.
void RaceWorldState::update_standings(const formats::GstCaptureRecord* ghost) {
    const auto count = racers.size();
    if (!count || count > settings.driver_order.size()) return;
    const bool early = timing.elapsed < 250;
    const auto nodes = u32(track.sequence.size());
    std::array<i32, 8> scores{};
    std::array<std::size_t, 8> order{};
    bool tied = false;
    for (std::size_t i = 0; i < count; ++i) {
        auto& r = racers[i];
        const u32 lap = (nodes + 10) * u32(r.completed_laps);
        u32 score = lap * 30 + u32(r.section_ticks);
        if (!r.has_quit_or_finished) {
            const auto node =
                r.road_section_index < 0 ? 0u - u32(r.road_section_index) : u32(r.road_section_index);
            if (i32(node) < i32(nodes / 4) || r.lap_gate) score += node * 30;
        } else {
            if (settings.game_mode == 3)
                score -= u32(r.finish_position) * 300;
            else
                score += (u32(count) - u32(r.finish_position)) * 300 - (early ? 11 : 0);
            for (std::size_t j = 0; j < i; ++j)
                if (r.has_quit_or_finished == 1 && racers[j].has_quit_or_finished == 1 &&
                    racers[j].finish_position == r.finish_position)
                    tied = true;
        }
        scores[i] = i32(score);
        order[i] = i;
    }
    for (auto pass = count - 1; pass > 0; --pass)
        for (std::size_t j = 0; j < pass; ++j)
            if (scores[order[j]] < scores[order[j + 1]]) std::swap(order[j], order[j + 1]);
    const auto best = scores[order[0]];
    for (std::size_t i = 0; i < count; ++i)
        racers[order[i]].current_standing_rank = i32(i + 1);

    // A single tied finish reassigns finish groups across the entire field.
    // The new groups only affect the progress ordering on the next step.
    if (tied) {
        for (std::size_t i = 0; i < count; ++i)
            order[i] = i;
        for (auto pass = count - 1; pass > 0; --pass)
            for (std::size_t j = 0; j < pass; ++j)
                if (!(racers[order[j + 1]].race_time_snapshot >= racers[order[j]].race_time_snapshot))
                    std::swap(order[j], order[j + 1]);
        for (std::size_t i = 0; i < count; ++i)
            racers[order[i]].finish_position = i32(i + 1);
    }
    if (racers[0].has_quit_or_finished) return;
    if (early)
        for (std::size_t i = 0; i < count; ++i)
            racers[i].current_standing_rank = settings.driver_order[i] + 1;
    if (ghost) {
        const bool behind = best < ghost->progress;
        racers[0].current_standing_rank = behind ? 2 : 1;
        ghost_result = behind ? 1 : 2;
    }
}
} // namespace rd

namespace rd {
// Race_UpdateElimination (0x423620). The sole active car behind the
// leading lap count loses its current place. Equal lap counts are safe.
int RaceWorldState::update_elimination() {
    int best = 0;
    for (auto& r : racers)
        if (!r.has_quit_or_finished) best = std::max(best, r.completed_laps);
    int victim = -1;
    for (std::size_t i = 0; i < racers.size(); ++i) {
        auto& r = racers[i];
        if (r.has_quit_or_finished || r.completed_laps >= best) continue;
        if (victim >= 0) return -1;
        victim = int(i);
    }
    if (victim < 0 || racers[victim].eliminated) return -1;
    auto& out = racers[victim];
    out.eliminated = true;
    out.elimination_frame = 1;
    out.reset_to_road = false;
    out.wrecked = true;
    out.has_quit_or_finished = 1;
    out.finish_position = out.current_standing_rank;
    pursuit.last = victim;
    if (std::size_t(victim) < players.size()) {
        constexpr const char* suffix[] = {" IS OUT", " IST AUSGESCHIEDEN", " \310 FUORI", " ESTA FUERA",
                                          " bR UTE", " EST ELIMINE"};
        const auto& name = players[victim].driver_name;
        std::string message(name.begin(), std::ranges::find(name, 0));
        message += suffix[std::min(5u, settings.language_id)];
        if (settings.game_splitscreen) {
            notify(message, 80, 8, 0);
            notify(message, 80, 8, 1);
        } else {
            notify(message, 80, 8, -1);
        }
    }
    pursuit.play_sound = true;
    bool local_done = racers[0].has_quit_or_finished &&
                      (!settings.game_splitscreen || (racers.size() > 1 && racers[1].has_quit_or_finished));
    if (local_done && timing.finish < 0) {
        timing.finish = 0;
        finish_hud.age[0] = finish_hud.age[1] = 0;
    }
    if (--pursuit.remaining == 1) {
        for (std::size_t i = 0; i < racers.size(); ++i) {
            auto& r = racers[i];
            if (!r.has_quit_or_finished) {
                r.has_quit_or_finished = 1;
                r.finish_position = r.current_standing_rank;
                if (timing.finish < 0) {
                    timing.finish = 0;
                    if (i < 2) finish_hud.age[i] = 0;
                }
            }
        }
    }
    if (victim == 0 || (victim == 1 && settings.game_splitscreen)) {
        begin_finish();
        finish_hud.age[victim] = 0;
    }
    return victim;
}
} // namespace rd
