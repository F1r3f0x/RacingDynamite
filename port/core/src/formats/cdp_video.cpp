#include <rd/core/formats/cdp_video.hpp>

#include <cstring>

namespace rd::formats {

bool CdpDecoder::open(std::span<const u8> file_bytes) noexcept {
    open_ = false;
    data_ = file_bytes;
    if (file_bytes.size() < kCdpHeaderSize) {
        return false;
    }
    if (file_bytes[1] != 'D' || file_bytes[2] != 'P' || file_bytes[3] != 0 || file_bytes[0] != 'C') {
        return false;
    }
    BinaryReader br(file_bytes);
    u16 version = 0;
    if (!br.seek(4) || !br.read_u16_le(version) || version != 100u) {
        return false;
    }
    if (!br.read_u16_le(frame_count_) || !br.read_u16_le(loop_flag_) ||
        !br.read_u16_le(width_) || !br.read_u16_le(height_)) {
        return false;
    }
    if (!br.seek(0x10)) {
        return false;
    }
    for (std::size_t i = 0; i < 256; ++i) {
        if (!br.read_u8(palette_[i].r) || !br.read_u8(palette_[i].g) || !br.read_u8(palette_[i].b)) {
            return false;
        }
    }
    cursor_ = kCdpHeaderSize;
    current_frame_ = 0;
    open_ = true;
    return true;
}

i32 CdpDecoder::decode_next_frame(std::span<u8> pixels) noexcept {
    if (!open_) {
        return -1;
    }
    bool complete = false;
    std::size_t out_pos = 0;
    while (cursor_ < data_.size()) {
        const u8 op = data_[cursor_++];
        if (op <= 0xF5u) {
            if (out_pos < pixels.size()) {
                pixels[out_pos] = op;
            }
            ++out_pos;
        } else if (op == 0xF6u) {
            if (cursor_ >= data_.size()) break;
            const u8 lit = data_[cursor_++];
            if (out_pos < pixels.size()) {
                pixels[out_pos] = lit;
            }
            ++out_pos;
        } else if (op >= 0xF7u && op <= 0xFAu) {
            out_pos += static_cast<std::size_t>(op - 0xF5u); // 2, 3, 4, or 5
        } else if (op == 0xFBu) {
            if (cursor_ >= data_.size()) break;
            out_pos += data_[cursor_++];
        } else if (op == 0xFCu) {
            if (cursor_ + 2 > data_.size()) break;
            BinaryReader br(data_.subspan(cursor_, 2));
            u16 skip = 0;
            br.read_u16_le(skip);
            cursor_ += 2;
            out_pos += skip;
        } else if (op == 0xFDu) {
            if (cursor_ + 2 > data_.size()) break;
            const u32 raw_count = data_[cursor_++];
            const u8 color = data_[cursor_++];
            const std::size_t count = (raw_count == 0u) ? 256u : raw_count;
            if (out_pos < pixels.size()) {
                const std::size_t n = (out_pos + count <= pixels.size()) ? count : (pixels.size() - out_pos);
                std::memset(pixels.data() + out_pos, color, n);
            }
            out_pos += count;
        } else if (op == 0xFEu) {
            if (cursor_ + 3 > data_.size()) break;
            BinaryReader br(data_.subspan(cursor_, 2));
            u16 raw_count = 0;
            br.read_u16_le(raw_count);
            cursor_ += 2;
            const u8 color = data_[cursor_++];
            const std::size_t count = (raw_count == 0u) ? 65536u : raw_count;
            if (out_pos < pixels.size()) {
                const std::size_t n = (out_pos + count <= pixels.size()) ? count : (pixels.size() - out_pos);
                std::memset(pixels.data() + out_pos, color, n);
            }
            out_pos += count;
        } else { // 0xFF end of frame
            complete = true;
            break;
        }
    }

    if (!complete) {
        open_ = false;
        return -1;
    }
    current_frame_ = static_cast<u16>(current_frame_ + 1u);
    if (current_frame_ == frame_count_) {
        cursor_ = kCdpHeaderSize;
        current_frame_ = 0;
        return (loop_flag_ == 1u) ? 1 : 0;
    }
    return 1;
}

hal::Palette256 blend_palette(const hal::Palette256& src,
                              const hal::Palette256& dst,
                              i32 factor) noexcept {
    if (factor >= 256) {
        return dst;
    }
    hal::Palette256 out{};
    auto blend_ch = [factor](u8 s, u8 d) -> u8 {
        const i32 diff = static_cast<i32>(d) - static_cast<i32>(s);
        const i32 prod = static_cast<i32>(static_cast<u32>(diff) * static_cast<u32>(factor));
        return static_cast<u8>((static_cast<i32>(s) + (prod / 256)) & 0xFF);
    };
    for (std::size_t i = 0; i < 256; ++i) {
        out[i].r = blend_ch(src[i].r, dst[i].r);
        out[i].g = blend_ch(src[i].g, dst[i].g);
        out[i].b = blend_ch(src[i].b, dst[i].b);
    }
    return out;
}

} // namespace rd::formats
