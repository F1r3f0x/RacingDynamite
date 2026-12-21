#include <cstring>
#include <rd/core/foundation/vfs_file.hpp>
#include <rd/core/gfx/font_system.hpp>
#include <vector>

namespace rd::gfx {

namespace {
constexpr i32 kFontCharBase = 32;
constexpr std::size_t kLftHeaderBytes = 2124;
constexpr i16 kLftExpectedVersion = 100;
constexpr f64 kFontSpaceFactor = 0.35;
constexpr f64 kFontPixelReciprocal = 1.0 / 256.0;
} // namespace

i32 FontSystem::init() noexcept {
    if (initialized) {
        return 1010;
    }
    initialized = true;
    for (auto& slot : fonts) {
        slot.in_use = 0;
        slot.alignment = 0;
        slot.field_08 = 0;
        slot.is_proportional = 0;
        slot.extra_spacing = 1;
        slot.field_14 = 1;
        slot.field_18 = 0;
        slot.height = 0;
        slot.spacing = 0;
        slot.glyph_present.fill(0);
        slot.glyph_handles.fill(0);
        slot.widths.fill(0);
    }
    return 1;
}

i32 FontSystem::shutdown(SpriteAtlas& atlas) {
    if (!initialized) {
        return 1020;
    }
    initialized = false;
    for (std::size_t i = 0; i < kMaxFonts; ++i) {
        if (fonts[i].in_use == 1) {
            unload(atlas, static_cast<i32>(i));
        }
    }
    return 1;
}

i32 FontSystem::unload(SpriteAtlas& atlas, i32 font_id) {
    if (font_id < 0 || static_cast<std::size_t>(font_id) >= kMaxFonts) {
        return 0;
    }
    FontSlot& slot = fonts[static_cast<std::size_t>(font_id)];
    slot.in_use = 0;
    for (std::size_t i = 0; i < kFontGlyphCount; ++i) {
        if (slot.glyph_present[i] == 1 && slot.glyph_handles[i] != 0) {
            atlas.handle_op(nullptr, slot.glyph_handles[i]);
            slot.glyph_handles[i] = 0;
        }
    }
    return 1;
}

i32 FontSystem::parse(SpriteAtlas& atlas, std::span<const u8> data) {
    if (!initialized) {
        init();
    }
    if (data.size() < kLftHeaderBytes) {
        file_error_line = 1050;
        return -1;
    }

    BinaryReader reader(data);
    std::array<u8, 4> sig{};
    if (!reader.read_bytes(sig) ||
        sig[0] != 'L' || sig[1] != 'F' || sig[2] != 'T' || sig[3] != 0) {
        file_error_line = 1050;
        return -1;
    }

    i16 version = 0;
    if (!reader.read_i16_le(version) || version != kLftExpectedVersion) {
        file_error_line = 1060;
        return -1;
    }

    i32 slot_idx = -1;
    for (i32 i = 0; i < static_cast<i32>(kMaxFonts); ++i) {
        if (fonts[static_cast<std::size_t>(i)].in_use == 0) {
            slot_idx = i;
            break;
        }
    }
    if (slot_idx < 0) {
        file_error_line = 1030;
        return -1;
    }

    u16 field_06 = 0;
    u16 height = 0;
    u16 spacing = 0;
    if (!reader.read_u16_le(field_06) ||
        !reader.read_u16_le(height) ||
        !reader.read_u16_le(spacing)) {
        file_error_line = 1050;
        return -1;
    }

    std::array<i32, kFontGlyphCount> offsets{};
    for (std::size_t i = 0; i < kFontGlyphCount; ++i) {
        if (!reader.read_i32_le(offsets[i])) {
            file_error_line = 1050;
            return -1;
        }
    }
    if (!reader.skip(768)) {
        file_error_line = 1050;
        return -1;
    }

    FontSlot& slot = fonts[static_cast<std::size_t>(slot_idx)];
    slot.field_18 = field_06;
    slot.height = height;
    slot.spacing = spacing;

    for (std::size_t i = 0; i < kFontGlyphCount; ++i) {
        u16 w = 0;
        if (!reader.read_u16_le(w)) {
            file_error_line = 1050;
            return -1;
        }
        slot.widths[i] = w;
    }

    const i32 glyph_height = static_cast<i16>(spacing); // .LFT uses header +10 as sprite height
    for (std::size_t i = 0; i < kFontGlyphCount; ++i) {
        if (offsets[i] == -1) {
            slot.glyph_present[i] = 0;
            slot.glyph_handles[i] = 0;
            continue;
        }
        const i32 w = static_cast<i16>(slot.widths[i]);
        slot.glyph_present[i] = 1;

        const u8* glyph_pixels = nullptr;
        if (offsets[i] >= 0 && w > 0 && glyph_height > 0) {
            const std::size_t start = kLftHeaderBytes + static_cast<std::size_t>(offsets[i]);
            const std::size_t byte_len = static_cast<std::size_t>(w) * static_cast<std::size_t>(glyph_height);
            if (start <= data.size() && byte_len <= data.size() - start) {
                glyph_pixels = data.data() + start;
            }
        }

        SpriteDesc desc{};
        desc.name = nullptr;
        desc.width = w;
        desc.height = glyph_height;
        desc.flags = 0;
        desc.pixels = glyph_pixels;
        desc.stride = w;
        desc.origin_x = 0;
        desc.origin_y = 0;
        slot.glyph_handles[i] = atlas.handle_op(&desc, 0);
    }

    slot.in_use = 1;
    return slot_idx;
}

i32 FontSystem::load(hal::IFileSystem& vfs, SpriteAtlas& atlas, std::string_view filename) {
    FileService fs(&vfs);
    std::vector<u8> bytes;
    if (!fs.load_to_memory(filename, bytes)) {
        file_error_line = 1000;
        return -1;
    }
    return parse(atlas, bytes);
}

i32 FontSystem::get_text_width(std::string_view text, i32 font_id) noexcept {
    if (font_id < 0 || static_cast<std::size_t>(font_id) >= kMaxFonts) {
        file_error_line = 1040;
        return 0;
    }
    const FontSlot& font = fonts[static_cast<std::size_t>(font_id)];
    if (!font.in_use) {
        file_error_line = 1040;
    }
    if (font.field_08 != 0) {
        return 2;
    }

    const i32 proportional = font.is_proportional;
    u32 width = 0u;
    for (char raw_c : text) {
        const i32 ch = static_cast<i8>(raw_c);
        if (ch == 0) {
            break;
        }
        const i32 idx = ch - kFontCharBase;
        const u8 present = (idx >= 0 && idx < static_cast<i32>(kFontGlyphCount))
            ? font.glyph_present[static_cast<std::size_t>(idx)]
            : 0u;
        if (present == 1u) {
            const i32 advance = (proportional != 0)
                ? static_cast<i16>(font.widths[static_cast<std::size_t>(idx)])
                : static_cast<i16>(font.height);
            width += static_cast<u32>(advance) + static_cast<u32>(font.extra_spacing);
        } else if (ch == kFontCharBase) {
            const i32 h = static_cast<i16>(font.height);
            if (proportional != 0) {
                const f64 space = static_cast<f64>(h * 256) * kFontSpaceFactor;
                width += static_cast<u32>(static_cast<i32>(space * kFontPixelReciprocal));
            } else {
                width += static_cast<u32>(h) + static_cast<u32>(font.extra_spacing);
            }
        }
    }
    return static_cast<i32>(width);
}

i32 FontSystem::draw_text(const SpriteAtlas& atlas, Renderer2D& renderer,
                          std::string_view text, i32 font_id, i32 x, i32 y) noexcept {
    if (font_id < 0 || static_cast<std::size_t>(font_id) >= kMaxFonts) {
        return 1040;
    }
    const FontSlot& font = fonts[static_cast<std::size_t>(font_id)];
    if (!font.in_use) {
        return 1040;
    }
    if (font.field_08 != 0) {
        return 2;
    }

    const i32 proportional = font.is_proportional;
    const u32 origin = static_cast<u32>(x);
    u32 cursor = origin;
    bool measure = (font.alignment != 0);

    for (;;) {
        for (char raw_c : text) {
            const i32 ch = static_cast<i8>(raw_c);
            if (ch == 0) {
                break;
            }
            const i32 idx = ch - kFontCharBase;
            const u8 present = (idx >= 0 && idx < static_cast<i32>(kFontGlyphCount))
                ? font.glyph_present[static_cast<std::size_t>(idx)]
                : 0u;
            if (present == 1u) {
                if (!measure) {
                    i32 inset = 0;
                    if (proportional == 0) {
                        const i32 h = static_cast<i16>(font.height);
                        const i32 w = static_cast<i16>(font.widths[static_cast<std::size_t>(idx)]);
                        inset = (h - w) / 2;
                    }
                    const Point2i pos{
                        static_cast<i32>((cursor + static_cast<u32>(inset)) << 8),
                        static_cast<i32>(static_cast<u32>(y) << 8),
                    };
                    renderer.draw_sprite(atlas, font.glyph_handles[static_cast<std::size_t>(idx)], pos, nullptr);
                }
                if (proportional != 0) {
                    const i32 w = static_cast<i16>(font.widths[static_cast<std::size_t>(idx)]);
                    cursor += static_cast<u32>(w) + static_cast<u32>(font.extra_spacing);
                } else {
                    const i32 h = static_cast<i16>(font.height);
                    cursor += static_cast<u32>(h) + static_cast<u32>(font.extra_spacing);
                }
            } else if (ch == kFontCharBase) {
                const i32 h = static_cast<i16>(font.height);
                if (proportional != 0) {
                    const f64 space = static_cast<f64>(h * 256) * kFontSpaceFactor;
                    cursor += static_cast<u32>(static_cast<i32>(space * kFontPixelReciprocal));
                } else {
                    cursor += static_cast<u32>(h) + static_cast<u32>(font.extra_spacing);
                }
            }
        }
        if (!measure) {
            return 1;
        }
        measure = false;
        switch (font.alignment) {
        case 1:
            cursor = origin + static_cast<u32>(static_cast<i32>(origin - cursor) / 2);
            break;
        case 2:
            cursor = origin * 2u - cursor;
            break;
        default:
            cursor = origin;
            break;
        }
    }
}

} // namespace rd::gfx
