#include <rd/core/formats/palette_lut.hpp>

#include <cstring>

namespace rd::formats {

bool load_col_palette(std::span<const u8> data, hal::Palette256& out) {
    if (data.size() != kColFileSize) {
        return false;
    }
    BinaryReader br(data);
    u32 declared_size = 0;
    u32 signature = 0;
    if (!br.read_u32_le(declared_size) || !br.read_u32_le(signature)) {
        return false;
    }
    if (declared_size != kColFileSize || signature != kColSignature) {
        return false;
    }
    for (std::size_t i = 0; i < 256; ++i) {
        if (!br.read_u8(out[i].r) || !br.read_u8(out[i].g) || !br.read_u8(out[i].b)) {
            return false;
        }
    }
    return true;
}

bool Lut64K::load(std::span<const u8> data) {
    if (data.size() != kLut64KSize) {
        return false;
    }
    bytes.assign(data.begin(), data.end());
    return true;
}

bool TexPageBank::load(std::span<const u8> data) {
    if (data.empty()) {
        return false;
    }
    bytes.assign(data.begin(), data.end());
    return true;
}

bool load_menubkg_atlas(std::span<const u8> data, MenuBkgAtlas& out) {
    if (data.size() != kMenuBkgSize) {
        return false;
    }
    out.glyphs.assign(data.begin(), data.begin() + static_cast<std::ptrdiff_t>(kMenuBkgGlyphBytes));
    std::memcpy(out.fill_colors.data(), data.data() + kMenuBkgGlyphBytes, kMenuBkgFillBytes);
    return true;
}

} // namespace rd::formats
