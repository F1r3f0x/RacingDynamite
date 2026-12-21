#ifndef RD_CORE_FORMATS_PALETTE_LUT_HPP
#define RD_CORE_FORMATS_PALETTE_LUT_HPP

#include <array>
#include <rd/core/hal/video.hpp>
#include <rd/core/types.hpp>
#include <span>
#include <vector>

namespace rd::formats {

inline constexpr std::size_t kColFileSize = 776;
inline constexpr u32 kColSignature = 0x0000B123u;
inline constexpr std::size_t kLut64KSize = 65536;
inline constexpr std::size_t kMenuBkgSize = 37720;
inline constexpr std::size_t kMenuBkgGlyphBytes = 37696;
inline constexpr std::size_t kMenuBkgFillBytes = 24;

bool load_col_palette(std::span<const u8> data, hal::Palette256& out);

struct Lut64K {
    std::vector<u8> bytes;

    bool load(std::span<const u8> data);
    u8 lookup_tab(u8 color_idx, u8 light_level) const noexcept {
        return bytes[(static_cast<std::size_t>(color_idx) << 8) | light_level];
    }
    u8 lookup_shd(u8 texel, u8 bg_pixel) const noexcept {
        return bytes[(static_cast<std::size_t>(texel) << 8) | bg_pixel];
    }
    u8 sample_pan(u8 x, u8 y) const noexcept {
        return bytes[(static_cast<std::size_t>(y) << 8) | x];
    }
};

struct TexPageBank {
    std::vector<u8> bytes;

    bool load(std::span<const u8> data);
    std::size_t full_pages() const noexcept { return bytes.size() / kLut64KSize; }
    u8 sample(u32 page_offset, u8 u, u8 v) const noexcept {
        const std::size_t idx = static_cast<std::size_t>(page_offset) +
                                (static_cast<std::size_t>(v) << 8) + u;
        return (idx < bytes.size()) ? bytes[idx] : static_cast<u8>(0);
    }
};

struct MenuBkgAtlas {
    std::vector<u8> glyphs; // 37,696 bytes
    std::array<u8, kMenuBkgFillBytes> fill_colors{};
};

bool load_menubkg_atlas(std::span<const u8> data, MenuBkgAtlas& out);

} // namespace rd::formats

#endif // RD_CORE_FORMATS_PALETTE_LUT_HPP
