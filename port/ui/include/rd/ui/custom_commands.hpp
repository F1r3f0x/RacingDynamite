#ifndef RD_UI_CUSTOM_COMMANDS_HPP
#define RD_UI_CUSTOM_COMMANDS_HPP

#include <clay.h>

#include <rd/core/types.hpp>

#include <type_traits>

namespace rd::ui {

struct MenuBandRow {
    i32 x = 0;
    i32 cell = 0;
    i32 width = 0;
    i32 offset = 0;
    bool alternate = false;
};

struct UiImageRef {
    u32 gl_texture = 0;
    f32 u0 = 0.0f;
    f32 v0 = 0.0f;
    f32 u1 = 1.0f;
    f32 v1 = 1.0f;
    bool flip_y = false;
};

enum class CustomKind : u8 {
    ignition_band_group = 0,
    ignition_card = 1,
    ignition_logo = 2,
    ignition_corners = 3,
    ignition_progress = 4,
    ignition_pill = 5,
};

struct CustomCommand {
    CustomKind kind = CustomKind::ignition_card;

    // ignition_band_group
    const MenuBandRow* rows = nullptr;
    u32 row_count = 0;
    i32 logical_w = 0;
    i32 logical_h = 0;
    i32 lut_row = 3;
    i32 focused_row = -1;

    // ignition_card
    bool highlighted = false;
    bool accent_left_bar = false;
    Clay_Color accent_color{255.0f, 208.0f, 42.0f, 255.0f};
    Clay_Color tint{255.0f, 255.0f, 255.0f, 232.0f};
    f32 bevel_px = 2.0f;

    // ignition_corners
    i32 scale = 0;

    // ignition_progress
    f32 fraction = 0.0f;
    bool indeterminate = false;
    f32 phase = 0.0f;

    // ignition_pill
    bool pill_blue = false;
    i32 pill_scale = 2;
};

static_assert(std::is_trivially_destructible_v<MenuBandRow>);
static_assert(std::is_trivially_destructible_v<UiImageRef>);
static_assert(std::is_trivially_destructible_v<CustomCommand>);

} // namespace rd::ui

#endif // RD_UI_CUSTOM_COMMANDS_HPP
