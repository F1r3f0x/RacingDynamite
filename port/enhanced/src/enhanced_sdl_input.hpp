#pragma once

#include <rd/core/hal/input.hpp>
#include <rd/enhanced/settings_menu.hpp>

#include <SDL3/SDL.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <deque>
#include <vector>

namespace rd::enhanced {

inline u8 sdl_to_pc_scan(SDL_Scancode key) noexcept {
    static constexpr u8 codes[] = {
        0,   0,  0,  0,  30,  48, 46, 32,  18, 33,  34,  35,  23,  36,  37,  38,  50,  49,  24,  25,  16,
        19,  31, 20, 22, 47,  17, 45, 21,  44, 2,   3,   4,   5,   6,   7,   8,   9,   10,  11,  28,  1,
        14,  15, 57, 12, 13,  26, 27, 43,  43, 39,  40,  41,  51,  52,  53,  58,  59,  60,  61,  62,  63,
        64,  65, 66, 67, 68,  87, 88, 183, 70, 197, 210, 199, 201, 211, 207, 209, 205, 203, 208, 200, 69,
        181, 55, 74, 78, 156, 79, 80, 81,  75, 76,  77,  71,  72,  73,  82,  83,  86,  221};
    static constexpr u8 modifiers[] = {29, 42, 56, 219, 157, 54, 184, 220};
    if (key >= SDL_SCANCODE_LCTRL && key <= SDL_SCANCODE_RGUI) return modifiers[key - SDL_SCANCODE_LCTRL];
    return unsigned(key) < std::size(codes) ? codes[key] : 0;
}

struct UiHints {
    bool results_advance = false;
    bool confirm_prompt = false;
    u8 confirm_yes_scan = 21;
};

class EnhancedSdlInput final : public hal::IInputSource {
  public:
    SDL_Window* window = nullptr;
    bool active = true;
    bool quit = false;
    bool settings_open = false;
    bool free_cam_open = false;
    bool in_game_menu_mouse_active = false;
    bool core_key_or_pad_activity = false;
    bool back_toggles_settings = true;
    bool gamepad_toggle_requested = false;
    bool gamepad_graphics_toggle_requested = false;
    bool fullscreen_toggle_requested = false;
    bool f2_toggle_requested = false;
    bool f3_toggle_requested = false;
    bool f10_toggle_requested = false;
    bool f11_toggle_requested = false;
    bool f12_screenshot_requested = false;
    bool free_cam_reset_requested = false;
    float mouse_rel_x = 0.0f;
    float mouse_rel_y = 0.0f;
    float mouse_wheel_y = 0.0f;
    struct FreeCamKeys {
        bool w = false, s = false, a = false, d = false;
        bool up = false, down = false, left = false, right = false;
        bool e = false, space = false, q = false, c = false;
        bool lshift = false, rshift = false, lctrl = false, rctrl = false;
    } fc_keys{};
    UiHints ui_hints{};
    std::vector<MenuInput> menu_inputs;
    std::vector<char> menu_digits;
    struct MouseEvent {
        float x = 0, y = 0;
        bool clicked = false;
    };
    std::vector<MouseEvent> mouse_events;

    ~EnhancedSdlInput() override {
        for (auto& d : devices_) d.close();
    }

    void open_initial_devices() {
        int count = 0;
        SDL_JoystickID* ids = SDL_GetJoysticks(&count);
        if (!ids) return;
        for (int i = 0; i < count; ++i) {
            attach_device(ids[i]);
        }
        SDL_free(ids);
    }

    bool has_gamepad(u32 index) const noexcept {
        return index < devices_.size() && devices_[index].pad != nullptr;
    }

    bool any_gamepad() const noexcept {
        for (const auto& d : devices_) {
            if (d.pad) return true;
        }
        return false;
    }

    void pump() {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            switch (e.type) {
            case SDL_EVENT_QUIT:
            case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
                quit = true;
                break;
            case SDL_EVENT_WINDOW_FOCUS_GAINED:
                active = true;
                if (free_cam_open && !settings_open && window) {
                    SDL_SetWindowRelativeMouseMode(window, true);
                }
                break;
            case SDL_EVENT_WINDOW_FOCUS_LOST:
                active = false;
                release_all_keys();
                if (free_cam_open && window) {
                    SDL_SetWindowRelativeMouseMode(window, false);
                }
                break;
            case SDL_EVENT_WINDOW_ENTER_FULLSCREEN:
                SDL_HideCursor();
                break;
            case SDL_EVENT_WINDOW_LEAVE_FULLSCREEN:
                SDL_ShowCursor();
                break;
            case SDL_EVENT_JOYSTICK_ADDED:
                attach_device(e.jdevice.which);
                break;
            case SDL_EVENT_JOYSTICK_REMOVED:
                for (auto& d : devices_) {
                    if (d.id == e.jdevice.which) {
                        d.close();
                        recompute_pad_keys();
                    }
                }
                break;
            case SDL_EVENT_KEY_DOWN:
            case SDL_EVENT_KEY_UP:
                handle_key_event(e.key);
                break;
            case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
            case SDL_EVENT_GAMEPAD_BUTTON_UP:
                handle_pad_button(e.gbutton);
                break;
            case SDL_EVENT_GAMEPAD_AXIS_MOTION:
                if (settings_open && active) handle_pad_axis(e.gaxis);
                break;
            case SDL_EVENT_MOUSE_MOTION:
                if ((settings_open || in_game_menu_mouse_active) && active && window) {
                    int ww = 1, wh = 1, pw = 1, ph = 1;
                    SDL_GetWindowSize(window, &ww, &wh);
                    SDL_GetWindowSizeInPixels(window, &pw, &ph);
                    const float sx = ww > 0 ? float(pw) / float(ww) : 1.0f;
                    const float sy = wh > 0 ? float(ph) / float(wh) : 1.0f;
                    mouse_events.push_back({e.motion.x * sx, e.motion.y * sy, false});
                } else if (free_cam_open && !settings_open && active) {
                    mouse_rel_x += e.motion.xrel;
                    mouse_rel_y += e.motion.yrel;
                }
                break;
            case SDL_EVENT_MOUSE_WHEEL:
                if (free_cam_open && !settings_open && active) {
                    mouse_wheel_y += e.wheel.y;
                }
                break;
            case SDL_EVENT_MOUSE_BUTTON_DOWN:
                if ((settings_open || in_game_menu_mouse_active) && active && window &&
                    e.button.button == SDL_BUTTON_LEFT) {
                    int ww = 1, wh = 1, pw = 1, ph = 1;
                    SDL_GetWindowSize(window, &ww, &wh);
                    SDL_GetWindowSizeInPixels(window, &pw, &ph);
                    const float sx = ww > 0 ? float(pw) / float(ww) : 1.0f;
                    const float sy = wh > 0 ? float(ph) / float(wh) : 1.0f;
                    mouse_events.push_back({e.button.x * sx, e.button.y * sy, true});
                }
                break;
            default:
                break;
            }
        }
    }

    void release_all_keys() {
        fullscreen_chord_ = {};
        stick_dir_ = {};
        std::erase_if(events_, [](const auto& e) { return e.pressed; });
        for (auto& d : devices_) d.button_scans = {};
        recompute_pad_keys();
        for (unsigned i = 1; i < keys_.size(); ++i) set_key(u8(i), false);
        menu_inputs.clear();
        menu_digits.clear();
        mouse_events.clear();
        gamepad_toggle_requested = false;
        gamepad_graphics_toggle_requested = false;
        f2_toggle_requested = false;
        f3_toggle_requested = false;
        f10_toggle_requested = false;
        f11_toggle_requested = false;
        f12_screenshot_requested = false;
        free_cam_reset_requested = false;
        fc_keys = {};
        mouse_rel_x = 0.0f;
        mouse_rel_y = 0.0f;
        mouse_wheel_y = 0.0f;
    }

    void poll() override {}

    bool pop_key_event(hal::KeyEvent& out) override {
        if (events_.empty()) return false;
        out = events_.front();
        events_.pop_front();
        return true;
    }

    bool is_key_held(u8 scan) const noexcept override { return effective_keys_[scan]; }

    hal::AnalogAxes axes(u32 index) const noexcept override {
        if (index >= devices_.size() || !devices_[index].id) return {};
        const auto& d = devices_[index];
        if (!d.pad) {
            auto axis = [&](int i) {
                const int raw = SDL_GetJoystickAxis(d.stick, i);
                return std::abs(raw) < 4096 ? 0.f : raw / (raw < 0 ? 32768.f : 32767.f);
            };
            auto button = [&](int i) { return SDL_GetJoystickButton(d.stick, i); };
            const float y = axis(1);
            return {axis(0), std::max(0.f, -y), std::max(0.f, y),
                    u32(button(0)) | (u32(button(1)) << 1), true};
        }
        auto rescale_stick = [](int raw) noexcept -> f32 {
            constexpr int dead = 4915;
            const int mag = std::abs(raw);
            if (mag < dead) return 0.f;
            const float max_mag = raw < 0 ? 32768.f : 32767.f;
            const float norm = (float(mag) - float(dead)) / (max_mag - float(dead));
            return std::clamp(raw < 0 ? -norm : norm, -1.f, 1.f);
        };
        auto rescale_trigger = [](int raw) noexcept -> f32 {
            constexpr int dead = 2621;
            if (raw < dead) return 0.f;
            return std::clamp((float(raw) - float(dead)) / (32767.f - float(dead)), 0.f, 1.f);
        };
        auto btn = [&](SDL_GamepadButton b) { return SDL_GetGamepadButton(d.pad, b); };
        const f32 lx = rescale_stick(SDL_GetGamepadAxis(d.pad, SDL_GAMEPAD_AXIS_LEFTX));
        const f32 ly = rescale_stick(SDL_GetGamepadAxis(d.pad, SDL_GAMEPAD_AXIS_LEFTY));
        const bool dpad_l = btn(SDL_GAMEPAD_BUTTON_DPAD_LEFT);
        const bool dpad_r = btn(SDL_GAMEPAD_BUTTON_DPAD_RIGHT);
        const bool dpad_u = btn(SDL_GAMEPAD_BUTTON_DPAD_UP);
        const bool dpad_d = btn(SDL_GAMEPAD_BUTTON_DPAD_DOWN);
        f32 steer = lx;
        if (dpad_l != dpad_r) steer = dpad_l ? -1.f : 1.f;
        f32 stick_up = 0.f, stick_down = 0.f;
        if (std::abs(ly) > 0.35f && std::abs(ly) >= std::abs(lx) * 0.6f) {
            const f32 mag = std::clamp((std::abs(ly) - 0.35f) / 0.65f, 0.f, 1.f);
            if (ly < 0.f) stick_up = mag;
            else stick_down = mag;
        }
        const f32 rt = rescale_trigger(SDL_GetGamepadAxis(d.pad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER));
        const f32 lt = rescale_trigger(SDL_GetGamepadAxis(d.pad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER));
        const f32 throttle = std::max({rt, dpad_u ? 1.f : 0.f, stick_up});
        const f32 brake = std::max({lt, dpad_d ? 1.f : 0.f, stick_down});
        u32 buttons = 0;
        if (!ui_hints.confirm_prompt) {
            const bool b0 = btn(SDL_GAMEPAD_BUTTON_SOUTH) || btn(SDL_GAMEPAD_BUTTON_WEST) ||
                            btn(SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER);
            const bool b1 = btn(SDL_GAMEPAD_BUTTON_EAST) || btn(SDL_GAMEPAD_BUTTON_NORTH) ||
                            btn(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER);
            buttons = u32(b0) | (u32(b1) << 1);
        }
        return {steer, throttle, brake, buttons, true};
    }

    bool quit_requested() const noexcept override { return quit; }

  private:
    struct Device {
        SDL_JoystickID id = 0;
        SDL_Gamepad* pad = nullptr;
        SDL_Joystick* stick = nullptr;
        std::array<u8, SDL_GAMEPAD_BUTTON_COUNT> button_scans{};
        void close() {
            if (pad) SDL_CloseGamepad(pad);
            else if (stick) SDL_CloseJoystick(stick);
            *this = {};
        }
    };

    std::array<Device, 2> devices_{};
    std::array<bool, 2> fullscreen_chord_{};
    std::array<int, 2> stick_dir_{};
    std::array<bool, 256> keys_{};
    std::array<bool, 256> pad_keys_{};
    std::array<bool, 256> effective_keys_{};
    std::deque<hal::KeyEvent> events_;

    void attach_device(SDL_JoystickID id) {
        for (auto& d : devices_) {
            if (d.id == id) return;
        }
        for (auto& d : devices_) {
            if (d.id) continue;
            if (SDL_IsGamepad(id)) d.pad = SDL_OpenGamepad(id);
            if (!d.pad) d.stick = SDL_OpenJoystick(id);
            if (d.pad || d.stick) d.id = id;
            break;
        }
    }

    void sync_key(u8 code) {
        if (!code) return;
        const bool next = keys_[code] || pad_keys_[code];
        if (effective_keys_[code] == next) return;
        effective_keys_[code] = next;
        events_.push_back({code, next});
    }

    void set_key(u8 code, bool down) {
        if (!code || keys_[code] == down) return;
        keys_[code] = down;
        sync_key(code);
    }

    void recompute_pad_keys() {
        std::array<bool, 256> next{};
        for (const auto& d : devices_) {
            if (!d.pad) continue;
            for (u8 code : d.button_scans) {
                if (code) next[code] = true;
            }
        }
        for (unsigned code = 1; code < next.size(); ++code) {
            if (pad_keys_[code] == next[code]) continue;
            pad_keys_[code] = next[code];
            sync_key(u8(code));
        }
    }

    void handle_key_event(const SDL_KeyboardEvent& k) {
        if (!active) return;
        if (k.scancode == SDL_SCANCODE_RETURN || k.scancode == SDL_SCANCODE_KP_ENTER) {
            auto& armed = fullscreen_chord_[k.scancode == SDL_SCANCODE_KP_ENTER];
            if (k.down && !k.repeat && (k.mod & SDL_KMOD_ALT)) armed = true;
            if (armed) {
                if (!k.down) {
                    armed = false;
                    fullscreen_toggle_requested = true;
                }
                return;
            }
        }
        if (k.down && k.scancode == SDL_SCANCODE_F4 && (k.mod & SDL_KMOD_ALT)) {
            quit = true;
            return;
        }
        // A key can go down before a modal opens and up while it owns input.
        // Always clear the original mapping, including the proxy's F-key latch.
        if (!k.down && (settings_open || free_cam_open)) {
            set_key(sdl_to_pc_scan(k.scancode), false);
        }
        if (settings_open) {
            if (!k.down) return;
            const auto sc = k.scancode;
            if (sc == SDL_SCANCODE_F2 && !k.repeat) {
                f2_toggle_requested = true;
            } else if (sc == SDL_SCANCODE_F3 && !k.repeat) {
                f3_toggle_requested = true;
            } else if (sc == SDL_SCANCODE_F11 && !k.repeat) {
                f11_toggle_requested = true;
            } else if (sc == SDL_SCANCODE_F12 && !k.repeat) {
                f12_screenshot_requested = true;
            } else if (sc == SDL_SCANCODE_UP || sc == SDL_SCANCODE_W) {
                menu_inputs.push_back(MenuInput::up);
            } else if (sc == SDL_SCANCODE_DOWN || sc == SDL_SCANCODE_S) {
                menu_inputs.push_back(MenuInput::down);
            } else if (sc == SDL_SCANCODE_LEFT || sc == SDL_SCANCODE_A) {
                menu_inputs.push_back(MenuInput::left);
            } else if (sc == SDL_SCANCODE_RIGHT || sc == SDL_SCANCODE_D) {
                menu_inputs.push_back(MenuInput::right);
            } else if ((sc == SDL_SCANCODE_RETURN || sc == SDL_SCANCODE_KP_ENTER ||
                        sc == SDL_SCANCODE_SPACE) && !k.repeat) {
                menu_inputs.push_back(MenuInput::confirm);
            } else if (sc == SDL_SCANCODE_ESCAPE && !k.repeat) {
                menu_inputs.push_back(MenuInput::cancel);
            } else if (sc == SDL_SCANCODE_BACKSPACE) {
                menu_inputs.push_back(MenuInput::backspace);
            } else if (sc == SDL_SCANCODE_PAGEUP) {
                menu_inputs.push_back(MenuInput::page_prev);
            } else if (sc == SDL_SCANCODE_PAGEDOWN) {
                menu_inputs.push_back(MenuInput::page_next);
            } else if (sc >= SDL_SCANCODE_1 && sc <= SDL_SCANCODE_0) {
                menu_digits.push_back(char('0' + (sc - SDL_SCANCODE_1 + 1) % 10));
            } else if (sc >= SDL_SCANCODE_KP_1 && sc <= SDL_SCANCODE_KP_0) {
                menu_digits.push_back(char('0' + (sc - SDL_SCANCODE_KP_1 + 1) % 10));
            }
            return;
        }
        if (free_cam_open) {
            const auto sc = k.scancode;
            if (sc == SDL_SCANCODE_W) fc_keys.w = k.down;
            else if (sc == SDL_SCANCODE_S) fc_keys.s = k.down;
            else if (sc == SDL_SCANCODE_A) fc_keys.a = k.down;
            else if (sc == SDL_SCANCODE_D) fc_keys.d = k.down;
            else if (sc == SDL_SCANCODE_UP) fc_keys.up = k.down;
            else if (sc == SDL_SCANCODE_DOWN) fc_keys.down = k.down;
            else if (sc == SDL_SCANCODE_LEFT) fc_keys.left = k.down;
            else if (sc == SDL_SCANCODE_RIGHT) fc_keys.right = k.down;
            else if (sc == SDL_SCANCODE_E) fc_keys.e = k.down;
            else if (sc == SDL_SCANCODE_SPACE) fc_keys.space = k.down;
            else if (sc == SDL_SCANCODE_Q) fc_keys.q = k.down;
            else if (sc == SDL_SCANCODE_C) fc_keys.c = k.down;
            else if (sc == SDL_SCANCODE_LSHIFT) fc_keys.lshift = k.down;
            else if (sc == SDL_SCANCODE_RSHIFT) fc_keys.rshift = k.down;
            else if (sc == SDL_SCANCODE_LCTRL) fc_keys.lctrl = k.down;
            else if (sc == SDL_SCANCODE_RCTRL) fc_keys.rctrl = k.down;
            else if (sc == SDL_SCANCODE_R && k.down && !k.repeat) {
                free_cam_reset_requested = true;
            }
            if ((sc == SDL_SCANCODE_F1 || sc == SDL_SCANCODE_F2 || sc == SDL_SCANCODE_F3 ||
                 sc == SDL_SCANCODE_F10 || sc == SDL_SCANCODE_F11 || sc == SDL_SCANCODE_F12) &&
                !k.repeat) {
                set_key(sdl_to_pc_scan(sc), k.down);
            }
            return;
        }
        if (!k.repeat) {
            if (k.down) core_key_or_pad_activity = true;
            set_key(sdl_to_pc_scan(k.scancode), k.down);
        }
    }

    void handle_pad_button(const SDL_GamepadButtonEvent& b) {
        if (!active || b.button >= SDL_GAMEPAD_BUTTON_COUNT) return;
        const auto btn = b.button;
        // Button-up belongs to the mapping saved at button-down, even in Settings.
        if (settings_open && b.down) {
            if (btn == SDL_GAMEPAD_BUTTON_DPAD_UP) menu_inputs.push_back(MenuInput::up);
            else if (btn == SDL_GAMEPAD_BUTTON_DPAD_DOWN) menu_inputs.push_back(MenuInput::down);
            else if (btn == SDL_GAMEPAD_BUTTON_DPAD_LEFT) menu_inputs.push_back(MenuInput::left);
            else if (btn == SDL_GAMEPAD_BUTTON_DPAD_RIGHT) menu_inputs.push_back(MenuInput::right);
            else if (btn == SDL_GAMEPAD_BUTTON_SOUTH || btn == SDL_GAMEPAD_BUTTON_START)
                menu_inputs.push_back(MenuInput::confirm);
            else if (btn == SDL_GAMEPAD_BUTTON_EAST) menu_inputs.push_back(MenuInput::cancel);
            else if (btn == SDL_GAMEPAD_BUTTON_LEFT_SHOULDER)
                menu_inputs.push_back(MenuInput::page_prev);
            else if (btn == SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER)
                menu_inputs.push_back(MenuInput::page_next);
            else if (btn == SDL_GAMEPAD_BUTTON_BACK) gamepad_toggle_requested = true;
            return;
        }
        if (b.down && btn == SDL_GAMEPAD_BUTTON_RIGHT_STICK) {
            gamepad_graphics_toggle_requested = true;
            return;
        }
        if (b.down && btn == SDL_GAMEPAD_BUTTON_BACK && back_toggles_settings) {
            gamepad_toggle_requested = true;
            return;
        }
        if (b.down) core_key_or_pad_activity = true;
        for (auto& d : devices_) {
            if (d.id != b.which || !d.pad) continue;
            if (b.down) {
                u8 mapped = 0;
                if (btn == SDL_GAMEPAD_BUTTON_START) mapped = 1;
                else if (btn == SDL_GAMEPAD_BUTTON_BACK) mapped = 15;
                else if (btn == SDL_GAMEPAD_BUTTON_SOUTH) {
                    if (ui_hints.confirm_prompt) mapped = ui_hints.confirm_yes_scan;
                    else if (ui_hints.results_advance) mapped = 28;
                } else if (btn == SDL_GAMEPAD_BUTTON_EAST) {
                    if (ui_hints.confirm_prompt) mapped = 49;
                }
                d.button_scans[btn] = mapped;
            } else {
                d.button_scans[btn] = 0;
            }
            recompute_pad_keys();
            break;
        }
    }

    void handle_pad_axis(const SDL_GamepadAxisEvent& a) {
        if (a.axis == SDL_GAMEPAD_AXIS_LEFTY) {
            const int dir = a.value < -16000 ? -1 : (a.value > 16000 ? 1 : 0);
            if (dir != 0 && dir != stick_dir_[1]) {
                menu_inputs.push_back(dir < 0 ? MenuInput::up : MenuInput::down);
            }
            stick_dir_[1] = dir;
        } else if (a.axis == SDL_GAMEPAD_AXIS_LEFTX) {
            const int dir = a.value < -16000 ? -1 : (a.value > 16000 ? 1 : 0);
            if (dir != 0 && dir != stick_dir_[0]) {
                menu_inputs.push_back(dir < 0 ? MenuInput::left : MenuInput::right);
            }
            stick_dir_[0] = dir;
        }
    }
};

} // namespace rd::enhanced
