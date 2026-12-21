#include <algorithm>
#include <cmath>
#include <rd/core/gfx/transition.hpp>

namespace rd::gfx {
bool draw_wave(std::span<u8> pixels, int width, int height, std::span<const u8> shade, Wave wave,
               double progress) {
    if (width < 320 || width > 800 || height <= 0 || height > 600 ||
        pixels.size() < std::size_t(width * height) || shade.size() < 65536 || !std::isfinite(progress) ||
        std::abs(progress) > 10000)
        return false;
    const int scale = width / 320, half = width / 2, center = height / 2;
    const bool menu = wave == Wave::menu;
    const double radius = (menu ? progress : std::trunc(progress)) * scale * 4;
    const double lower = center - radius;
    for (int y = 0; y < std::min(height, 300 * scale); ++y) {
        int shift = 0;
        if (y > lower && y < center + radius) {
            const double t = ((y - lower) / (2 * radius) - 0.5) * 2;
            const double arc = std::cos(std::asin(std::clamp(t, -1., 1.)));
            const double horizontal = menu ? arc * width / height : arc / height * width;
            shift = std::max(0, int(horizontal * radius * 0.75));
        }
        if (shift > half + 4) continue;
        // Game_InitViewGradientTable paints six successively inset spans
        // [400-shift+i, 400+shift-i). Evaluate only the visible part of this row.
        auto row = pixels.subspan(y * width, width);
        for (int x = 0; x < width; ++x) {
            const int inset = shift + std::min(x - half, half - 1 - x);
            const int light = inset < 0 ? 20 : std::max(0, 5 - inset);
            row[x] = shade[light * 256 + row[x]];
        }
    }
    return true;
}
} // namespace rd::gfx
