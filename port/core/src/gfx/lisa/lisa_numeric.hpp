#pragma once

#include <limits>
#include <rd/core/types.hpp>

namespace rd::gfx::lisa {
constexpr f64 radians = 0.0017453292519943333;

inline i32 trunc_word(f64 v) {
    if (v >= -2147483648.0 && v < 2147483648.0) return static_cast<i32>(v);
    return std::numeric_limits<i32>::min();
}

} // namespace rd::gfx::lisa
