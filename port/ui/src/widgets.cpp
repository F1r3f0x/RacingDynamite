#include <rd/ui/widgets.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

namespace rd::ui {
namespace {

Clay_Color scale_alpha(Clay_Color c, f32 alpha) noexcept {
    c.a = std::clamp(c.a * std::clamp(alpha, 0.0f, 1.0f), 0.0f, 255.0f);
    return c;
}

std::string to_mini_lft_text(std::string_view sv) {
    std::string out;
    out.reserve(sv.size());
    for (char c : sv) {
        if (c >= 'a' && c <= 'z') {
            out.push_back(static_cast<char>(c - ('a' - 'A')));
        } else if (c == '[') {
            out.push_back('(');
        } else if (c == ']') {
            out.push_back(')');
        } else if (c == '|') {
            out.push_back('/');
        } else if (c == '<' || c == '>') {
            out.push_back('-');
        } else {
            out.push_back(c);
        }
    }
    return out;
}

std::string_view trim_brackets(std::string_view sv) noexcept {
    while (!sv.empty() && sv.front() == ' ') sv.remove_prefix(1);
    while (!sv.empty() && sv.back() == ' ') sv.remove_suffix(1);
    if (sv.size() >= 2 &&
        ((sv.front() == '[' && sv.back() == ']') || (sv.front() == '(' && sv.back() == ')'))) {
        sv.remove_prefix(1);
        sv.remove_suffix(1);
    }
    while (!sv.empty() && sv.front() == ' ') sv.remove_prefix(1);
    while (!sv.empty() && sv.back() == ' ') sv.remove_suffix(1);
    return sv;
}

Clay_TextElementConfig make_text_cfg(UiFontId font_id, u16 font_size, Clay_Color color,
                                     Clay_TextAlignment align = CLAY_TEXT_ALIGN_LEFT,
                                     Clay_TextElementConfigWrapMode wrap = CLAY_TEXT_WRAP_NONE) {
    Clay_TextElementConfig cfg{};
    cfg.textColor = color;
    cfg.fontId = static_cast<u16>(font_id);
    cfg.fontSize = font_size;
    cfg.letterSpacing = 0;
    cfg.lineHeight = 0;
    cfg.wrapMode = wrap;
    cfg.textAlignment = align;
    return cfg;
}

} // namespace

f32 compute_ui_scale(f32 layout_w, f32 layout_h) noexcept {
    if (layout_w <= 0.0f || layout_h <= 0.0f) return 1.0f;
    const f32 sx = layout_w / 640.0f;
    const f32 sy = layout_h / 480.0f;
    return std::clamp(std::min(sx, sy), 1.0f, 3.0f);
}

UiFontId pick_lft_font(bool focused, bool enabled, bool blue_theme) noexcept {
    if (!enabled) {
        return blue_theme ? UiFontId::lft_blue_grey : UiFontId::lft_red_grey;
    }
    if (focused) {
        return blue_theme ? UiFontId::lft_blue_lite : UiFontId::lft_red_lite;
    }
    return blue_theme ? UiFontId::lft_blue_dark : UiFontId::lft_red_dark;
}

void ignition_header(ClayContext& ctx, const IgnitionHeaderDesc& desc) {
    const f32 s = std::max(1.0f, desc.scale);
    Clay_ElementDeclaration wrap{};
    wrap.layout.sizing = {sizing_grow(), sizing_fit()};
    wrap.layout.layoutDirection = CLAY_TOP_TO_BOTTOM;
    wrap.layout.childAlignment = {CLAY_ALIGN_X_CENTER, CLAY_ALIGN_Y_CENTER};
    wrap.layout.childGap = static_cast<u16>(std::lround(6.0f * s));
    ClayElementScope scope(wrap);

    if (desc.show_logo && desc.assets_loaded) {
        auto* cmd = ctx.alloc_frame<CustomCommand>();
        cmd->kind = CustomKind::ignition_logo;
        cmd->lut_row = 3;

        const f32 logo_scale = std::max(1.0f, std::floor(s * 1.35f));
        Clay_ElementDeclaration logo{};
        logo.layout.sizing = {sizing_fixed(173.0f * logo_scale), sizing_fixed(57.0f * logo_scale)};
        logo.custom.customData = cmd;
        ClayElementScope logo_scope(logo);
    } else if (!desc.title.empty()) {
        const u16 title_px = static_cast<u16>(std::clamp<i32>(
            static_cast<i32>(std::lround(26.0f * s)), 18, 56));
        emit_text(ctx.intern_string(desc.title),
                  make_text_cfg(desc.assets_loaded ? UiFontId::lft_red_lite : UiFontId::ui_sans,
                                title_px, desc.assets_loaded ? theme::kTextBright : theme::kGold,
                                CLAY_TEXT_ALIGN_CENTER));
    }

    if (!desc.subtitle.empty()) {
        const u16 sub_px = static_cast<u16>(std::clamp<i32>(
            static_cast<i32>(std::lround(14.0f * s)), 12, 28));
        emit_text(ctx.intern_string(desc.subtitle),
                  make_text_cfg(UiFontId::ui_sans, sub_px, theme::kTextMuted,
                                CLAY_TEXT_ALIGN_CENTER));
    }
}

void ignition_band_group(ClayContext& ctx, const IgnitionBandGroupDesc& desc,
                         const std::function<void()>& body) {
    const u32 n = static_cast<u32>(desc.row_widths_logical.size());
    const f32 bs = std::max(1.0f, desc.band_scale);

    i32 max_w = 120;
    for (i32 rw : desc.row_widths_logical) {
        max_w = std::max(max_w, rw);
    }
    // MENUBKG.DAT interior fill is [x + 13, x + 13 + width]; left cap reaches x - 19,
    // right cap reaches x + width + 45. Margin of +80 centers every band symmetrically with
    // zero cap clipping (x >= 27 >= 20, x + width + 45 <= logical_w - 7).
    const i32 logical_w = max_w + 80;
    const i32 logical_h = static_cast<i32>(n) * 19 + 21;

    MenuBandRow* rows = ctx.alloc_frame_array<MenuBandRow>(n);
    for (u32 i = 0; i < n; ++i) {
        const i32 w = std::max<i32>(32, desc.row_widths_logical[i]);
        rows[i].x = (logical_w - w) / 2 - 13;
        rows[i].cell = static_cast<i32>(i);
        rows[i].width = w;
        rows[i].offset = 0;
        rows[i].alternate = (static_cast<i32>(i) == desc.focused_row);
    }

    auto* cmd = ctx.alloc_frame<CustomCommand>();
    cmd->kind = CustomKind::ignition_band_group;
    cmd->rows = rows;
    cmd->row_count = n;
    cmd->logical_w = logical_w;
    cmd->logical_h = logical_h;
    cmd->lut_row = desc.lut_row;
    cmd->focused_row = desc.focused_row;

    Clay_ElementDeclaration decl{};
    decl.id = desc.id;
    decl.layout.sizing = {sizing_fixed(static_cast<f32>(logical_w) * bs),
                          sizing_fixed(static_cast<f32>(logical_h) * bs)};
    decl.layout.layoutDirection = CLAY_TOP_TO_BOTTOM;
    decl.layout.childAlignment = {CLAY_ALIGN_X_CENTER, CLAY_ALIGN_Y_TOP};
    decl.layout.padding.left = static_cast<u16>(std::lround(32.0f * bs));
    decl.layout.padding.right = static_cast<u16>(std::lround(32.0f * bs));
    decl.layout.padding.top = static_cast<u16>(std::lround(10.0f * bs));
    decl.layout.padding.bottom = static_cast<u16>(std::lround(11.0f * bs));
    decl.layout.childGap = 0;
    decl.custom.customData = cmd;

    ClayElementScope scope(decl);
    if (body) body();
}

void ignition_band_button(ClayContext& ctx, const IgnitionBandButtonDesc& desc) {
    Clay_ElementDeclaration decl{};
    decl.id = desc.id;
    decl.layout.sizing = {sizing_grow(), sizing_fixed(desc.row_height)};
    decl.layout.layoutDirection = CLAY_LEFT_TO_RIGHT;
    decl.layout.childAlignment = {
        desc.badge.empty() ? CLAY_ALIGN_X_CENTER : CLAY_ALIGN_X_LEFT,
        CLAY_ALIGN_Y_CENTER,
    };
    decl.layout.padding = padding_xy(14, 2);
    decl.layout.childGap = 8;

    ClayElementScope scope(decl);

    const UiFontId fid =
        desc.use_lft ? pick_lft_font(desc.focused, desc.enabled, desc.blue_theme)
                     : UiFontId::ui_sans;
    const Clay_Color col =
        desc.use_lft
            ? (desc.enabled ? theme::kTextBright : Clay_Color{180.0f, 180.0f, 180.0f, 200.0f})
            : (!desc.enabled ? theme::kTextDisabled
                             : (desc.focused ? theme::kGold : theme::kTextBright));

    emit_text(ctx.intern_string(desc.label),
              make_text_cfg(fid, desc.font_size, col,
                            desc.badge.empty() ? CLAY_TEXT_ALIGN_CENTER : CLAY_TEXT_ALIGN_LEFT));

    if (!desc.badge.empty()) {
        Clay_ElementDeclaration spacer{};
        spacer.layout.sizing = {sizing_grow(), sizing_fixed(1.0f)};
        {
            ClayElementScope sp(spacer);
        }
        const u16 badge_px = static_cast<u16>(std::max<i32>(11, static_cast<i32>(desc.font_size) - 3));
        emit_text(ctx.intern_string(desc.badge),
                  make_text_cfg(UiFontId::ui_mono, badge_px,
                                desc.focused ? theme::kGold : theme::kTextMuted,
                                CLAY_TEXT_ALIGN_RIGHT));
    }
}

void ignition_cycler(ClayContext& ctx, const IgnitionCyclerDesc& desc) {
    Clay_ElementDeclaration decl{};
    decl.id = desc.id;
    decl.layout.sizing = {sizing_grow(), sizing_fixed(desc.row_height)};
    decl.layout.layoutDirection = CLAY_LEFT_TO_RIGHT;
    decl.layout.childAlignment = {CLAY_ALIGN_X_LEFT, CLAY_ALIGN_Y_CENTER};
    decl.layout.padding = padding_xy(14, 2);
    decl.layout.childGap = 10;
    if (desc.focused && desc.enabled) {
        decl.backgroundColor = Clay_Color{168.0f, 34.0f, 34.0f, 128.0f};
        decl.cornerRadius = corner_radius_all(3.0f);
    }

    ClayElementScope scope(decl);

    const UiFontId lbl_font =
        desc.use_lft ? pick_lft_font(desc.focused, desc.enabled, desc.blue_theme)
                     : UiFontId::ui_sans;
    const Clay_Color lbl_col =
        !desc.enabled ? theme::kTextDisabled
                      : (desc.use_lft ? theme::kTextBright
                                      : (desc.focused ? theme::kGold : theme::kTextBright));

    emit_text(ctx.intern_string(desc.label), make_text_cfg(lbl_font, desc.font_size, lbl_col));

    Clay_ElementDeclaration spacer{};
    spacer.layout.sizing = {sizing_grow(), sizing_fixed(1.0f)};
    {
        ClayElementScope sp(spacer);
    }

    std::string val_str;
    val_str.reserve(desc.value.size() + 4);
    val_str += "< ";
    val_str.append(desc.value);
    val_str += " >";

    const Clay_Color val_col =
        !desc.enabled ? theme::kTextDisabled
                      : (desc.focused ? theme::kGold : theme::kTextMuted);
    emit_text(ctx.intern_string(val_str),
              make_text_cfg(UiFontId::ui_sans, desc.font_size, val_col, CLAY_TEXT_ALIGN_RIGHT));
}

void ignition_toggle(ClayContext& ctx, const IgnitionToggleDesc& desc) {
    IgnitionCyclerDesc cyc{};
    cyc.id = desc.id;
    cyc.label = desc.label;
    cyc.value = desc.value ? desc.on_label : desc.off_label;
    cyc.focused = desc.focused;
    cyc.enabled = desc.enabled;
    cyc.use_lft = desc.use_lft;
    cyc.row_height = desc.row_height;
    cyc.font_size = desc.font_size;
    ignition_cycler(ctx, cyc);
}

void ignition_number_field(ClayContext& ctx, const IgnitionNumberFieldDesc& desc) {
    Clay_ElementDeclaration decl{};
    decl.id = desc.id;
    decl.layout.sizing = {sizing_grow(), sizing_fixed(desc.row_height)};
    decl.layout.layoutDirection = CLAY_LEFT_TO_RIGHT;
    decl.layout.childAlignment = {CLAY_ALIGN_X_LEFT, CLAY_ALIGN_Y_CENTER};
    decl.layout.padding = padding_xy(14, 2);
    decl.layout.childGap = 10;
    if (desc.focused && desc.enabled) {
        decl.backgroundColor = Clay_Color{168.0f, 34.0f, 34.0f, 128.0f};
        decl.cornerRadius = corner_radius_all(3.0f);
    }

    ClayElementScope scope(decl);

    const Clay_Color lbl_col =
        !desc.enabled ? theme::kTextDisabled
                      : (desc.focused ? theme::kGold : theme::kTextBright);
    emit_text(ctx.intern_string(desc.label),
              make_text_cfg(UiFontId::ui_sans, desc.font_size, lbl_col));

    Clay_ElementDeclaration spacer{};
    spacer.layout.sizing = {sizing_grow(), sizing_fixed(1.0f)};
    {
        ClayElementScope sp(spacer);
    }

    Clay_ElementDeclaration box{};
    box.layout.sizing = {sizing_fit(72.0f, 180.0f), sizing_fixed(desc.row_height - 6.0f)};
    box.layout.childAlignment = {CLAY_ALIGN_X_CENTER, CLAY_ALIGN_Y_CENTER};
    box.layout.padding = padding_xy(10, 2);
    box.backgroundColor = theme::kInsetBg;
    box.cornerRadius = corner_radius_all(3.0f);
    box.border.color =
        desc.editing ? theme::kGold : (desc.focused ? theme::kCrimson : theme::kBorderIdle);
    box.border.width = Clay_BorderWidth{1, 1, 1, 1, 0};

    ClayElementScope box_scope(box);
    std::string display(desc.value_text);
    if (desc.editing) display.push_back('_');
    emit_text(ctx.intern_string(display),
              make_text_cfg(UiFontId::ui_mono, desc.font_size,
                            desc.enabled ? theme::kTextBright : theme::kTextDisabled,
                            CLAY_TEXT_ALIGN_CENTER));
}

void ignition_text_input(ClayContext& ctx, const IgnitionTextInputDesc& desc) {
    Clay_ElementDeclaration outer{};
    outer.layout.sizing = {sizing_grow(), sizing_fit()};
    outer.layout.layoutDirection = CLAY_TOP_TO_BOTTOM;
    outer.layout.childGap = 4;
    ClayElementScope outer_scope(outer);

    if (!desc.label.empty()) {
        const u16 lbl_px = static_cast<u16>(std::max<i32>(12, static_cast<i32>(desc.font_size) - 1));
        emit_text(ctx.intern_string(desc.label),
                  make_text_cfg(UiFontId::ui_sans, lbl_px,
                                desc.focused ? theme::kGold : theme::kTextMuted));
    }

    Clay_ElementDeclaration box{};
    box.id = desc.id;
    box.layout.sizing = {sizing_grow(), sizing_fixed(desc.height)};
    box.layout.layoutDirection = CLAY_LEFT_TO_RIGHT;
    box.layout.childAlignment = {CLAY_ALIGN_X_LEFT, CLAY_ALIGN_Y_CENTER};
    box.layout.padding = padding_xy(10, 4);
    box.backgroundColor = theme::kInsetBg;
    box.cornerRadius = corner_radius_all(4.0f);
    box.border.color =
        desc.editing ? theme::kGold : (desc.focused ? theme::kCrimson : theme::kBorderIdle);
    box.border.width = Clay_BorderWidth{2, 2, 2, 2, 0};
    box.clip.horizontal = true;
    box.clip.vertical = false;

    ClayElementScope box_scope(box);
    const bool show_placeholder = desc.value.empty() && !desc.editing;
    std::string text;
    if (show_placeholder) {
        text.assign(desc.placeholder);
    } else {
        text.assign(desc.value);
        if (desc.editing) text.push_back('|');
    }
    const Clay_Color tc =
        !desc.enabled ? theme::kTextDisabled
                      : (show_placeholder ? theme::kTextMuted : theme::kTextBright);
    emit_text(ctx.intern_string(text), make_text_cfg(UiFontId::ui_mono, desc.font_size, tc));
}

void ignition_progress_bar(ClayContext& ctx, const IgnitionProgressBarDesc& desc) {
    const f32 frac = std::clamp(desc.fraction, 0.0f, 1.0f);

    Clay_ElementDeclaration outer{};
    outer.layout.sizing = {sizing_grow(), sizing_fit()};
    outer.layout.layoutDirection = CLAY_TOP_TO_BOTTOM;
    outer.layout.childGap = 4;
    ClayElementScope outer_scope(outer);

    if (!desc.status_label.empty() || desc.show_percent) {
        Clay_ElementDeclaration row{};
        row.layout.sizing = {sizing_grow(), sizing_fit()};
        row.layout.layoutDirection = CLAY_LEFT_TO_RIGHT;
        row.layout.childAlignment = {CLAY_ALIGN_X_LEFT, CLAY_ALIGN_Y_CENTER};
        ClayElementScope row_scope(row);

        if (!desc.status_label.empty()) {
            emit_text(ctx.intern_string(desc.status_label),
                      make_text_cfg(UiFontId::ui_sans, desc.font_size, theme::kTextBright));
        }
        Clay_ElementDeclaration spacer{};
        spacer.layout.sizing = {sizing_grow(), sizing_fixed(1.0f)};
        {
            ClayElementScope sp(spacer);
        }
        if (desc.show_percent) {
            char pct[16];
            if (desc.indeterminate) {
                std::snprintf(pct, sizeof(pct), "...");
            } else {
                std::snprintf(pct, sizeof(pct), "%d%%", static_cast<int>(std::lround(frac * 100.0f)));
            }
            emit_text(ctx.intern_string(pct),
                      make_text_cfg(UiFontId::ui_mono, desc.font_size, theme::kGold,
                                    CLAY_TEXT_ALIGN_RIGHT));
        }
    }

    auto* cmd = ctx.alloc_frame<CustomCommand>();
    cmd->kind = CustomKind::ignition_progress;
    cmd->fraction = frac;
    cmd->indeterminate = desc.indeterminate;
    cmd->phase = desc.phase;

    Clay_ElementDeclaration bar{};
    bar.id = desc.id;
    bar.layout.sizing = {sizing_grow(), sizing_fixed(desc.bar_height)};
    bar.custom.customData = cmd;
    ClayElementScope bar_scope(bar);
}

void ignition_scroll_list(ClayContext& ctx, const IgnitionScrollListDesc& desc,
                          const std::function<void()>& body) {
    Clay_ElementDeclaration frame{};
    frame.layout.sizing = {sizing_grow(), sizing_fixed(desc.height)};
    frame.layout.layoutDirection = CLAY_LEFT_TO_RIGHT;
    frame.layout.childGap = 4;
    frame.backgroundColor = theme::kInsetBg;
    frame.cornerRadius = corner_radius_all(4.0f);
    frame.border.color = theme::kBorderIdle;
    frame.border.width = Clay_BorderWidth{1, 1, 1, 1, 0};

    ClayElementScope frame_scope(frame);

    Clay_ElementDeclaration scroller{};
    scroller.id = desc.id;
    scroller.layout.sizing = {sizing_grow(), sizing_grow()};
    scroller.layout.layoutDirection = CLAY_TOP_TO_BOTTOM;
    scroller.layout.padding = padding_all(desc.padding);
    scroller.layout.childGap = desc.child_gap;
    scroller.clip.horizontal = false;
    scroller.clip.vertical = true;
    scroller.clip.childOffset = Clay_GetScrollOffset();

    {
        ClayElementScope scroll_scope(scroller);
        if (body) body();
    }

    // Proportional scrollbar indicator based on previous frame's scroll container metrics.
    const Clay_ScrollContainerData sdata = ctx.scroll_container_data(desc.id.id);
    if (sdata.found && sdata.contentDimensions.height > sdata.scrollContainerDimensions.height &&
        sdata.scrollContainerDimensions.height > 8.0f) {
        const f32 view_h = sdata.scrollContainerDimensions.height;
        const f32 content_h = sdata.contentDimensions.height;
        const f32 track_h = std::max(8.0f, view_h - 8.0f);
        const f32 thumb_h = std::clamp(track_h * (view_h / content_h), 16.0f, track_h);
        const f32 max_scroll = std::max(1.0f, content_h - view_h);
        const f32 scroll_y = sdata.scrollPosition ? -sdata.scrollPosition->y : 0.0f;
        const f32 t = std::clamp(scroll_y / max_scroll, 0.0f, 1.0f);
        const f32 top_pad = std::floor(t * (track_h - thumb_h));

        Clay_ElementDeclaration track{};
        track.layout.sizing = {sizing_fixed(8.0f), sizing_grow()};
        track.layout.layoutDirection = CLAY_TOP_TO_BOTTOM;
        track.layout.padding = Clay_Padding{1, 2, static_cast<u16>(4 + top_pad), 4};
        ClayElementScope track_scope(track);

        Clay_ElementDeclaration thumb{};
        thumb.layout.sizing = {sizing_fixed(5.0f), sizing_fixed(thumb_h)};
        thumb.backgroundColor = theme::kCrimson;
        thumb.cornerRadius = corner_radius_all(2.0f);
        ClayElementScope thumb_scope(thumb);
    }
}

void ignition_toast(ClayContext& ctx, const IgnitionToastDesc& desc) {
    if (desc.text.empty() || desc.alpha <= 0.01f) return;

    const i32 s = std::clamp<i32>(
        static_cast<i32>(std::lround(static_cast<f32>(desc.font_size) / 8.0f)), 1, 4);
    const u16 font_px = static_cast<u16>(8 * s);

    auto* cmd = ctx.alloc_frame<CustomCommand>();
    cmd->kind = CustomKind::ignition_pill;
    cmd->pill_blue = !desc.classic_accent;
    cmd->pill_scale = s;
    cmd->tint = scale_alpha(Clay_Color{255.0f, 255.0f, 255.0f, 255.0f}, desc.alpha);

    Clay_ElementDeclaration decl{};
    decl.layout.sizing = {sizing_fit(), sizing_fit()};
    decl.layout.padding = padding_xy(static_cast<u16>(13 * s), static_cast<u16>(5 * s));
    decl.layout.childAlignment = {CLAY_ALIGN_X_CENTER, CLAY_ALIGN_Y_CENTER};
    decl.floating.attachTo = CLAY_ATTACH_TO_ROOT;
    decl.floating.attachPoints = {CLAY_ATTACH_POINT_CENTER_TOP, CLAY_ATTACH_POINT_CENTER_TOP};
    decl.floating.offset = {0.0f, desc.top_offset};
    decl.floating.zIndex = 200;
    decl.floating.pointerCaptureMode = CLAY_POINTER_CAPTURE_MODE_PASSTHROUGH;
    decl.custom.customData = cmd;

    ClayElementScope scope(decl);
    const std::string text_u = to_mini_lft_text(desc.text);
    emit_text(ctx.intern_string(text_u),
              make_text_cfg(UiFontId::lft_mini, font_px,
                            scale_alpha(Clay_Color{255.0f, 255.0f, 255.0f, 255.0f}, desc.alpha),
                            CLAY_TEXT_ALIGN_CENTER));
}

void ignition_hint_stack(ClayContext& ctx, const IgnitionHintStackDesc& desc) {
    if (desc.items.empty()) return;

    const i32 s = std::clamp<i32>(
        static_cast<i32>(std::lround(static_cast<f32>(desc.font_size) / 8.0f)), 1, 4);
    const u16 font_px = static_cast<u16>(8 * s);

    Clay_ElementDeclaration stack{};
    stack.layout.sizing = {sizing_fit(), sizing_fit()};
    stack.layout.layoutDirection = CLAY_TOP_TO_BOTTOM;
    stack.layout.childAlignment = {CLAY_ALIGN_X_RIGHT, CLAY_ALIGN_Y_TOP};
    stack.layout.childGap = static_cast<u16>(std::max<i32>(4, 3 * s));
    stack.floating.attachTo = CLAY_ATTACH_TO_ROOT;
    if (desc.align_bottom) {
        stack.floating.attachPoints = {CLAY_ATTACH_POINT_RIGHT_BOTTOM,
                                       CLAY_ATTACH_POINT_RIGHT_BOTTOM};
        stack.floating.offset = {-desc.right_offset, -desc.top_offset};
    } else {
        stack.floating.attachPoints = {CLAY_ATTACH_POINT_RIGHT_TOP, CLAY_ATTACH_POINT_RIGHT_TOP};
        stack.floating.offset = {-desc.right_offset, desc.top_offset};
    }
    stack.floating.zIndex = 190;
    stack.floating.pointerCaptureMode = CLAY_POINTER_CAPTURE_MODE_PASSTHROUGH;

    ClayElementScope stack_scope(stack);

    for (const auto& item : desc.items) {
        std::string combined;
        const std::string_view key_clean = trim_brackets(item.key_badge);
        if (!key_clean.empty() && !item.label.empty()) {
            combined = to_mini_lft_text(key_clean) + ": " + to_mini_lft_text(item.label);
        } else if (!key_clean.empty()) {
            combined = to_mini_lft_text(key_clean);
        } else if (!item.label.empty()) {
            combined = to_mini_lft_text(item.label);
        }
        if (combined.empty()) continue;

        auto* cmd = ctx.alloc_frame<CustomCommand>();
        cmd->kind = CustomKind::ignition_pill;
        cmd->pill_blue = !item.crimson_accent;
        cmd->pill_scale = s;
        cmd->tint = Clay_Color{255.0f, 255.0f, 255.0f, 255.0f};

        Clay_ElementDeclaration pill{};
        pill.layout.sizing = {sizing_fit(), sizing_fit()};
        pill.layout.layoutDirection = CLAY_LEFT_TO_RIGHT;
        pill.layout.childAlignment = {CLAY_ALIGN_X_CENTER, CLAY_ALIGN_Y_CENTER};
        pill.layout.padding = padding_xy(static_cast<u16>(12 * s), static_cast<u16>(5 * s));
        pill.custom.customData = cmd;

        ClayElementScope pill_scope(pill);
        emit_text(ctx.intern_string(combined),
                  make_text_cfg(UiFontId::lft_mini, font_px,
                                Clay_Color{255.0f, 255.0f, 255.0f, 255.0f}));
    }
}

void ignition_footer_hints(ClayContext& ctx, std::span<const IgnitionFooterHint> hints,
                           u16 font_size) {
    if (hints.empty()) return;

    Clay_ElementDeclaration bar{};
    bar.layout.sizing = {sizing_grow(), sizing_fit()};
    bar.layout.layoutDirection = CLAY_LEFT_TO_RIGHT;
    bar.layout.childAlignment = {CLAY_ALIGN_X_CENTER, CLAY_ALIGN_Y_CENTER};
    bar.layout.padding = padding_xy(12, 6);
    bar.layout.childGap = 18;
    bar.backgroundColor = Clay_Color{12.0f, 14.0f, 20.0f, 176.0f};
    bar.cornerRadius = corner_radius_all(4.0f);

    ClayElementScope bar_scope(bar);

    for (const auto& h : hints) {
        Clay_ElementDeclaration pair{};
        pair.layout.sizing = {sizing_fit(), sizing_fit()};
        pair.layout.layoutDirection = CLAY_LEFT_TO_RIGHT;
        pair.layout.childAlignment = {CLAY_ALIGN_X_LEFT, CLAY_ALIGN_Y_CENTER};
        pair.layout.childGap = 5;
        ClayElementScope pair_scope(pair);

        if (!h.key.empty()) {
            emit_text(ctx.intern_string(h.key),
                      make_text_cfg(UiFontId::ui_mono, font_size, theme::kGold));
        }
        if (!h.action.empty()) {
            emit_text(ctx.intern_string(h.action),
                      make_text_cfg(UiFontId::ui_sans, font_size, theme::kTextMuted));
        }
    }
}

void ignition_corners(ClayContext& ctx, const IgnitionCornersDesc& desc) {
    auto* cmd = ctx.alloc_frame<CustomCommand>();
    cmd->kind = CustomKind::ignition_corners;
    cmd->scale = desc.scale;
    cmd->lut_row = desc.lut_row;

    Clay_ElementDeclaration decl{};
    decl.layout.sizing = {sizing_percent(1.0f), sizing_percent(1.0f)};
    decl.floating.attachTo = CLAY_ATTACH_TO_ROOT;
    decl.floating.attachPoints = {CLAY_ATTACH_POINT_LEFT_TOP, CLAY_ATTACH_POINT_LEFT_TOP};
    decl.floating.zIndex = 180;
    decl.floating.pointerCaptureMode = CLAY_POINTER_CAPTURE_MODE_PASSTHROUGH;
    decl.custom.customData = cmd;

    ClayElementScope scope(decl);
}

void ignition_card(ClayContext& ctx, const IgnitionCardDesc& desc,
                   const std::function<void()>& body) {
    auto* cmd = ctx.alloc_frame<CustomCommand>();
    cmd->kind = CustomKind::ignition_card;
    cmd->highlighted = desc.highlighted;
    cmd->accent_left_bar = desc.accent_left_bar;
    cmd->accent_color = desc.accent_color;
    cmd->tint = desc.tint;
    cmd->bevel_px = desc.bevel_px;

    Clay_ElementDeclaration decl{};
    decl.id = desc.id;
    decl.layout.sizing = desc.sizing;
    decl.layout.padding = desc.padding;
    decl.layout.childGap = desc.child_gap;
    decl.layout.layoutDirection = desc.direction;
    decl.layout.childAlignment = desc.alignment;
    decl.custom.customData = cmd;

    ClayElementScope scope(decl);
    if (body) body();
}

} // namespace rd::ui
