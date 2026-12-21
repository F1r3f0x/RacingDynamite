#include <rd/core/math/scalar_math.hpp>

#include <cmath>

namespace rd {

f64 normalize_angle_radians(f64 angle) noexcept {
    if (angle < 0.0) {
        do {
            angle = angle + kRadiansPeriod;
        } while (angle < 0.0);
    }
    while (angle >= kRadiansPeriod) {
        angle -= kRadiansPeriod;
    }
    return angle;
}

f64 normalize_angle_degrees(f64 angle) noexcept {
    if (angle < 0.0) {
        do {
            angle += 360.0;
        } while (angle < 0.0);
    }
    while (angle >= 360.0) {
        angle -= 360.0;
    }
    return angle;
}

f64 sign_double(f64 val) noexcept {
    if (val > 0.0) return 1.0;
    if (val == 0.0) return 0.0;
    if (val < 0.0) return -1.0;
    return -2.0; // Original NaN fallback (VA 0x0047AD80).
}

i32 sign_int(i32 val) noexcept {
    if (val > 0) return 1;
    if (val == 0) return 0;
    return -1;
}

f64 wrap_range(f64 val, f64 range) noexcept {
    if (range <= 0.0) {
        return val;
    }
    if (val < 0.0) {
        do {
            val = range + val;
        } while (val < 0.0);
    } else if (!(range > val)) {
        do {
            val -= range;
        } while (val >= range);
    }
    return val;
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
