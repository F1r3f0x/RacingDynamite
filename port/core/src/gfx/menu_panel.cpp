#include <rd/core/gfx/menu_panel.hpp>

namespace rd::gfx {
bool draw_menu_panels(std::span<u8> pixels, int pitch, std::span<const u8> tiles,
                      std::span<const MenuPanel> panels) {
    if (pitch <= 0 || pixels.size() % pitch || tiles.size() != 37720) return false;
    for (const auto& p : panels) {
        if (p.width < 0 || p.width > 4096 || p.x < -4096 || p.x > 4096 || p.cell < -128 || p.cell > 128 ||
            p.offset < -4096 || p.offset > 4096)
            return false;
    }
    return rd_draw_panels(pixels.data(), pixels.size(), pitch, tiles.data(), panels.data(), panels.size());
}
} // namespace rd::gfx
