#include <rd/enhanced/lut_blend.hpp>

#include <algorithm>

namespace rd::enhanced {

void fit_lut_blend_table(std::span<const u8> lut_65536, const hal::Palette256& palette,
                         std::array<LutBlendEntry, 256>& out) noexcept {
    if (lut_65536.size() < 65536) {
        out.fill(LutBlendEntry{0.0f, 0.0f, 0.0f, 1.0f});
        return;
    }

    struct Rgb {
        f64 r, g, b;
    };
    std::array<Rgb, 256> pal{};
    f64 xr_mean = 0.0, xg_mean = 0.0, xb_mean = 0.0;
    for (std::size_t d = 0; d < 256; ++d) {
        pal[d] = {
            static_cast<f64>(palette[d].r) / 255.0,
            static_cast<f64>(palette[d].g) / 255.0,
            static_cast<f64>(palette[d].b) / 255.0,
        };
        xr_mean += pal[d].r;
        xg_mean += pal[d].g;
        xb_mean += pal[d].b;
    }
    xr_mean /= 256.0;
    xg_mean /= 256.0;
    xb_mean /= 256.0;

    f64 den = 0.0;
    for (std::size_t d = 0; d < 256; ++d) {
        const f64 dr = pal[d].r - xr_mean;
        const f64 dg = pal[d].g - xg_mean;
        const f64 db = pal[d].b - xb_mean;
        den += dr * dr + dg * dg + db * db;
    }

    for (std::size_t s = 0; s < 256; ++s) {
        const u8* row = lut_65536.data() + (s << 8);
        bool is_identity = true;
        bool is_constant = true;
        const u8 c0 = row[0];
        for (std::size_t d = 0; d < 256; ++d) {
            if (row[d] != static_cast<u8>(d)) is_identity = false;
            if (row[d] != c0) is_constant = false;
            if (!is_identity && !is_constant) break;
        }
        if (is_identity) {
            out[s] = {0.0f, 0.0f, 0.0f, 1.0f};
            continue;
        }
        if (is_constant) {
            out[s] = {
                static_cast<f32>(pal[c0].r),
                static_cast<f32>(pal[c0].g),
                static_cast<f32>(pal[c0].b),
                0.0f,
            };
            continue;
        }

        f64 yr_mean = 0.0, yg_mean = 0.0, yb_mean = 0.0;
        for (std::size_t d = 0; d < 256; ++d) {
            const auto& y = pal[row[d]];
            yr_mean += y.r;
            yg_mean += y.g;
            yb_mean += y.b;
        }
        yr_mean /= 256.0;
        yg_mean /= 256.0;
        yb_mean /= 256.0;

        f64 num = 0.0;
        for (std::size_t d = 0; d < 256; ++d) {
            const auto& x = pal[d];
            const auto& y = pal[row[d]];
            num += (x.r - xr_mean) * (y.r - yr_mean) +
                   (x.g - xg_mean) * (y.g - yg_mean) +
                   (x.b - xb_mean) * (y.b - yb_mean);
        }

        const f64 mul = (den > 1e-9) ? std::clamp(num / den, 0.0, 1.0) : 0.0;
        const f64 add_r = std::clamp(yr_mean - mul * xr_mean, 0.0, 1.0);
        const f64 add_g = std::clamp(yg_mean - mul * xg_mean, 0.0, 1.0);
        const f64 add_b = std::clamp(yb_mean - mul * xb_mean, 0.0, 1.0);
        out[s] = {
            static_cast<f32>(add_r),
            static_cast<f32>(add_g),
            static_cast<f32>(add_b),
            static_cast<f32>(mul),
        };
    }
}

} // namespace rd::enhanced
