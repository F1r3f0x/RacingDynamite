#include "sdl_backend.hpp"
#include <rd/core/audio/request.h>
#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace rd::sdl {
namespace {
void require(bool ok) {
    if (!ok) throw std::runtime_error(SDL_GetError());
}
// SDL uses USB key positions. The game saves DirectInput scan codes.
u8 scan(SDL_Scancode key) {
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
} // namespace

void Backend::Device::close() {
    if (pad)
        SDL_CloseGamepad(pad);
    else if (stick)
        SDL_CloseJoystick(stick);
    *this = {};
}

Backend::~Backend() {
    for (auto& d : devices_)
        d.close();
    if (stream_) SDL_DestroyAudioStream(stream_);
    if (texture_) SDL_DestroyTexture(texture_);
    if (renderer_) SDL_DestroyRenderer(renderer_);
    if (window_) SDL_DestroyWindow(window_);
}

bool Backend::open() {
    frequency_ = SDL_GetPerformanceFrequency();
    start_counter_ = SDL_GetPerformanceCounter();
    if (!SDL_CreateWindowAndRenderer("Racing Dynamite", 960, 720, SDL_WINDOW_RESIZABLE, &window_,
                                     &renderer_))
        return false;
    // The launcher or edition picker can consume SDL's initial device events.
    int count = 0;
    if (auto* ids = SDL_GetJoysticks(&count)) {
        for (int i = 0; i < count; ++i) {
            if (SDL_IsGamepad(ids[i])) attach_device(ids[i]);
        }
        for (int i = 0; i < count; ++i) {
            if (!SDL_IsGamepad(ids[i])) attach_device(ids[i]);
        }
        SDL_free(ids);
    }
    // Audio_InitSoundSystem returns success with sound disabled on device failure.
    if (!SDL_WasInit(SDL_INIT_AUDIO) && !SDL_InitSubSystem(SDL_INIT_AUDIO)) return true;
    const SDL_AudioSpec spec{SDL_AUDIO_S16, 2, int(sample_rate())};
    stream_ = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, nullptr, nullptr);
    if (stream_ && !SDL_ResumeAudioStreamDevice(stream_)) {
        SDL_DestroyAudioStream(stream_);
        stream_ = nullptr;
    }
    return true;
}

hal::INetworkTransport::Setup Backend::network_dialog(std::string& endpoint, bool retry) {
    // SDL keeps the window and stream alive across the modal display change.
    // Preserve an already suspended device and discard the previous menu audio.
    int initialized = stream_ && !SDL_AudioStreamDevicePaused(stream_) ? 1 : 0;
    const bool playing = initialized == 1;
    rd_suspend_sound(&initialized, 0, [](void* p) {
        require(SDL_PauseAudioStreamDevice(static_cast<SDL_AudioStream*>(p)));
    }, stream_);
    release_keyboard();
    discard_queued_audio();
    const auto choice = edit_endpoint(endpoint, retry);
    if (playing) {
        rd_resume_sound(&initialized, 0, [](void* p) {
            require(SDL_ResumeAudioStreamDevice(static_cast<SDL_AudioStream*>(p)));
        }, stream_);
    }
    return choice;
}

hal::INetworkTransport::Setup Backend::edit_endpoint(std::string& endpoint, bool retry) {
    using Setup = hal::INetworkTransport::Setup;
    const auto split = endpoint.find(':');
    std::string fields[2] = {
        split == std::string::npos ? endpoint : endpoint.substr(0, split),
        split == std::string::npos ? std::string{} : endpoint.substr(split + 1)};
    int field = 0;
    bool replace = true;
    auto paint = [&] {
        auto color = [&](u8 r, u8 g, u8 b) { require(SDL_SetRenderDrawColor(renderer_, r, g, b, 255)); };
        auto box = [&](float x, float y, float w, float h) {
            SDL_FRect rect{x, y, w, h};
            require(SDL_RenderFillRect(renderer_, &rect));
        };
        auto text = [&](float x, float y, const char* s) { require(SDL_RenderDebugText(renderer_, x, y, s)); };
        require(SDL_SetRenderLogicalPresentation(renderer_, 640, 480, SDL_LOGICAL_PRESENTATION_LETTERBOX));
        require(SDL_SetRenderScale(renderer_, 2, 2));
        color(12, 14, 21);
        require(SDL_RenderClear(renderer_));
        color(35, 39, 49);
        box(16, 18, 288, 203);
        color(255, 208, 42);
        text(32, 31, "NETWORK GAME");
        color(119, 24, 24);
        box(join_ ? 162 : 32, 50, 126, 22);
        color(245, 245, 245);
        text(78, 57, "HOST");
        text(208, 57, "JOIN");
        text(32, 88, join_ ? "Host IPv4 address" : "Local IPv4 address");
        text(234, 88, "Port");
        for (int i = 0; i < 2; ++i) {
            float x = i ? 228 : 32;
            if (i == field) color(255, 208, 42);
            else color(130, 140, 156);
            box(x, 102, i ? 60 : 186, 22);
            color(10, 12, 18);
            text(x+6, 109, fields[i].c_str());
        }
        if (retry) {
            color(255, 160, 100);
            text(32, 137, "Check address, port and host.");
        }
        color(225, 229, 235);
        text(32, 157, "Left/Right  Host or join");
        text(32, 172, "Tab         Switch field");
        text(32, 194, "Enter  Connect     Esc  Cancel");
        require(SDL_SetRenderScale(renderer_, 1, 1));
        color(0, 0, 0);
        require(SDL_RenderPresent(renderer_));
        require(SDL_SetRenderLogicalPresentation(renderer_, 0, 0, SDL_LOGICAL_PRESENTATION_DISABLED));
    };
    for (;;) {
        paint();
        SDL_Event e;
        if (!SDL_WaitEvent(&e)) return Setup::cancelled;
        if (e.type == SDL_EVENT_QUIT || e.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED) {
            quit_ = true;
            return Setup::cancelled;
        }
        device_event(e);
        if (e.type == SDL_EVENT_WINDOW_FOCUS_LOST) active_ = false;
        if (e.type == SDL_EVENT_WINDOW_FOCUS_GAINED) active_ = true;
        if (!active_ || e.type != SDL_EVENT_KEY_DOWN) continue;
        auto key = e.key.scancode;
        if (e.key.repeat && key != SDL_SCANCODE_BACKSPACE) continue;
        if (key == SDL_SCANCODE_ESCAPE) return Setup::cancelled;
        if (key == SDL_SCANCODE_F4 && (e.key.mod & SDL_KMOD_ALT)) {
            quit_ = true;
            return Setup::cancelled;
        }
        if (key == SDL_SCANCODE_RETURN || key == SDL_SCANCODE_KP_ENTER) {
            endpoint = fields[0] + ":" + fields[1];
            return join_ ? Setup::join : Setup::host;
        }
        if (key == SDL_SCANCODE_LEFT || key == SDL_SCANCODE_RIGHT)
            join_ = key == SDL_SCANCODE_RIGHT;
        if (key == SDL_SCANCODE_TAB) {
            field ^= 1;
            replace = true;
        }
        auto& value = fields[field];
        if (key == SDL_SCANCODE_BACKSPACE && !value.empty()) {
            value.pop_back();
            replace = false;
        }
        char digit = 0;
        if (key >= SDL_SCANCODE_1 && key <= SDL_SCANCODE_0)
            digit = char('0' + (key - SDL_SCANCODE_1 + 1) % 10);
        if (key >= SDL_SCANCODE_KP_1 && key <= SDL_SCANCODE_KP_0)
            digit = char('0' + (key - SDL_SCANCODE_KP_1 + 1) % 10);
        if (!field && (key == SDL_SCANCODE_PERIOD || key == SDL_SCANCODE_KP_PERIOD)) digit = '.';
        if (digit) {
            if (replace) value.clear();
            replace = false;
            if (value.size() < (field ? 5u : 15u)) value += digit;
        }
    }
}

bool Backend::set_mode(u32 width, u32 height) {
    if (texture_ && width == width_ && height == height_) return true;
    if (width > std::numeric_limits<int>::max() || height > std::numeric_limits<int>::max())
        return SDL_SetError("Video mode exceeds SDL dimensions");
    // Keep the previous mode usable until its replacement is ready.
    auto* next = SDL_CreateTexture(renderer_, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STREAMING,
                                   static_cast<int>(width), static_cast<int>(height));
    if (!next) return false;
    if (!SDL_SetTextureScaleMode(next, SDL_SCALEMODE_NEAREST)) {
        SDL_DestroyTexture(next);
        return false;
    }
    if (texture_) SDL_DestroyTexture(texture_);
    texture_ = next;
    width_ = width;
    height_ = height;
    return true;
}

void Backend::present(const hal::FrameView& frame) {
    if (!frame.palette || frame.pitch_bytes < frame.width ||
        frame.pixels.size() < size_t(frame.pitch_bytes) * frame.height)
        throw std::runtime_error("Invalid indexed frame");
    if (!texture_ || frame.width != width_ || frame.height != height_)
        throw std::runtime_error("Indexed frame does not match the active display mode");
    std::array<SDL_Color, 256> colors;
    for (size_t i = 0; i < colors.size(); ++i) {
        auto c = (*frame.palette)[i];
        colors[i] = {c.r, c.g, c.b, 255};
    }
    void* pixels;
    int pitch;
    require(SDL_LockTexture(texture_, nullptr, &pixels, &pitch));
    for (u32 y = 0; y < height_; ++y) {
        auto* row = reinterpret_cast<SDL_Color*>(static_cast<u8*>(pixels) + size_t(y) * pitch);
        for (u32 x = 0; x < width_; ++x)
            row[x] = colors[frame.pixels[size_t(y) * frame.pitch_bytes + x]];
    }
    SDL_UnlockTexture(texture_);
    // Choose a whole-pixel 4:3 rectangle in output pixels. Fractional
    // logical viewports otherwise round the two edges independently.
    int width, height;
    require(SDL_GetRenderOutputSize(renderer_, &width, &height));
    const int unit = std::min(width / 4, height / 3);
    require(SDL_SetRenderDrawColor(renderer_, 0, 0, 0, 255));
    require(SDL_RenderClear(renderer_));
    if (unit > 0) {
        const int w = unit * 4, h = unit * 3;
        const SDL_FRect rect{float((width - w) / 2), float((height - h) / 2), float(w), float(h)};
        require(SDL_RenderTexture(renderer_, texture_, nullptr, &rect));
    }
    require(SDL_RenderPresent(renderer_));
}

u64 Backend::monotonic_ms() const noexcept {
    const auto previous = clock_.accumulated;
    const auto now = rd_game_time(&clock_, active_, frequency_ > 0, start_counter_,
                                  SDL_GetPerformanceCounter(), frequency_, u32(SDL_GetTicks()));
    if (now < previous) epoch_ += u64{1} << 32;
    return epoch_ + now;
}

// WinMain drains messages before deciding whether to dispatch a frame.
// Keep the same event batch for the engine's subsequent InputState poll.
bool Backend::begin_frame() {
    pump_events();
    input_ready_ = active_ && !quit_;
    return input_ready_;
}

void Backend::poll() {
    if (!input_ready_) pump_events();
    input_ready_ = false;
}

void Backend::sync_key(u8 code) {
    if (!code) return;
    const bool next = keys_[code] || pad_keys_[code];
    if (effective_keys_[code] == next) return;
    effective_keys_[code] = next;
    events_.push_back({code, next});
}

void Backend::recompute_pad_keys() {
    std::array<bool, 256> next{};
    for (const auto& d : devices_) {
        if (!d.pad) continue;
        for (u8 code : d.button_scans)
            if (code) next[code] = true;
    }
    for (unsigned code = 1; code < next.size(); ++code) {
        if (pad_keys_[code] == next[code]) continue;
        pad_keys_[code] = next[code];
        sync_key(u8(code));
    }
}

void Backend::release_keyboard() {
    // Drop any unread portion of the old device buffer. The modal loop
    // consumes releases, so end every held scan before returning to play.
    input_ready_ = false;
    events_.clear();
    for (auto& d : devices_) d.button_scans = {};
    for (unsigned i = 1; i < effective_keys_.size(); ++i)
        if (effective_keys_[i]) events_.push_back({u8(i), false});
    keys_ = {};
    pad_keys_ = {};
    effective_keys_ = {};
    fullscreen_chord_ = {};
}

void Backend::attach_device(SDL_JoystickID id) {
    for (const auto& d : devices_)
        if (d.id == id) return;
    for (auto& d : devices_) {
        if (d.id) continue;
        if (SDL_IsGamepad(id)) d.pad = SDL_OpenGamepad(id);
        if (!d.pad) d.stick = SDL_OpenJoystick(id);
        if (d.pad || d.stick) d.id = id;
        break;
    }
}

void Backend::device_event(const SDL_Event& e) {
    switch (e.type) {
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
        {
            int count = 0;
            if (auto* ids = SDL_GetJoysticks(&count)) {
                for (int i = 0; i < count; ++i) {
                    if (SDL_IsGamepad(ids[i])) attach_device(ids[i]);
                }
                for (int i = 0; i < count; ++i) {
                    if (!SDL_IsGamepad(ids[i])) attach_device(ids[i]);
                }
                SDL_free(ids);
            }
        }
        break;
    }
}

void Backend::pump_events() {
    auto change = [&](u8 code, bool down) {
        if (!code || keys_[code] == down) return;
        keys_[code] = down;
        sync_key(code);
    };
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        switch (e.type) {
        case SDL_EVENT_QUIT:
        case SDL_EVENT_WINDOW_CLOSE_REQUESTED: quit_ = true; break;
        case SDL_EVENT_KEY_DOWN:
        case SDL_EVENT_KEY_UP:
            if (!active_) break;
            // Game_WindowProc handles VK_RETURN on WM_SYSKEYUP. Remember
            // which Enter started the shortcut even if Alt comes up first.
            if (e.key.scancode == SDL_SCANCODE_RETURN || e.key.scancode == SDL_SCANCODE_KP_ENTER) {
                auto& armed = fullscreen_chord_[e.key.scancode == SDL_SCANCODE_KP_ENTER];
                if (e.key.down && !e.key.repeat && (e.key.mod & SDL_KMOD_ALT)) armed = true;
                if (armed) {
                    if (!e.key.down) {
                        armed = false;
                        const bool fullscreen = (SDL_GetWindowFlags(window_) & SDL_WINDOW_FULLSCREEN) != 0;
                        require(SDL_SetWindowFullscreen(window_, !fullscreen));
                    }
                    break;
                }
            }
            if (e.key.down && e.key.scancode == SDL_SCANCODE_F4 && (e.key.mod & SDL_KMOD_ALT)) quit_ = true;
            if (!e.key.repeat) change(scan(e.key.scancode), e.key.down);
            break;
        case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
        case SDL_EVENT_GAMEPAD_BUTTON_UP: {
            if (!active_) break;
            const auto btn = e.gbutton.button;
            if (btn >= SDL_GAMEPAD_BUTTON_COUNT) break;
            for (auto& d : devices_) {
                if (d.id != e.gbutton.which || !d.pad) continue;
                if (e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
                    u8 mapped = 0;
                    if (btn == SDL_GAMEPAD_BUTTON_START) mapped = 1;       // Escape: pause / skip / cancel
                    else if (btn == SDL_GAMEPAD_BUTTON_BACK) mapped = 15;  // Tab: cycle results camera
                    else if (btn == SDL_GAMEPAD_BUTTON_SOUTH) {
                        if (ui_hints_.confirm_prompt) {
                            mapped = ui_hints_.confirm_yes_scan;
                            d.suppress_b0_until_release = true;
                        } else if (ui_hints_.results_advance) {
                            mapped = 28;   // Enter: advance results
                            d.suppress_b0_until_release = true;
                        }
                    } else if (btn == SDL_GAMEPAD_BUTTON_EAST) {
                        if (ui_hints_.confirm_prompt) {
                            mapped = 49;         // N: decline prompt
                            d.suppress_b1_until_release = true;
                        }
                    }
                    d.button_scans[btn] = mapped;
                } else {
                    d.button_scans[btn] = 0;
                }
                recompute_pad_keys();
                break;
            }
            break;
        }
        case SDL_EVENT_WINDOW_ENTER_FULLSCREEN: require(SDL_HideCursor()); break;
        case SDL_EVENT_WINDOW_LEAVE_FULLSCREEN: require(SDL_ShowCursor()); break;
        case SDL_EVENT_WINDOW_FOCUS_GAINED: active_ = true; break;
        case SDL_EVENT_WINDOW_FOCUS_LOST:
            active_ = false;
            fullscreen_chord_ = {};
            for (auto& d : devices_) d.button_scans = {};
            recompute_pad_keys();
            for (unsigned i = 1; i < keys_.size(); ++i)
                change(u8(i), false);
            break;
        default: device_event(e); break;
        }
    }
}

bool Backend::pop_key_event(hal::KeyEvent& event) {
    if (events_.empty()) return false;
    event = events_.front();
    events_.pop_front();
    return true;
}

bool Backend::has_gamepad(u32 index) const noexcept {
    return index < devices_.size() && devices_[index].pad != nullptr;
}

hal::AnalogAxes Backend::axes(u32 index) const noexcept {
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
        constexpr int dead = 4915; // ~15% deadzone
        const int mag = std::abs(raw);
        if (mag < dead) return 0.f;
        const float max_mag = raw < 0 ? 32768.f : 32767.f;
        const float norm = (float(mag) - float(dead)) / (max_mag - float(dead));
        return std::clamp(raw < 0 ? -norm : norm, -1.f, 1.f);
    };
    auto rescale_trigger = [](int raw) noexcept -> f32 {
        constexpr int dead = 2621; // ~8% deadzone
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

    // Axial dominance filter on Left Stick Y prevents accidental throttle/brake when steering.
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
    const bool raw_b0 = btn(SDL_GAMEPAD_BUTTON_SOUTH) || btn(SDL_GAMEPAD_BUTTON_WEST) ||
                        btn(SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER);
    const bool raw_b1 = btn(SDL_GAMEPAD_BUTTON_EAST) || btn(SDL_GAMEPAD_BUTTON_NORTH) ||
                        btn(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER);
    auto& md = const_cast<Device&>(d);
    if (!raw_b0) md.suppress_b0_until_release = false;
    if (!raw_b1) md.suppress_b1_until_release = false;
    if (!ui_hints_.confirm_prompt) {
        const bool b0 = raw_b0 && !md.suppress_b0_until_release;
        const bool b1 = raw_b1 && !md.suppress_b1_until_release;
        buttons = u32(b0) | (u32(b1) << 1);
    }
    return {steer, throttle, brake, buttons, true};
}

void Backend::submit_pcm_s16(std::span<const i16> pcm) {
    if (stream_) require(SDL_PutAudioStreamData(stream_, pcm.data(), int(pcm.size_bytes())));
}

void Backend::discard_queued_audio() {
    if (stream_) require(SDL_ClearAudioStream(stream_));
}

int Backend::queued_audio_bytes() const {
    return stream_ ? SDL_GetAudioStreamQueued(stream_) : 0;
}

void Backend::fill_audio(Engine& engine) {
    if (!stream_) return;
    // Keep the mutable mixer and CD decoder on the simulation thread.
    const auto queued = queued_audio_bytes();
    require(queued >= 0);
    std::array<i16, 4096> samples;
    const int missing = int(samples.size()) - queued / int(sizeof(i16));
    if (missing < 2) return;
    auto pcm = std::span(samples).first(missing & ~1);
    engine.mix_audio(pcm);
    submit_pcm_s16(pcm);
}
} // namespace rd::sdl
