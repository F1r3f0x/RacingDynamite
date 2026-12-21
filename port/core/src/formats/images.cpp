#include <rd/core/formats/images.hpp>

namespace rd::formats {

bool load_pic_image(std::span<const u8> data, PicImage& out) {
    if (data.size() < kPicHeaderSize) {
        return false;
    }
    BinaryReader br(data);
    u32 file_size = 0;
    u16 magic = 0;
    u8 bpp = 0;
    if (!br.read_u32_le(file_size) || !br.read_u16_le(magic) ||
        !br.read_u16_le(out.width) || !br.read_u16_le(out.height) ||
        !br.read_i16_le(out.x_offset) || !br.read_i16_le(out.y_offset)) {
        return false;
    }
    if (magic != kPicMagic) {
        return false;
    }
    if (!br.skip(4) || !br.read_u8(bpp) || bpp != 8) {
        return false;
    }
    const std::size_t expected_pixels = static_cast<std::size_t>(out.width) * out.height;
    if (data.size() < kPicHeaderSize + expected_pixels) {
        return false;
    }
    if (!br.seek(0x48)) {
        return false;
    }
    for (std::size_t i = 0; i < 256; ++i) {
        if (!br.read_u8(out.palette[i].r) || !br.read_u8(out.palette[i].g) || !br.read_u8(out.palette[i].b)) {
            return false;
        }
    }
    if (!br.seek(kPicHeaderSize)) {
        return false;
    }
    out.pixels.resize(expected_pixels);
    return br.read_bytes(out.pixels);
}

bool load_tga_indexed(std::span<const u8> data, TgaIndexedImage& out) {
    if (data.size() < 18) {
        return false;
    }
    BinaryReader br(data);
    u8 id_len = 0, cmap_type = 0, cmap_bits = 0, bpp = 0;
    u16 cmap_len = 0;
    if (!br.read_u8(id_len) || !br.read_u8(cmap_type) || cmap_type != 1) {
        return false;
    }
    if (!br.seek(5) || !br.read_u16_le(cmap_len) || !br.read_u8(cmap_bits)) {
        return false;
    }
    if (!br.seek(12) || !br.read_u16_le(out.width) || !br.read_u16_le(out.height) ||
        !br.read_u8(bpp) || bpp != 8) {
        return false;
    }
    const std::size_t pixel_offset =
        18u + static_cast<std::size_t>(id_len) +
        static_cast<std::size_t>(cmap_len) * static_cast<std::size_t>(cmap_bits / 8u);
    const std::size_t pixel_bytes = static_cast<std::size_t>(out.width) * out.height;
    if (pixel_offset > data.size() || pixel_bytes > data.size() - pixel_offset) {
        return false;
    }
    out.pixels.assign(
        data.begin() + static_cast<std::ptrdiff_t>(pixel_offset),
        data.begin() + static_cast<std::ptrdiff_t>(pixel_offset + pixel_bytes));
    return true;
}

bool load_tga_rgb555(std::span<const u8> data, TgaRgb555Image& out) {
    if (data.size() < 18) {
        return false;
    }
    BinaryReader br(data);
    u8 id_len = 0, cmap_type = 0, img_type = 0, bpp = 0;
    if (!br.read_u8(id_len) || !br.read_u8(cmap_type) || !br.read_u8(img_type)) {
        return false;
    }
    if (cmap_type != 0 || img_type != 2) {
        return false;
    }
    if (!br.seek(12) || !br.read_u16_le(out.width) || !br.read_u16_le(out.height) ||
        !br.read_u8(bpp) || !br.read_u8(out.descriptor) || bpp != 16) {
        return false;
    }
    const std::size_t pixel_offset = 18u + id_len;
    const std::size_t count = static_cast<std::size_t>(out.width) * out.height;
    if (pixel_offset > data.size() || count * 2u > data.size() - pixel_offset) {
        return false;
    }
    if (!br.seek(pixel_offset)) return false;
    out.pixels_rgb555.resize(count);
    for (std::size_t i = 0; i < count; ++i) {
        if (!br.read_u16_le(out.pixels_rgb555[i])) return false;
    }
    return true;
}

std::vector<u8> encode_tga_screenshot(u16 width, u16 height,
                                      const hal::Palette256& palette,
                                      std::span<const u8> pixels) {
    const std::size_t expected = static_cast<std::size_t>(width) * height;
    if (pixels.size() < expected) {
        return {};
    }
    std::vector<u8> out(0x312u + expected, 0);
    BinaryWriter bw(out);
    bw.write_u8(0);      // ID length
    bw.write_u8(1);      // color map present
    bw.write_u8(1);      // uncompressed color-mapped
    bw.write_u16_le(0);  // color map origin
    bw.write_u16_le(256);
    bw.write_u8(24);
    bw.write_u16_le(0);  // X origin
    bw.write_u16_le(0);  // Y origin
    bw.write_u16_le(width);
    bw.write_u16_le(height);
    bw.write_u8(8);
    bw.write_u8(0x20);   // top-left origin
    for (std::size_t i = 0; i < 256; ++i) {
        bw.write_u8(palette[i].b);
        bw.write_u8(palette[i].g);
        bw.write_u8(palette[i].r);
    }
    for (std::size_t i = 0; i < expected; ++i) {
        bw.write_u8(pixels[i]);
    }
    return out;
}

} // namespace rd::formats
