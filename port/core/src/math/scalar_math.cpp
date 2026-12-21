#include <rd/core/math/scalar_math.hpp>

#include <cmath>
#include "../../../../decomp/include/math3d.h"

namespace rd {

f64 normalize_angle_radians(f64 angle) noexcept { return Math_NormalizeAngleRadians(angle); }
f64 normalize_angle_degrees(f64 angle) noexcept { return Math_NormalizeAngleDegrees(angle); }
f64 sign_double(f64 val) noexcept { return Math_SignDouble(val); }
i32 sign_int(i32 val) noexcept { return Math_SignInt(val); }

f64 wrap_range(f64 val, f64 range) noexcept {
    // Nonpositive ranges cannot make progress in the original subtraction loop.
    return range <= 0.0 ? val : Math_WrapRange(val, range);
}

void SineTable::init() noexcept {
    for (std::size_t i = 0; i < kEntries; ++i) {
        f64 phase = static_cast<f64>(i) * kSineStep;
        phase *= kSineFullCircle;
        table[i] = static_cast<i32>(std::sin(phase) * kSineAmplitude);
    }
}

i32 SineTable::sine_fixed(u32 phase) const noexcept {
    const u32 byte_offset = (phase & 0xFFF3FFFFu) >> 18;
    const std::size_t idx = (byte_offset / 4u) & (kEntries - 1u);
    return table[idx];
}

i32 SineTable::cosine_fixed(u32 phase) const noexcept {
    return sine_fixed(phase + 0x40000000u);
}

} // namespace rd
