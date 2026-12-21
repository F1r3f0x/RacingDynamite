#ifndef RD_CORE_FORMATS_IMAGES_HPP
#define RD_CORE_FORMATS_IMAGES_HPP

#include <rd/core/hal/video.hpp>
#include <rd/core/types.hpp>
#include <span>
#include <vector>

namespace rd::formats {

inline constexpr std::size_t kPicHeaderSize = 846; // 0x34E
inline constexpr u16 kPicMagic = 0x9500u;

struct PicImage {
    u16 width = 0;
    u16 height = 0;
    i16 x_offset = 0;
    i16 y_offset = 0;
    hal::Palette256 palette{};
    std::vector<u8> pixels;
};

bool load_pic_image(std::span<const u8> data, PicImage& out);

// Preserves Gfx_LoadLegacyPicTexture (RVA 0x63250) independent signed-byte extension quirk.
inline constexpr i32 decode_legacy_pic_dim(u8 lo, u8 hi) noexcept {
    return static_cast<i32>(static_cast<i8>(lo)) + (static_cast<i32>(static_cast<i8>(hi)) << 8);
}

struct TgaIndexedImage {
    u16 width = 0;
    u16 height = 0;
    std::vector<u8> pixels;
};

struct TgaRgb555Image {
    u16 width = 0;
    u16 height = 0;
    u8 descriptor = 0;
    std::vector<u16> pixels_rgb555;
};

// Matches Gfx_LoadTgaTexture (RVA 0x633A0): color_map_type==1, bpp==8, ignores image_type.
bool load_tga_indexed(std::span<const u8> data, TgaIndexedImage& out);
bool load_tga_rgb555(std::span<const u8> data, TgaRgb555Image& out);

// Matches Screenshot_SaveTGA (VA 0x00446040): 786 + W*H Type 1 TGA with BGR palette & 0x20 descriptor.
std::vector<u8> encode_tga_screenshot(u16 width, u16 height,
                                      const hal::Palette256& palette,
                                      std::span<const u8> pixels);

} // namespace rd::formats

#endif // RD_CORE_FORMATS_IMAGES_HPP
