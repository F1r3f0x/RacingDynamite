#include <rd/core/gfx/bitmap_hud.h>
#include <rd/core/formats/fonts.hpp>

#include <cstring>

namespace rd::formats {

bool load_lft_font(std::span<const u8> data, LftFont& out) {
    if (data.size() < kLftHeaderSize) {
        return false;
    }
    if (std::memcmp(data.data(), "LFT\0", 4) != 0) {
        return false;
    }
    BinaryReader br(data);
    u16 version = 0;
    if (!br.seek(4) || !br.read_u16_le(version) || version != 100u) {
        return false;
    }
    if (!br.read_u16_le(out.field_06) || !br.read_u16_le(out.height) ||
        !br.read_u16_le(out.spacing)) {
        return false;
    }
    std::array<i32, kLftGlyphCount> offsets{};
    for (std::size_t i = 0; i < kLftGlyphCount; ++i) {
        if (!br.read_i32_le(offsets[i])) return false;
    }
    if (!br.seek(1676)) {
        return false;
    }
    std::array<u16, kLftGlyphCount> widths{};
    for (std::size_t i = 0; i < kLftGlyphCount; ++i) {
        if (!br.read_u16_le(widths[i])) return false;
    }
    const std::span<const u8> pixel_base = data.subspan(kLftHeaderSize);
    for (std::size_t i = 0; i < kLftGlyphCount; ++i) {
        auto& g = out.glyphs[i];
        g = LftGlyph{};
        g.width = widths[i];
        g.height = out.spacing;
        if (offsets[i] == -1) {
            continue;
        }
        if (offsets[i] >= 0) {
            const std::size_t off = static_cast<std::size_t>(offsets[i]);
            const std::size_t sz = static_cast<std::size_t>(widths[i]) * out.spacing;
            if (off <= pixel_base.size() && sz <= pixel_base.size() - off) {
                g.present = true;
                g.pixels.assign(
                    pixel_base.begin() + static_cast<std::ptrdiff_t>(off),
                    pixel_base.begin() + static_cast<std::ptrdiff_t>(off + sz));
            }
        }
    }
    return true;
}

bool HudBitmapFont::load(std::span<const u8> data) {
    if (data.size() < 1350) {
        return false;
    }
    BinaryReader br(data);
    if (!br.seek(2) || !br.read_i16_le(height) || !br.read_i16_le(spacing)) {
        return false;
    }
    raw.assign(data.begin(), data.end());
    return true;
}

i8 HudBitmapFont::glyph_index(i8 ch) const noexcept {
    const std::ptrdiff_t pos = 198 + static_cast<std::ptrdiff_t>(ch);
    if (pos < 0 || static_cast<std::size_t>(pos) >= raw.size()) return -1;
    return static_cast<i8>(raw[static_cast<std::size_t>(pos)]);
}

i8 HudBitmapFont::glyph_width(i8 idx) const noexcept {
    const std::ptrdiff_t pos = 6 + static_cast<std::ptrdiff_t>(idx);
    if (pos < 0 || static_cast<std::size_t>(pos) >= raw.size()) return 0;
    return static_cast<i8>(raw[static_cast<std::size_t>(pos)]);
}

std::size_t HudBitmapFont::glyph_pixel_offset(i8 idx) const noexcept {
    if (idx < -6) return raw.size();
    const auto off_pos = static_cast<std::size_t>(454 + idx * 4);
    if (off_pos + 4u > raw.size()) return raw.size();
    u32 rel = 0;
    BinaryReader br(std::span<const u8>(raw).subspan(off_pos, 4));
    if (!br.read_u32_le(rel)) return raw.size();
    return 1350u + rel;
}

i32 draw_hud_text(const HudBitmapFont& font, std::span<u8> dst, i32 pitch,
                  i32 x, i32 y, u8 color_offset, std::string_view text) {
    const RdBitmapHud hud{dst.data(), dst.size(), pitch, font.raw.data(), font.raw.size()};
    return rd_bitmap_text(&hud, x, y, text.data(), text.size(), color_offset);
}

} // namespace rd::formats
