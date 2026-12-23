#include <rd/enhanced/enhanced_clock.hpp>

#include <algorithm>

namespace rd::enhanced {

void EnhancedClock::set_frozen(bool frozen) noexcept {
    if (frozen && !frozen_) {
        accumulator_ns_ = 0;
    }
    frozen_ = frozen;
}

void EnhancedClock::advance_realtime_ns(u64 dt_ns) noexcept {
    if (frozen_) return;
    sim_ns_ += std::min(dt_ns, kMaxRealtimeFrameNs);
}

int EnhancedClock::accumulate_race_ns(u64 dt_ns) noexcept {
    if (frozen_) return 0;
    constexpr u64 kMaxFrame = kRaceStepNs * static_cast<u64>(kMaxCatchupSteps);
    accumulator_ns_ += std::min(dt_ns, kMaxFrame);
    const int steps = std::min(kMaxCatchupSteps, static_cast<int>(accumulator_ns_ / kRaceStepNs));
    accumulator_ns_ -= static_cast<u64>(steps) * kRaceStepNs;
    if (accumulator_ns_ >= kRaceStepNs) {
        accumulator_ns_ = kRaceStepNs - 1ull;
    }
    return steps;
}

double EnhancedClock::interpolation_alpha(bool interpolation_enabled) const noexcept {
    if (!interpolation_enabled) return 1.0;
    return std::clamp(static_cast<double>(accumulator_ns_) / static_cast<double>(kRaceStepNs),
                      0.0, 1.0);
}

} // namespace rd::enhanced
