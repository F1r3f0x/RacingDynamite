#ifndef RD_UI_FONT_IDS_HPP
#define RD_UI_FONT_IDS_HPP

#include <rd/core/types.hpp>

namespace rd::ui {

enum class UiFontId : u16 {
    lft_red_lite = 0,
    lft_red_dark = 1,
    lft_red_grey = 2,
    lft_blue_lite = 3,
    lft_blue_dark = 4,
    lft_blue_grey = 5,
    lft_small = 6,
    lft_mini = 7,
    lft_result = 8,
    ui_sans = 9,
    ui_mono = 10,
    count = 11,
};

constexpr bool is_lft_font(UiFontId id) noexcept {
    return static_cast<u16>(id) <= static_cast<u16>(UiFontId::lft_result);
}

} // namespace rd::ui

#endif // RD_UI_FONT_IDS_HPP
