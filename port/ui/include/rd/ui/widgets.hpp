#ifndef RD_UI_WIDGETS_HPP
#define RD_UI_WIDGETS_HPP

#include <rd/core/types.hpp>
#include <rd/ui/clay_context.hpp>
#include <rd/ui/custom_commands.hpp>
#include <rd/ui/ui_font_ids.hpp>

#include <functional>
#include <span>
#include <string_view>

namespace rd::ui {

namespace theme {
inline constexpr Clay_Color kGold{255.0f, 208.0f, 42.0f, 255.0f};
inline constexpr Clay_Color kCrimson{192.0f, 36.0f, 36.0f, 255.0f};
inline constexpr Clay_Color kCrimsonDark{128.0f, 22.0f, 26.0f, 255.0f};
inline constexpr Clay_Color kSlatePanel{22.0f, 26.0f, 36.0f, 224.0f};
inline constexpr Clay_Color kInsetBg{12.0f, 15.0f, 22.0f, 236.0f};
inline constexpr Clay_Color kTextBright{246.0f, 248.0f, 252.0f, 255.0f};
inline constexpr Clay_Color kTextMuted{172.0f, 180.0f, 196.0f, 255.0f};
inline constexpr Clay_Color kTextDisabled{114.0f, 120.0f, 134.0f, 255.0f};
inline constexpr Clay_Color kSuccess{92.0f, 224.0f, 128.0f, 255.0f};
inline constexpr Clay_Color kError{255.0f, 96.0f, 96.0f, 255.0f};
inline constexpr Clay_Color kBorderIdle{92.0f, 102.0f, 124.0f, 210.0f};
inline constexpr Clay_Color kBorderFocus{255.0f, 208.0f, 42.0f, 255.0f};
} // namespace theme

f32 compute_ui_scale(f32 layout_w, f32 layout_h) noexcept;
UiFontId pick_lft_font(bool focused, bool enabled, bool blue_theme = false) noexcept;

struct IgnitionHeaderDesc {
    std::string_view title;
    std::string_view subtitle;
    bool show_logo = true;
    bool assets_loaded = false;
    f32 scale = 1.0f;
};

struct IgnitionBandGroupDesc {
    Clay_ElementId id{};
    std::span<const i32> row_widths_logical; // width of each band in 320x200 MENUBKG units
    i32 focused_row = -1;
    f32 band_scale = 2.0f; // logical layout pixels per MENUBKG pixel
    i32 lut_row = 3;
};

struct IgnitionBandButtonDesc {
    Clay_ElementId id{};
    std::string_view label;
    std::string_view badge;
    bool focused = false;
    bool enabled = true;
    bool blue_theme = false;
    bool use_lft = true;
    f32 row_height = 38.0f;
    u16 font_size = 18;
};

struct IgnitionCyclerDesc {
    Clay_ElementId id{};
    std::string_view label;
    std::string_view value;
    bool focused = false;
    bool enabled = true;
    bool blue_theme = false;
    bool use_lft = false;
    f32 row_height = 34.0f;
    u16 font_size = 16;
};

struct IgnitionToggleDesc {
    Clay_ElementId id{};
    std::string_view label;
    bool value = false;
    std::string_view on_label = "ON";
    std::string_view off_label = "OFF";
    bool focused = false;
    bool enabled = true;
    bool use_lft = false;
    f32 row_height = 34.0f;
    u16 font_size = 16;
};

struct IgnitionNumberFieldDesc {
    Clay_ElementId id{};
    std::string_view label;
    std::string_view value_text;
    bool focused = false;
    bool editing = false;
    bool enabled = true;
    f32 row_height = 34.0f;
    u16 font_size = 16;
};

struct IgnitionTextInputDesc {
    Clay_ElementId id{};
    std::string_view label;
    std::string_view value;
    std::string_view placeholder;
    bool focused = false;
    bool editing = false;
    bool enabled = true;
    f32 height = 36.0f;
    u16 font_size = 15;
};

struct IgnitionProgressBarDesc {
    Clay_ElementId id{};
    f32 fraction = 0.0f;
    bool indeterminate = false;
    f32 phase = 0.0f;
    std::string_view status_label;
    bool show_percent = true;
    f32 bar_height = 22.0f;
    u16 font_size = 14;
};

struct IgnitionScrollListDesc {
    Clay_ElementId id{};
    f32 height = 160.0f;
    u16 padding = 8;
    u16 child_gap = 4;
};

struct IgnitionToastDesc {
    std::string_view text;
    bool classic_accent = false; // crimson when true (Original GFX), gold when false (Enhanced)
    f32 alpha = 1.0f;
    f32 top_offset = 18.0f;
    u16 font_size = 16;
};

struct IgnitionHintItem {
    std::string_view key_badge;
    std::string_view label;
    bool crimson_accent = false;
};

struct IgnitionHintStackDesc {
    std::span<const IgnitionHintItem> items;
    f32 right_offset = 16.0f;
    f32 top_offset = 14.0f;
    u16 font_size = 14;
    bool align_bottom = false;
};

struct IgnitionFooterHint {
    std::string_view key;
    std::string_view action;
};

struct IgnitionCornersDesc {
    i32 scale = 0;
    i32 lut_row = 3;
};

struct IgnitionCardDesc {
    Clay_ElementId id{};
    Clay_Sizing sizing{sizing_grow(), sizing_fit()};
    Clay_Padding padding{14, 14, 12, 12};
    u16 child_gap = 8;
    Clay_LayoutDirection direction = CLAY_TOP_TO_BOTTOM;
    Clay_ChildAlignment alignment{CLAY_ALIGN_X_LEFT, CLAY_ALIGN_Y_TOP};
    bool highlighted = false;
    bool accent_left_bar = false;
    Clay_Color accent_color = theme::kGold;
    Clay_Color tint{255.0f, 255.0f, 255.0f, 232.0f};
    f32 bevel_px = 2.0f;
};

void ignition_header(ClayContext& ctx, const IgnitionHeaderDesc& desc);
void ignition_band_group(ClayContext& ctx, const IgnitionBandGroupDesc& desc,
                         const std::function<void()>& body);
void ignition_band_button(ClayContext& ctx, const IgnitionBandButtonDesc& desc);
void ignition_cycler(ClayContext& ctx, const IgnitionCyclerDesc& desc);
void ignition_toggle(ClayContext& ctx, const IgnitionToggleDesc& desc);
void ignition_number_field(ClayContext& ctx, const IgnitionNumberFieldDesc& desc);
void ignition_text_input(ClayContext& ctx, const IgnitionTextInputDesc& desc);
void ignition_progress_bar(ClayContext& ctx, const IgnitionProgressBarDesc& desc);
void ignition_scroll_list(ClayContext& ctx, const IgnitionScrollListDesc& desc,
                          const std::function<void()>& body);
void ignition_toast(ClayContext& ctx, const IgnitionToastDesc& desc);
void ignition_hint_stack(ClayContext& ctx, const IgnitionHintStackDesc& desc);
void ignition_footer_hints(ClayContext& ctx, std::span<const IgnitionFooterHint> hints,
                           u16 font_size = 13);
void ignition_corners(ClayContext& ctx, const IgnitionCornersDesc& desc = {});
void ignition_card(ClayContext& ctx, const IgnitionCardDesc& desc,
                   const std::function<void()>& body);

} // namespace rd::ui

#endif // RD_UI_WIDGETS_HPP
