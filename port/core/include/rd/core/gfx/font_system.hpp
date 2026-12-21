#ifndef RD_CORE_GFX_FONT_SYSTEM_HPP
#define RD_CORE_GFX_FONT_SYSTEM_HPP

#include <array>
#include <rd/core/gfx/renderer_2d.hpp>
#include <rd/core/gfx/sprite_atlas.hpp>
#include <rd/core/hal/vfs.hpp>
#include <rd/core/types.hpp>
#include <span>
#include <string_view>

namespace rd::gfx {

inline constexpr std::size_t kMaxFonts = 30;
inline constexpr std::size_t kFontGlyphCount = 224;

struct FontSlot {
    i32 in_use = 0;
    i32 alignment = 0;       // 0 = left, 1 = center, 2 = right
    i32 field_08 = 0;        // nonzero returns 2 without scanning
    i32 is_proportional = 0; // 0 = fixed width, 1 = proportional
    i32 extra_spacing = 1;
    i32 field_14 = 1;
    u16 field_18 = 0;        // .LFT header +6
    u16 height = 0;          // .LFT header +8 (text advance / inset / space scale)
    u16 spacing = 0;         // .LFT header +10 (glyph sprite height)
    std::array<u8, kFontGlyphCount> glyph_present{};
    std::array<SpriteHandleId, kFontGlyphCount> glyph_handles{};
    std::array<u16, kFontGlyphCount> widths{};
};

// Complete C++20 port of decomp/src/font.c (.LFT font slots, measurement, and rendering).
struct FontSystem {
    bool initialized = false;
    i32 file_error_line = 0;
    std::array<FontSlot, kMaxFonts> fonts{};
    std::array<i32, 8> system_fonts{};

    i32 init() noexcept;
    i32 shutdown(SpriteAtlas& atlas);
    i32 unload(SpriteAtlas& atlas, i32 font_id);
    i32 parse(SpriteAtlas& atlas, std::span<const u8> data);
    i32 load(hal::IFileSystem& vfs, SpriteAtlas& atlas, std::string_view filename);

    i32 get_text_width(std::string_view text, i32 font_id) noexcept;
    i32 draw_text(const SpriteAtlas& atlas, Renderer2D& renderer,
                  std::string_view text, i32 font_id, i32 x, i32 y) noexcept;
};

} // namespace rd::gfx

#endif // RD_CORE_GFX_FONT_SYSTEM_HPP
