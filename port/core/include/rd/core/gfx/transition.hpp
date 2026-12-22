#pragma once

#include <rd/core/types.hpp>
#include <span>

namespace rd::gfx {
std::span<const u8> wave_gradient();
enum class Wave { menu, race };
bool draw_wave(std::span<u8> pixels, int width, int height, std::span<const u8> shade, Wave wave,
               double progress);
} // namespace rd::gfx
