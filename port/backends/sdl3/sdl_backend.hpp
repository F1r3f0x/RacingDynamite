#pragma once
#include <SDL3/SDL.h>
#include <deque>
#include <rd/core/engine.hpp>
#include <rd/core/hal/game_time.h>

namespace rd::sdl {
struct GamepadUiHints {
    bool results_advance = false; // Championship results boards (pages 1..6, not paused)
    bool confirm_prompt = false;  // Pause Quit/Restart Y/N or post-race Play Again Y/N
    u8 confirm_yes_scan = 21;     // Localized Yes scancode (EN=21, DE/SE=36, ES/IT=31, FR=24)
};

class Backend final : public hal::IClock,
                      public hal::IInputSource,
                      public hal::IVideoOutput,
                      public hal::IAudioOutput {
  public:
    Backend() = default;
    Backend(const Backend&) = delete;
    Backend& operator=(const Backend&) = delete;
    ~Backend() override;
    bool open();
    bool begin_frame();
    const char* renderer_name() const { return SDL_GetRendererName(renderer_); }
    hal::INetworkTransport::Setup network_dialog(std::string& endpoint, bool retry);
    u64 monotonic_ms() const noexcept override;
    u64 monotonic_ns() const noexcept override { return SDL_GetTicksNS(); }
    bool set_mode(u32 width, u32 height) override;
    void present(const hal::FrameView& frame) override;
    void poll() override;
    bool pop_key_event(hal::KeyEvent& event) override;
    bool is_key_held(u8 scan) const noexcept override { return effective_keys_[scan]; }
    hal::AnalogAxes axes(u32 index) const noexcept override;
    bool has_gamepad(u32 index) const noexcept;
    void set_gamepad_ui_hints(GamepadUiHints hints) noexcept { ui_hints_ = hints; }
    bool quit_requested() const noexcept override { return quit_; }
    u32 sample_rate() const noexcept override { return 44100; }
    void submit_pcm_s16(std::span<const i16> pcm) override;
    void discard_queued_audio() override;
    bool audio_available() const { return stream_ != nullptr; }
    int queued_audio_bytes() const;
    void fill_audio(Engine& engine) override;

  private:
    SDL_Window* window_ = nullptr;
    SDL_Renderer* renderer_ = nullptr;
    SDL_Texture* texture_ = nullptr;
    SDL_AudioStream* stream_ = nullptr;
    u32 width_ = 0, height_ = 0;
    void pump_events();
    void release_keyboard();
    void sync_key(u8 code);
    void recompute_pad_keys();
    void attach_device(SDL_JoystickID id);
    void device_event(const SDL_Event& event);
    hal::INetworkTransport::Setup edit_endpoint(std::string& endpoint, bool retry);
    bool join_ = false;
    bool quit_ = false, active_ = true, input_ready_ = false;
    long long start_counter_ = 0, frequency_ = 0;
    mutable RdGameClock clock_{};
    mutable u64 epoch_ = 0;
    std::array<bool, 2> fullscreen_chord_{};
    std::array<bool, 256> keys_{};
    std::array<bool, 256> pad_keys_{};
    std::array<bool, 256> effective_keys_{};
    GamepadUiHints ui_hints_{};
    std::deque<hal::KeyEvent> events_;
    struct Device {
        SDL_JoystickID id = 0;
        SDL_Gamepad* pad = nullptr;
        SDL_Joystick* stick = nullptr;
        std::array<u8, SDL_GAMEPAD_BUTTON_COUNT> button_scans{};
        bool suppress_b0_until_release = false;
        bool suppress_b1_until_release = false;
        void close();
    };
    std::array<Device, 2> devices_{};
};
} // namespace rd::sdl
