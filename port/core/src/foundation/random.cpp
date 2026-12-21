#include <rd/core/foundation/random.hpp>

#include <bit>

namespace rd {

void crt_seed_random(RandomState& state, u32 seed) noexcept {
    state.seed = seed;
}

i32 crt_random(RandomState& state) noexcept {
    state.seed = state.seed * 214013u + 2531011u;
    return static_cast<i32>((state.seed >> 16) & 0x7FFFu);
}

f32 random_unit_float(RandomState& state, bool* out_of_range) noexcept {
    constexpr f64 kScale = 1.0 / 16384.0;
    const i32 rv = crt_random(state) & 0x3FFF;
    const f32 unit = static_cast<f32>(static_cast<f64>(rv) * kScale);
    const bool bad = (unit < 0.0f) || (std::bit_cast<i32>(unit) > 0x3F800000);
    if (out_of_range != nullptr) {
        *out_of_range = bad;
    }
    return unit;
}

} // namespace rd
