#ifndef RD_CORE_HAL_CLOCK_HPP
#define RD_CORE_HAL_CLOCK_HPP

#include <rd/core/types.hpp>

namespace rd::hal {

class IClock {
public:
    virtual ~IClock() = default;

    // Monotonic elapsed milliseconds since engine startup.
    virtual u64 monotonic_ms() const noexcept = 0;
    // High-resolution monotonic counter in nanoseconds.
    virtual u64 monotonic_ns() const noexcept = 0;
};

} // namespace rd::hal

#endif // RD_CORE_HAL_CLOCK_HPP
