#ifndef RD_CORE_MATH_SCALAR_MATH_HPP
#define RD_CORE_MATH_SCALAR_MATH_HPP

#include <array>
#include <rd/core/types.hpp>

namespace rd {

// Exact constants from decomp/src/scalar_math.c and decomp/src/graphics_resources.c.
inline constexpr f64 kRadiansPeriod = 6.2831853071796;
inline constexpr f64 kSineStep = 0.000244140625;
inline constexpr f64 kSineFullCircle = 6.283192;
inline constexpr f64 kSineAmplitude = 2147418112.0;

f64 normalize_angle_radians(f64 angle) noexcept;
f64 normalize_angle_degrees(f64 angle) noexcept;
f64 sign_double(f64 val) noexcept;
i32 sign_int(i32 val) noexcept;
f64 wrap_range(f64 val, f64 range) noexcept;

struct SineTable {
    static constexpr std::size_t kEntries = 4096;
    std::array<i32, kEntries> table{};

    void init() noexcept;
    i32 sine_fixed(u32 phase) const noexcept;
    i32 cosine_fixed(u32 phase) const noexcept;
};

} // namespace rd

#endif // RD_CORE_MATH_SCALAR_MATH_HPP
