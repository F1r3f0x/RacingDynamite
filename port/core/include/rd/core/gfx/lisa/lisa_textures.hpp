#pragma once

#include <array>
#include <rd/core/hal/vfs.hpp>

namespace rd::gfx {

using LisaPalette = std::span<const u8, 768>;

// Unlike the Windows pointer table, copies of a sheet retain valid bindings.
// Each four adjacent U slots select the same expanded strip.
class LisaTextureSheet {
  public:
    friend struct LisaSystem;
    bool has_mipmaps() const { return !levels_[1].empty(); }
    bool expanded() const { return !strips_[0].empty(); }
    std::span<const u8> mip_level(u32 level) const;
    std::span<const u8> expanded_plane(u32 slot) const;

  private:
    friend class LisaTextures;
    std::array<std::vector<u8>, 5> levels_;
    std::array<std::vector<u8>, 4> strips_;
};

class LisaTextures {
  public:
    void load_or_create_shading_table(LisaPalette palette, hal::IFileSystem* fs = nullptr);
    bool generate_mipmaps(u32 slot, std::span<const u8> pixels, i32 levels, i32 tile_width = 64,
                          i32 tile_height = 64, bool expand = false);
    std::span<const u8> rgb_lookup() const { return lookup_; }
    // Scene dispatch is shared by all sheets. A plain sheet still participates
    // in adaptive batches once a different sheet has enabled them.
    bool mip_batches() const { return mip_batches_; }
    bool adaptive_batches() const { return mip_batches_ && expansion_enabled; }
    bool expansion_enabled = false;
    i32 touch_iteration = 1;
    std::vector<LisaTextureSheet> sheets;

  private:
    bool mip_batches_ = false;
    std::array<u8, 768> palette_{};
    std::vector<u8> lookup_;
};

} // namespace rd::gfx
