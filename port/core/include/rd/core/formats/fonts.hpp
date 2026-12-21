#ifndef RD_CORE_FORMATS_FONTS_HPP
#define RD_CORE_FORMATS_FONTS_HPP

#include <array>
#include <rd/core/types.hpp>
#include <span>
#include <string_view>
#include <vector>

namespace rd::formats {

inline constexpr std::size_t kLftGlyphCount = 224;
inline constexpr std::size_t kLftHeaderSize = 2124;

struct LftGlyph {
    bool present = false;
    u16 width = 0;
    u16 height = 0;
    std::vector<u8> pixels;
};

struct LftFont {
    u16 field_06 = 0;
    u16 height = 0;
    u16 spacing = 0;
    std::array<LftGlyph, kLftGlyphCount> glyphs{};
};

bool load_lft_font(std::span<const u8> data, LftFont& out);

// IGNITION.FNT bitmap font consumed by Menu_DrawHUDText (RVA 0x133D0).
struct HudBitmapFont {
    i16 height = 0;
    i16 spacing = 0;
    std::vector<u8> raw; // kept intact so negative signed-char indexing matches Menu_DrawHUDText

    bool load(std::span<const u8> data);
    i8 glyph_index(i8 ch) const noexcept;
    i8 glyph_width(i8 idx) const noexcept;
    std::size_t glyph_pixel_offset(i8 idx) const noexcept;
};

// Matches Menu_DrawHUDText (RVA 0x133D0): nonzero pixels write (src + color_offset) & 0xFF.
i32 draw_hud_text(const HudBitmapFont& font, std::span<u8> dst, i32 pitch,
                  i32 x, i32 y, u8 color_offset, std::string_view text);

} // namespace rd::formats

#endif // RD_CORE_FORMATS_FONTS_HPP
