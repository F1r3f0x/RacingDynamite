#ifndef RD_ENHANCED_LUT_BLEND_HPP
#define RD_ENHANCED_LUT_BLEND_HPP

#include <rd/core/hal/video.hpp>
#include <rd/core/types.hpp>

#include <array>
#include <span>

namespace rd::enhanced {

struct LutBlendEntry {
    f32 add_r = 0.0f;
    f32 add_g = 0.0f;
    f32 add_b = 0.0f;
    f32 mul = 1.0f;
};

// Fits each source row s in [0..255] of a 65,536-byte palette lookup table
// indexed as lut[(s << 8) | d] into an affine RGB blend:
//   dst_new = add_rgb + mul * dst_old
// designed for glBlendFunc(GL_ONE, GL_SRC_ALPHA) with output vec4(add_rgb, mul).
void fit_lut_blend_table(std::span<const u8> lut_65536, const hal::Palette256& palette,
                         std::array<LutBlendEntry, 256>& out) noexcept;

} // namespace rd::enhanced

#endif // RD_ENHANCED_LUT_BLEND_HPP
