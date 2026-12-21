#pragma once

#include <rd/core/types.hpp>
#include <span>

namespace rd::gfx {
struct MenuPanel {
    int x, cell, width, offset;
    bool alternate;
};
bool draw_menu_panels(std::span<u8> pixels, int pitch, std::span<const u8> tiles,
                      std::span<const MenuPanel> panels);
} // namespace rd::gfx
