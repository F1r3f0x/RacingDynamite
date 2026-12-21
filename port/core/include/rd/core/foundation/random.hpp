#ifndef RD_CORE_FOUNDATION_RANDOM_HPP
#define RD_CORE_FOUNDATION_RANDOM_HPP

#include <rd/core/types.hpp>

namespace rd {

// Matches MSVCRT rand()/srand() LCG used by IGN_WIN.EXE (decomp/src/random.c).
struct RandomState {
    u32 seed = 1u;
};

void crt_seed_random(RandomState& state, u32 seed) noexcept;
i32 crt_random(RandomState& state) noexcept;
f32 random_unit_float(RandomState& state, bool* out_of_range = nullptr) noexcept;

} // namespace rd

#endif // RD_CORE_FOUNDATION_RANDOM_HPP
