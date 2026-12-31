#include "headless_backend.hpp"

#include <rd/ui/clay_context.hpp>
#include <rd/ui/custom_commands.hpp>
#include <rd/ui/focus_manager.hpp>
#include <rd/ui/glide_materials.hpp>
#include <rd/ui/ignition_menu.hpp>
#include <rd/ui/menu_assets.hpp>
#include <rd/ui/widgets.hpp>

#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

void require(bool cond, const std::string& msg) {
    if (!cond) throw std::runtime_error(msg);
}

Clay_RenderCommandArray run_sample_layout(rd::ui::ClayContext& ctx) {
    ctx.begin_layout();
    {
        Clay_ElementDeclaration root{};
        root.id = ctx.hash_id("Root");
        root.layout.sizing = {rd::ui::sizing_grow(), rd::ui::sizing_grow()};
        root.layout.padding = rd::ui::padding_all(20);
        root.layout.childGap = 12;
        root.layout.layoutDirection = CLAY_TOP_TO_BOTTOM;
        root.backgroundColor = Clay_Color{16.0f, 20.0f, 28.0f, 255.0f};
        rd::ui::ClayElementScope root_scope(root);

        {
            Clay_ElementDeclaration hdr{};
            hdr.id = ctx.hash_id("Header");
            hdr.layout.sizing = {rd::ui::sizing_grow(), rd::ui::sizing_fixed(60.0f)};
            hdr.layout.padding = rd::ui::padding_all(10);
            hdr.backgroundColor = Clay_Color{180.0f, 36.0f, 36.0f, 255.0f};
            rd::ui::ClayElementScope hdr_scope(hdr);

            Clay_TextElementConfig tcfg{};
            tcfg.textColor = Clay_Color{255.0f, 210.0f, 48.0f, 255.0f};
            tcfg.fontSize = 24;
            rd::ui::emit_text(ctx.intern_string("RACING DYNAMITE"), tcfg);
        }

        {
            Clay_ElementDeclaration btn{};
            btn.id = ctx.hash_id("ButtonRow");
            btn.layout.sizing = {rd::ui::sizing_fixed(300.0f), rd::ui::sizing_fixed(48.0f)};
            btn.backgroundColor = Clay_Color{40.0f, 52.0f, 70.0f, 255.0f};
            rd::ui::ClayElementScope btn_scope(btn);
        }
    }
    return ctx.end_layout();
}

void test_clay_context_and_slabs() {
    rd::ui::ClayContext ctx;
    require(ctx.init(1280.0f, 720.0f), "ClayContext::init failed");
    require(ctx.initialized(), "ClayContext must report initialized");
    require(ctx.arena_ptr() != nullptr, "ClayContext arena pointer must be non-null");
    require(reinterpret_cast<std::uintptr_t>(ctx.arena_ptr()) % alignof(std::max_align_t) == 0,
            "ClayContext arena must be aligned to alignof(std::max_align_t)");

    Clay_RenderCommandArray cmds = run_sample_layout(ctx);
    require(ctx.error_count() == 0, "Unexpected Clay error: " + ctx.last_error());
    require(cmds.length >= 4, "Expected at least 4 render commands (3 rects + 1 text)");

    bool saw_text = false;
    int rect_count = 0;
    for (int32_t i = 0; i < cmds.length; ++i) {
        const Clay_RenderCommand* cmd = Clay_RenderCommandArray_Get(&cmds, i);
        require(cmd != nullptr, "Null render command");
        require(cmd->boundingBox.width > 0.0f && cmd->boundingBox.height > 0.0f,
                "Render command bounding box must have positive dimensions");
        if (cmd->commandType == CLAY_RENDER_COMMAND_TYPE_RECTANGLE) ++rect_count;
        if (cmd->commandType == CLAY_RENDER_COMMAND_TYPE_TEXT) saw_text = true;
    }
    require(rect_count == 3, "Expected 3 rectangle commands, got " + std::to_string(rect_count));
    require(saw_text, "Expected text render command");

    const rd::u32 root_id = ctx.hash_id("Root").id;
    const rd::u32 btn_id = ctx.hash_id("ButtonRow").id;
    const rd::u32 hdr_id = ctx.hash_id("Header").id;

    const Clay_ElementData root_data = ctx.element_data(root_id);
    require(root_data.found, "Root element data not found");
    require(std::abs(root_data.boundingBox.width - 1280.0f) < 0.5f &&
                std::abs(root_data.boundingBox.height - 720.0f) < 0.5f,
            "Root bounding box must match 1280x720");

    const Clay_ElementData btn_data = ctx.element_data(btn_id);
    require(btn_data.found, "ButtonRow element data not found");
    require(std::abs(btn_data.boundingBox.width - 300.0f) < 0.5f &&
                std::abs(btn_data.boundingBox.height - 48.0f) < 0.5f,
            "ButtonRow bounding box must match 300x48");

    const float inside_x = btn_data.boundingBox.x + btn_data.boundingBox.width * 0.5f;
    const float inside_y = btn_data.boundingBox.y + btn_data.boundingBox.height * 0.5f;
    ctx.set_pointer_state(inside_x, inside_y, false);
    (void)run_sample_layout(ctx);
    require(ctx.error_count() == 0, "Unexpected Clay error on frame 2: " + ctx.last_error());
    require(ctx.pointer_over(btn_id), "Expected pointer over ButtonRow");
    require(!ctx.pointer_over(hdr_id), "Expected pointer NOT over Header");

    ctx.set_pointer_state(1200.0f, 680.0f, false);
    (void)run_sample_layout(ctx);
    require(!ctx.pointer_over(btn_id), "Expected pointer NOT over ButtonRow");

    ctx.set_dimensions(1920.0f, 1080.0f);
    (void)run_sample_layout(ctx);
    require(ctx.error_count() == 0, "Unexpected Clay error after resize: " + ctx.last_error());
    const Clay_ElementData resized_root = ctx.element_data(root_id);
    require(resized_root.found &&
                std::abs(resized_root.boundingBox.width - 1920.0f) < 0.5f &&
                std::abs(resized_root.boundingBox.height - 1080.0f) < 0.5f,
            "Resized root bounding box must match 1920x1080");

    // Multi-slab pointer stability check (>64 KB allocated within a single frame)
    ctx.begin_layout();
    std::vector<Clay_String> strings;
    strings.reserve(256);
    for (int i = 0; i < 256; ++i) {
        std::string payload(320, static_cast<char>('A' + (i % 26)));
        strings.push_back(ctx.intern_string(payload));
    }
    require(ctx.frame_slab_count() >= 4, "Expected multi-slab growth for >64 KB frame allocations");
    for (int i = 0; i < 256; ++i) {
        require(strings[static_cast<std::size_t>(i)].length == 320, "Corrupted interned length");
        const char expected = static_cast<char>('A' + (i % 26));
        require(strings[static_cast<std::size_t>(i)].chars[0] == expected &&
                    strings[static_cast<std::size_t>(i)].chars[319] == expected,
                "Earlier slab pointer invalidated or corrupted after slab growth");
    }
    (void)ctx.end_layout();

    // Next frame must reuse slabs without growing
    const std::size_t slabs_before = ctx.frame_slab_count();
    ctx.begin_layout();
    (void)ctx.intern_string("reuse");
    (void)ctx.end_layout();
    require(ctx.frame_slab_count() == slabs_before, "Slabs must be reused across frames");

    ctx.shutdown();
    require(!ctx.initialized(), "ClayContext must report uninitialized after shutdown");
    require(ctx.init(800.0f, 600.0f), "ClayContext re-init failed");
    (void)run_sample_layout(ctx);
    require(ctx.error_count() == 0, "Unexpected Clay error after re-init: " + ctx.last_error());
    ctx.shutdown();
}

void test_focus_manager_and_stick_repeater() {
    using namespace rd::ui;

    // 1. StickRepeater deadzone, edge, initial delay, steady repeat, neutral reset
    StickRepeater stick;
    std::vector<UiNavAction> acts;
    stick.update(0.2f, -0.49f, 0.016f, acts);
    require(acts.empty(), "Inside deadzone must emit no actions");

    stick.update(0.0f, 0.8f, 0.016f, acts);
    require(acts.size() == 1 && acts[0] == UiNavAction::down, "Initial stick edge must emit down");

    acts.clear();
    stick.update(0.0f, 0.8f, 0.20f, acts);
    require(acts.empty(), "Before initial_delay must not repeat");

    stick.update(0.0f, 0.8f, 0.20f, acts);
    require(acts.size() == 1 && acts[0] == UiNavAction::down, "After initial_delay must repeat");

    acts.clear();
    stick.update(0.0f, 0.8f, 0.23f, acts);
    require(acts.size() == 2 && acts[0] == UiNavAction::down && acts[1] == UiNavAction::down,
            "Steady repeat must emit at repeat_interval cadence");

    acts.clear();
    stick.update(0.0f, 0.0f, 0.016f, acts);
    stick.update(0.0f, 0.8f, 0.016f, acts);
    require(acts.size() == 1 && acts[0] == UiNavAction::down,
            "Returning to neutral must reset edge detection");

    // 2. FocusManager traversal & disabled-row skipping
    FocusManager fm;
    const std::array<FocusItem, 5> items = {{
        {10, false, false, false}, // disabled first
        {20, true, false, false},  // enabled
        {30, false, false, false}, // disabled middle
        {40, true, true, false},   // enabled + accepts_horizontal
        {50, false, false, false}, // disabled last
    }};
    fm.set_items(items);
    require(fm.focused_id() == 20 && fm.focused_index() == 1,
            "Initial focus must skip disabled first item");

    UiInputFrame in{};
    in.actions = {UiNavAction::down};
    auto res = fm.process(in);
    require(res.focus_changed && fm.focused_id() == 40,
            "Down must skip disabled middle item (30) to 40");

    in.actions = {UiNavAction::down};
    res = fm.process(in);
    require(res.focus_changed && fm.focused_id() == 20,
            "Down must wrap and skip disabled last/first items back to 20");

    in.actions = {UiNavAction::up};
    res = fm.process(in);
    require(res.focus_changed && fm.focused_id() == 40,
            "Up must wrap backwards to 40");

    // Horizontal delta only on accepts_horizontal item (40)
    in.actions = {UiNavAction::right, UiNavAction::right};
    res = fm.process(in);
    require(res.horizontal_delta == 2, "Expected horizontal_delta == +2 on item 40");

    in.actions = {UiNavAction::tab_next};
    res = fm.process(in);
    require(fm.focused_id() == 20, "Tab must advance to 20");

    in.actions = {UiNavAction::left};
    res = fm.process(in);
    require(res.horizontal_delta == 0, "Item 20 does not accept horizontal delta");

    // Confirm and Back
    in.actions = {UiNavAction::confirm, UiNavAction::back};
    res = fm.process(in);
    require(res.activated_id == 20 && res.back_pressed, "Confirm and Back must be reported");

    // Mouse hover sync, disabled ignore, click activation, clicked_outside
    in.clear_frame_edges();
    in.mouse_moved = true;
    res = fm.process(in, [](rd::u32 id) { return id == 30; }); // disabled item 30
    require(fm.focused_id() == 20 && fm.hovered_id() == 0,
            "Hovering disabled item must not change focus or hovered_id");

    in.clear_frame_edges();
    in.mouse_pressed = true;
    res = fm.process(in, [](rd::u32 id) { return id == 40; });
    require(fm.focused_id() == 40 && res.activated_id == 40 && !res.clicked_outside,
            "Clicking enabled item 40 must focus and activate it");

    in.clear_frame_edges();
    in.mouse_pressed = true;
    res = fm.process(in, [](rd::u32) { return false; });
    require(res.clicked_outside && res.activated_id == 0,
            "Clicking empty space must set clicked_outside");

    // All-disabled edge case
    const std::array<FocusItem, 2> all_off = {{
        {100, false, false, false},
        {200, false, false, false},
    }};
    fm.set_items(all_off);
    require(fm.focused_id() == 0 && fm.focused_index() == -1,
            "All-disabled list must yield no focused item");
    in.clear_frame_edges();
    in.actions = {UiNavAction::down, UiNavAction::up, UiNavAction::confirm};
    res = fm.process(in);
    require(res.activated_id == 0 && fm.focused_id() == 0,
            "Navigating all-disabled list must remain safe");
}

void test_ignition_widget_kit_and_hittest() {
    using namespace rd::ui;

    ClayContext ctx;
    require(ctx.init(1280.0f, 720.0f), "ClayContext::init failed");

    FocusManager fm;
    const rd::u32 id_play_orig = ctx.hash_id("btn_play_orig").id;
    const rd::u32 id_play_enh = ctx.hash_id("btn_play_enh").id;
    const rd::u32 id_disabled = ctx.hash_id("btn_disabled").id;
    const rd::u32 id_cycler = ctx.hash_id("row_cycler").id;
    const rd::u32 id_toggle = ctx.hash_id("row_toggle").id;
    const rd::u32 id_number = ctx.hash_id("row_number").id;
    const rd::u32 id_text = ctx.hash_id("input_path").id;
    const rd::u32 id_scroll = ctx.hash_id("scroll_missing").id;

    const std::array<FocusItem, 7> focus_items = {{
        {id_play_orig, true, false, false},
        {id_play_enh, true, false, false},
        {id_disabled, false, false, false},
        {id_cycler, true, true, false},
        {id_toggle, true, true, false},
        {id_number, true, true, true},
        {id_text, true, false, true},
    }};
    fm.set_items(focus_items);

    auto build_screen = [&]() -> Clay_RenderCommandArray {
        ctx.begin_layout();
        {
            Clay_ElementDeclaration root{};
            root.id = ctx.hash_id("WidgetKitRoot");
            root.layout.sizing = {sizing_grow(), sizing_grow()};
            root.layout.layoutDirection = CLAY_TOP_TO_BOTTOM;
            root.layout.childAlignment = {CLAY_ALIGN_X_CENTER, CLAY_ALIGN_Y_TOP};
            root.layout.padding = padding_all(18);
            root.layout.childGap = 10;
            ClayElementScope root_scope(root);

            IgnitionHeaderDesc hdr{};
            hdr.title = "RACING DYNAMITE";
            hdr.subtitle = "Ignition Widget Kit Smoke";
            hdr.show_logo = true;
            hdr.assets_loaded = true;
            hdr.scale = 1.0f;
            ignition_header(ctx, hdr);

            const std::array<rd::i32, 3> widths = {140, 150, 110};
            IgnitionBandGroupDesc bg{};
            bg.id = ctx.hash_id("MainBands");
            bg.row_widths_logical = widths;
            bg.focused_row = fm.is_focused(id_play_orig) ? 0 : (fm.is_focused(id_play_enh) ? 1 : -1);
            bg.band_scale = 2.0f;
            ignition_band_group(ctx, bg, [&] {
                ignition_band_button(ctx, {ctx.hash_id("btn_play_orig"), "PLAY ORIGINAL", {},
                                           fm.is_focused(id_play_orig), true, false, true, 38.0f, 18});
                ignition_band_button(ctx, {ctx.hash_id("btn_play_enh"), "PLAY ENHANCED", "GL 3.3",
                                           fm.is_focused(id_play_enh), true, false, true, 38.0f, 18});
                ignition_band_button(ctx, {ctx.hash_id("btn_disabled"), "LOCKED", {},
                                           false, false, false, true, 38.0f, 18});
            });

            IgnitionCardDesc card{};
            card.id = ctx.hash_id("SettingsCard");
            card.sizing = {sizing_fixed(560.0f), sizing_fit()};
            card.accent_left_bar = true;
            ignition_card(ctx, card, [&] {
                ignition_cycler(ctx, {ctx.hash_id("row_cycler"), "HUD Scale", "2x",
                                      fm.is_focused(id_cycler), true, false, false, 30.0f, 15});
                ignition_toggle(ctx, {ctx.hash_id("row_toggle"), "Perf Overlay", true, "ON", "OFF",
                                      fm.is_focused(id_toggle), true, false, 30.0f, 15});
                ignition_number_field(ctx, {ctx.hash_id("row_number"), "FPS Cap", "144",
                                            fm.is_focused(id_number), true, true, 30.0f, 15});
                ignition_text_input(ctx, {ctx.hash_id("input_path"), "Source Path",
                                          "/media/ignition/game.cue", "Select media...",
                                          fm.is_focused(id_text), false, true, 32.0f, 14});
                ignition_progress_bar(ctx, {ctx.hash_id("prog_extract"), 0.65f, false, 0.0f,
                                            "Extracting tracks...", true, 20.0f, 13});
                ignition_scroll_list(ctx, {ctx.hash_id("scroll_missing"), 72.0f, 6, 4}, [&] {
                    for (int i = 0; i < 8; ++i) {
                        Clay_TextElementConfig tc{};
                        tc.textColor = theme::kTextMuted;
                        tc.fontId = static_cast<rd::u16>(UiFontId::ui_mono);
                        tc.fontSize = 12;
                        emit_text(ctx.intern_string("LEVELS/TRACK_" + std::to_string(i) + ".PLC"),
                                  tc);
                    }
                });
            });

            const std::array<IgnitionFooterHint, 3> footer = {{
                {"[UP/DN]", "Navigate"},
                {"[ENTER]", "Select"},
                {"[ESC]", "Back"},
            }};
            ignition_footer_hints(ctx, footer, 13);

            ignition_toast(ctx, {"Original Graphics (320x200)", true, 0.9f, 16.0f, 15});

            const std::array<IgnitionHintItem, 2> hints = {{
                {"[F1 / R3]", "Original GFX", true},
                {"[F2 / Back]", "Settings", false},
            }};
            ignition_hint_stack(ctx, {hints, 16.0f, 14.0f, 13});
            ignition_corners(ctx, {0, 3});
        }
        return ctx.end_layout();
    };

    // Frame 1: verify all render command types and custom payloads
    Clay_RenderCommandArray cmds = build_screen();
    require(ctx.error_count() == 0, "Widget kit Clay error: " + ctx.last_error());
    bool saw_band = false, saw_card = false, saw_logo = false, saw_corners = false,
         saw_progress = false, saw_scissor = false, saw_border = false, saw_text = false;
    for (int32_t i = 0; i < cmds.length; ++i) {
        const auto& cmd = cmds.internalArray[i];
        if (cmd.commandType == CLAY_RENDER_COMMAND_TYPE_TEXT) saw_text = true;
        if (cmd.commandType == CLAY_RENDER_COMMAND_TYPE_BORDER) saw_border = true;
        if (cmd.commandType == CLAY_RENDER_COMMAND_TYPE_SCISSOR_START) saw_scissor = true;
        if (cmd.commandType == CLAY_RENDER_COMMAND_TYPE_CUSTOM && cmd.renderData.custom.customData) {
            const auto* cc = static_cast<const CustomCommand*>(cmd.renderData.custom.customData);
            if (cc->kind == CustomKind::ignition_band_group) {
                require(cc->rows != nullptr && cc->row_count == 3, "Invalid band group payload");
                saw_band = true;
            }
            if (cc->kind == CustomKind::ignition_card) saw_card = true;
            if (cc->kind == CustomKind::ignition_logo) saw_logo = true;
            if (cc->kind == CustomKind::ignition_corners) saw_corners = true;
            if (cc->kind == CustomKind::ignition_progress) saw_progress = true;
        }
    }
    require(saw_band && saw_card && saw_logo && saw_corners && saw_progress && saw_scissor &&
                saw_border && saw_text,
            "Widget kit frame missing expected Clay command types");

    // Frame 2: verify floating passthrough does NOT block clicking Play Enhanced underneath!
    const Clay_ElementData enh_box = ctx.element_data(id_play_enh);
    require(enh_box.found && enh_box.boundingBox.width > 50.0f &&
                enh_box.boundingBox.height > 20.0f,
            "btn_play_enh must have valid bounding box");
    const Clay_ElementData scroll_box = ctx.element_data(id_scroll);
    require(scroll_box.found && scroll_box.boundingBox.height > 40.0f,
            "scroll_missing must have valid bounding box");

    UiInputFrame in{};
    in.mouse_x = enh_box.boundingBox.x + enh_box.boundingBox.width * 0.5f;
    in.mouse_y = enh_box.boundingBox.y + enh_box.boundingBox.height * 0.5f;
    in.mouse_moved = true;
    in.mouse_pressed = true;
    in.mouse_down = true;
    ctx.set_pointer_state(in.mouse_x, in.mouse_y, in.mouse_down);
    const FocusUpdateResult res =
        fm.process(in, [&](rd::u32 id) { return ctx.pointer_over(id); });
    require(res.activated_id == id_play_enh && fm.focused_id() == id_play_enh,
            "Clicking btn_play_enh must hit-test through passthrough floating corners/toast");

    (void)build_screen();
    require(ctx.error_count() == 0, "Widget kit frame 2 Clay error: " + ctx.last_error());
    ctx.shutdown();
}

void test_menu_asset_bundle() {
    rd::ui::MenuAssetBundle bundle;
    require(!bundle.loaded(), "Default MenuAssetBundle must not report loaded");
    require(bundle.panel_fill_rgb()[3].r > 150 && bundle.panel_fill_rgb()[3].g < 20,
            "Baked pre-asset panel gradient must have Ignition crimson body");
    require(bundle.lft_font(rd::ui::UiFontId::lft_red_lite) == nullptr,
            "Unloaded MenuAssetBundle must return null LFT font");

    std::error_code ec;
    if (!std::filesystem::is_directory("build/port-assets/data", ec)) {
        std::cout << "  [SKIP] MenuAssetBundle retail check (build/port-assets/data not found)\n";
        return;
    }

    rd::headless::PosixCaseInsensitiveVfs vfs("build/port-assets/data");
    std::string err;
    require(bundle.load(vfs, &err), "MenuAssetBundle::load failed: " + err);
    require(bundle.loaded(), "MenuAssetBundle must report loaded");
    require(bundle.menu_tab().size() == 65536u, "MENU.TAB must be 65536 bytes");
    require(bundle.canada_shd().size() == 65536u, "CANADA.SHD must be 65536 bytes");
    require(bundle.panel_tiles().size() == 37720u, "MENUBKG.DAT must be 37720 bytes");
    require(bundle.logo().width == 173 && bundle.logo().height == 57,
            "IGN_LOGO.PIC must be 173x57");
    for (std::size_t i = 0; i < 4; ++i) {
        require(!bundle.corners()[i].empty() && bundle.corners()[i].width == 20 &&
                    bundle.corners()[i].height == 20,
                "Corner sprite must be 20x20");
    }
    require(bundle.panel_fill_rgb()[3].r > 150, "Loaded MENUBKG.DAT fill must resolve crimson");

    for (rd::u16 i = 0; i <= static_cast<rd::u16>(rd::ui::UiFontId::lft_result); ++i) {
        const auto* font = bundle.lft_font(static_cast<rd::ui::UiFontId>(i));
        require(font != nullptr, "Missing LFT font slot " + std::to_string(i));
        require(font->spacing > 0, "LFT font spacing must be > 0");
        require(font->glyphs['A' - 32].present && font->glyphs['0' - 32].present,
                "LFT font must contain 'A' and '0'");
    }
    require(bundle.lft_font(rd::ui::UiFontId::ui_sans) == nullptr,
            "ui_sans must not map to an LFT font");
    bundle.clear();
    require(!bundle.loaded(), "MenuAssetBundle::clear must reset loaded flag");
}

void test_ignition_menu_controller() {
    using namespace rd::ui;

    require(menu_sound_slot(MenuSoundEvent::none) == -1, "none slot");
    require(menu_sound_slot(MenuSoundEvent::confirm) == 0, "confirm slot");
    require(menu_sound_slot(MenuSoundEvent::move) == 1, "move slot");
    require(menu_sound_slot(MenuSoundEvent::error) == 2, "error slot");

    // Hub page with subpage, action, confirm_action, and disabled item
    MenuPage hub{};
    hub.id = "hub";
    hub.title = "TEST HUB";
    hub.two_column = false;
    {
        MenuItem a{};
        a.id = "go_widgets";
        a.label = "WIDGETS";
        a.kind = MenuItemKind::subpage;
        a.target_page_id = "widgets";
        hub.items.push_back(a);

        MenuItem dis{};
        dis.id = "locked";
        dis.label = "LOCKED";
        dis.kind = MenuItemKind::action;
        dis.enabled = false;
        hub.items.push_back(dis);

        MenuItem cfm{};
        cfm.id = "reset";
        cfm.label = "RESET";
        cfm.kind = MenuItemKind::confirm_action;
        cfm.confirm_prompt = "CONFIRM RESET?";
        hub.items.push_back(cfm);

        MenuItem act{};
        act.id = "quit";
        act.label = "QUIT";
        act.kind = MenuItemKind::action;
        hub.items.push_back(act);
    }

    // Widgets page with 10 items (tests pagination with kMaxVisibleRows == 6 and all remaining kinds)
    MenuPage widgets{};
    widgets.id = "widgets";
    widgets.title = "WIDGETS";
    widgets.two_column = true;
    {
        MenuItem cyc{};
        cyc.id = "mode";
        cyc.label = "MODE";
        cyc.kind = MenuItemKind::cycler;
        cyc.options = {"LOW", "MED", "HIGH"};
        cyc.selected_option = 0;
        widgets.items.push_back(cyc);

        MenuItem tog{};
        tog.id = "vsync";
        tog.label = "VSYNC";
        tog.kind = MenuItemKind::toggle;
        tog.bool_value = false;
        tog.on_label = "ON";
        tog.off_label = "OFF";
        widgets.items.push_back(tog);

        MenuItem num{};
        num.id = "width";
        num.label = "WIDTH";
        num.kind = MenuItemKind::number_field;
        num.int_value = 1280;
        num.int_min = 320;
        num.int_max = 3840;
        num.int_step = 16;
        num.max_length = 5;
        num.digits_only = true;
        widgets.items.push_back(num);

        MenuItem txt{};
        txt.id = "ip";
        txt.label = "HOST IP";
        txt.kind = MenuItemKind::text_field;
        txt.text_value = "127.0.0.1";
        txt.max_length = 15;
        txt.ipv4_filter = true;
        widgets.items.push_back(txt);

        MenuItem sld{};
        sld.id = "vol";
        sld.label = "VOLUME";
        sld.kind = MenuItemKind::slider;
        sld.int_value = 50;
        sld.int_min = 0;
        sld.int_max = 100;
        sld.int_step = 10;
        sld.slider_suffix = "%";
        widgets.items.push_back(sld);

        MenuItem rt0{};
        rt0.id = "pack_a";
        rt0.label = "PACK A";
        rt0.kind = MenuItemKind::reorderable_toggle;
        rt0.bool_value = true;
        widgets.items.push_back(rt0);

        MenuItem rt1{};
        rt1.id = "pack_b";
        rt1.label = "PACK B";
        rt1.kind = MenuItemKind::reorderable_toggle;
        rt1.bool_value = false;
        widgets.items.push_back(rt1);

        MenuItem kb{};
        kb.id = "accel";
        kb.label = "ACCEL";
        kb.kind = MenuItemKind::key_binder;
        kb.text_value = "UP";
        widgets.items.push_back(kb);

        MenuItem extra1{};
        extra1.id = "extra1";
        extra1.label = "EXTRA 1";
        extra1.kind = MenuItemKind::action;
        widgets.items.push_back(extra1);

        MenuItem extra2{};
        extra2.id = "extra2";
        extra2.label = "EXTRA 2";
        extra2.kind = MenuItemKind::action;
        widgets.items.push_back(extra2);
    }

    IgnitionMenuController ctrl;
    ctrl.set_pages({hub, widgets}, "hub");
    require(ctrl.stack_depth() == 1 && ctrl.selected_index() == 0, "Initial hub state");
    require(ctrl.current_page()->id == "hub", "Initial page id must be hub");

    // Disabled item skip: down from 0 skips disabled index 1 -> lands on 2
    auto ev = ctrl.handle_command(MenuCommand::down);
    require(ctrl.selected_index() == 2 && ev.sound == MenuSoundEvent::move,
            "Down must skip disabled row");

    // Confirm prompt on row 2 defaults safely to NO (1)
    ev = ctrl.handle_command(MenuCommand::confirm);
    require(ctrl.in_confirm_prompt() && ctrl.confirm_selected_index() == 1,
            "Confirm prompt must default to NO (index 1)");
    ev = ctrl.handle_command(MenuCommand::confirm);
    require(!ctrl.in_confirm_prompt() && !ev.action_triggered,
            "Confirming NO must cancel confirm action");

    // Re-open confirm prompt, select YES (0), verify action triggers
    ctrl.handle_command(MenuCommand::confirm);
    ev = ctrl.handle_command(MenuCommand::left);
    require(ctrl.confirm_selected_index() == 0, "Left selects YES");
    ev = ctrl.handle_command(MenuCommand::confirm);
    require(!ctrl.in_confirm_prompt() && ev.action_triggered && ev.action_id == "reset" &&
                ev.sound == MenuSoundEvent::confirm,
            "Confirming YES must fire action_id");

    // Root back closes menu
    ev = ctrl.handle_command(MenuCommand::back);
    require(ev.closed, "Back on root page must close controller");

    // Push subpage -> widgets (10 items -> 2 subpages at kMaxVisibleRows=6)
    ctrl.select_index(0);
    ev = ctrl.handle_command(MenuCommand::confirm);
    require(ev.page_changed && ctrl.stack_depth() == 2 && ctrl.current_page()->id == "widgets",
            "Confirm on subpage item must push widgets");
    require(ctrl.subpage_count() == 2 && ctrl.current_subpage() == 0,
            "10 items must paginate into 2 subpages");

    // Page next/prev
    ev = ctrl.handle_command(MenuCommand::page_next);
    require(ctrl.current_subpage() == 1 && ctrl.selected_index() == IgnitionMenuController::kMaxVisibleRows,
            "page_next must advance to subpage 1");
    ev = ctrl.handle_command(MenuCommand::page_prev);
    require(ctrl.current_subpage() == 0 && ctrl.selected_index() == 0,
            "page_prev must return to subpage 0");

    // cycler
    ev = ctrl.handle_command(MenuCommand::right);
    require(ev.value_changed && ctrl.current_page()->items[0].selected_option == 1 &&
                ctrl.current_page()->items[0].display_value() == "MED",
            "cycler right step failed");

    // toggle
    ctrl.select_index(1);
    ev = ctrl.handle_command(MenuCommand::confirm);
    require(ev.value_changed && ctrl.current_page()->items[1].bool_value &&
                ctrl.current_page()->items[1].display_value() == "ON",
            "toggle confirm failed");

    // number_field: step + digit edit + cancel + commit
    ctrl.select_index(2);
    ev = ctrl.handle_command(MenuCommand::right);
    require(ev.value_changed && ctrl.current_page()->items[2].int_value == 1296,
            "number_field step failed");
    ctrl.handle_command(MenuCommand::confirm);
    require(ctrl.is_editing(), "number_field confirm must begin editing");
    for (int i = 0; i < 6; ++i) ctrl.handle_command(MenuCommand::backspace);
    for (char ch : {'1', '9', '2', '0'}) ctrl.handle_text_char(ch);
    ctrl.handle_command(MenuCommand::back);
    require(!ctrl.is_editing() && ctrl.current_page()->items[2].int_value == 1296,
            "number_field back must cancel edit");
    ctrl.handle_command(MenuCommand::confirm);
    for (int i = 0; i < 6; ++i) ctrl.handle_command(MenuCommand::backspace);
    for (char ch : {'8', '0', '0'}) ctrl.handle_text_char(ch);
    ev = ctrl.handle_command(MenuCommand::confirm);
    require(!ctrl.is_editing() && ev.value_changed && ctrl.current_page()->items[2].int_value == 800,
            "number_field commit failed");

    // text_field: ipv4 filter + backspace + commit + cancel
    ctrl.select_index(3);
    ctrl.handle_command(MenuCommand::confirm);
    require(ctrl.is_editing(), "text_field confirm must begin editing");
    for (int i = 0; i < 16; ++i) ctrl.handle_command(MenuCommand::backspace);
    ev = ctrl.handle_text_char('x');
    require(ctrl.edit_buffer().empty(), "ipv4_filter must reject letters");
    for (char ch : std::string_view("10.0.0.1")) ctrl.handle_text_char(ch);
    ev = ctrl.handle_command(MenuCommand::confirm);
    require(!ctrl.is_editing() && ev.value_changed &&
                ctrl.current_page()->items[3].text_value == "10.0.0.1",
            "text_field commit failed");
    ctrl.handle_command(MenuCommand::confirm);
    ctrl.handle_command(MenuCommand::backspace);
    ctrl.handle_command(MenuCommand::back);
    require(ctrl.current_page()->items[3].text_value == "10.0.0.1",
            "text_field cancel must preserve value");

    // slider: step + set_slider_normalized + clamp
    ctrl.select_index(4);
    ev = ctrl.handle_command(MenuCommand::right);
    require(ev.value_changed && ctrl.current_page()->items[4].int_value == 60,
            "slider right step failed");
    ev = ctrl.set_slider_normalized(4, 1.5f);
    require(ctrl.current_page()->items[4].int_value == 100, "slider must clamp high");
    ev = ctrl.set_slider_normalized(4, -0.5f);
    require(ctrl.current_page()->items[4].int_value == 0, "slider must clamp low");
    ev = ctrl.set_slider_normalized(4, 0.3f);
    require(std::abs(ctrl.current_page()->items[4].slider_normalized() - 0.3f) < 0.01f,
            "slider normalized round-trip failed");

    // reorderable_toggle: toggle + priority swap
    ctrl.select_index(5);
    ev = ctrl.handle_command(MenuCommand::confirm);
    require(ev.value_changed && !ctrl.current_page()->items[5].bool_value,
            "reorderable_toggle confirm must flip bool");
    ev = ctrl.reorder_item(5, +1);
    require(ev.value_changed && ctrl.current_page()->items[5].id == "pack_b" &&
                ctrl.current_page()->items[6].id == "pack_a",
            "reorder_item must swap adjacent reorderable_toggle rows");

    // key_binder: capture + conflict notice + error sound
    ctrl.select_index(7);
    ctrl.handle_command(MenuCommand::confirm);
    require(ctrl.is_binding_key(), "key_binder confirm must enter binding mode");
    ev = ctrl.handle_key_bind_capture("LEFT", true);
    require(ctrl.is_binding_key() && ev.sound == MenuSoundEvent::error && !ev.notice_text.empty(),
            "key_binder conflict must stay binding and emit error sound/notice");
    ev = ctrl.handle_key_bind_capture("W", false);
    require(!ctrl.is_binding_key() && ev.value_changed &&
                ctrl.current_page()->items[7].text_value == "W" && ev.sound == MenuSoundEvent::confirm,
            "key_binder capture must commit non-conflicting key");

    // Back pops subpage back to hub
    ev = ctrl.handle_command(MenuCommand::back);
    require(ev.page_changed && !ev.closed && ctrl.stack_depth() == 1 &&
                ctrl.current_page()->id == "hub",
            "Back on subpage must pop to hub");

    // Tooltips, focused_tooltip() & per-page max_visible_rows override
    {
        MenuPage p8{};
        p8.id = "eight";
        p8.max_visible_rows = 8;
        for (int i = 0; i < 8; ++i) {
            MenuItem it{};
            it.id = "r" + std::to_string(i);
            it.label = "ROW " + std::to_string(i);
            it.tooltip = "TOOLTIP FOR ROW " + std::to_string(i);
            it.kind = (i == 7) ? MenuItemKind::confirm_action : MenuItemKind::action;
            it.confirm_prompt = "CONFIRM?";
            p8.items.push_back(std::move(it));
        }
        IgnitionMenuController c2;
        c2.set_pages({std::move(p8)}, "eight");
        require(c2.max_visible_rows() == 8 && c2.subpage_count() == 1,
                "max_visible_rows=8 must keep 8 rows on 1 subpage");
        require(c2.focused_tooltip() == "TOOLTIP FOR ROW 0",
                "focused_tooltip must return active item tooltip");
        c2.select_index(7);
        require(c2.focused_tooltip() == "TOOLTIP FOR ROW 7",
                "focused_tooltip must follow selection");
        c2.handle_command(MenuCommand::confirm);
        require(c2.in_confirm_prompt() && c2.focused_tooltip().empty(),
                "focused_tooltip must be empty inside confirm prompt");
    }

    // Inverted min/max slider and negative cycler wrap must not crash or return OOB.
    {
        MenuPage edge{};
        edge.id = "edge";
        MenuItem sld{};
        sld.id = "inv_slider";
        sld.label = "INV";
        sld.kind = MenuItemKind::slider;
        sld.int_value = 50;
        sld.int_min = 100;
        sld.int_max = 10;
        sld.int_step = 5;
        edge.items.push_back(sld);

        MenuItem cyc{};
        cyc.id = "neg_cyc";
        cyc.label = "CYC";
        cyc.kind = MenuItemKind::cycler;
        cyc.options = {"A", "B", "C"};
        cyc.selected_option = -5;
        edge.items.push_back(cyc);

        IgnitionMenuController c3;
        c3.set_pages({std::move(edge)}, "edge");
        (void)c3.handle_command(MenuCommand::right);
        (void)c3.handle_command(MenuCommand::left);
        (void)c3.set_slider_normalized(0, 0.5f);
        c3.select_index(1);
        auto cev = c3.handle_command(MenuCommand::left);
        require(cev.value_changed && c3.current_page()->items[1].selected_option >= 0 &&
                    c3.current_page()->items[1].selected_option < 3,
                "negative cycler wrap produced out-of-bounds index");
    }

    // Two ClayContext instances must preserve their own measure_fn across make_current() switches.
    {
        static auto measure_a = [](Clay_StringSlice s, Clay_TextElementConfig*, void*) -> Clay_Dimensions {
            return {static_cast<float>(s.length) * 10.0f, 16.0f};
        };
        static auto measure_b = [](Clay_StringSlice s, Clay_TextElementConfig*, void*) -> Clay_Dimensions {
            return {static_cast<float>(s.length) * 20.0f, 24.0f};
        };
        rd::ui::ClayContext c1, c2;
        require(c1.init(640.0f, 480.0f) && c2.init(640.0f, 480.0f), "Multi-context init failed");
        c1.set_measure_text_fn(measure_a, nullptr);
        c2.set_measure_text_fn(measure_b, nullptr);
        auto measure_with = [](rd::ui::ClayContext& c) -> float {
            c.make_current();
            c.begin_layout();
            {
                Clay_ElementDeclaration box{};
                box.id = c.hash_id("TxtBox");
                box.layout.sizing = {rd::ui::sizing_fit(), rd::ui::sizing_fit()};
                rd::ui::ClayElementScope scope(box);
                Clay_TextElementConfig tc{};
                tc.fontSize = 16;
                rd::ui::emit_text(c.intern_string("ABCD"), tc);
            }
            (void)c.end_layout();
            return c.element_data(c.hash_id("TxtBox").id).boundingBox.width;
        };
        require(std::abs(measure_with(c1) - 40.0f) < 0.5f, "c1 measure_fn lost");
        require(std::abs(measure_with(c2) - 80.0f) < 0.5f, "c2 measure_fn lost");
        require(std::abs(measure_with(c1) - 40.0f) < 0.5f, "c1 measure_fn lost after switch");
    }

    std::cout << "  [OK] IgnitionMenuController (stack, pagination, disabled skip, tooltips, max_visible_rows, all 10 kinds)\n";
}

void test_glide_materials() {
    using namespace rd::ui;

    // 1. All 4 Ign_3dfx.exe tables present with expected spot-checked entries.
    require(kGlideRaceSpriteBlend.size() == 8 && kGlideRaceSpriteBlend[0].size() == 16,
            "kGlideRaceSpriteBlend dimensions mismatch");
    require(kGlideRaceTrackBlend.size() == 7 && kGlideRaceTrackBlend[0].size() == 256,
            "kGlideRaceTrackBlend dimensions mismatch");
    require(kGlideMenuSpriteBlend.size() == 8 && kGlideMenuSpriteBlend[0].size() == 16,
            "kGlideMenuSpriteBlend dimensions mismatch");
    require(kGlideMenuTrackBlend.size() == 256, "kGlideMenuTrackBlend dimensions mismatch");

    require(kGlideRaceTrackBlend[6][0x20] == 0xFF04u, "Japan neon tile 0x20 mismatch");
    require(kGlideMenuTrackBlend[0x55] == 0x7F04u, "Menu CANADA tile 0x55 mismatch");
    require(kGlideMenuSpriteBlend[2][0] == 0xCF04u, "Menu DIVSPR tile 0 mismatch");
    require(kGlideMenuSpriteBlend[5][0] == 0x7F05u, "Menu DARKSMOK tile 0 mismatch");
    require(kGlideMenuSpriteBlend[7][7] == 0x3F03u, "Menu EXSMOKE tile 7 mismatch");
    require(kGlideRainTopArgb == static_cast<rd::i32>(0x800000FFu) &&
                kGlideRainBottomArgb == static_cast<rd::i32>(0x80FFFFFFu),
            "Rain gradient ARGB constants mismatch");

    // 2. 64x64 and 42x42 tile classifiers.
    require(classify_glide_tile_64x64(0, 0, 0) == 0, "64x64 (0,0,0)");
    require(classify_glide_tile_64x64(63, 63, 0) == 0, "64x64 (63,63,0)");
    require(classify_glide_tile_64x64(64, 0, 0) == 1, "64x64 (64,0,0)");
    require(classify_glide_tile_64x64(0, 64, 0) == 4, "64x64 (0,64,0)");
    require(classify_glide_tile_64x64(192, 192, 2) == 47, "64x64 (192,192,2)");
    require(classify_glide_divspr_42x42(0, 0) == 0, "42x42 (0,0)");
    require(classify_glide_divspr_42x42(42, 0) == 1, "42x42 (42,0)");
    require(classify_glide_divspr_42x42(0, 42) == 4, "42x42 (0,42)");
    require(classify_glide_divspr_42x42(0, 126) == 12, "42x42 (0,126)");
    require(classify_glide_divspr_42x42(0, 168) == 13, "42x42 (0,168)");

    // 3. Triangle & billboard & menu classifiers.
    const auto jp_neon = classify_glide_race_triangle(6, 0, 17, 0, 0, 0, 0, 0, 0, 2 << 16);
    require(jp_neon.kind == GlideBlendKind::additive && jp_neon.alpha == 0x4Fu,
            "Japan tile 0x20 must return additive 0x4F");
    const auto can_opaque = classify_glide_race_triangle(0, 0, 17, 0, 0, 0, 0, 0, 0, 0);
    require(can_opaque.kind == GlideBlendKind::opaque && can_opaque.alpha == 0xFFu,
            "CANADA tile 0 must be opaque");
    const auto menu_add = classify_glide_menu_triangle(5, 64 << 8, 64 << 8, 17, 0);
    require(menu_add.kind == GlideBlendKind::additive && menu_add.alpha == 0x3Fu,
            "Menu CANADA page 5 tile (1,1)=0x55 must be additive 0x3F");
    const auto menu_divspr = classify_glide_menu_quad(23, 0, 0);
    require(menu_divspr.kind == GlideBlendKind::additive && menu_divspr.alpha == 0xCFu,
            "Menu DIVSPR quad 0 must be additive 0xCF");
    const auto menu_darksmok = classify_glide_menu_quad(26, 0, 0);
    require(menu_darksmok.kind == GlideBlendKind::darken && menu_darksmok.alpha == 0x7Fu,
            "Menu DARKSMOK quad 0 must be darken 0x7F");
    const auto bb_divspr = classify_glide_race_billboard(2, 0, 0);
    require(bb_divspr.kind == GlideBlendKind::additive, "Race DIVSPR billboard must be additive");
    const auto bb_fallback = classify_glide_race_billboard(1, 0, 0);
    require(bb_fallback.kind == GlideBlendKind::cutout, "Non-sprite sheet billboard must be cutout");

    // 4. 0x14 / 0x1C / 0x1D / 0x02 RGB color helpers.
    rd::hal::Palette256 pal{};
    pal[229] = {10, 20, 30};
    pal[232] = {40, 50, 60};
    pal[235] = {70, 80, 90};
    pal[100] = {200, 100, 50};

    rd::i32 argb = 0;
    require(glide_shadow_translucent_color(0x20u, pal, argb) &&
                argb == pack_glide_argb(0x7Fu, 10, 20, 30),
            "shadow 0x20 color mismatch");
    require(glide_shadow_translucent_color(0x26u, pal, argb) &&
                argb == pack_glide_argb(0x7Fu, 10, 20, 30),
            "shadow 0x26 alias mismatch");
    require(glide_shadow_translucent_color(0x5Cu, pal, argb) &&
                argb == pack_glide_argb(0x7Fu, 40, 50, 60),
            "shadow 0x5C alias mismatch");
    require(!glide_shadow_translucent_color(0x10u, pal, argb), "shadow out-of-range must fail");

    require(glide_ghost_additive_color(0x20u, pal, argb) &&
                argb == pack_glide_argb(0x7Fu, 10, 20, 30),
            "ghost 0x20 color mismatch");
    require(!glide_ghost_additive_color(0x1Fu, pal, argb), "ghost out-of-range must fail");

    require(glide_skid_darken_color(0x20u, argb) &&
                argb == pack_glide_argb(0x3Fu, 0x80u, 0x80u, 0x80u),
            "skid 0x20 darken mismatch");
    require(glide_skid_darken_color(0x5Cu, argb) &&
                argb == pack_glide_argb(0x3Fu, 0x34u, 0x28u, 0x1Eu),
            "skid 0x5C darken mismatch");
    require(!glide_skid_darken_color(0x10u, argb), "skid out-of-range must fail");

    std::vector<rd::u8> shd(65536u, 0u);
    shd[(10u << 8) + 10u] = 100u;
    require(glide_point_translucent_color(10u, shd, pal) == pack_glide_argb(0x80u, 200, 100, 50),
            "point translucent color mismatch");

    std::cout << "  [OK] glide_materials (tables, classifiers, RGB color math)\n";
}

} // namespace

int main() {
    test_clay_context_and_slabs();
    test_focus_manager_and_stick_repeater();
    test_ignition_widget_kit_and_hittest();
    test_menu_asset_bundle();
    test_ignition_menu_controller();
    test_glide_materials();
    std::cout << "rd_ui_tests: ALL PASSED\n";
    return 0;
}
