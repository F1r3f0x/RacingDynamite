#include <algorithm>
#include <array>
#include <rd/core/gfx/menu_panel.hpp>

namespace rd::gfx {
namespace {
constexpr auto remap = [] {
    std::array<u8, 256> table{};
    for (int i = 0; i < 256; ++i)
        table[i] = u8(i);
    table[0xc1] = 0xf5;
    table[0xc3] = table[0xc0] = 0xbd;
    table[0xc4] = 0xbe;
    table[0xd5] = 0xb4;
    table[0xd6] = 0xbb;
    table[0xfd] = 0xbc;
    table[0xc2] = 0xf4;
    return table;
}();
} // namespace

bool draw_menu_panels(std::span<u8> pixels, int pitch, std::span<const u8> tiles,
                      std::span<const MenuPanel> panels) {
    if (pitch <= 0 || pixels.size() % pitch || tiles.size() != 37720) return false;
    for (const auto& p : panels) {
        if (p.width < 0 || p.width > 4096 || p.x < -4096 || p.x > 4096 || p.cell < -128 || p.cell > 128 ||
            p.offset < -4096 || p.offset > 4096)
            return false;
    }
    for (const auto& p : panels) {
        const int origin = p.cell * 19 + p.offset, end = p.x + p.width;
        auto put = [&](int x, int y, u8 c, bool alt) {
            if (x >= 0 && x < pitch && y >= 0 && std::size_t(y) < pixels.size() / pitch)
                pixels[std::size_t(y) * pitch + x] = alt ? remap[c] : c;
        };
        for (int row = 0; row < 24; ++row)
            for (int x = p.x + 13; x < end + 13; ++x)
                put(x, origin + 8 + row, tiles[0x9340 + row], p.alternate);
        // Border tiles are bottom-up. A join inherits its first ten rows
        // from the preceding cell and its remaining nine from this one.
        auto tile = [&](int offset, int width, int x, int y, bool upper) {
            for (int row = 0; row < 19; ++row)
                for (int col = 0; col < width; ++col) {
                    u8 c = tiles[offset + (18 - row) * width + col];
                    if (c) put(x + col, origin + y + row, c, row < 10 ? upper : p.alternate);
                }
        };
        bool tl = false, tr = false, bl = false, br = false;
        for (const auto& other : panels) {
            const int other_end = other.x + other.width, l = other.x - p.x, r = other_end - end;
            if (other.cell == p.cell - 1) {
                if (l >= -13 && l <= 13 && !tl) {
                    tile(l < 0 ? 0x23a0 - l * 608 : 0x4c0 + l * 608, 32, p.x - 19 + std::max(l, 0), 0,
                         other.alternate);
                    tl = true;
                }
                if (l < -13 && p.x < other_end - 2) {
                    tile(0x8e80, 16, p.x, 0, other.alternate);
                    tl = true;
                }
                if (l > 13 && other.x < end - 2) tile(0x90e0, 16, other.x, 0, other.alternate);
                if (r >= -15 && r <= 15 && !tr) {
                    tile(r < 0 ? 0x6880 - r * 608 : 0x44e0 + r * 608, 32, end + 13 + std::min(r, 0), 0,
                         other.alternate);
                    tr = true;
                }
                if (r > 15 && end >= other.x) {
                    tile(0x8fb0, 16, end + 13, 0, other.alternate);
                    tr = true;
                }
                if (r < -15 && other_end >= p.x) tile(0x9210, 16, other_end + 13, 0, other.alternate);
            } else if (other.cell == p.cell + 1) {
                if (l >= -13 && l <= 13) bl = true;
                // Retail tests the upper right flag, so list order matters.
                if (r >= -15 && r <= 15 && !tr) br = true;
            }
        }
        if (!tl) tile(0, 16, p.x - 3, 0, p.alternate);
        if (!bl) tile(0x260, 16, p.x - 3, 19, p.alternate);
        if (!tr) tile(0x130, 16, end + 13, 0, p.alternate);
        if (!br) tile(0x390, 16, end + 13, 19, p.alternate);
    }
    return true;
}
} // namespace rd::gfx
