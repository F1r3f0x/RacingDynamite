#ifndef RD_CORE_FORMATS_CDP_VIDEO_HPP
#define RD_CORE_FORMATS_CDP_VIDEO_HPP

#include <rd/core/hal/video.hpp>
#include <rd/core/types.hpp>
#include <span>

namespace rd::formats {

inline constexpr std::size_t kCdpHeaderSize = 0x310; // 784 bytes

// Port of Menu_CdpOpenFile (0x12580), Menu_CdpDecodeFrame (0x12610), and Cdp_DecompressRLE (0x99ABC).
class CdpDecoder {
public:
    bool open(std::span<const u8> file_bytes) noexcept;
    // Returns 1 if more frames remain (or loop==1), 0 on end of non-looping clip, -1 if closed.
    i32 decode_next_frame(std::span<u8> pixels) noexcept;

    bool is_open() const noexcept { return open_; }
    u16 frame_count() const noexcept { return frame_count_; }
    u16 current_frame() const noexcept { return current_frame_; }
    u16 loop_flag() const noexcept { return loop_flag_; }
    u16 width() const noexcept { return width_; }
    u16 height() const noexcept { return height_; }
    std::size_t cursor() const noexcept { return cursor_; }
    const hal::Palette256& palette() const noexcept { return palette_; }

private:
    std::span<const u8> data_;
    bool open_ = false;
    u16 frame_count_ = 0;
    u16 current_frame_ = 0;
    u16 loop_flag_ = 0;
    u16 width_ = 0;
    u16 height_ = 0;
    std::size_t cursor_ = 0;
    hal::Palette256 palette_{};
};

// Matches Color_BlendPalette (RVA 0x464F0).
hal::Palette256 blend_palette(const hal::Palette256& src,
                              const hal::Palette256& dst,
                              i32 factor) noexcept;

} // namespace rd::formats

#endif // RD_CORE_FORMATS_CDP_VIDEO_HPP
