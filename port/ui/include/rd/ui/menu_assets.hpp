#ifndef RD_UI_MENU_ASSETS_HPP
#define RD_UI_MENU_ASSETS_HPP

#include <rd/core/formats/fonts.hpp>
#include <rd/core/hal/vfs.hpp>
#include <rd/core/hal/video.hpp>
#include <rd/core/types.hpp>
#include <rd/ui/ui_font_ids.hpp>

#include <array>
#include <span>
#include <string>
#include <vector>

namespace rd::ui {

struct IndexedSprite {
    i32 width = 0;
    i32 height = 0;
    std::vector<u8> pixels;

    bool empty() const noexcept {
        return width <= 0 || height <= 0 ||
               pixels.size() < static_cast<std::size_t>(width) * static_cast<std::size_t>(height);
    }
};

enum class LftFontSlot : u8 {
    red_lite = 0,
    red_dark = 1,
    red_grey = 2,
    blue_lite = 3,
    blue_dark = 4,
    blue_grey = 5,
    small = 6,
    mini = 7,
    result = 8,
    count = 9,
};

class MenuAssetBundle {
  public:
    MenuAssetBundle();

    bool load(hal::IFileSystem& files, std::string* error = nullptr);
    void clear();

    bool loaded() const noexcept { return loaded_; }
    const hal::Palette256& menu_palette() const noexcept { return menu_palette_; }
    std::span<const u8> menu_tab() const noexcept { return menu_tab_; }
    std::span<const u8> canada_shd() const noexcept { return canada_shd_; }
    std::span<const u8> panel_tiles() const noexcept { return panel_tiles_; }
    const std::array<u8, 24>& panel_fill_indices() const noexcept { return panel_fill_indices_; }
    const std::array<hal::RgbColor, 24>& panel_fill_rgb() const noexcept {
        return panel_fill_rgb_;
    }
    const IndexedSprite& logo() const noexcept { return logo_; }
    const std::array<IndexedSprite, 4>& corners() const noexcept { return corners_; }
    const IndexedSprite& cursor() const noexcept { return cursor_; }
    const formats::LftFont* lft_font(UiFontId id) const noexcept;

  private:
    void reset_fallback_gradient() noexcept;

    bool loaded_ = false;
    hal::Palette256 menu_palette_{};
    std::vector<u8> menu_tab_;
    std::vector<u8> canada_shd_;
    std::vector<u8> panel_tiles_;
    std::array<u8, 24> panel_fill_indices_{};
    std::array<hal::RgbColor, 24> panel_fill_rgb_{};
    IndexedSprite logo_{};
    std::array<IndexedSprite, 4> corners_{};
    IndexedSprite cursor_{};
    std::array<formats::LftFont, static_cast<std::size_t>(LftFontSlot::count)> lft_fonts_{};
};

} // namespace rd::ui

#endif // RD_UI_MENU_ASSETS_HPP
