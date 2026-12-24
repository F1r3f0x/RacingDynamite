#include "particle_c.h"
#include <algorithm>
#include <rd/core/race/standings.h>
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
    RdCountdown state{timing.countdown, timing.finish, delta, timing.origin_ms, timing.ordering_updates,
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
    // The game clears the ordering counter at every physics sort. The trace
    // and frame scheduler also need a monotonic count of countdown ticks.
    timing.ordering_updates = state.updates;
    ++timing.updates;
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
    RdStanding rows[8]{};
    for (std::size_t i = 0; i < count; ++i) {
        const auto& r = racers[i];
        rows[i] = {r.road_section_index, r.completed_laps, r.lap_gate, r.current_standing_rank,
                   r.finish_position, r.race_time_snapshot, r.has_quit_or_finished, r.section_ticks};
    }
    rd_standings(rows, int(count), int(track.sequence.size()), settings.game_mode, timing.elapsed,
                 settings.driver_order.data(), ghost != nullptr, ghost ? ghost->progress : 0,
                 &ghost_result, &timing.ordering_updates);
    for (std::size_t i = 0; i < count; ++i) {
        racers[i].current_standing_rank = rows[i].current_standing_rank;
        racers[i].finish_position = rows[i].finish_order_group;
    }
}

int RaceWorldState::update_elimination(audio::AudioEngine* mixer) {
    if (racers.empty() || racers.size() > 8) return -1;
    RdEliminationCar cars[8]{};
    for (std::size_t i = 0; i < racers.size(); ++i) {
        const auto& r = racers[i];
        cars[i] = {r.completed_laps, r.has_quit_or_finished, r.current_standing_rank,
                   r.finish_position, r.eliminated || r.elimination_frame != 0, {}, 0, r.pos_y, 0, r.pos_x, r.pos_z};
        if (i < physics.size()) {
            cars[i].rear_x = physics[i].rear_point[0];
            cars[i].rear_z = physics[i].rear_point[1];
        }
        if (i < players.size()) std::ranges::copy(players[i].driver_name, cars[i].name);
    }
    RdElimination state{pursuit.remaining, packets.event, packets.quitting, results.angle,
                        results.debounce, timing.finish, {finish_hud.age[0], finish_hud.age[1]}};
    struct Context {
        RaceWorldState& world;
        audio::AudioEngine* mixer;
    } context{*this, mixer};
    const RdEliminationEffects effects{
        &context,
        [](void* data, const SceneryParticle* packet) {
            const int index = packet->vel_x;
            auto& world = static_cast<Context*>(data)->world;
            auto& car = world.racers[index];
            car.wrecked = true;
            car.reset_to_road = false;
            RaceParticle wreck;
            wreck.kind = static_cast<RaceParticle::Kind>(packet->type);
            wreck.racer = index;
            wreck.position = {packet->pos_x, packet->pos_y, packet->pos_z};
            wreck.age = packet->vel_y;
            wreck.lifetime = packet->vel_z;
            wreck.drag = packet->drag;
            if (world.publish_particle(wreck)) car.speed_metric = 0;
            car.eliminated = true;
            car.elimination_frame = 1;
        },
        [](void* data, i32 bank, i32 group, i32 sample, i32 loops, i32 volume, i32 frequency,
           i32 priority, float x, float z) {
            auto& ctx = *static_cast<Context*>(data);
            if (ctx.mixer) ctx.world.play_spatial(*ctx.mixer, bank, group, sample, loops, volume,
                                                  frequency, priority, x, z);
        },
        [](void* data, const char* text, i32 duration, i32 interval, i32 target) {
            static_cast<Context*>(data)->world.notify(text, duration, interval, target);
        }};
    const int victim = rd_eliminate(&state, cars, int(racers.size()), settings.game_splitscreen,
                                    settings.multiplayer_mode, std::min<u32>(5u, settings.language_id), &effects);
    if (victim < 0) return -1;
    for (std::size_t i = 0; i < racers.size(); ++i) {
        racers[i].has_quit_or_finished = cars[i].done;
        racers[i].finish_position = cars[i].place;
    }
    packets.event = state.event;
    packets.quitting = state.quitting;
    results.angle = state.angle;
    results.debounce = state.debounce;
    timing.finish = state.timer;
    finish_hud.age[0] = state.shake[0];
    finish_hud.age[1] = state.shake[1];
    pursuit.remaining = state.remaining;
    pursuit.last = victim;
    return victim;
}
} // namespace rd
