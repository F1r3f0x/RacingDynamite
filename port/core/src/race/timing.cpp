#include <algorithm>
#include <rd/core/context.hpp>

namespace rd {
namespace {
// VC4.2 truncates to a signed 64-bit integer, then keeps the low word.
i32 truncate(f64 value) { return i32(u32(i64(value))); }
} // namespace

f64 RaceTiming::sample(PlatformState& p) {
    const auto now = p.last_frame_time_ms;
    const double scaled = i32(now) * 0.036;
    const double elapsed = scaled - p.timer_frame_delta_accumulator;
    if (elapsed < 1.) return elapsed;
    p.timer_frame_delta_accumulator = scaled;
    p.timer_frame_rate_estimate = i32(36. / elapsed);
    rate_sum += u32(p.timer_frame_rate_estimate);
    ++samples;
    if (p.race_paused == 1) origin_ms = u32(truncate(i32(origin_ms) + elapsed * 27.77777777777778));
    seconds = i32(now - origin_ms) * 0.001;
    return std::min(elapsed, 10.799999999999999);
}

void RaceWorldState::reset_racer_timing(u32 now) {
    timing.origin_ms = now;
    timing.track_best = settings.track_records.at(track.index)[1].times[0];
    for (auto& r : racers) {
        r.race_time_snapshot = 0;
        r.lap_best = 0;
        r.splits.fill(0);
    }
}

void RaceWorldState::begin_countdown(PlatformState& p) {
    timing = {};
    timing.sample(p);
    reset_racer_timing(p.last_frame_time_ms);
    timing.active = true;
}

bool RaceWorldState::advance_clock(PlatformState& p) {
    const auto delta = timing.sample(p);
    if (p.race_paused || delta < 1.) return false;
    timing.delta = delta;
    timing.elapsed += delta;
    if (timing.countdown > -1.) {
        const auto now = p.last_frame_time_ms;
        timing.countdown = i32(now - timing.origin_ms) * 0.036;
        if (timing.countdown >= 200. || timing.skip == 1) {
            if (timing.countdown < 200.) {
                timing.origin_ms = u32(truncate(i32(now) - 5555.555555555556));
            } else {
                timing.sample(p);
                reset_racer_timing(now);
            }
            timing.countdown = -1.;
            timing.skip = 2;
            racers.at(0).start_signal = 10;
        }
    }
    ++timing.updates;
    for (auto& r : racers) {
        if (r.has_quit_or_finished || (settings.game_mode != 3 && r.completed_laps >= 3)) continue;
        r.race_time_snapshot = timing.seconds;
        r.lap_elapsed = timing.seconds - r.lap_start;
    }
    if (settings.game_splitscreen == 1 && racers.size() >= 2 && racers[0].has_quit_or_finished == 1 &&
        racers[1].has_quit_or_finished == 1 && timing.finish >= 120.)
        timing.merged_view = true;
    if (timing.trial_ticks > 0) {
        timing.trial_ticks = truncate(timing.trial_ticks + delta);
        if (timing.trial_ticks > 20) timing.trial_limit = true;
    }
    return true;
}
} // namespace rd
