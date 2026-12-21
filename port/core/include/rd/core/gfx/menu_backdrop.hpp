#pragma once
#include <rd/core/formats/menu_3d_formats.hpp>
#include <rd/core/gfx/lisa/lisa_grid.hpp>

namespace rd::gfx {
class MenuBackdrop {
  public:
    // Frame spans point into the owned PFM buffer.
    MenuBackdrop() = default;
    MenuBackdrop(const MenuBackdrop&) = delete;
    MenuBackdrop& operator=(const MenuBackdrop&) = delete;
    bool load(hal::IFileSystem& files);
    bool advance(u32 elapsed_ms, std::span<const u8> lookup);
    std::span<const u8> pixels() const { return pixels_; }

  private:
    struct Frame {
        std::span<const u8> points, commands;
    };
    std::vector<u8> data_, shade_, transparent_, pixels_;
    std::vector<formats::PsqSequence> sequences_;
    std::vector<Frame> frames_;
    std::span<const u8> triangles_, quads_;
    std::vector<LisaRasterCommand> packets_;
    LisaSystem raster_;
    size_t sequence_ = 0;
    i32 offset_ = 0;
    double phase_ = 0;
    bool decode(Frame frame);
};
} // namespace rd::gfx
