#include <rd/core/foundation/random.hpp>

extern "C" {
#include "../../../../decomp/include/crt_random.h"
#include "../../../../decomp/include/random.h"
}

namespace {
// The C entry has no arguments. Copy the caller's seed for the duration
// of one draw, so interleaved engine instances keep independent streams.
thread_local rd::u32 active_seed;
thread_local bool range_warning;
} // namespace

extern "C" int32_t Crt_Random(void) { return rd::crt_random(active_seed); }

// random.c has exactly one diagnostic, exposed by the adapter as out_of_range.
extern "C" int32_t rd_random_range_warning(const char*, ...) {
    range_warning = true;
    return 0;
}

namespace rd {

void crt_seed_random(RandomState& state, u32 seed) noexcept { state.seed = seed; }

i32 crt_random(u32& seed) noexcept {
    seed = seed * 214013u + 2531011u;
    return static_cast<i32>((seed >> 16) & 0x7FFFu);
}

f32 random_unit_float(u32& seed, bool* out_of_range) noexcept {
    active_seed = seed;
    range_warning = false;
    const auto result = Random_GetUnitFloat();
    seed = active_seed;
    if (out_of_range) *out_of_range = range_warning;
    return result;
}

} // namespace rd
