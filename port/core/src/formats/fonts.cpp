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
        g.present = true;
        if (offsets[i] >= 0) {
            const std::size_t off = static_cast<std::size_t>(offsets[i]);
            const std::size_t sz = static_cast<std::size_t>(widths[i]) * out.spacing;
            if (off <= pixel_base.size() && sz <= pixel_base.size() - off) {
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
    if (idx < 0) return raw.size();
    const std::size_t off_pos = 454u + static_cast<std::size_t>(idx) * 4u;
    if (off_pos + 4u > raw.size()) return raw.size();
    u32 rel = 0;
    BinaryReader br(std::span<const u8>(raw).subspan(off_pos, 4));
    if (!br.read_u32_le(rel)) return raw.size();
    return 1350u + rel;
}

i32 draw_hud_text(const HudBitmapFont& font, std::span<u8> dst, i32 pitch,
                  i32 x, i32 y, u8 color_offset, std::string_view text) {
    i32 cursor_x = x;
    for (char raw_ch : text) {
        const i8 ch = static_cast<i8>(raw_ch);
        if (ch == 0) break;
        const i8 idx = font.glyph_index(ch);
        const i8 width = font.glyph_width(idx);
        if (idx >= 0 && width > 0 && font.height > 0) {
            const std::size_t pix_off = font.glyph_pixel_offset(idx);
            for (i32 row = 0; row < font.height; ++row) {
                for (i32 col = 0; col < width; ++col) {
                    const std::size_t src_i = pix_off + static_cast<std::size_t>(row * width + col);
                    if (src_i >= font.raw.size()) continue;
                    const u8 v = font.raw[src_i];
                    if (v != 0) {
                        const i64 dst_i = static_cast<i64>(y + row) * pitch + (cursor_x + col);
                        if (dst_i >= 0 && static_cast<std::size_t>(dst_i) < dst.size()) {
                            dst[static_cast<std::size_t>(dst_i)] =
                                static_cast<u8>((static_cast<u32>(v) + color_offset) & 0xFFu);
                        }
                    }
                }
            }
        }
        cursor_x += static_cast<i32>(width) + static_cast<i32>(font.spacing);
    }
    return cursor_x;
}

} // namespace rd::formats
