#include <rd/enhanced/enhanced_runner.hpp>

#include "headless_backend.hpp"
#include "profile.hpp"
#include "tcp_transport.hpp"

#include <rd/core/engine.hpp>
#include <rd/enhanced/debug_overlay.hpp>
#include <rd/enhanced/enhanced_clock.hpp>
#include <rd/enhanced/enhanced_config.hpp>
#include <rd/enhanced/enhanced_in_game_menu.hpp>
#include <rd/enhanced/enhanced_proxies.hpp>
#include <rd/enhanced/enhanced_save.hpp>
#include <rd/enhanced/free_camera.hpp>
#include <rd/enhanced/gl_api.hpp>
#include <rd/enhanced/gl_race_renderer.hpp>
#include <rd/enhanced/gl_ui_renderer.hpp>
#include <rd/enhanced/hd_in_game_menu_renderer.hpp>
#include <rd/enhanced/interpolation.hpp>
#include <rd/enhanced/network_dialog.hpp>
#include <rd/enhanced/settings_menu.hpp>
#include <rd/ui/gl_horizontal_wipe.hpp>
#include <rd/ui/menu_assets.hpp>
#include <rd/ui/menu_sfx_player.hpp>
#include <rd/ui/ui_host.hpp>

#include <SDL3/SDL.h>

#include <algorithm>
#include <array>
#include <cerrno>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <deque>
#include <fstream>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>

namespace rd::enhanced {
namespace {

u8 sdl_to_pc_scan(SDL_Scancode key) noexcept {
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

void capture_tga(const std::filesystem::path& root, unsigned& sequence,
                 std::span<const rd::u8> bytes) {
    std::filesystem::create_directories(root);
    for (;;) {
        const auto path = root / ("IGN" + std::to_string(sequence++) + ".TGA");
        auto* file = std::fopen(path.c_str(), "wbx");
        if (!file && errno == EEXIST) continue;
        if (!file) throw std::runtime_error("Cannot create " + path.string());
        const auto written = std::fwrite(bytes.data(), 1, bytes.size(), file);
        if (std::fclose(file) || written != bytes.size()) {
            std::remove(path.c_str());
            throw std::runtime_error("Cannot write " + path.string());
        }
        return;
    }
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
                fullscreen_chord_ = {};
                stick_dir_ = {};
                fc_keys = {};
                mouse_rel_x = 0.0f;
                mouse_rel_y = 0.0f;
                mouse_wheel_y = 0.0f;
                if (free_cam_open && window) {
                    SDL_SetWindowRelativeMouseMode(window, false);
                }
                for (auto& d : devices_) d.button_scans = {};
                recompute_pad_keys();
                for (unsigned i = 1; i < keys_.size(); ++i) set_key(u8(i), false);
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
        for (auto& d : devices_) d.button_scans = {};
        recompute_pad_keys();
        for (unsigned i = 1; i < keys_.size(); ++i) set_key(u8(i), false);
        events_.clear();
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
        if (settings_open) {
            if (!b.down) return;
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

class EnhancedSdlAudio final : public hal::IAudioOutput {
  public:
    ~EnhancedSdlAudio() override {
        if (stream_) SDL_DestroyAudioStream(stream_);
    }

    bool open() {
        if (!SDL_WasInit(SDL_INIT_AUDIO) && !SDL_InitSubSystem(SDL_INIT_AUDIO)) return false;
        const SDL_AudioSpec spec{SDL_AUDIO_S16, 2, int(sample_rate())};
        stream_ = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, nullptr, nullptr);
        if (stream_ && !SDL_ResumeAudioStreamDevice(stream_)) {
            SDL_DestroyAudioStream(stream_);
            stream_ = nullptr;
        }
        return stream_ != nullptr;
    }

    bool available() const noexcept { return stream_ != nullptr; }
    u32 sample_rate() const noexcept override { return 44100; }

    void submit_pcm_s16(std::span<const i16> pcm) override {
        if (stream_) SDL_PutAudioStreamData(stream_, pcm.data(), int(pcm.size_bytes()));
    }

    void discard_queued_audio() override {
        if (stream_) SDL_ClearAudioStream(stream_);
    }

    void fill_audio(Engine& engine) override {
        if (!stream_) return;
        const int queued = SDL_GetAudioStreamQueued(stream_);
        if (queued < 0) return;
        std::array<i16, 4096> samples{};
        const int missing = int(samples.size()) - queued / int(sizeof(i16));
        if (missing < 2) return;
        auto pcm = std::span(samples).first(missing & ~1);
        engine.mix_audio(pcm);
        submit_pcm_s16(pcm);
    }

  private:
    SDL_AudioStream* stream_ = nullptr;
};

u64 target_frame_ns(SDL_Window* window, const EnhancedConfig& cfg) noexcept {
    auto hz_to_ns = [](double hz) -> u64 {
        if (hz <= 1.0) return 0;
        return static_cast<u64>(1'000'000'000.0 / hz);
    };
    switch (cfg.fps_limit) {
    case FpsLimit::fps_36: return hz_to_ns(36.0);
    case FpsLimit::fps_60: return hz_to_ns(60.0);
    case FpsLimit::fps_90: return hz_to_ns(90.0);
    case FpsLimit::fps_120: return hz_to_ns(120.0);
    case FpsLimit::fps_144: return hz_to_ns(144.0);
    case FpsLimit::fps_165: return hz_to_ns(165.0);
    case FpsLimit::fps_240: return hz_to_ns(240.0);
    case FpsLimit::match_display: {
        if (window) {
            const SDL_DisplayID did = SDL_GetDisplayForWindow(window);
            if (const SDL_DisplayMode* mode = SDL_GetCurrentDisplayMode(did)) {
                if (mode->refresh_rate > 1.0f) return hz_to_ns(mode->refresh_rate);
            }
        }
        return hz_to_ns(60.0);
    }
    case FpsLimit::unlimited:
        return 0;
    }
    return hz_to_ns(60.0);
}

void apply_display_mode(SDL_Window* window, DisplayMode mode) {
    if (!window) return;
    if (mode == DisplayMode::windowed) {
        SDL_SetWindowFullscreen(window, false);
    } else if (mode == DisplayMode::borderless) {
        SDL_SetWindowFullscreenMode(window, nullptr);
        SDL_SetWindowFullscreen(window, true);
    } else {
        const SDL_DisplayID did = SDL_GetDisplayForWindow(window);
        const SDL_DisplayMode* desktop = SDL_GetDesktopDisplayMode(did);
        SDL_SetWindowFullscreenMode(window, desktop);
        SDL_SetWindowFullscreen(window, true);
    }
}

void apply_vsync(VsyncMode mode) {
    if (mode == VsyncMode::off) {
        SDL_GL_SetSwapInterval(0);
    } else if (mode == VsyncMode::adaptive) {
        if (!SDL_GL_SetSwapInterval(-1)) {
            SDL_GL_SetSwapInterval(1);
        }
    } else {
        SDL_GL_SetSwapInterval(1);
    }
}

std::string build_flavor_string() {
    std::string out;
#if defined(__SANITIZE_ADDRESS__)
    out = "Sanitizer(ASan/UBSan)";
#elif defined(__has_feature)
#if __has_feature(address_sanitizer)
    out = "Sanitizer(ASan/UBSan)";
#elif defined(__OPTIMIZE__)
    out = "Release(-O2)";
#else
    out = "Debug(-O0)";
#endif
#elif defined(__OPTIMIZE__)
    out = "Release(-O2)";
#else
    out = "Debug(-O0)";
#endif

#if defined(__clang__)
    out += " | Clang " + std::to_string(__clang_major__) + "." + std::to_string(__clang_minor__);
#elif defined(__GNUC__)
    out += " | GCC " + std::to_string(__GNUC__) + "." + std::to_string(__GNUC_MINOR__);
#endif

#if defined(RD_USE_SOFT_EXT80)
    out += " | SoftExt80";
#else
    out += " | x87";
#endif
    return out;
}

const char* fps_limit_short(FpsLimit f) noexcept {
    switch (f) {
    case FpsLimit::fps_36: return "36";
    case FpsLimit::fps_60: return "60";
    case FpsLimit::fps_90: return "90";
    case FpsLimit::fps_120: return "120";
    case FpsLimit::fps_144: return "144";
    case FpsLimit::fps_165: return "165";
    case FpsLimit::fps_240: return "240";
    case FpsLimit::match_display: return "Match";
    case FpsLimit::unlimited: return "Unlim";
    }
    return "Match";
}

const char* vsync_short(VsyncMode v) noexcept {
    switch (v) {
    case VsyncMode::off: return "Off";
    case VsyncMode::on: return "On";
    case VsyncMode::adaptive: return "Adap";
    }
    return "On";
}

const char* display_mode_short(DisplayMode m) noexcept {
    switch (m) {
    case DisplayMode::windowed: return "Win";
    case DisplayMode::borderless: return "Bdlss";
    case DisplayMode::fullscreen: return "Full";
    }
    return "Win";
}

} // namespace

int run_enhanced_edition(const EnhancedRunOptions& opts) {
    const char* video_driver = SDL_GetCurrentVideoDriver();
    const bool is_dummy = video_driver && std::strcmp(video_driver, "dummy") == 0;

    SDL_Window* window = nullptr;
    SDL_GLContext gl_ctx = nullptr;
    GlApi gl_api{};
    GlUiRenderer ui_renderer;
    GlRaceRenderer race_renderer;
    HdInGameMenuRenderer hd_menu_renderer;
    rd::ui::GlHorizontalWipe menu_wipe;
    struct WipeTargets {
        const GlApi* gl = nullptr;
        GLuint fbo[2]{0, 0};
        GLuint tex[2]{0, 0};
        int w = 0;
        int h = 0;
        bool ensure(const GlApi& api, int req_w, int req_h) {
            if (req_w <= 0 || req_h <= 0) return false;
            gl = &api;
            if (fbo[0] && fbo[1] && w == req_w && h == req_h) return true;
            if (!fbo[0]) api.GenFramebuffers(2, fbo);
            if (!tex[0]) api.GenTextures(2, tex);
            api.ActiveTexture(GL_TEXTURE0);
            for (int i = 0; i < 2; ++i) {
                api.BindTexture(GL_TEXTURE_2D, tex[i]);
                api.TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, req_w, req_h, 0, GL_RGBA,
                               GL_UNSIGNED_BYTE, nullptr);
                api.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
                api.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
                api.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
                api.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
                api.BindFramebuffer(GL_FRAMEBUFFER, fbo[i]);
                api.FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D,
                                         tex[i], 0);
                if (api.CheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
                    api.BindFramebuffer(GL_FRAMEBUFFER, 0);
                    api.BindTexture(GL_TEXTURE_2D, 0);
                    return false;
                }
            }
            api.BindFramebuffer(GL_FRAMEBUFFER, 0);
            api.BindTexture(GL_TEXTURE_2D, 0);
            w = req_w;
            h = req_h;
            return true;
        }
        void shutdown() {
            if (gl) {
                if (fbo[0] || fbo[1]) gl->DeleteFramebuffers(2, fbo);
                if (tex[0] || tex[1]) gl->DeleteTextures(2, tex);
                gl = nullptr;
            }
            fbo[0] = fbo[1] = tex[0] = tex[1] = 0;
            w = h = 0;
        }
    } wipe_targets;
    bool gl_active = false;
    bool owns_window = false;

    if (opts.ui_host && opts.ui_host->is_open()) {
        window = opts.ui_host->window();
        gl_ctx = opts.ui_host->gl_context();
        gl_api = opts.ui_host->gl();
        SDL_GL_MakeCurrent(window, gl_ctx);
        opts.ui_host->set_title("Racing Dynamite");
        std::string gl_err;
        if (!ui_renderer.init(gl_api, &gl_err) || !race_renderer.init(gl_api, &gl_err) ||
            !hd_menu_renderer.init(gl_api, &gl_err) || !menu_wipe.init(gl_api, &gl_err)) {
            if (!opts.tick_limit) throw std::runtime_error(gl_err);
            menu_wipe.shutdown();
            hd_menu_renderer.shutdown();
            race_renderer.shutdown();
            ui_renderer.shutdown();
            window = nullptr;
            gl_ctx = nullptr;
        } else {
            gl_active = true;
            owns_window = false;
        }
    } else if (!is_dummy) {
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
        SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
        window = SDL_CreateWindow("Racing Dynamite", 960, 720,
                                  SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
        if (!window) {
            if (!opts.tick_limit) throw std::runtime_error(SDL_GetError());
        } else {
            gl_ctx = SDL_GL_CreateContext(window);
            if (!gl_ctx) {
                if (!opts.tick_limit) throw std::runtime_error(SDL_GetError());
                SDL_DestroyWindow(window);
                window = nullptr;
            } else {
                std::string gl_err;
                if (!load_gl_api(gl_api, &gl_err) || !ui_renderer.init(gl_api, &gl_err) ||
                    !race_renderer.init(gl_api, &gl_err) ||
                    !hd_menu_renderer.init(gl_api, &gl_err) ||
                    !menu_wipe.init(gl_api, &gl_err)) {
                    if (!opts.tick_limit) throw std::runtime_error(gl_err);
                    menu_wipe.shutdown();
                    hd_menu_renderer.shutdown();
                    race_renderer.shutdown();
                    ui_renderer.shutdown();
                    SDL_GL_DestroyContext(gl_ctx);
                    gl_ctx = nullptr;
                    SDL_DestroyWindow(window);
                    window = nullptr;
                } else {
                    gl_active = true;
                    owns_window = true;
                }
            }
        }
    }

    struct Cleanup {
        WipeTargets& wipe_targets;
        rd::ui::GlHorizontalWipe& menu_wipe;
        HdInGameMenuRenderer& hd_menu;
        GlRaceRenderer& race;
        GlUiRenderer& ui;
        SDL_GLContext& gl_ctx;
        SDL_Window*& window;
        bool& owns_window;
        ~Cleanup() {
            wipe_targets.shutdown();
            menu_wipe.shutdown();
            hd_menu.shutdown();
            race.shutdown();
            ui.shutdown();
            if (owns_window) {
                if (gl_ctx) {
                    SDL_GL_DestroyContext(gl_ctx);
                    gl_ctx = nullptr;
                }
                if (window) {
                    SDL_DestroyWindow(window);
                    window = nullptr;
                }
            }
        }
    } cleanup{wipe_targets, menu_wipe, hd_menu_renderer, race_renderer, ui_renderer,
              gl_ctx, window, owns_window};

    EnhancedSdlInput sdl_input;
    sdl_input.window = window;
    sdl_input.open_initial_devices();

    EnhancedSdlAudio sdl_audio;
    const bool audio_ok = sdl_audio.open();
    if (!audio_ok) {
        std::cerr << "Audio output unavailable. Continuing without sound.\n";
    }

    EnhancedClock clock;
    EnhancedVideoProxy video_proxy;
    video_proxy.set_suppress_race_present(gl_active);
    EnhancedInputProxy input_proxy(sdl_input);

    rd::headless::PosixCaseInsensitiveVfs files(opts.assets_dir / "data");
    rd::ui::MenuAssetBundle local_menu_assets;
    if (gl_active) {
        if (opts.ui_host && opts.ui_host->is_open()) {
            if (!opts.ui_host->assets().loaded()) {
                opts.ui_host->load_menu_assets(files);
            }
            if (opts.ui_host->assets().loaded()) {
                ui_renderer.set_menu_assets(&opts.ui_host->assets());
            }
        } else if (local_menu_assets.load(files)) {
            ui_renderer.set_menu_assets(&local_menu_assets);
        }
        hd_menu_renderer.load_assets(files);
    }
    std::error_code fs_ec;
    rd::headless::TocCdAudio cd = [&] {
        if (!opts.music_dir.empty()) return rd::headless::TocCdAudio::from_music_dir(opts.music_dir);
        if (!opts.toc_override.empty() && std::filesystem::is_regular_file(opts.toc_override, fs_ec))
            return rd::headless::TocCdAudio(opts.toc_override);
        fs_ec.clear();
        if (!opts.music_override.empty() && std::filesystem::is_directory(opts.music_override, fs_ec))
            return rd::headless::TocCdAudio::from_music_dir(opts.music_override);
        return rd::headless::TocCdAudio(opts.assets_dir / "toc.json");
    }();

    std::filesystem::path profile_path = opts.profile_path;
    if (profile_path.empty() && !opts.tick_limit && opts.ghost_path.empty() && opts.default_profile_fn) {
        profile_path = opts.default_profile_fn();
    }

    rd::EngineContext ctx;
    ctx.services.clock = &clock;
    ctx.services.video = &video_proxy;
    if (audio_ok) ctx.services.audio = &sdl_audio;
    else ctx.services.audio_device_failed = true;
    ctx.services.input = &input_proxy;
    ctx.services.vfs = &files;
    ctx.services.cd_audio = &cd;
    ctx.services.automatic_music = audio_ok;
    ctx.services.network = opts.net;

    rd::ui::MenuSfxPlayer menu_sfx;
    if (audio_ok) (void)menu_sfx.load(files);

    // Wire Enhanced Clay Network Game Dialog when running interactively with OpenGL.
    const EnhancedConfig* active_cfg_ptr = nullptr;
    bool classic_graphics = false;
    bool installed_net_prompt = false;
    bool net_default_join = false;
    struct NetPromptGuard {
        rd::headless::TcpTransport* net = nullptr;
        bool& installed;
        ~NetPromptGuard() {
            if (installed && net) net->prompt = nullptr;
        }
    } net_prompt_guard{opts.net, installed_net_prompt};

    if (opts.net && !opts.net->prompt && gl_active && window) {
        installed_net_prompt = true;
        opts.net->prompt = [&](std::string& endpoint, bool retry) -> hal::INetworkTransport::Setup {
            using Setup = hal::INetworkTransport::Setup;
            clock.set_frozen(true);
            sdl_audio.discard_queued_audio();
            sdl_input.release_all_keys();
            (void)input_proxy.consume_graphics_toggle();
            (void)input_proxy.consume_settings_toggle();
            (void)input_proxy.consume_perf_toggle();
            (void)input_proxy.consume_free_cam_toggle();
            (void)input_proxy.consume_debug_toggle();
            (void)input_proxy.consume_screenshot_request();

            NetworkDialogState dlg;
            dlg.open(endpoint, retry, net_default_join);
            if (retry && ctx.game.in_race == 0) {
                menu_sfx.play(rd::ui::MenuSoundEvent::error);
            }
            SDL_StartTextInput(window);

            f64 net_time_s = 0.0;
            auto net_sfx = [&](rd::ui::MenuSoundEvent ev) {
                if (ctx.game.in_race == 0) menu_sfx.play(ev);
            };
            Setup result = Setup::cancelled;
            bool modal_open = true;
            while (modal_open) {
                net_time_s += 0.016;
                int fb_w = 0, fb_h = 0, ww = 1, wh = 1;
                SDL_GetWindowSize(window, &ww, &wh);
                SDL_GetWindowSizeInPixels(window, &fb_w, &fb_h);
                const float sx = ww > 0 ? static_cast<float>(fb_w) / static_cast<float>(ww) : 1.0f;
                const float sy = wh > 0 ? static_cast<float>(fb_h) / static_cast<float>(wh) : 1.0f;

                SDL_Event e;
                while (SDL_PollEvent(&e)) {
                    if (e.type == SDL_EVENT_QUIT || e.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED) {
                        sdl_input.quit = true;
                        result = Setup::cancelled;
                        modal_open = false;
                        break;
                    }
                    if (e.type == SDL_EVENT_TEXT_INPUT && e.text.text) {
                        for (const char* p = e.text.text; *p; ++p) dlg.handle_char(*p);
                    } else if (e.type == SDL_EVENT_KEY_DOWN) {
                        const auto sc = e.key.scancode;
                        if (sc == SDL_SCANCODE_F4 && (e.key.mod & SDL_KMOD_ALT)) {
                            sdl_input.quit = true;
                            result = Setup::cancelled;
                            modal_open = false;
                            break;
                        }
                        NetworkDialogOutcome out = NetworkDialogOutcome::pending;
                        if (sc == SDL_SCANCODE_ESCAPE) {
                            net_sfx(rd::ui::MenuSoundEvent::confirm);
                            out = dlg.handle_input(NetworkDialogInput::cancel);
                        } else if (sc == SDL_SCANCODE_RETURN || sc == SDL_SCANCODE_KP_ENTER) {
                            net_sfx(rd::ui::MenuSoundEvent::confirm);
                            out = dlg.handle_input(NetworkDialogInput::confirm);
                        } else if (sc == SDL_SCANCODE_UP) {
                            net_sfx(rd::ui::MenuSoundEvent::move);
                            out = dlg.handle_input(NetworkDialogInput::up);
                        } else if (sc == SDL_SCANCODE_DOWN) {
                            net_sfx(rd::ui::MenuSoundEvent::move);
                            out = dlg.handle_input(NetworkDialogInput::down);
                        } else if (sc == SDL_SCANCODE_LEFT) {
                            net_sfx(rd::ui::MenuSoundEvent::move);
                            out = dlg.handle_input(NetworkDialogInput::left);
                        } else if (sc == SDL_SCANCODE_RIGHT) {
                            net_sfx(rd::ui::MenuSoundEvent::move);
                            out = dlg.handle_input(NetworkDialogInput::right);
                        } else if (sc == SDL_SCANCODE_TAB) {
                            net_sfx(rd::ui::MenuSoundEvent::move);
                            out = dlg.handle_input((e.key.mod & SDL_KMOD_SHIFT)
                                                       ? NetworkDialogInput::tab_prev
                                                       : NetworkDialogInput::tab_next);
                        } else if (sc == SDL_SCANCODE_BACKSPACE) {
                            out = dlg.handle_input(NetworkDialogInput::backspace);
                        }
                        if (out != NetworkDialogOutcome::pending) {
                            if (out == NetworkDialogOutcome::host) {
                                endpoint = dlg.endpoint();
                                net_default_join = false;
                                result = Setup::host;
                            } else if (out == NetworkDialogOutcome::join) {
                                endpoint = dlg.endpoint();
                                net_default_join = true;
                                result = Setup::join;
                            } else {
                                result = Setup::cancelled;
                            }
                            modal_open = false;
                            break;
                        }
                    } else if (e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
                        const auto btn = e.gbutton.button;
                        NetworkDialogOutcome out = NetworkDialogOutcome::pending;
                        if (btn == SDL_GAMEPAD_BUTTON_DPAD_UP) out = dlg.handle_input(NetworkDialogInput::up);
                        else if (btn == SDL_GAMEPAD_BUTTON_DPAD_DOWN) out = dlg.handle_input(NetworkDialogInput::down);
                        else if (btn == SDL_GAMEPAD_BUTTON_DPAD_LEFT) out = dlg.handle_input(NetworkDialogInput::left);
                        else if (btn == SDL_GAMEPAD_BUTTON_DPAD_RIGHT) out = dlg.handle_input(NetworkDialogInput::right);
                        else if (btn == SDL_GAMEPAD_BUTTON_SOUTH || btn == SDL_GAMEPAD_BUTTON_START)
                            out = dlg.handle_input(NetworkDialogInput::confirm);
                        else if (btn == SDL_GAMEPAD_BUTTON_EAST)
                            out = dlg.handle_input(NetworkDialogInput::cancel);
                        if (out != NetworkDialogOutcome::pending) {
                            if (out == NetworkDialogOutcome::host) {
                                endpoint = dlg.endpoint();
                                net_default_join = false;
                                result = Setup::host;
                            } else if (out == NetworkDialogOutcome::join) {
                                endpoint = dlg.endpoint();
                                net_default_join = true;
                                result = Setup::join;
                            } else {
                                result = Setup::cancelled;
                            }
                            modal_open = false;
                            break;
                        }
                    } else if (e.type == SDL_EVENT_MOUSE_MOTION) {
                        const int hit = ui_renderer.hit_test_network_row(
                            fb_w, fb_h, e.motion.x * sx, e.motion.y * sy, dlg);
                        if (hit >= 0) dlg.select_row(hit);
                    } else if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN &&
                               e.button.button == SDL_BUTTON_LEFT) {
                        const auto hit = ui_renderer.hit_test_network(
                            fb_w, fb_h, e.button.x * sx, e.button.y * sy, dlg);
                        if (hit.item_index >= 0) {
                            dlg.select_row(hit.item_index);
                            if (hit.item_index == static_cast<int>(NetworkDialogRow::role)) {
                                net_sfx(rd::ui::MenuSoundEvent::move);
                                (void)dlg.handle_input(
                                    hit.zone == rd::ui::MenuHitZone::value_left
                                        ? NetworkDialogInput::left
                                        : (hit.zone == rd::ui::MenuHitZone::value_right
                                               ? NetworkDialogInput::right
                                               : NetworkDialogInput::confirm));
                            } else if (hit.item_index ==
                                           static_cast<int>(NetworkDialogRow::connect) ||
                                       hit.item_index ==
                                           static_cast<int>(NetworkDialogRow::cancel)) {
                                net_sfx(rd::ui::MenuSoundEvent::confirm);
                                const auto out = dlg.handle_input(NetworkDialogInput::confirm);
                                if (out != NetworkDialogOutcome::pending) {
                                    if (out == NetworkDialogOutcome::host) {
                                        endpoint = dlg.endpoint();
                                        net_default_join = false;
                                        result = Setup::host;
                                    } else if (out == NetworkDialogOutcome::join) {
                                        endpoint = dlg.endpoint();
                                        net_default_join = true;
                                        result = Setup::join;
                                    } else {
                                        result = Setup::cancelled;
                                    }
                                    modal_open = false;
                                    break;
                                }
                            }
                        }
                    }
                }

                if (!modal_open) break;
                bool drew_net_screen = false;
                if (active_cfg_ptr && !classic_graphics && hd_menu_renderer.assets_loaded()) {
                    hd_menu_renderer.backdrop().advance(0.016);
                    const auto b_aspect =
                        (active_cfg_ptr->menu_backdrop_aspect == MenuBackdropAspect::aspect_4_3)
                            ? rd::ui::BackdropAspect::aspect_4_3
                            : rd::ui::BackdropAspect::cover;
                    drew_net_screen = ui_renderer.draw_network_screen(
                        hd_menu_renderer.pipeline(), hd_menu_renderer.backdrop(),
                        hd_menu_renderer.band_compositor(), fb_w, fb_h, dlg, b_aspect, 0.0f,
                        net_time_s);
                }
                if (!drew_net_screen) {
                    ui_renderer.draw_frame_4_3(
                        fb_w, fb_h, video_proxy.last_frame(),
                        active_cfg_ptr ? active_cfg_ptr->menu_filter : MenuFilter::nearest);
                    ui_renderer.draw_network_dialog(fb_w, fb_h, dlg, net_time_s);
                }
                SDL_GL_SwapWindow(window);
                SDL_Delay(16);
            }

            SDL_StopTextInput(window);
            sdl_input.release_all_keys();
            (void)input_proxy.consume_graphics_toggle();
            (void)input_proxy.consume_settings_toggle();
            (void)input_proxy.consume_perf_toggle();
            (void)input_proxy.consume_free_cam_toggle();
            (void)input_proxy.consume_debug_toggle();
            (void)input_proxy.consume_screenshot_request();
            clock.set_frozen(!sdl_input.active);
            return result;
        };
    }

    rd::Engine engine(ctx);
    if (!engine.init()) throw std::runtime_error("Engine initialization failed");

    engine.on_screenshot = [profile_path, default_fn = opts.default_profile_fn,
                              sequence = 0u](std::span<const rd::u8> bytes) mutable {
        try {
            const auto target = !profile_path.empty() ? profile_path
                                                      : (default_fn ? default_fn() : std::filesystem::path("."));
            capture_tga(target, sequence, bytes);
        } catch (const std::exception& error) {
            std::cerr << "Screenshot failed: " << error.what() << '\n';
        }
    };

    rd::headless::PosixCaseInsensitiveVfs texture_cache(profile_path);
    if (!profile_path.empty()) ctx.services.texture_cache = &texture_cache;

    const bool fresh_profile =
        profile_path.empty() || !std::filesystem::exists(profile_path / "IGN_WIN.BTZ");
    rd::sdl::Profile profile(profile_path);
    profile.load(engine);

    EnhancedProfileExtension enh_profile(profile_path);
    std::string enh_err;
    if (!enh_profile.load(&enh_err)) {
        throw std::runtime_error("Enhanced profile load failed: " + enh_err);
    }
    enh_profile.ensure_ghosts_dir();
    active_cfg_ptr = &enh_profile.config();

    sdl_input.pump();
    if (fresh_profile) {
        for (rd::u32 slot = 0; slot < 2; ++slot) {
            if (sdl_input.has_gamepad(slot) && ctx.menu.values[12 + slot][2] == 0) {
                ctx.menu.values[12 + slot][2] = 1;
            }
        }
    }

    engine.on_menu_settings_applied = [&] { profile.store(engine); };
    engine.on_best_trial = [&](const auto& best) { profile.save_trial(best); };
    ctx.intro.requested = opts.intro && opts.ghost_path.empty();

    auto classic_resolution_dims = [](ClassicResolution res) noexcept -> std::pair<i32, i32> {
        switch (res) {
        case ClassicResolution::res_640x480: return {640, 480};
        case ClassicResolution::res_800x600: return {800, 600};
        case ClassicResolution::res_320x200:
        default: return {320, 200};
        }
    };
    DisplayMode active_display = enh_profile.config().display_mode;
    VsyncMode active_vsync = enh_profile.config().vsync;
    bool perf_overlay_open = opts.perf_overlay || enh_profile.config().perf_overlay;
    if (opts.perf_overlay) {
        enh_profile.config().perf_overlay = true;
    }
    bool debug_overlay_open = false;
    FreeCameraController free_cam{};
    EnhancedSettingsMenu settings_menu;
    EnhancedInGameMenu enhanced_in_game_menu;
    InterpolationState interp;
    bool settings_open = false;
    bool opened_from_page_10 = false;
    bool pending_exit_page_10 = false;
    int exit_page_10_guard = 0;
    i32 last_mouse_menu_page = -1;
    i32 last_mouse_hover_row = -1;
    i32 pending_mouse_target_row = -1;
    i32 pending_mouse_target_page = -1;
    u8 pending_mouse_action_scan = 0;
    i32 pending_mouse_steps = 0;
    std::string status_msg;
    u64 status_until_ns = 0;
    f64 settings_time_s = 0.0;
    u64 race_surface_generation = 1;
    i32 last_classic_w = 0;
    i32 last_classic_h = 0;
    std::string mode_toast_msg;
    bool mode_toast_classic = false;
    u64 mode_toast_until_ns = 0;
    constexpr u64 kModeToastDurationNs = 1'800'000'000ull;
    constexpr u64 kModeToastFadeNs = 500'000'000ull;

    constexpr f32 kMenuLoadWipeDuration = 0.95f;
    constexpr f32 kModeToggleWipeDuration = 0.72f;
    bool initial_main_menu_wipe_done = false;
    bool menu_wipe_active = false;
    bool menu_wipe_to_hd = true;
    bool menu_wipe_pixelated = false;
    f32 menu_wipe_t = 0.0f;
    f32 menu_wipe_duration = kMenuLoadWipeDuration;
    bool race_wipe_active = false;
    bool race_wipe_to_hd = true;
    bool race_wipe_pixelated = false;
    f32 race_wipe_t = 0.0f;

    auto clamp_core_race_display = [&]() {
        if (!gl_active || classic_graphics || race_wipe_active) return;
        if (ctx.game.race_load_stage == 2 || ctx.game.in_race != 0) {
            if (ctx.world.settings.screen_size != 0) {
                ctx.world.settings.screen_size = 0;
                if (ctx.game.in_race != 0) ctx.world.raster.display_dirty = true;
            }
        }
    };

    auto sync_core_classic_resolution = [&](ClassicResolution res, bool allow_paused_refresh) {
        if (!gl_active) return;
        if (ctx.game.race_load_stage == 2 || ctx.game.in_race != 0) {
            const i32 mode = to_core_resolution_mode(res);
            if (ctx.world.settings.resolution_mode != mode) {
                ctx.world.settings.resolution_mode = mode;
                ctx.world.scene.weather.restore_resolution_palette(
                    ctx.primary_surface.palette, ctx.world.settings.game_splitscreen);
                if (ctx.game.in_race != 0) ctx.world.raster.display_dirty = true;
            }
            if (allow_paused_refresh && ctx.game.in_race != 0 && ctx.world.raster.display_dirty &&
                ctx.platform.race_paused != 0 && ctx.world.settings.multiplayer_mode != 3 &&
                ctx.world.settings.multiplayer_mode != 4) {
                clock.set_frozen(true);
                if (engine.tick()) {
                    if (++race_surface_generation == 0) race_surface_generation = 1;
                }
                clock.set_frozen(settings_open || !sdl_input.active);
            }
        }
    };

    if (!opts.ghost_path.empty()) {
        std::ifstream file(opts.ghost_path, std::ios::binary);
        std::vector<rd::u8> bytes(rd::formats::kGstFileSize);
        if (!file.read(reinterpret_cast<char*>(bytes.data()), bytes.size()) ||
            file.peek() != std::char_traits<char>::eof() || !engine.start_trial(bytes)) {
            throw std::runtime_error("Cannot start ghost trial " + ctx.world.load_error);
        }
        sync_core_classic_resolution(enh_profile.config().classic_resolution, false);
        clamp_core_race_display();
    }

    std::unique_ptr<rd::headless::DebugSocketServer> debug;
    if (!opts.debug_socket.empty()) {
        debug = std::make_unique<rd::headless::DebugSocketServer>(opts.debug_socket);
        if (!debug->listen()) throw std::runtime_error("Cannot open debug socket");
    }

    auto is_gpu_race_active = [&]() {
        return gl_active && ctx.game.in_race != 0 && ctx.world.timing.active &&
               !ctx.world.racers.empty() && !ctx.world.cameras.empty();
    };

    auto apply_config = [&](const EnhancedConfig& cfg, bool save) {
        if (window && cfg.display_mode != active_display) {
            apply_display_mode(window, cfg.display_mode);
            active_display = cfg.display_mode;
        }
        if (gl_active && cfg.vsync != active_vsync) {
            apply_vsync(cfg.vsync);
            active_vsync = cfg.vsync;
        }
        perf_overlay_open = cfg.perf_overlay;
        enh_profile.config() = cfg;
        sync_core_classic_resolution(cfg.classic_resolution, true);
        if (save && !profile_path.empty()) {
            std::string err;
            if (!enh_profile.save_config(&err)) {
                std::cerr << "Failed saving enhanced.json: " << err << '\n';
            }
        }
    };
    if (window && active_display != DisplayMode::windowed) {
        apply_display_mode(window, active_display);
    }
    if (gl_active) {
        apply_vsync(active_vsync);
    }
    auto show_mode_toast = [&](u64 now_ns, bool include_res = true) {
        const std::string_view hint = sdl_input.any_gamepad() ? "(F1/R3)" : "(F1)";
        mode_toast_classic = classic_graphics;
        if (classic_graphics) {
            if (include_res) {
                i32 sw = ctx.primary_surface.width > 0 ? ctx.primary_surface.width : 320;
                i32 sh = ctx.primary_surface.height > 0 ? ctx.primary_surface.height : 200;
                if (ctx.world.raster.display_dirty) {
                    const auto [tw, th] = classic_resolution_dims(
                        classic_resolution_from_core_mode(ctx.world.settings.resolution_mode));
                    sw = tw;
                    sh = th;
                }
                mode_toast_msg = "ORIGINAL GRAPHICS (" + std::to_string(sw) + "X" +
                                 std::to_string(sh) + ") " + std::string(hint);
            } else {
                mode_toast_msg = "ORIGINAL GRAPHICS " + std::string(hint);
            }
        } else {
            mode_toast_msg = "ENHANCED GRAPHICS " + std::string(hint);
        }
        mode_toast_until_ns = now_ns + kModeToastDurationNs;
    };

    auto show_toast = [&](u64 now_ns, std::string msg, bool classic_accent = false) {
        mode_toast_msg = std::move(msg);
        mode_toast_classic = classic_accent;
        mode_toast_until_ns = now_ns + kModeToastDurationNs;
    };

    auto current_view0_camera = [&]() -> gfx::LisaCamera {
        gfx::LisaCamera cam = ctx.lisa.camera;
        if (!classic_graphics && interp.ready()) {
            cam = interp.interpolated_camera(0, 1.0);
        } else {
            ctx.world.set_race_view(cam, 0);
        }
        return cam;
    };

    auto set_free_cam = [&](bool open, u64 now_ns, bool notify = true) {
        free_cam.active = open;
        sdl_input.free_cam_open = open;
        input_proxy.set_free_cam_active(open);
        sdl_input.fc_keys = {};
        sdl_input.mouse_rel_x = 0.0f;
        sdl_input.mouse_rel_y = 0.0f;
        sdl_input.mouse_wheel_y = 0.0f;
        sdl_input.free_cam_reset_requested = false;
        if (open) {
            free_cam.sync_from_camera(current_view0_camera());
            if (window && sdl_input.active) {
                SDL_SetWindowRelativeMouseMode(window, true);
            }
            if (notify) {
                show_toast(now_ns,
                           "FREE CAM ON - WASD MOVE / EQ UP-DN / MOUSE / F10 EXIT",
                           false);
            }
        } else {
            if (window) {
                SDL_SetWindowRelativeMouseMode(window, false);
            }
            if (notify) {
                show_toast(now_ns, "FREE CAM OFF - CAMERA TO CAR", false);
            }
        }
    };

    auto set_settings_open = [&](bool open, bool from_page_10 = false, bool play_sfx = true) {
        if (open && free_cam.active) {
            set_free_cam(false, SDL_GetTicksNS(), false);
        }
        settings_open = open;
        sdl_input.settings_open = open;
        input_proxy.set_settings_open(open);
        clock.set_frozen(open || !sdl_input.active);
        sdl_input.menu_inputs.clear();
        sdl_input.menu_digits.clear();
        sdl_input.mouse_events.clear();
        sdl_input.f2_toggle_requested = false;
        sdl_input.gamepad_toggle_requested = false;
        if (open) {
            menu_wipe_active = false;
            opened_from_page_10 = from_page_10;
            settings_menu.open(enh_profile.config(), classic_graphics, debug_overlay_open);
            status_msg.clear();
            if (play_sfx && !from_page_10 && !ctx.game.in_race) {
                menu_sfx.play(rd::ui::MenuSoundEvent::confirm);
            }
        } else {
            if (play_sfx && !opened_from_page_10 && !ctx.game.in_race) {
                menu_sfx.play(rd::ui::MenuSoundEvent::confirm);
            }
            if (opened_from_page_10) {
                pending_exit_page_10 = true;
                exit_page_10_guard = 30;
            }
            opened_from_page_10 = false;
        }
    };

    unsigned ticks = 0;
    int intro_frames = 0;
    double peak_speed = 0.0;
    bool was_racing_timed = false;
    u64 last_ns = SDL_GetTicksNS();
    u64 menu_accum_ns = 0;
    constexpr u64 kMenuTickNs = 16'000'000ull;
    bool running = true;

    // Runtime & performance overlay state
    PerfOverlayData perf_data{};
    perf_data.build_info = build_flavor_string();
    perf_data.video_driver = video_driver ? std::string(video_driver) : "unknown";
    if (gl_active && gl_api.GetString) {
        if (const auto* s = reinterpret_cast<const char*>(gl_api.GetString(GL_RENDERER))) {
            perf_data.gl_renderer = s;
        }
        if (const auto* s = reinterpret_cast<const char*>(gl_api.GetString(GL_VERSION))) {
            perf_data.gl_version = s;
        }
    }
    bool perf_ema_init = false;
    u64 sim_hz_window_start_ns = last_ns;
    u32 sim_hz_window_ticks = 0;
    f64 prev_ui_ms = 0.0;
    f64 prev_swap_ms = 0.0;
    f64 prev_pace_ms = 0.0;

    while (running && (!opts.tick_limit || ticks < opts.tick_limit)) {
        const u64 frame_start_ns = SDL_GetTicksNS();
        const u64 dt_ns = frame_start_ns >= last_ns ? (frame_start_ns - last_ns) : 0;
        last_ns = frame_start_ns;

        {
            const auto& w = ctx.world;
            const bool in_race = ctx.game.in_race != 0;
            if (ctx.game.menu_state == 1 && !in_race && !ctx.game.race_load_stage) {
                last_classic_w = 0;
                last_classic_h = 0;
            }
            const bool gpu_race_active = is_gpu_race_active();
            const bool paused = ctx.platform.race_paused != 0;
            const auto page = w.results.page;
            const bool play_again = in_race && page != 0 && !paused && w.settings.game_mode != 0 &&
                                    w.settings.multiplayer_mode != 4;
            constexpr rd::u8 yes_scans[6] = {21, 36, 31, 31, 36, 24};
            UiHints hints;
            hints.confirm_prompt = in_race && (w.pause.prompt != 0 || play_again);
            hints.results_advance =
                in_race && !paused && !hints.confirm_prompt && page > 0 && page < 7 && w.settings.game_mode == 0;
            hints.confirm_yes_scan = yes_scans[std::min<rd::u32>(5u, w.settings.language_id)];
            sdl_input.ui_hints = hints;
            sdl_input.back_toggles_settings = !in_race || paused;
            sdl_input.in_game_menu_mouse_active =
                !settings_open && !free_cam.active && !in_race && gl_active && !classic_graphics &&
                EnhancedInGameMenu::supports_page(ctx) && hd_menu_renderer.assets_loaded();
            video_proxy.set_in_race(gpu_race_active);
            input_proxy.set_in_race(in_race);
            input_proxy.set_block_legacy_display_keys(!classic_graphics);
        }

        sdl_input.pump();
        if (sdl_input.quit) break;

        if (sdl_input.fullscreen_toggle_requested) {
            sdl_input.fullscreen_toggle_requested = false;
            auto cfg = enh_profile.config();
            cfg.display_mode = (cfg.display_mode == DisplayMode::windowed)
                                   ? DisplayMode::borderless
                                   : DisplayMode::windowed;
            apply_config(cfg, true);
        }

        if (!sdl_input.active && !opts.tick_limit) {
            clock.set_frozen(true);
            if (debug) debug->poll(ctx);
            SDL_WaitEventTimeout(nullptr, debug ? 16 : 100);
            last_ns = SDL_GetTicksNS();
            continue;
        }

        bool screenshot_requested = false;
        if (settings_open) {
            pending_mouse_target_row = -1;
            pending_mouse_action_scan = 0;
            last_mouse_hover_row = -1;
            bool close = sdl_input.f2_toggle_requested || sdl_input.gamepad_toggle_requested;
            sdl_input.f2_toggle_requested = false;
            if (sdl_input.f3_toggle_requested) {
                sdl_input.f3_toggle_requested = false;
                perf_overlay_open = !perf_overlay_open;
                enh_profile.config().perf_overlay = perf_overlay_open;
            }
            if (sdl_input.f11_toggle_requested) {
                sdl_input.f11_toggle_requested = false;
                debug_overlay_open = !debug_overlay_open;
            }
            if (sdl_input.f12_screenshot_requested) {
                sdl_input.f12_screenshot_requested = false;
                screenshot_requested = true;
            }
            sdl_input.f10_toggle_requested = false;
            sdl_input.gamepad_toggle_requested = false;
            sdl_input.gamepad_graphics_toggle_requested = false;
            (void)input_proxy.consume_graphics_toggle();
            (void)input_proxy.consume_perf_toggle();
            (void)input_proxy.consume_free_cam_toggle();
            (void)input_proxy.consume_debug_toggle();
            (void)input_proxy.consume_screenshot_request();

            settings_time_s += static_cast<f64>(dt_ns) * 1e-9;

            bool played_close_sfx = false;
            auto process_settings_result = [&](const MenuStepResult& res) {
                if (res.sound != rd::ui::MenuSoundEvent::none && !ctx.game.in_race &&
                    !(res.close_requested && opened_from_page_10)) {
                    menu_sfx.play(res.sound);
                    if (res.close_requested) played_close_sfx = true;
                }
                if (res.live_apply || res.save_requested) {
                    apply_config(settings_menu.working_config(), res.save_requested);
                }
                if (res.classic_graphics_changed) {
                    classic_graphics = settings_menu.classic_graphics();
                    input_proxy.set_block_legacy_display_keys(!classic_graphics);
                    show_mode_toast(frame_start_ns);
                }
                if (res.debug_overlay_changed) {
                    debug_overlay_open = settings_menu.debug_overlay();
                }
                if (!res.notice_text.empty()) {
                    status_msg = res.notice_text;
                    status_until_ns = frame_start_ns + 2'000'000'000ull;
                } else if (res.save_requested) {
                    status_msg = "SETTINGS SAVED";
                    status_until_ns = frame_start_ns + 2'000'000'000ull;
                }
                if (res.save_requested) {
                    settings_menu.mark_saved();
                }
                if (res.close_requested) {
                    close = true;
                }
            };

            if (!close && gl_active && window) {
                int fb_w = 0, fb_h = 0;
                SDL_GetWindowSizeInPixels(window, &fb_w, &fb_h);
                const bool paused_race_settings = is_gpu_race_active();
                for (const auto& me : sdl_input.mouse_events) {
                    const auto hit = ui_renderer.hit_test_settings(
                        fb_w, fb_h, me.x, me.y, settings_menu, paused_race_settings);
                    if (hit.item_index >= 0) {
                        settings_menu.select_row(hit.item_index);
                        if (me.clicked) {
                            process_settings_result(settings_menu.handle_mouse_click(hit));
                            if (close) break;
                        }
                    }
                }
            }
            sdl_input.mouse_events.clear();

            for (char digit : sdl_input.menu_digits) {
                if (close) break;
                process_settings_result(settings_menu.handle_digit(digit));
            }
            sdl_input.menu_digits.clear();

            for (MenuInput mi : sdl_input.menu_inputs) {
                if (close) break;
                process_settings_result(settings_menu.handle_input(mi));
            }
            sdl_input.menu_inputs.clear();
            if (close) set_settings_open(false, false, !played_close_sfx);
        } else {
            // Check F1 / R3 instant graphics toggle and F2 / Gamepad Back settings toggle
            input_proxy.poll();
            const bool gfx_toggle = input_proxy.consume_graphics_toggle() ||
                                    sdl_input.gamepad_graphics_toggle_requested;
            sdl_input.gamepad_graphics_toggle_requested = false;
            if (gfx_toggle) {
                if (is_gpu_race_active()) {
                    classic_graphics = !classic_graphics;
                    if (classic_graphics && free_cam.active) {
                        set_free_cam(false, frame_start_ns, false);
                    }
                    input_proxy.set_block_legacy_display_keys(!classic_graphics);
                    if (opts.tick_limit == 0) {
                        race_wipe_active = true;
                        race_wipe_to_hd = !classic_graphics;
                        race_wipe_pixelated = classic_graphics;
                        race_wipe_t = 0.0f;
                    }
                    if (!classic_graphics) {
                        enh_profile.config().classic_resolution =
                            classic_resolution_from_core_mode(ctx.world.settings.resolution_mode);
                        clamp_core_race_display();
                        last_classic_w = 0;
                        last_classic_h = 0;
                    } else {
                        sync_core_classic_resolution(enh_profile.config().classic_resolution, true);
                        if (ctx.world.raster.display_dirty) {
                            const auto [tw, th] = classic_resolution_dims(
                                classic_resolution_from_core_mode(ctx.world.settings.resolution_mode));
                            last_classic_w = tw;
                            last_classic_h = th;
                        } else {
                            last_classic_w = ctx.primary_surface.width;
                            last_classic_h = ctx.primary_surface.height;
                        }
                    }
                    show_mode_toast(frame_start_ns, true);
                } else if (gl_active && HdInGameMenuRenderer::can_toggle_graphics(ctx)) {
                    classic_graphics = !classic_graphics;
                    if (opts.tick_limit == 0 && !video_proxy.last_frame().pixels.empty()) {
                        menu_wipe_active = true;
                        menu_wipe_to_hd = !classic_graphics;
                        menu_wipe_pixelated = classic_graphics;
                        menu_wipe_t = 0.0f;
                        menu_wipe_duration = kModeToggleWipeDuration;
                    }
                    show_mode_toast(frame_start_ns, false);
                }
            }
            const bool toggle = input_proxy.consume_settings_toggle() || sdl_input.gamepad_toggle_requested;
            sdl_input.gamepad_toggle_requested = false;
            if (toggle) {
                set_settings_open(true, false);
            }
            const bool perf_toggle =
                input_proxy.consume_perf_toggle() || sdl_input.f3_toggle_requested;
            sdl_input.f3_toggle_requested = false;
            if (perf_toggle) {
                perf_overlay_open = !perf_overlay_open;
                enh_profile.config().perf_overlay = perf_overlay_open;
            }
            const bool dbg_toggle =
                input_proxy.consume_debug_toggle() || sdl_input.f11_toggle_requested;
            sdl_input.f11_toggle_requested = false;
            if (dbg_toggle) {
                debug_overlay_open = !debug_overlay_open;
            }
            const bool fc_toggle =
                input_proxy.consume_free_cam_toggle() || sdl_input.f10_toggle_requested;
            sdl_input.f10_toggle_requested = false;
            if (fc_toggle) {
                if (free_cam.active) {
                    set_free_cam(false, frame_start_ns, true);
                } else if (is_gpu_race_active() && !classic_graphics) {
                    set_free_cam(true, frame_start_ns, true);
                } else if (is_gpu_race_active() && classic_graphics) {
                    show_toast(frame_start_ns, "FREE CAM REQUIRES ENHANCED GRAPHICS (F1)", true);
                }
            }
            if (input_proxy.consume_screenshot_request() || sdl_input.f12_screenshot_requested) {
                sdl_input.f12_screenshot_requested = false;
                screenshot_requested = true;
            }
            if (sdl_input.core_key_or_pad_activity ||
                ctx.menu.active_page != last_mouse_menu_page || !sdl_input.in_game_menu_mouse_active) {
                sdl_input.core_key_or_pad_activity = false;
                pending_mouse_target_row = -1;
                pending_mouse_action_scan = 0;
                if (ctx.menu.active_page != last_mouse_menu_page) {
                    last_mouse_menu_page = ctx.menu.active_page;
                    last_mouse_hover_row = -1;
                }
            }
            if (!settings_open && sdl_input.in_game_menu_mouse_active &&
                !sdl_input.mouse_events.empty() && window) {
                const bool busy_menu = ctx.menu.editing_name || ctx.menu.binding_key ||
                                       ctx.menu.pending_callback != 0 ||
                                       ctx.menu.opening_timer > 0.0 || ctx.menu.motion.conflict != 0;
                if (!busy_menu && enhanced_in_game_menu.sync(ctx)) {
                    int fb_w = 0, fb_h = 0;
                    SDL_GetWindowSizeInPixels(window, &fb_w, &fb_h);
                    for (const auto& me : sdl_input.mouse_events) {
                        if (enhanced_in_game_menu.is_info_page()) {
                            if (me.clicked && !input_proxy.has_injected_events()) {
                                input_proxy.inject_key_tap(EnhancedInputProxy::kScanEnter);
                            }
                            continue;
                        }
                        if (enhanced_in_game_menu.is_car_select_page()) {
                            if (me.clicked && !input_proxy.has_injected_events()) {
                                rd::ui::PixelRect c = ui_renderer.in_game_menu_canvas();
                                if (c.w <= 0 || c.h <= 0) {
                                    const i32 unit = std::max<i32>(1, std::min(fb_w / 4, fb_h / 3));
                                    c = {(fb_w - unit * 4) / 2, (fb_h - unit * 3) / 2, unit * 4,
                                         unit * 3};
                                }
                                const u8 scan = EnhancedInGameMenu::hit_test_car_select_click(
                                    c.x, c.y, c.w, c.h, me.x, me.y);
                                if (scan != 0) input_proxy.inject_key_tap(scan);
                            }
                            continue;
                        }
                        const auto hit = ui_renderer.hit_test_in_game_menu(
                            fb_w, fb_h, me.x, me.y, enhanced_in_game_menu);
                        if (hit.item_index < 0 ||
                            !enhanced_in_game_menu.item_enabled(hit.item_index)) {
                            continue;
                        }
                        if (me.clicked) {
                            const u8 scan = enhanced_in_game_menu.click_action_scancode(
                                hit.item_index, hit.zone == rd::ui::MenuHitZone::value_left);
                            if (scan != 0) {
                                last_mouse_hover_row = hit.item_index;
                                pending_mouse_target_row = hit.item_index;
                                pending_mouse_target_page = ctx.menu.active_page;
                                pending_mouse_action_scan = scan;
                                pending_mouse_steps = 10;
                            }
                        } else if (hit.item_index != last_mouse_hover_row) {
                            last_mouse_hover_row = hit.item_index;
                            if (hit.item_index != ctx.menu.selected_item) {
                                pending_mouse_target_row = hit.item_index;
                                pending_mouse_target_page = ctx.menu.active_page;
                                pending_mouse_action_scan = 0;
                                pending_mouse_steps = 10;
                            }
                        }
                    }
                }
            }
            sdl_input.mouse_events.clear();
        }

        if (free_cam.active && (!is_gpu_race_active() || classic_graphics)) {
            set_free_cam(false, frame_start_ns, false);
        }
        if (free_cam.active && !settings_open && sdl_input.active) {
            if (sdl_input.free_cam_reset_requested) {
                sdl_input.free_cam_reset_requested = false;
                free_cam.sync_from_camera(current_view0_camera());
            }
            if (sdl_input.mouse_wheel_y != 0.0f) {
                free_cam.adjust_speed(sdl_input.mouse_wheel_y);
                sdl_input.mouse_wheel_y = 0.0f;
            }
            if (sdl_input.mouse_rel_x != 0.0f || sdl_input.mouse_rel_y != 0.0f) {
                free_cam.apply_mouse_look(sdl_input.mouse_rel_x, sdl_input.mouse_rel_y);
                sdl_input.mouse_rel_x = 0.0f;
                sdl_input.mouse_rel_y = 0.0f;
            }
            const auto& k = sdl_input.fc_keys;
            const f64 fwd = ((k.w || k.up) ? 1.0 : 0.0) - ((k.s || k.down) ? 1.0 : 0.0);
            const f64 rgt = ((k.d || k.right) ? 1.0 : 0.0) - ((k.a || k.left) ? 1.0 : 0.0);
            const f64 vert = ((k.e || k.space) ? 1.0 : 0.0) - ((k.q || k.c) ? 1.0 : 0.0);
            const bool boost = k.lshift || k.rshift;
            const bool slow = k.lctrl || k.rctrl;
            free_cam.step_movement(fwd, rgt, vert, static_cast<f64>(dt_ns) * 1e-9, boost, slow);
        }

        clock.set_frozen(settings_open || !sdl_input.active);

        const u64 t_sim_start = SDL_GetTicksNS();
        i32 sim_steps_this_frame = 0;
        if (!settings_open) {
            const bool race_timed =
                ctx.game.in_race != 0 && ctx.world.timing.active && ctx.platform.race_paused == 0;
            if (race_timed && !was_racing_timed) {
                clock.enter_race_mode();
            }
            was_racing_timed = race_timed;

            auto run_one_tick = [&]() -> bool {
                if (pending_exit_page_10) {
                    if (ctx.menu.active_page != 10 || --exit_page_10_guard <= 0) {
                        pending_exit_page_10 = false;
                    } else if (ctx.menu.control_delay == 0 && !input_proxy.has_injected_events()) {
                        input_proxy.inject_key_tap(EnhancedInputProxy::kScanEsc);
                    }
                } else if (pending_mouse_target_row >= 0 && !input_proxy.has_injected_events()) {
                    if (ctx.menu.active_page != pending_mouse_target_page ||
                        ctx.menu.pending_callback != 0 || ctx.menu.editing_name ||
                        ctx.menu.binding_key || pending_mouse_steps <= 0) {
                        pending_mouse_target_row = -1;
                        pending_mouse_action_scan = 0;
                    } else if (ctx.menu.control_delay == 0) {
                        if (ctx.menu.selected_item != pending_mouse_target_row) {
                            --pending_mouse_steps;
                            input_proxy.inject_key_tap(
                                ctx.menu.selected_item < pending_mouse_target_row
                                    ? EnhancedInputProxy::kScanDown
                                    : EnhancedInputProxy::kScanUp);
                        } else {
                            pending_mouse_target_row = -1;
                            if (pending_mouse_action_scan != 0) {
                                input_proxy.inject_key_tap(pending_mouse_action_scan);
                                pending_mouse_action_scan = 0;
                            }
                        }
                    }
                }
                if (ctx.game.race_load_stage == 2) {
                    sync_core_classic_resolution(enh_profile.config().classic_resolution, false);
                }
                clamp_core_race_display();
                const bool racing_before = ctx.game.in_race != 0 && ctx.world.timing.active &&
                                           ctx.platform.race_paused == 0;
                if (racing_before) interp.capture_before_tick(ctx);
                if (!engine.tick()) {
                    if (!sdl_input.quit && !ctx.menu.exit_requested) {
                        throw std::runtime_error("Frame failed " + ctx.world.load_error);
                    }
                    running = false;
                    return false;
                }
                if (ctx.game.in_race != 0) {
                    if (++race_surface_generation == 0) race_surface_generation = 1;
                }
                if (ctx.game.in_race != 0 && ctx.world.timing.active) {
                    interp.capture_after_tick(ctx);
                } else {
                    interp.reset();
                }
                if (ctx.menu.callback == 4 || ctx.menu.callback == 5) {
                    profile.store(engine, ctx.menu.callback == 5);
                }
                if (opts.tick_limit) {
                    intro_frames = std::max(intro_frames, ctx.intro.frame);
                    if (ctx.game.in_race && !ctx.world.physics.empty()) {
                        peak_speed = std::max(peak_speed, std::abs(ctx.world.physics[0].speed));
                    }
                }
                ++ticks;
                ++sim_steps_this_frame;
                ++sim_hz_window_ticks;
                if (ctx.game.menu_state == 1 && !ctx.game.in_race &&
                    ctx.menu.active_page == 10 && !settings_open && !pending_exit_page_10) {
                    set_settings_open(true, true);
                    return false;
                }
                return true;
            };

            if (opts.tick_limit) {
                if (race_timed) clock.advance_one_race_step();
                else if (ctx.platform.race_paused == 0) clock.advance_realtime_ns(kMenuTickNs);
                run_one_tick();
            } else if (race_timed) {
                const int steps = clock.accumulate_race_ns(dt_ns);
                for (int s = 0; s < steps && running && !settings_open; ++s) {
                    clock.advance_one_race_step();
                    if (!run_one_tick()) break;
                }
            } else {
                if (ctx.platform.race_paused == 0) clock.advance_realtime_ns(dt_ns);
                menu_accum_ns += std::min(dt_ns, kMenuTickNs * 4);
                if (menu_accum_ns >= kMenuTickNs) {
                    menu_accum_ns %= kMenuTickNs;
                    run_one_tick();
                }
            }
            if (classic_graphics && is_gpu_race_active() && ctx.primary_surface.width > 0 &&
                ctx.primary_surface.height > 0 &&
                (ctx.primary_surface.width != last_classic_w ||
                 ctx.primary_surface.height != last_classic_h)) {
                enh_profile.config().classic_resolution =
                    classic_resolution_from_core_mode(ctx.world.settings.resolution_mode);
                if (last_classic_w != 0) show_mode_toast(frame_start_ns);
                last_classic_w = ctx.primary_surface.width;
                last_classic_h = ctx.primary_surface.height;
            }
        }

        const f64 sim_ms = static_cast<f64>(SDL_GetTicksNS() - t_sim_start) * 1e-6;

        const u64 t_aud_start = SDL_GetTicksNS();
        sdl_audio.fill_audio(engine);
        const f64 audio_ms = static_cast<f64>(SDL_GetTicksNS() - t_aud_start) * 1e-6;
        if (debug) debug->poll(ctx);

        // Update rolling performance metrics (EMA + 120-frame ring buffer)
        const f64 dt_ms = static_cast<f64>(dt_ns) * 1e-6;
        if (dt_ns > 0 && dt_ms < 2000.0) {
            perf_data.frame_history_ms[perf_data.history_head] = static_cast<f32>(dt_ms);
            perf_data.history_head = (perf_data.history_head + 1) % PerfOverlayData::kHistorySize;
            if (perf_data.history_count < PerfOverlayData::kHistorySize) {
                ++perf_data.history_count;
            }
            if (!perf_ema_init) {
                perf_data.frame_ms = dt_ms;
                perf_data.sim_ms = sim_ms;
                perf_data.audio_ms = audio_ms;
                perf_data.ui_ms = prev_ui_ms;
                perf_data.swap_ms = prev_swap_ms;
                perf_data.pace_ms = prev_pace_ms;
                perf_ema_init = true;
            } else {
                constexpr f64 kEma = 0.1;
                perf_data.frame_ms += (dt_ms - perf_data.frame_ms) * kEma;
                perf_data.sim_ms += (sim_ms - perf_data.sim_ms) * kEma;
                perf_data.audio_ms += (audio_ms - perf_data.audio_ms) * kEma;
                perf_data.ui_ms += (prev_ui_ms - perf_data.ui_ms) * kEma;
                perf_data.swap_ms += (prev_swap_ms - perf_data.swap_ms) * kEma;
                perf_data.pace_ms += (prev_pace_ms - perf_data.pace_ms) * kEma;
            }
            perf_data.fps = perf_data.frame_ms > 0.001 ? (1000.0 / perf_data.frame_ms) : 0.0;
        }
        perf_data.sim_steps_last = sim_steps_this_frame;
        if (frame_start_ns > sim_hz_window_start_ns + 500'000'000ull) {
            const f64 win_s = static_cast<f64>(frame_start_ns - sim_hz_window_start_ns) * 1e-9;
            perf_data.sim_hz = win_s > 0.0 ? (static_cast<f64>(sim_hz_window_ticks) / win_s) : 0.0;
            sim_hz_window_start_ns = frame_start_ns;
            sim_hz_window_ticks = 0;
        }

        if (gl_active && window) {
            int fb_w = 0, fb_h = 0;
            SDL_GetWindowSizeInPixels(window, &fb_w, &fb_h);
            const bool gpu_race_active = is_gpu_race_active();
            bool drew_menu_settings_screen = false;
            f64 alpha_used = 1.0;
            const u64 t_ren_start = SDL_GetTicksNS();
            if (gpu_race_active) {
                menu_wipe_active = false;
                const f64 dt_s = static_cast<f64>(dt_ns) * 1e-9;
                const u32 sw =
                    ctx.primary_surface.width > 0 ? static_cast<u32>(ctx.primary_surface.width) : 0u;
                const u32 sh =
                    ctx.primary_surface.height > 0 ? static_cast<u32>(ctx.primary_surface.height) : 0u;
                const u64 classic_key =
                    (1ull << 62) | (race_surface_generation & ((1ull << 62) - 1ull));
                const bool freeze_interp = settings_open || ctx.platform.race_paused != 0 ||
                                           !enh_profile.config().interpolation ||
                                           opts.tick_limit != 0;
                alpha_used = freeze_interp ? 1.0 : clock.interpolation_alpha(true);

                bool drew_race_wipe = false;
                if (race_wipe_active) {
                    race_wipe_t +=
                        static_cast<f32>(std::clamp(dt_s, 0.0, 0.05)) / kModeToggleWipeDuration;
                    if (race_wipe_t >= 1.0f) {
                        race_wipe_active = false;
                    } else if (wipe_targets.ensure(gl_api, fb_w, fb_h)) {
                        ui_renderer.draw_indexed_4_3(fb_w, fb_h, sw, sh,
                                                     ctx.primary_surface.pixels,
                                                     ctx.primary_surface.palette, classic_key,
                                                     MenuFilter::nearest, wipe_targets.fbo[0]);
                        race_renderer.render_race(
                            ctx, fb_w, fb_h, enh_profile.config(), &interp, alpha_used,
                            RaceRenderTarget{wipe_targets.fbo[1], true, nullptr});
                        const GLuint from_tex =
                            race_wipe_to_hd ? wipe_targets.tex[0] : wipe_targets.tex[1];
                        const GLuint to_tex =
                            race_wipe_to_hd ? wipe_targets.tex[1] : wipe_targets.tex[0];
                        menu_wipe.draw_cross_wipe(fb_w, fb_h, from_tex, to_tex, race_wipe_t, 0,
                                                  race_wipe_pixelated);
                        drew_race_wipe = true;
                    }
                }

                if (!drew_race_wipe) {
                    if (classic_graphics) {
                        ui_renderer.draw_indexed_4_3(fb_w, fb_h, sw, sh, ctx.primary_surface.pixels,
                                                     ctx.primary_surface.palette, classic_key,
                                                     MenuFilter::nearest);
                    } else {
                        gfx::LisaCamera free_cam_lisa{};
                        RaceRenderTarget race_target{};
                        if (free_cam.active) {
                            free_cam_lisa = free_cam.to_lisa_camera();
                            race_target.draw_hud = false;
                            race_target.camera_override = &free_cam_lisa;
                        }
                        race_renderer.render_race(ctx, fb_w, fb_h, enh_profile.config(), &interp,
                                                  alpha_used, race_target);
                    }
                }
            } else {
                interp.reset();
                race_wipe_active = false;
                const auto& cfg = enh_profile.config();
                const f64 dt_s = static_cast<f64>(dt_ns) * 1e-9;
                if (!settings_open) {
                    settings_time_s += dt_s;
                }
                const bool want_hd = (!classic_graphics && HdInGameMenuRenderer::can_render_hd(ctx));
                const auto b_aspect =
                    (cfg.menu_backdrop_aspect == MenuBackdropAspect::aspect_4_3)
                        ? rd::ui::BackdropAspect::aspect_4_3
                        : rd::ui::BackdropAspect::cover;
                auto render_hd_menu = [&](GLuint target_fbo) -> bool {
                    if (EnhancedInGameMenu::supports_page(ctx) &&
                        hd_menu_renderer.assets_loaded() && enhanced_in_game_menu.sync(ctx)) {
                        hd_menu_renderer.backdrop().advance(std::clamp(dt_s, 0.0, 0.1));
                        std::function<void(rd::ui::GlIndexedPipeline&, const rd::ui::PixelRect&)>
                            before_hook;
                        std::function<void(rd::ui::GlIndexedPipeline&, const rd::ui::PixelRect&)>
                            after_hook;
                        if (enhanced_in_game_menu.is_car_select_page()) {
                            before_hook = [&](rd::ui::GlIndexedPipeline&,
                                              const rd::ui::PixelRect& ui_canvas) {
                                hd_menu_renderer.draw_car_select_480(ctx, ui_canvas);
                            };
                        } else if (enhanced_in_game_menu.is_track_select_page()) {
                            after_hook = [&](rd::ui::GlIndexedPipeline&,
                                             const rd::ui::PixelRect& ui_canvas) {
                                hd_menu_renderer.draw_track_preview_480(ctx, ui_canvas);
                            };
                        } else if (enhanced_in_game_menu.is_lobby_page()) {
                            after_hook = [&](rd::ui::GlIndexedPipeline&,
                                             const rd::ui::PixelRect& ui_canvas) {
                                hd_menu_renderer.draw_lobby_showcase_480(ctx, ui_canvas);
                            };
                        }
                        return ui_renderer.draw_in_game_menu_screen(
                            hd_menu_renderer.pipeline(), hd_menu_renderer.backdrop(),
                            hd_menu_renderer.band_compositor(), fb_w, fb_h, enhanced_in_game_menu,
                            b_aspect, target_fbo, settings_time_s, std::move(before_hook),
                            std::move(after_hook));
                    }
                    return hd_menu_renderer.render(ctx, fb_w, fb_h, cfg, dt_s, target_fbo);
                };

                // Horizontal wipe once on initial Main Menu (page 23) load only — NOT on
                // Language Selection (page 24) and NOT on subsequent returns from a race.
                if (!initial_main_menu_wipe_done && ctx.menu.active_page == 23 &&
                    HdInGameMenuRenderer::can_render_hd(ctx)) {
                    initial_main_menu_wipe_done = true;
                    if (opts.tick_limit == 0 && !classic_graphics &&
                        !video_proxy.last_frame().pixels.empty()) {
                        menu_wipe_active = true;
                        menu_wipe_to_hd = true;
                        menu_wipe_pixelated = false;
                        menu_wipe_t = 0.0f;
                        menu_wipe_duration = kMenuLoadWipeDuration;
                    }
                }

                bool drew_cross_wipe = false;
                if (menu_wipe_active) {
                    menu_wipe_t += static_cast<f32>(std::clamp(dt_s, 0.0, 0.05)) / menu_wipe_duration;
                    if (menu_wipe_t >= 1.0f || !HdInGameMenuRenderer::can_render_hd(ctx)) {
                        menu_wipe_active = false;
                    } else if (wipe_targets.ensure(gl_api, fb_w, fb_h)) {
                        ui_renderer.draw_frame_4_3(fb_w, fb_h, video_proxy.last_frame(),
                                                   cfg.menu_filter, wipe_targets.fbo[0]);
                        if (render_hd_menu(wipe_targets.fbo[1])) {
                            const GLuint from_tex =
                                menu_wipe_to_hd ? wipe_targets.tex[0] : wipe_targets.tex[1];
                            const GLuint to_tex =
                                menu_wipe_to_hd ? wipe_targets.tex[1] : wipe_targets.tex[0];
                            menu_wipe.draw_cross_wipe(fb_w, fb_h, from_tex, to_tex, menu_wipe_t, 0,
                                                      menu_wipe_pixelated);
                            drew_cross_wipe = true;
                        } else {
                            menu_wipe_active = false;
                        }
                    }
                }

                if (!drew_cross_wipe) {
                    bool drew_hd_menu = false;
                    if (settings_open && HdInGameMenuRenderer::can_render_hd(ctx) &&
                        hd_menu_renderer.assets_loaded()) {
                        const std::string_view msg =
                            (frame_start_ns < status_until_ns) ? std::string_view(status_msg)
                                                               : std::string_view{};
                        hd_menu_renderer.backdrop().advance(dt_s);
                        drew_hd_menu = ui_renderer.draw_settings_screen(
                            hd_menu_renderer.pipeline(), hd_menu_renderer.backdrop(),
                            hd_menu_renderer.band_compositor(), fb_w, fb_h, settings_menu, b_aspect,
                            0.0f, msg, settings_time_s);
                        drew_menu_settings_screen = drew_hd_menu;
                    } else if (want_hd) {
                        drew_hd_menu = render_hd_menu(0);
                    }
                    if (!drew_hd_menu) {
                        ui_renderer.draw_frame_4_3(fb_w, fb_h, video_proxy.last_frame(),
                                                   cfg.menu_filter);
                    }
                }
            }
            const f64 render_ms = static_cast<f64>(SDL_GetTicksNS() - t_ren_start) * 1e-6;
            if (!perf_ema_init) {
                perf_data.render_ms = render_ms;
            } else {
                perf_data.render_ms += (render_ms - perf_data.render_ms) * 0.1;
            }

            const u64 t_ui_start = SDL_GetTicksNS();
            const bool can_toggle_menu =
                !gpu_race_active && HdInGameMenuRenderer::can_toggle_graphics(ctx);
            if (!settings_open &&
                ((!ctx.game.in_race && ctx.game.menu_state == 1 && ctx.intro.elapsed == 0.0) ||
                 (ctx.game.in_race && ctx.platform.race_paused != 0))) {
                const bool show_race_hint = gpu_race_active && ctx.platform.race_paused != 0;
                const bool show_menu_hint = can_toggle_menu;
                ui_renderer.draw_settings_badge(fb_w, fb_h, sdl_input.any_gamepad(),
                                                show_race_hint || show_menu_hint,
                                                classic_graphics);
            }
            if (!settings_open && frame_start_ns < mode_toast_until_ns && !mode_toast_msg.empty()) {
                const u64 rem_ns = mode_toast_until_ns - frame_start_ns;
                const float toast_alpha =
                    (rem_ns < kModeToastFadeNs)
                        ? static_cast<float>(rem_ns) / static_cast<float>(kModeToastFadeNs)
                        : 1.0f;
                ui_renderer.draw_mode_toast(fb_w, fb_h, mode_toast_msg, mode_toast_classic,
                                            toast_alpha);
            }
            if (settings_open && !drew_menu_settings_screen) {
                const std::string_view msg =
                    (frame_start_ns < status_until_ns) ? std::string_view(status_msg)
                                                       : std::string_view{};
                ui_renderer.draw_settings_overlay(fb_w, fb_h, settings_menu, msg,
                                                  gpu_race_active, settings_time_s);
            }
            if (perf_overlay_open) {
                // Compute rolling min/max/1%-low FPS from frame history
                const std::size_t n = perf_data.history_count;
                if (n > 0) {
                    std::array<f32, PerfOverlayData::kHistorySize> sorted{};
                    for (std::size_t i = 0; i < n; ++i) sorted[i] = perf_data.frame_history_ms[i];
                    std::sort(sorted.begin(), sorted.begin() + static_cast<std::ptrdiff_t>(n));
                    perf_data.frame_min_ms = sorted[0];
                    perf_data.frame_max_ms = sorted[n - 1];
                    const std::size_t p99_idx = std::min(n - 1, (n * 99) / 100);
                    perf_data.fps_1pct_low =
                        sorted[p99_idx] > 0.001f ? (1000.0 / static_cast<f64>(sorted[p99_idx])) : 0.0;
                }
                perf_data.interp_alpha = alpha_used;
                perf_data.has_race_stats = gpu_race_active && !classic_graphics;
                if (perf_data.has_race_stats) {
                    perf_data.race = race_renderer.last_stats();
                }

                const auto& cfg = enh_profile.config();
                const u64 tgt_ns = target_frame_ns(window, cfg);
                perf_data.target_frame_ms =
                    tgt_ns > 0 ? static_cast<f32>(static_cast<f64>(tgt_ns) * 1e-6) : 16.67f;
                float refresh_hz = 60.0f;
                if (const SDL_DisplayMode* dm =
                        SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(window))) {
                    if (dm->refresh_rate > 1.0f) refresh_hz = dm->refresh_rate;
                }
                int actual_swap = 0;
                SDL_GL_GetSwapInterval(&actual_swap);

                char info_buf[192];
                const i32 rw = perf_data.has_race_stats ? perf_data.race.render_w : fb_w;
                const i32 rh = perf_data.has_race_stats ? perf_data.race.render_h : fb_h;
                std::snprintf(info_buf, sizeof(info_buf), "Win %dx%d -> FBO %dx%d @ %.0fHz (%s)",
                              fb_w, fb_h, rw, rh, refresh_hz, display_mode_short(cfg.display_mode));
                perf_data.display_info = info_buf;

                std::snprintf(info_buf, sizeof(info_buf),
                              "%s | Lim:%s | VSync:%s(%d) | Int:%s(%.2f) | HUD:%dx",
                              cfg.aspect_mode == AspectMode::hor_plus ? "Hor+" : "4:3",
                              fps_limit_short(cfg.fps_limit), vsync_short(cfg.vsync), actual_swap,
                              cfg.interpolation ? "On" : "Off", alpha_used,
                              perf_data.has_race_stats ? perf_data.race.hud_scale : 1);
                perf_data.settings_info = info_buf;

                if (gpu_race_active) {
                    const std::string_view tname =
                        ctx.world.track.name.empty() ? std::string_view("RACE") : ctx.world.track.name;
                    if (classic_graphics) {
                        std::snprintf(info_buf, sizeof(info_buf),
                                      "Race: %.*s [Classic %dx%d] %s%s",
                                      static_cast<int>(tname.size()), tname.data(),
                                      ctx.primary_surface.width, ctx.primary_surface.height,
                                      ctx.world.settings.game_splitscreen ? "Split" : "Solo",
                                      ctx.platform.race_paused ? " (PAUSED)" : "");
                    } else {
                        std::snprintf(info_buf, sizeof(info_buf),
                                      "Race: %.*s [Enhanced RG8UI] %s%s",
                                      static_cast<int>(tname.size()), tname.data(),
                                      (perf_data.race.view_count == 2) ? "Split" : "Solo",
                                      ctx.platform.race_paused ? " (PAUSED)" : "");
                    }
                    perf_data.scene_info = info_buf;
                } else if (ctx.game.in_race) {
                    perf_data.scene_info = "Race Loading";
                } else if (ctx.intro.elapsed > 0.0 || ctx.intro.requested) {
                    perf_data.scene_info = "Intro";
                } else {
                    const bool hd_menu_active =
                        !classic_graphics && HdInGameMenuRenderer::can_render_hd(ctx);
                    std::snprintf(info_buf, sizeof(info_buf), "Menu (page %d, %s)",
                                  ctx.menu.active_page, hd_menu_active ? "HD" : "Classic");
                    perf_data.scene_info = info_buf;
                }
                ui_renderer.draw_perf_overlay(fb_w, fb_h, perf_data);
            }
            if (debug_overlay_open) {
                constexpr f64 kRadToDeg = 180.0 / 3.14159265358979323846;
                const auto& cfg = enh_profile.config();
                const auto& w = ctx.world;

                DebugOverlayData dbg{};
                dbg.in_race = gpu_race_active;
                dbg.classic_graphics = classic_graphics;
                dbg.paused = ctx.platform.race_paused != 0;
                dbg.split_screen = (w.settings.game_splitscreen != 0) && !w.timing.merged_view &&
                                   w.racers.size() >= 2 && w.cameras.size() >= 2;
                dbg.interp_enabled = cfg.interpolation;
                dbg.interp_alpha = alpha_used;
                dbg.free_cam_active = free_cam.active;
                dbg.free_cam_speed = free_cam.move_speed;
                dbg.track_index = w.track.index;
                dbg.track_name = std::string(w.track.name);
                dbg.menu_page = ctx.menu.active_page;
                dbg.menu_selection = ctx.menu.selected_item;
                dbg.win_w = fb_w;
                dbg.win_h = fb_h;
                dbg.classic_w = ctx.primary_surface.width;
                dbg.classic_h = ctx.primary_surface.height;
                dbg.aspect_label = (cfg.aspect_mode == AspectMode::hor_plus) ? "Hor+" : "4:3";
                dbg.app_ticks = ticks;
                dbg.race_ticks = w.timing.updates;
                dbg.physics_steps = w.timing.physics_steps;
                dbg.race_seconds = w.timing.seconds;
                dbg.race_elapsed = w.timing.elapsed;
                dbg.countdown = w.timing.countdown;
                dbg.ai_random = w.ai_random;

                dbg.has_race_stats = gpu_race_active && !classic_graphics;
                if (dbg.has_race_stats) {
                    dbg.race = race_renderer.last_stats();
                    dbg.render_w = dbg.race.render_w;
                    dbg.render_h = dbg.race.render_h;
                } else {
                    dbg.render_w = fb_w;
                    dbg.render_h = fb_h;
                }

                if (gpu_race_active) {
                    const auto& objs = ctx.lisa.spatial_objects;
                    dbg.spatial_slots = static_cast<u32>(objs.size());
                    u32 linked_cnt = 0;
                    for (const auto& o : objs) {
                        if (o.linked && !o.released && !o.binding.mesh.empty()) ++linked_cnt;
                    }
                    dbg.linked_spatial = linked_cnt;
                    dbg.lisa_visible_objects = ctx.lisa.camera.visible_object_count;
                    dbg.lisa_candidates = ctx.lisa.camera.candidate_count;
                    dbg.lisa_draw_commands = static_cast<i32>(ctx.lisa.draw_commands.size());

                    const int vc = dbg.split_screen ? 2 : 1;
                    dbg.view_count = vc;
                    for (int v = 0; v < vc; ++v) {
                        const std::size_t vi = static_cast<std::size_t>(v);
                        auto& vt = dbg.views[vi];
                        if (vi < w.racers.size()) {
                            const auto& r = w.racers[vi];
                            vt.car_x = r.pos_x;
                            vt.car_y = r.pos_y;
                            vt.car_z = r.pos_z;
                            vt.ground_y = r.ground_y;
                            vt.car_yaw_deg = r.yaw * kRadToDeg;
                            vt.car_pitch_deg = r.pitch * kRadToDeg;
                            vt.car_roll_deg = r.roll * kRadToDeg;
                            vt.gear = r.gear;
                            vt.lap = r.completed_laps;
                            vt.road_section = r.road_section_index;
                            vt.wheel_section = r.last_wheel_section;
                            vt.tracking_gate = r.tracking_gate;
                            vt.chassis_material = r.chassis_material;
                            vt.airborne = r.airborne != 0;
                            vt.offroad = r.offroad_ticks > 0;
                            vt.wrecked = r.in_wreck();
                            vt.rear_view = r.rear_view;
                        }
                        if (vi < w.physics.size()) {
                            vt.car_speed = w.physics[vi].speed;
                            vt.drift = w.physics[vi].drift_mode;
                        }
                        if (vi < w.wheel_surfaces.size()) {
                            for (const auto& ws : w.wheel_surfaces[vi]) {
                                if (ws.hit.object.value != 0) {
                                    vt.has_ground_hit = true;
                                    vt.ground_obj = ws.hit.object.value;
                                    vt.ground_section = ws.hit.section;
                                    vt.ground_kind = ws.hit.kind;
                                    vt.ground_material = ws.hit.material;
                                    break;
                                }
                            }
                        }
                        if (!vt.has_ground_hit && v == 0 && w.ground.result.object.value != 0) {
                            vt.has_ground_hit = true;
                            vt.ground_obj = w.ground.result.object.value;
                            vt.ground_section = w.ground.result.section;
                            vt.ground_kind = w.ground.result.kind;
                            vt.ground_material = w.ground.result.material;
                        }

                        gfx::LisaCamera cam = ctx.lisa.camera;
                        if (v == 0 && free_cam.active) {
                            cam = free_cam.to_lisa_camera();
                        } else if (!classic_graphics && interp.ready()) {
                            cam = interp.interpolated_camera(vi, alpha_used);
                        } else {
                            w.set_race_view(cam, vi);
                        }
                        vt.cam_x = cam.position[0];
                        vt.cam_y = cam.position[1];
                        vt.cam_z = cam.position[2];
                        vt.cam_rot_x = cam.rotation[0];
                        vt.cam_rot_y = cam.rotation[1];
                        vt.cam_rot_z = cam.rotation[2];
                        vt.cam_zoom = cam.zoom;
                        vt.lisa_vis_region = ctx.lisa.visibility_region;
                        vt.orbit_view = w.orbit_view;
                        vt.wave_view = w.wave_view;
                        vt.debug_camera = w.debug_camera != 0;
                        vt.cinematic = w.results.cinematic;
                        if (vi < w.cameras.size()) {
                            const auto& cc = w.cameras[vi];
                            vt.target_x = cc.target_pos[0];
                            vt.target_y = cc.target_pos[1];
                            vt.target_z = cc.target_pos[2];
                            vt.cam_region = cc.region;
                            vt.fov_preset = cc.camera_fov_preset;
                        }

                        // Find 3 closest linked track placements to car v
                        struct Cand {
                            f64 d2;
                            DebugNearPlacement info;
                        };
                        std::array<Cand, 3> best{};
                        int best_n = 0;
                        const auto& plcs = w.scene.placements;
                        const auto& plc_objs = w.track.placements.objects;
                        const f64 ref_x = (v == 0 && free_cam.active) ? free_cam.position[0] : vt.car_x;
                        const f64 ref_y = (v == 0 && free_cam.active) ? free_cam.position[1] : vt.car_y;
                        const f64 ref_z = (v == 0 && free_cam.active) ? free_cam.position[2] : vt.car_z;
                        for (std::size_t pi = 0; pi < plcs.size(); ++pi) {
                            const u32 h = plcs[pi].object.value;
                            if (h >= objs.size()) continue;
                            const auto& so = objs[h];
                            if (!so.linked || so.released || so.binding.mesh.empty()) continue;
                            const f64 dx = static_cast<f64>(so.position[0]) - ref_x;
                            const f64 dy = static_cast<f64>(so.position[1]) - ref_y;
                            const f64 dz = static_cast<f64>(so.position[2]) - ref_z;
                            const f64 d2 = dx * dx + dy * dy + dz * dz;
                            if (best_n < 3 || d2 < best[2].d2) {
                                DebugNearPlacement np{};
                                np.plc_index = static_cast<i32>(pi);
                                np.lisa_handle = h;
                                np.model_type = (pi < plc_objs.size()) ? plc_objs[pi].model_type : -1;
                                np.dist = static_cast<i32>(std::lround(std::sqrt(d2)));
                                int pos = best_n < 3 ? best_n++ : 2;
                                best[static_cast<std::size_t>(pos)] = {d2, np};
                                while (pos > 0 && best[static_cast<std::size_t>(pos)].d2 <
                                                      best[static_cast<std::size_t>(pos - 1)].d2) {
                                    std::swap(best[static_cast<std::size_t>(pos)],
                                              best[static_cast<std::size_t>(pos - 1)]);
                                    --pos;
                                }
                            }
                        }
                        vt.near_placement_count = best_n;
                        for (int i = 0; i < best_n; ++i) {
                            vt.near_placements[static_cast<std::size_t>(i)] =
                                best[static_cast<std::size_t>(i)].info;
                        }
                    }
                }
                ui_renderer.draw_debug_overlay(fb_w, fb_h, dbg);
            }
            if (screenshot_requested) {
                const auto shots_root =
                    (!profile_path.empty()
                         ? profile_path
                         : (opts.default_profile_fn ? opts.default_profile_fn()
                                                    : std::filesystem::path("."))) /
                    "screenshots";
                const std::string_view tag =
                    (gpu_race_active && !ctx.world.track.name.empty())
                        ? ctx.world.track.name
                        : std::string_view("MENU");
                std::filesystem::path saved_path;
                std::string shot_err;
                if (capture_gl_screenshot(gl_api, fb_w, fb_h, shots_root, tag, &saved_path,
                                          &shot_err)) {
                    std::cout << "Screenshot saved: " << saved_path.string() << '\n';
                    show_toast(frame_start_ns, "SAVED: " + saved_path.filename().string(), false);
                } else {
                    std::cerr << "Screenshot failed: " << shot_err << '\n';
                    show_toast(frame_start_ns, "SCREENSHOT FAILED", true);
                }
            }
            prev_ui_ms = static_cast<f64>(SDL_GetTicksNS() - t_ui_start) * 1e-6;

            const u64 t_swap_start = SDL_GetTicksNS();
            SDL_GL_SwapWindow(window);
            prev_swap_ms = static_cast<f64>(SDL_GetTicksNS() - t_swap_start) * 1e-6;
        }

        const u64 t_pace_start = SDL_GetTicksNS();
        if (!opts.tick_limit && running) {
            const auto& cfg = enh_profile.config();
            const u64 tgt_ns = target_frame_ns(window, cfg);
            const bool manual_pace =
                tgt_ns > 0 && (!gl_active || cfg.vsync == VsyncMode::off ||
                               (cfg.fps_limit != FpsLimit::match_display &&
                                cfg.fps_limit != FpsLimit::unlimited));
            if (manual_pace) {
                const u64 spent = SDL_GetTicksNS() - frame_start_ns;
                if (spent < tgt_ns) {
                    const u64 rem = tgt_ns - spent;
                    if (rem > 500'000ull) SDL_DelayPrecise(rem - 500'000ull);
                    while (true) {
                        const u64 now_ns = SDL_GetTicksNS();
                        if (now_ns - frame_start_ns >= tgt_ns) break;
                        if (tgt_ns - (now_ns - frame_start_ns) > 120'000ull) {
                            SDL_DelayPrecise(50'000ull);
                        }
                    }
                }
            }
        }
        prev_pace_ms = static_cast<f64>(SDL_GetTicksNS() - t_pace_start) * 1e-6;
    }

    if (opts.tick_limit) {
        std::cout << "ticks=" << ticks << " menu=" << ctx.menu.active_page
                  << " intro_frames=" << intro_frames << " peak_speed=" << peak_speed
                  << " renderer=" << (gl_active ? "opengl33" : "dummy")
                  << " race=" << ctx.game.in_race << " track=" << ctx.cd.current_track << '\n';
    }
    if (window) {
        SDL_SetWindowRelativeMouseMode(window, false);
    }
    if (!ctx.menu.exit_requested) profile.store(engine);
    menu_sfx.shutdown();
    engine.shutdown();
    return 0;
}

} // namespace rd::enhanced
