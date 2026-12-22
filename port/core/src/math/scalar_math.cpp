#include <rd/core/math/scalar_math.hpp>

#include <rd/core/gfx/resource_projection.h>
#include <rd/core/math/sign.h>

namespace rd {

f64 normalize_angle_radians(f64 angle) noexcept { return Math_NormalizeAngleRadians(angle); }
f64 normalize_angle_degrees(f64 angle) noexcept { return Math_NormalizeAngleDegrees(angle); }
f64 sign_double(f64 val) noexcept { return rd_math_sign(val); }
i32 sign_int(i32 val) noexcept { return Math_SignInt(val); }

f64 wrap_range(f64 val, f64 range) noexcept {
    // Nonpositive ranges cannot make progress in the original subtraction loop.
    return range <= 0.0 ? val : Math_WrapRange(val, range);
}

void SineTable::init() noexcept { rd_sine_init(table.data()); }

i32 SineTable::sine_fixed(u32 phase) const noexcept { return rd_sine_fixed(table.data(), phase); }

i32 SineTable::cosine_fixed(u32 phase) const noexcept { return rd_cosine_fixed(table.data(), phase); }

} // namespace rd
