#include "main_menu.hpp"

#include <rd/ui/focus_manager.hpp>
#include <rd/ui/ui_host.hpp>
#include <rd/ui/widgets.hpp>

#include <SDL3/SDL.h>

#include <algorithm>
#include <array>
#include <cmath>

namespace rd::app {

MainMenuChoice run_main_menu(rd::ui::UiHost& host) {
    if (!host.is_open()) return MainMenuChoice::exit;
    host.set_title("Racing Dynamite");
    host.set_text_input_active(false);

    static constexpr std::array<const char*, 3> kLabels = {
        "PLAY ORIGINAL",
        "PLAY ENHANCED",
        "EXIT",
    };
    static constexpr std::array<rd::i32, 3> kBandWidths = {144, 152, 92};

    auto& clay = host.clay();
    const std::array<rd::u32, 3> item_ids = {
        clay.hash_id("mm_play_original").id,
        clay.hash_id("mm_play_enhanced").id,
        clay.hash_id("mm_exit").id,
    };

    rd::ui::FocusManager focus;
    const std::array<rd::ui::FocusItem, 3> focus_items = {{
        {item_ids[0], true, false, false},
        {item_ids[1], true, false, false},
        {item_ids[2], true, false, false},
    }};
    focus.set_items(focus_items);
    focus.set_focused_index(1); // Default highlight on Play Enhanced? No, preserve Original (0) as initial default.
    focus.set_focused_index(0);

    MainMenuChoice choice = MainMenuChoice::exit;
    bool running = true;
    bool transitioning_enhanced = false;
    rd::f32 wave_progress = 0.0f;
    constexpr rd::f32 kWaveDuration = 0.36f;

    rd::ui::UiInputFrame input{};
    rd::u64 last_ns = SDL_GetTicksNS();

    while (running) {
        const rd::u64 now_ns = SDL_GetTicksNS();
        const rd::f32 dt = std::clamp(
            static_cast<rd::f32>(now_ns >= last_ns ? (now_ns - last_ns) : 0ull) * 1e-9f,
            0.001f, 0.1f);
        last_ns = now_ns;

        host.poll_input(input, dt);
        if (input.quit_requested || input.alt_f4) {
            choice = MainMenuChoice::exit;
            break;
        }

        host.backdrop().advance(static_cast<rd::f64>(dt));
        host.begin_ui_frame(input);

        if (transitioning_enhanced) {
            wave_progress += dt / kWaveDuration;
            if (wave_progress >= 1.0f) {
                choice = MainMenuChoice::play_enhanced;
                break;
            }
        } else {
            const auto res = focus.process(
                input, [&](rd::u32 id) { return clay.pointer_over(id); });
            if (res.back_pressed) {
                choice = MainMenuChoice::exit;
                break;
            }
            if (res.activated_id == item_ids[0]) {
                choice = MainMenuChoice::play_original;
                break;
            }
            if (res.activated_id == item_ids[1]) {
                if (host.backdrop().assets_loaded()) {
                    transitioning_enhanced = true;
                    wave_progress = 0.01f;
                } else {
                    choice = MainMenuChoice::play_enhanced;
                    break;
                }
            }
            if (res.activated_id == item_ids[2]) {
                choice = MainMenuChoice::exit;
                break;
            }
        }

        const rd::f32 lw = static_cast<rd::f32>(host.window_width());
        const rd::f32 lh = static_cast<rd::f32>(host.window_height());
        const rd::f32 ui_scale = rd::ui::compute_ui_scale(lw, lh);
        const rd::f32 band_scale = std::clamp(std::floor(ui_scale * 1.45f), 1.5f, 4.0f);
        const rd::f32 row_h = 19.0f * band_scale;
        const rd::u16 btn_font_px = static_cast<rd::u16>(
            std::clamp<rd::i32>(static_cast<rd::i32>(std::lround(14.0f * band_scale * 0.72f)), 14, 42));

        clay.begin_layout();
        {
            Clay_ElementDeclaration root{};
            root.id = clay.hash_id("MainMenuRoot");
            root.layout.sizing = {rd::ui::sizing_grow(), rd::ui::sizing_grow()};
            root.layout.layoutDirection = CLAY_TOP_TO_BOTTOM;
            root.layout.childAlignment = {CLAY_ALIGN_X_CENTER, CLAY_ALIGN_Y_CENTER};
            root.layout.padding = rd::ui::padding_all(
                static_cast<rd::u16>(std::lround(24.0f * ui_scale)));
            root.layout.childGap = static_cast<rd::u16>(std::lround(22.0f * ui_scale));
            rd::ui::ClayElementScope root_scope(root);

            rd::ui::IgnitionHeaderDesc hdr{};
            hdr.title = "RACING DYNAMITE";
            hdr.subtitle = "SELECT EDITION";
            hdr.show_logo = true;
            hdr.assets_loaded = host.assets().loaded();
            hdr.scale = ui_scale;
            rd::ui::ignition_header(clay, hdr);

            rd::ui::IgnitionBandGroupDesc bg{};
            bg.id = clay.hash_id("MainMenuBands");
            bg.row_widths_logical = kBandWidths;
            bg.focused_row = focus.focused_index();
            bg.band_scale = band_scale;
            bg.lut_row = 3;
            rd::ui::ignition_band_group(clay, bg, [&] {
                for (std::size_t i = 0; i < kLabels.size(); ++i) {
                    rd::ui::IgnitionBandButtonDesc btn{};
                    btn.id = clay.hash_id(i == 0 ? "mm_play_original"
                                                 : (i == 1 ? "mm_play_enhanced" : "mm_exit"));
                    btn.label = kLabels[i];
                    btn.focused = focus.is_focused(item_ids[i]);
                    btn.enabled = true;
                    btn.blue_theme = false;
                    btn.use_lft = host.assets().loaded();
                    btn.row_height = row_h;
                    btn.font_size = btn_font_px;
                    rd::ui::ignition_band_button(clay, btn);
                }
            });

            const std::array<rd::ui::IgnitionFooterHint, 4> footer = {{
                {"[UP/DN]", "Navigate"},
                {"[ENTER/A]", "Select"},
                {"[ESC/B]", "Exit"},
                {"[MOUSE]", "Click"},
            }};
            rd::ui::ignition_footer_hints(
                clay, footer,
                static_cast<rd::u16>(std::clamp<rd::i32>(
                    static_cast<rd::i32>(std::lround(13.0f * ui_scale)), 12, 24)));

            if (host.assets().loaded()) {
                rd::ui::ignition_corners(clay, {0, 3});
            }
        }
        Clay_RenderCommandArray cmds = clay.end_layout();

        host.render_menu_frame(cmds, rd::ui::BackdropAspect::cover,
                               transitioning_enhanced ? wave_progress : 0.0f, false);
        host.swap_buffers();

        const rd::u64 elapsed_ns = SDL_GetTicksNS() - now_ns;
        constexpr rd::u64 kMinFrameNs = 8'000'000ull;
        if (elapsed_ns < kMinFrameNs) {
            SDL_DelayNS(kMinFrameNs - elapsed_ns);
        }
    }

    return choice;
}

} // namespace rd::app
