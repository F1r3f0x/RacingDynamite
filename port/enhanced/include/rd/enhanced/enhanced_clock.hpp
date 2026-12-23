#ifndef RD_ENHANCED_CLOCK_HPP
#define RD_ENHANCED_CLOCK_HPP

#include <rd/core/hal/clock.hpp>
#include <rd/core/types.hpp>

namespace rd::enhanced {

class EnhancedClock final : public hal::IClock {
  public:
    // Smallest integer millisecond step where rd_timer_delta triggers (28 * 0.036 = 1.008 >= 1.0).
    static constexpr u64 kRaceStepMs = 28;
    static constexpr u64 kRaceStepNs = kRaceStepMs * 1'000'000ull;
    static constexpr u64 kMaxRealtimeFrameNs = 100'000'000ull;
    static constexpr int kMaxCatchupSteps = 4;

    EnhancedClock() = default;

    u64 monotonic_ms() const noexcept override { return sim_ns_ / 1'000'000ull; }
    u64 monotonic_ns() const noexcept override { return sim_ns_; }

    void set_frozen(bool frozen) noexcept;
    bool frozen() const noexcept { return frozen_; }

    void advance_realtime_ns(u64 dt_ns) noexcept;

    void enter_race_mode() noexcept { accumulator_ns_ = 0; }
    int accumulate_race_ns(u64 dt_ns) noexcept;
    void advance_one_race_step() noexcept { sim_ns_ += kRaceStepNs; }

    double interpolation_alpha(bool interpolation_enabled) const noexcept;
    void reset_accumulator() noexcept { accumulator_ns_ = 0; }

  private:
    u64 sim_ns_ = 0;
    u64 accumulator_ns_ = 0;
    bool frozen_ = false;
};

} // namespace rd::enhanced

#endif // RD_ENHANCED_CLOCK_HPP
