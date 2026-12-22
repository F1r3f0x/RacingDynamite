#include <rd/core/formats/cdp_video.hpp>
#include <rd/core/gfx/color.hpp>

#include <cstring>

namespace rd::formats {

bool CdpDecoder::open(std::span<const u8> file_bytes) noexcept {
    stream_ = {};
    if (file_bytes.size() < kCdpHeaderSize) return false;
    stream_.file_data = file_bytes.data();
    stream_.end = file_bytes.data() + file_bytes.size();
    if (!Menu_CdpOpenFile(&stream_)) return false;
    static_assert(sizeof(palette_) == 768);
    std::memcpy(palette_.data(), stream_.palette, sizeof(palette_));
    return true;
}

i32 CdpDecoder::decode_next_frame(std::span<u8> pixels) noexcept {
    stream_.pixel_buffer = pixels.data();
    stream_.capacity = pixels.size();
    const auto result = Menu_CdpDecodeFrame(&stream_);
    stream_.pixel_buffer = nullptr;
    stream_.capacity = 0;
    return result;
}

hal::Palette256 blend_palette(const hal::Palette256& src,
                              const hal::Palette256& dst,
                              i32 factor) noexcept {
    static_assert(sizeof(hal::Palette256) == 768);
    hal::Palette256 out{};
    gfx::blend_palette(reinterpret_cast<const u8*>(&src), reinterpret_cast<const u8*>(&dst),
                       reinterpret_cast<u8*>(&out), factor);
    return out;
}

} // namespace rd::formats
