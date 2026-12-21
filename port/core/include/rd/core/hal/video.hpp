#ifndef RD_CORE_HAL_VIDEO_HPP
#define RD_CORE_HAL_VIDEO_HPP

#include <array>
#include <rd/core/types.hpp>
#include <span>

namespace rd::hal {

struct RgbColor {
    u8 r = 0;
    u8 g = 0;
    u8 b = 0;
};

using Palette256 = std::array<RgbColor, 256>;

struct FrameView {
    u32 width = 0;
    u32 height = 0;
    u32 pitch_bytes = 0;
    std::span<const u8> pixels;
    const Palette256* palette = nullptr;
};

class IVideoOutput {
public:
    virtual ~IVideoOutput() = default;

    virtual bool set_mode(u32 width, u32 height) = 0;
    virtual void present(const FrameView& frame) = 0;
};

} // namespace rd::hal

#endif // RD_CORE_HAL_VIDEO_HPP
