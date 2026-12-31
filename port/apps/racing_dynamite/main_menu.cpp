#include "main_menu.hpp"

#include <rd/ui/ignition_menu.hpp>
#include <rd/ui/ui_host.hpp>

#include <SDL3/SDL.h>

#include <algorithm>
#include <cmath>
#include <optional>
#include <string>
#include <vector>

namespace rd::app {

MainMenuChoice run_main_menu(rd::ui::UiHost& host, bool tfx_available) {
    if (!host.is_open()) return MainMenuChoice::exit;
    host.set_title("Racing Dynamite");
    host.set_text_input_active(false);

    rd::ui::MenuPage main_page{};
    main_page.id = "main";
    main_page.title = "SELECT EDITION";
    main_page.footer_hint = "UP/DN: NAVIGATE   ENTER/A: SELECT   ESC/B: EXIT";
    main_page.two_column = false;
    main_page.show_logo = true;
    auto make_action = [](const char* id, const char* label, const char* tooltip = "") {
        rd::ui::MenuItem item{};
        item.id = id;
        item.label = label;
        item.tooltip = tooltip;
        item.kind = rd::ui::MenuItemKind::action;
        return item;
    };
    main_page.items = {
        make_action("play_original", "PLAY ORIGINAL"),
        make_action("play_classic_3dfx", "PLAY CLASSIC 3DFX",
                    tfx_available ? "1998 3DFX GLIDE PRESET (640X480, 36 HZ)"
                                  : "REQUIRES 3DFX .TFX PATCH (LAUNCHER OR --3DFX-DIR)"),
        make_action("play_enhanced", "PLAY ENHANCED"),
        make_action("track_editor", "TRACK EDITOR (WIP)"),
        make_action("exit", "EXIT"),
    };

    rd::ui::IgnitionMenuController menu;
    menu.set_pages({std::move(main_page)}, "main");

    MainMenuChoice choice = MainMenuChoice::exit;
    bool running = true;
    std::optional<MainMenuChoice> transitioning_choice;
    rd::f32 wave_progress = 0.0f;
    constexpr rd::f32 kWaveDuration = 0.36f;
    rd::f64 elapsed_s = 0.0;
    std::string notice_text;
    rd::f64 notice_until_s = 0.0;

    rd::ui::UiInputFrame input{};
    rd::u64 last_ns = SDL_GetTicksNS();

    while (running) {
        const rd::u64 now_ns = SDL_GetTicksNS();
        const rd::f32 dt = std::clamp(
            static_cast<rd::f32>(now_ns >= last_ns ? (now_ns - last_ns) : 0ull) * 1e-9f,
            0.001f, 0.1f);
        last_ns = now_ns;
        elapsed_s += static_cast<rd::f64>(dt);

        host.poll_input(input, dt);
        if (input.quit_requested || input.alt_f4) {
            choice = MainMenuChoice::exit;
            break;
        }

        host.backdrop().advance(static_cast<rd::f64>(dt));
        host.begin_ui_frame(input);

        const rd::i32 fb_w = host.framebuffer_width();
        const rd::i32 fb_h = host.framebuffer_height();
        const rd::ui::MenuAssetBundle* assets_ptr =
            host.assets().loaded() ? &host.assets() : nullptr;

        const auto* cur_page = menu.current_page();
        const bool hovering_3dfx =
            (transitioning_choice == MainMenuChoice::play_classic_3dfx) ||
            (cur_page && menu.selected_index() >= 0 &&
             menu.selected_index() < static_cast<rd::i32>(cur_page->items.size()) &&
             cur_page->items[static_cast<std::size_t>(menu.selected_index())].id ==
                 "play_classic_3dfx");

        rd::ui::IgnitionMenuRenderOptions opts{};
        opts.procedural_chrome = true;
        opts.hd_fonts = true;
        opts.show_logo = true;
        opts.show_corners = host.assets().loaded();
        opts.backdrop_aspect = rd::ui::BackdropAspect::cover;
        opts.time_seconds = elapsed_s;
        opts.wave_progress = transitioning_choice.has_value()
                                 ? std::max(0.01f, (1.0f - wave_progress) * 40.0f)
                                 : 0.0f;
        if (elapsed_s < notice_until_s) opts.notice_text = notice_text;
        if (hovering_3dfx && tfx_available && host.backdrop().has_tfx_textures()) {
            opts.glide = {true, true};
        }

        auto handle_action = [&](const rd::ui::MenuStepEvent& ev) -> bool {
            if (ev.action_triggered && ev.action_id == "play_classic_3dfx" && !tfx_available) {
                host.menu_sfx().play(rd::ui::MenuSoundEvent::error);
                notice_text = "3DFX PATCH NOT FOUND - USE LAUNCHER OR --3DFX-DIR";
                notice_until_s = elapsed_s + 2.5;
                return false;
            }
            host.menu_sfx().play(ev.sound);
            if (ev.closed) {
                choice = MainMenuChoice::exit;
                return true;
            }
            if (ev.action_triggered) {
                if (ev.action_id == "play_original") {
                    choice = MainMenuChoice::play_original;
                    return true;
                }
                if (ev.action_id == "play_classic_3dfx") {
                    if (host.backdrop().assets_loaded()) {
                        transitioning_choice = MainMenuChoice::play_classic_3dfx;
                        wave_progress = 0.01f;
                        return false;
                    }
                    choice = MainMenuChoice::play_classic_3dfx;
                    return true;
                }
                if (ev.action_id == "play_enhanced") {
                    if (host.backdrop().assets_loaded()) {
                        transitioning_choice = MainMenuChoice::play_enhanced;
                        wave_progress = 0.01f;
                        return false;
                    }
                    choice = MainMenuChoice::play_enhanced;
                    return true;
                }
                if (ev.action_id == "track_editor") {
                    choice = MainMenuChoice::track_editor;
                    return true;
                }
                if (ev.action_id == "exit") {
                    choice = MainMenuChoice::exit;
                    return true;
                }
            }
            return false;
        };

        if (transitioning_choice.has_value()) {
            wave_progress += dt / kWaveDuration;
            opts.wave_progress = std::max(0.01f, (1.0f - std::min(1.0f, wave_progress)) * 40.0f);
            if (wave_progress >= 1.0f) {
                choice = *transitioning_choice;
                break;
            }
        } else {
            // Keep hit rects fresh before handling mouse events.
            host.menu_renderer().ensure_layout(host.font_atlas(), assets_ptr, menu, fb_w, fb_h, opts);

            if (input.mouse_moved || input.mouse_pressed) {
                const rd::f32 fx = input.mouse_x * host.dpi_scale_x();
                const rd::f32 fy = input.mouse_y * host.dpi_scale_y();
                const auto hit = host.menu_renderer().hit_test(fx, fy);
                if (hit.item_index >= 0) {
                    menu.select_index(hit.item_index); // Silent focus on hover
                    if (input.mouse_pressed) {
                        if (handle_action(menu.handle_command(rd::ui::MenuCommand::confirm))) {
                            running = false;
                        }
                    }
                }
            }

            if (running && !transitioning_choice.has_value()) {
                for (rd::ui::UiNavAction act : input.actions) {
                    rd::ui::MenuStepEvent ev{};
                    switch (act) {
                    case rd::ui::UiNavAction::up:
                        ev = menu.handle_command(rd::ui::MenuCommand::up);
                        break;
                    case rd::ui::UiNavAction::down:
                        ev = menu.handle_command(rd::ui::MenuCommand::down);
                        break;
                    case rd::ui::UiNavAction::confirm:
                        ev = menu.handle_command(rd::ui::MenuCommand::confirm);
                        break;
                    case rd::ui::UiNavAction::back:
                        ev = menu.handle_command(rd::ui::MenuCommand::back);
                        break;
                    default:
                        break;
                    }
                    if (handle_action(ev)) {
                        running = false;
                        break;
                    }
                }
            }
        }

        if (!running) break;

        host.menu_renderer().render_screen(host.pipeline(), host.backdrop(),
                                           host.band_compositor(), host.font_atlas(), assets_ptr,
                                           menu, fb_w, fb_h, opts);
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
