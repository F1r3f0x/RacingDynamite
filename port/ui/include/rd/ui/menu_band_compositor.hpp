#ifndef RD_UI_MENU_BAND_COMPOSITOR_HPP
#define RD_UI_MENU_BAND_COMPOSITOR_HPP

#include <rd/core/types.hpp>
#include <rd/ui/custom_commands.hpp>
#include <rd/ui/gl_indexed_pipeline.hpp>
#include <rd/ui/menu_assets.hpp>

#include <array>
#include <span>
#include <vector>

namespace rd::ui {

class MenuBandCompositor {
  public:
    MenuBandCompositor() = default;

    MenuBandCompositor(const MenuBandCompositor&) = delete;
    MenuBandCompositor& operator=(const MenuBandCompositor&) = delete;

    bool init(GlIndexedPipeline& pipeline);
    void shutdown(GlIndexedPipeline& pipeline);
    void invalidate_asset_cache() noexcept;
    // The caller owns the premultiplied texture. Zero selects the retail logo.
    void set_logo_texture(GLuint texture) noexcept { logo_texture_ = texture; }

    bool composite_bands(GlIndexedPipeline& pipeline, const MenuAssetBundle& assets,
                         const PixelRect& dst_rect, i32 logical_w, i32 logical_h,
                         std::span<const MenuBandRow> rows, i32 lut_row = 3);

    void composite_logo(GlIndexedPipeline& pipeline, const MenuAssetBundle& assets,
                        const PixelRect& dst_rect, i32 lut_row = 3);

    void composite_corners(GlIndexedPipeline& pipeline, const MenuAssetBundle& assets,
                           const PixelRect& canvas, i32 scale, i32 lut_row = 3);

  private:
    bool initialized_ = false;
    IndexedOverlaySlot band_slot_{};
    IndexedOverlaySlot logo_slot_{};
    GLuint logo_texture_ = 0;
    std::array<IndexedOverlaySlot, 4> corner_slots_{};
    bool logo_uploaded_ = false;
    bool corners_uploaded_ = false;
    std::vector<u8> scratch_;
};

} // namespace rd::ui

#endif // RD_UI_MENU_BAND_COMPOSITOR_HPP
