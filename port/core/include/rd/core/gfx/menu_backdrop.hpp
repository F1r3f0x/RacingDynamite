#pragma once
#include <rd/core/formats/menu_3d_formats.hpp>
#include <rd/core/gfx/lisa/lisa_grid.hpp>

struct RdMenuIO;

namespace rd::gfx {
class MenuBackdrop {
  public:
    // Frame spans point into the owned PFM buffer.
    MenuBackdrop() = default;
    MenuBackdrop(const MenuBackdrop&) = delete;
    MenuBackdrop& operator=(const MenuBackdrop&) = delete;
    bool load(hal::IFileSystem& files);
    bool advance(double delta, std::span<const u8> lookup, RdMenuIO* audio = nullptr,
                 bool skip_raster = false);
    std::span<const u8> pixels() const { return pixels_; }
    std::span<const LisaRasterCommand> packets() const { return packets_; }
    const LisaTextures& textures() const { return raster_.textures; }
    std::span<const u8> shade() const { return shade_; }
    std::span<const u8> transparent() const { return transparent_; }

  private:
    friend struct MenuBackdropTrace;
    struct Frame {
        std::span<const u8> points, commands;
    };
    std::vector<u8> data_, shade_, transparent_, pixels_;
    std::vector<formats::PsqSequence> sequences_;
    std::vector<Frame> frames_;
    std::vector<u32> triangles_, quads_, coordinates_;
    i32 command_bytes_ = 0, point_bytes_ = 0;
    std::vector<LisaRasterCommand> packets_;
    LisaSystem raster_;
    i32 sequence_ = 0;
    i32 offset_ = 0;
    double phase_ = 0;
    bool decode(Frame frame);
};
} // namespace rd::gfx
