#include <array>
#include <cmath>
#include <rd/core/gfx/transition.hpp>

namespace rd::gfx {
extern "C" {
void rd_wave_build(u8*);
void rd_wave_menu(u8*, int32_t, int32_t, const u8*, const u8*, double);
void rd_wave_race(u8*, int32_t, int32_t, const u8*, const u8*, int32_t);
}

std::span<const u8> wave_gradient() {
    static const auto table = [] {
        std::array<u8, 405 * 800> data;
        rd_wave_build(data.data());
        return data;
    }();
    return table;
}

bool draw_wave(std::span<u8> pixels, int width, int height, std::span<const u8> shade, Wave wave,
               double progress) {
    if (width < 320 || width > 800 || height <= 0 || height > 600 ||
        pixels.size() < std::size_t(width * height) || shade.size() < 65536 || !std::isfinite(progress) ||
        std::abs(progress) > 10000)
        return false;
    if (wave == Wave::menu)
        rd_wave_menu(pixels.data(), width, height, shade.data(), wave_gradient().data(), progress);
    else
        rd_wave_race(pixels.data(), width, height, shade.data(), wave_gradient().data(), int32_t(progress));
    return true;
}
} // namespace rd::gfx
