#include <rd/ui/ui_host.hpp>

#include <algorithm>
#include <cmath>

namespace rd::ui {

UiHost::~UiHost() {
    close();
}

void UiHost::refresh_sizes() {
    if (!window_) return;
    int ww = 0, wh = 0, pw = 0, ph = 0;
    SDL_GetWindowSize(window_, &ww, &wh);
    SDL_GetWindowSizeInPixels(window_, &pw, &ph);
    win_w_ = std::max(1, ww);
    win_h_ = std::max(1, wh);
    fb_w_ = std::max(1, pw);
    fb_h_ = std::max(1, ph);
}

void UiHost::open_initial_gamepads() {
    int count = 0;
    SDL_JoystickID* ids = SDL_GetGamepads(&count);
    if (!ids) return;
    for (int i = 0; i < count; ++i) {
        if (SDL_Gamepad* gp = SDL_OpenGamepad(ids[i])) {
            pads_.push_back(gp);
        }
    }
    SDL_free(ids);
}

void UiHost::close_gamepads() {
    for (SDL_Gamepad* gp : pads_) {
        if (gp) SDL_CloseGamepad(gp);
    }
    pads_.clear();
}

bool UiHost::open(const UiHostConfig& cfg, std::string* error) {
    close();

    const SDL_InitFlags needed = SDL_INIT_VIDEO | SDL_INIT_GAMEPAD | SDL_INIT_JOYSTICK;
    if ((SDL_WasInit(needed) & needed) != needed) {
        if (!SDL_InitSubSystem(needed)) {
            if (error) *error = std::string("SDL_InitSubSystem failed: ") + SDL_GetError();
            return false;
        }
    }

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_RED_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 8);

    SDL_WindowFlags flags = SDL_WINDOW_OPENGL | SDL_WINDOW_HIGH_PIXEL_DENSITY;
    if (cfg.resizable) flags |= SDL_WINDOW_RESIZABLE;
    if (cfg.fullscreen) flags |= SDL_WINDOW_FULLSCREEN;
    if (cfg.hidden) flags |= SDL_WINDOW_HIDDEN;

    window_ = SDL_CreateWindow(cfg.title.c_str(), std::max<i32>(320, cfg.width),
                               std::max<i32>(240, cfg.height), flags);
    if (!window_) {
        if (error) *error = std::string("SDL_CreateWindow failed: ") + SDL_GetError();
        close();
        return false;
    }

    gl_ctx_ = SDL_GL_CreateContext(window_);
    if (!gl_ctx_) {
        if (error) *error = std::string("SDL_GL_CreateContext failed: ") + SDL_GetError();
        close();
        return false;
    }
    if (!SDL_GL_MakeCurrent(window_, gl_ctx_)) {
        if (error) *error = std::string("SDL_GL_MakeCurrent failed: ") + SDL_GetError();
        close();
        return false;
    }

    SDL_GL_SetSwapInterval(cfg.vsync ? 1 : 0);

    if (!load_gl_api(gl_, error)) {
        close();
        return false;
    }

    refresh_sizes();

    if (!pipeline_.init(gl_, error) || !blitter_.init(gl_, error) ||
        !backdrop_.init_gl(gl_, error) || !band_compositor_.init(pipeline_) ||
        !clay_renderer_.init(gl_, error) || !menu_renderer_.init(gl_, error)) {
        close();
        return false;
    }

    font_atlas_.init_cpu(nullptr);
    if (!font_atlas_.init_gl(gl_, error)) {
        close();
        return false;
    }
    font_atlas_.set_dpi_scale(dpi_scale_x());

    if (!clay_.init(static_cast<f32>(win_w_), static_cast<f32>(win_h_))) {
        if (error) *error = "ClayContext::init failed";
        close();
        return false;
    }
    clay_.set_measure_text_fn(&UiFontAtlas::clay_measure_text, &font_atlas_);

    open_initial_gamepads();
    stick_.reset();
    return true;
}

void UiHost::close() {
    if (window_ && text_input_active_) {
        SDL_StopTextInput(window_);
        text_input_active_ = false;
    }
    close_gamepads();

    if (window_ && gl_ctx_) {
        SDL_GL_MakeCurrent(window_, gl_ctx_);
    }

    menu_sfx_.shutdown();
    menu_renderer_.shutdown();
    clay_renderer_.shutdown();
    band_compositor_.shutdown(pipeline_);
    backdrop_.shutdown_gl();
    backdrop_.unload_assets();
    font_atlas_.shutdown();
    blitter_.shutdown();
    pipeline_.shutdown();
    clay_.shutdown();
    assets_.clear();

    if (gl_ctx_) {
        SDL_GL_DestroyContext(gl_ctx_);
        gl_ctx_ = nullptr;
    }
    if (window_) {
        SDL_DestroyWindow(window_);
        window_ = nullptr;
    }
    win_w_ = win_h_ = fb_w_ = fb_h_ = 0;
    mouse_down_ = false;
    mouse_x_ = mouse_y_ = -1.0f;
    stick_.reset();
}

bool UiHost::load_menu_assets(hal::IFileSystem& files, std::string* error) {
    const bool assets_ok = assets_.load(files, error);
    if (assets_ok) {
        std::string bg_err;
        backdrop_.load_assets(files, &bg_err);
        font_atlas_.set_menu_assets(&assets_);
        font_atlas_.sync_gpu();
        band_compositor_.invalidate_asset_cache();
        clay_renderer_.invalidate_asset_cache();
        menu_renderer_.invalidate_asset_cache();
        menu_sfx_.load(files);
    }
    return assets_ok;
}

void UiHost::unload_menu_assets() {
    menu_sfx_.shutdown();
    backdrop_.unload_assets();
    assets_.clear();
    font_atlas_.set_menu_assets(nullptr);
    band_compositor_.invalidate_asset_cache();
    clay_renderer_.invalidate_asset_cache();
    menu_renderer_.invalidate_asset_cache();
}

void UiHost::set_title(const char* title) {
    if (window_ && title) SDL_SetWindowTitle(window_, title);
}

void UiHost::set_fullscreen(bool fullscreen) {
    if (!window_) return;
    SDL_SetWindowFullscreen(window_, fullscreen);
    refresh_sizes();
}

bool UiHost::is_fullscreen() const noexcept {
    if (!window_) return false;
    return (SDL_GetWindowFlags(window_) & SDL_WINDOW_FULLSCREEN) != 0;
}

void UiHost::set_vsync(bool enabled) {
    if (window_ && gl_ctx_) {
        SDL_GL_SetSwapInterval(enabled ? 1 : 0);
    }
}

void UiHost::set_text_input_active(bool active) {
    if (!window_ || text_input_active_ == active) return;
    text_input_active_ = active;
    if (active) {
        SDL_StartTextInput(window_);
    } else {
        SDL_StopTextInput(window_);
    }
}

void UiHost::resync_after_external_loop() {
    mouse_down_ = false;
    stick_.reset();
    text_input_active_ = false;
    if (window_) {
        SDL_StopTextInput(window_);
        SDL_SetWindowRelativeMouseMode(window_, false);
    }
    refresh_sizes();
    font_atlas_.set_dpi_scale(dpi_scale_x());
    close_gamepads();
    open_initial_gamepads();
}

void UiHost::update_stick_input(f32 dt_seconds, std::vector<UiNavAction>& out_actions) {
    f32 best_x = 0.0f;
    f32 best_y = 0.0f;
    for (SDL_Gamepad* gp : pads_) {
        if (!gp) continue;
        const Sint16 raw_x = SDL_GetGamepadAxis(gp, SDL_GAMEPAD_AXIS_LEFTX);
        const Sint16 raw_y = SDL_GetGamepadAxis(gp, SDL_GAMEPAD_AXIS_LEFTY);
        const f32 nx = static_cast<f32>(raw_x) / (raw_x < 0 ? 32768.0f : 32767.0f);
        const f32 ny = static_cast<f32>(raw_y) / (raw_y < 0 ? 32768.0f : 32767.0f);
        if (std::abs(nx) > std::abs(best_x)) best_x = nx;
        if (std::abs(ny) > std::abs(best_y)) best_y = ny;
    }
    stick_.update(best_x, best_y, dt_seconds, out_actions);
}

void UiHost::poll_input(UiInputFrame& out, f32 dt_seconds,
                        const std::function<bool(const SDL_Event&)>& raw_filter) {
    out.clear_frame_edges();
    out.dt_seconds = dt_seconds;
    out.mouse_x = mouse_x_;
    out.mouse_y = mouse_y_;
    out.mouse_down = mouse_down_;

    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        if (raw_filter && raw_filter(e)) continue;

        switch (e.type) {
        case SDL_EVENT_QUIT:
        case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
            out.quit_requested = true;
            break;
        case SDL_EVENT_WINDOW_RESIZED:
        case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
        case SDL_EVENT_WINDOW_DISPLAY_SCALE_CHANGED:
            refresh_sizes();
            break;
        case SDL_EVENT_GAMEPAD_ADDED:
            if (SDL_Gamepad* gp = SDL_OpenGamepad(e.gdevice.which)) {
                pads_.push_back(gp);
            }
            break;
        case SDL_EVENT_GAMEPAD_REMOVED:
            for (auto it = pads_.begin(); it != pads_.end(); ++it) {
                if (SDL_GetGamepadID(*it) == e.gdevice.which) {
                    SDL_CloseGamepad(*it);
                    pads_.erase(it);
                    break;
                }
            }
            break;
        case SDL_EVENT_TEXT_INPUT:
            if (text_input_active_ && e.text.text) {
                out.text_input.append(e.text.text);
            }
            break;
        case SDL_EVENT_KEY_DOWN: {
            const SDL_Scancode sc = e.key.scancode;
            const SDL_Keymod mod = e.key.mod;
            if (sc == SDL_SCANCODE_F4 && (mod & SDL_KMOD_ALT)) {
                out.alt_f4 = true;
                out.quit_requested = true;
                break;
            }
            if (sc == SDL_SCANCODE_UP || (!text_input_active_ && sc == SDL_SCANCODE_W)) {
                out.actions.push_back(UiNavAction::up);
            } else if (sc == SDL_SCANCODE_DOWN || (!text_input_active_ && sc == SDL_SCANCODE_S)) {
                out.actions.push_back(UiNavAction::down);
            } else if (sc == SDL_SCANCODE_LEFT || (!text_input_active_ && sc == SDL_SCANCODE_A)) {
                out.actions.push_back(UiNavAction::left);
            } else if (sc == SDL_SCANCODE_RIGHT || (!text_input_active_ && sc == SDL_SCANCODE_D)) {
                out.actions.push_back(UiNavAction::right);
            } else if (sc == SDL_SCANCODE_TAB) {
                out.actions.push_back((mod & SDL_KMOD_SHIFT) ? UiNavAction::tab_prev
                                                            : UiNavAction::tab_next);
            } else if (sc == SDL_SCANCODE_RETURN || sc == SDL_SCANCODE_KP_ENTER ||
                       (!text_input_active_ && sc == SDL_SCANCODE_SPACE)) {
                out.actions.push_back(UiNavAction::confirm);
            } else if (sc == SDL_SCANCODE_ESCAPE) {
                out.actions.push_back(UiNavAction::back);
            } else if (sc == SDL_SCANCODE_BACKSPACE) {
                out.actions.push_back(UiNavAction::backspace);
            } else if (sc == SDL_SCANCODE_DELETE) {
                out.actions.push_back(UiNavAction::delete_key);
            } else if (sc == SDL_SCANCODE_HOME) {
                out.actions.push_back(UiNavAction::home);
            } else if (sc == SDL_SCANCODE_END) {
                out.actions.push_back(UiNavAction::end);
            }
            break;
        }
        case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
            switch (e.gbutton.button) {
            case SDL_GAMEPAD_BUTTON_DPAD_UP:
                out.actions.push_back(UiNavAction::up);
                break;
            case SDL_GAMEPAD_BUTTON_DPAD_DOWN:
                out.actions.push_back(UiNavAction::down);
                break;
            case SDL_GAMEPAD_BUTTON_DPAD_LEFT:
                out.actions.push_back(UiNavAction::left);
                break;
            case SDL_GAMEPAD_BUTTON_DPAD_RIGHT:
                out.actions.push_back(UiNavAction::right);
                break;
            case SDL_GAMEPAD_BUTTON_SOUTH:
            case SDL_GAMEPAD_BUTTON_START:
                out.actions.push_back(UiNavAction::confirm);
                break;
            case SDL_GAMEPAD_BUTTON_EAST:
                out.actions.push_back(UiNavAction::back);
                break;
            default:
                break;
            }
            break;
        case SDL_EVENT_MOUSE_MOTION:
            mouse_x_ = e.motion.x;
            mouse_y_ = e.motion.y;
            out.mouse_x = mouse_x_;
            out.mouse_y = mouse_y_;
            out.mouse_moved = true;
            break;
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
            if (e.button.button == SDL_BUTTON_LEFT) {
                mouse_x_ = e.button.x;
                mouse_y_ = e.button.y;
                mouse_down_ = true;
                out.mouse_x = mouse_x_;
                out.mouse_y = mouse_y_;
                out.mouse_down = true;
                out.mouse_pressed = true;
            }
            break;
        case SDL_EVENT_MOUSE_BUTTON_UP:
            if (e.button.button == SDL_BUTTON_LEFT) {
                mouse_x_ = e.button.x;
                mouse_y_ = e.button.y;
                mouse_down_ = false;
                out.mouse_x = mouse_x_;
                out.mouse_y = mouse_y_;
                out.mouse_down = false;
                out.mouse_released = true;
            }
            break;
        case SDL_EVENT_MOUSE_WHEEL:
            out.wheel_x += e.wheel.x;
            out.wheel_y += e.wheel.y;
            break;
        default:
            break;
        }
    }

    update_stick_input(dt_seconds, out.actions);
    out.gamepad_connected = !pads_.empty();
}

void UiHost::begin_ui_frame(const UiInputFrame& input) {
    if (!is_open()) return;
    refresh_sizes();
    font_atlas_.set_dpi_scale(dpi_scale_x());
    clay_.make_current();
    clay_.set_dimensions(static_cast<f32>(win_w_), static_cast<f32>(win_h_));
    clay_.set_pointer_state(input.mouse_x, input.mouse_y, input.mouse_down);
    clay_.update_scroll_containers(true, input.wheel_x, input.wheel_y, input.dt_seconds);
}

void UiHost::render_menu_frame(Clay_RenderCommandArray cmds, BackdropAspect aspect,
                               f32 wave_progress, bool wave_reveal) {
    if (!is_open()) return;
    refresh_sizes();
    const f32 lw = static_cast<f32>(win_w_);
    const f32 lh = static_cast<f32>(win_h_);

    if (backdrop_.assets_loaded() && backdrop_.render_indexed(pipeline_, fb_w_, fb_h_, aspect)) {
        const bool indexed_done = clay_renderer_.render_indexed_pass(
            cmds, pipeline_, band_compositor_, assets_, lw, lh, fb_w_, fb_h_);
        if (wave_progress > 0.0f && wave_progress < 1.0f) {
            const f32 prog = (wave_reveal ? wave_progress : (1.0f - wave_progress)) * 40.0f;
            pipeline_.draw_wave_overlay(backdrop_.compute_canvas(fb_w_, fb_h_, aspect), prog);
        }
        backdrop_.resolve_backdrop(pipeline_, fb_w_, fb_h_, aspect, 0);
        clay_renderer_.render_rgba_pass(cmds, font_atlas_, &assets_, lw, lh, fb_w_, fb_h_,
                                        indexed_done, 0);
    } else {
        backdrop_.render_procedural_fallback(fb_w_, fb_h_, 0);
        clay_renderer_.render_rgba_pass(cmds, font_atlas_, assets_.loaded() ? &assets_ : nullptr,
                                        lw, lh, fb_w_, fb_h_, false, 0);
    }
}

void UiHost::swap_buffers() {
    if (window_) SDL_GL_SwapWindow(window_);
}

} // namespace rd::ui
