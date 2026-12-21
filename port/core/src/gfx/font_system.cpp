#include <cstring>
#include <rd/core/foundation/vfs_file.hpp>
#include <rd/core/gfx/font_system.hpp>
#include <vector>

namespace rd::gfx {

namespace {
constexpr std::size_t kLftHeaderBytes = 2124;
constexpr i16 kLftExpectedVersion = 100;
} // namespace

i32 FontSystem::init() noexcept {
    if (initialized) {
        return 1010;
    }
    initialized = true;
    fonts = {};
    rd_font_init(fonts.data());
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
    return rd_font_width(fonts.data(), font_id, text.data(), text.size(), &file_error_line);
}

i32 FontSystem::draw_text(const SpriteAtlas& atlas, Renderer2D& renderer,
                          std::string_view text, i32 font_id, i32 x, i32 y) noexcept {
    if (font_id < 0 || static_cast<std::size_t>(font_id) >= kMaxFonts) return 1040;
    struct Target {
        const SpriteAtlas& atlas;
        Renderer2D& renderer;
    } target{atlas, renderer};
    return rd_font_draw(fonts.data(), font_id, text.data(), text.size(), x, y, &target,
                        [](void* ptr, u32 handle, i32 gx, i32 gy) {
                            auto& t = *static_cast<Target*>(ptr);
                            t.renderer.draw_sprite(t.atlas, handle, {gx, gy}, nullptr);
                        });
}

} // namespace rd::gfx
