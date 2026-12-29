#ifndef RD_ENHANCED_PROXIES_HPP
#define RD_ENHANCED_PROXIES_HPP

#include <rd/core/hal/input.hpp>
#include <rd/core/hal/video.hpp>
#include <rd/core/types.hpp>

#include <array>
#include <deque>
#include <functional>
#include <vector>

namespace rd {
struct EngineContext;
}

namespace rd::enhanced {

struct CapturedFrame {
    u32 width = 0;
    u32 height = 0;
    std::vector<u8> pixels;
    hal::Palette256 palette{};
    u64 generation = 0;
};

class EnhancedVideoProxy final : public hal::IVideoOutput {
  public:
    using PresentCallback = std::function<void(const CapturedFrame&)>;

    bool set_mode(u32 width, u32 height) override;
    void present(const hal::FrameView& frame) override;

    static bool can_skip_race_raster(const EngineContext& ctx) noexcept;
    void set_in_race(bool in_race) noexcept { in_race_ = in_race; }
    void set_suppress_race_present(bool suppress) noexcept { suppress_race_present_ = suppress; }
    void set_on_present(PresentCallback cb) { on_present_ = std::move(cb); }

    const CapturedFrame& last_frame() const noexcept { return captured_; }
    u32 mode_width() const noexcept { return mode_width_; }
    u32 mode_height() const noexcept { return mode_height_; }
    u64 present_count() const noexcept { return present_count_; }
    u64 suppressed_count() const noexcept { return suppressed_count_; }

  private:
    u32 mode_width_ = 0;
    u32 mode_height_ = 0;
    bool in_race_ = false;
    bool suppress_race_present_ = false;
    u64 present_count_ = 0;
    u64 suppressed_count_ = 0;
    CapturedFrame captured_{};
    PresentCallback on_present_{};
};

class EnhancedInputProxy final : public hal::IInputSource {
  public:
    static constexpr u8 kScanEsc = 1;
    static constexpr u8 kScanMinus = 12;
    static constexpr u8 kScanEquals = 13;
    static constexpr u8 kScanEnter = 28;
    static constexpr u8 kScanF1 = 59;
    static constexpr u8 kScanF2 = 60;
    static constexpr u8 kScanF3 = 61;
    static constexpr u8 kScanF10 = 68;
    static constexpr u8 kScanF11 = 87;
    static constexpr u8 kScanF12 = 88;
    static constexpr u8 kScanKpMinus = 74;
    static constexpr u8 kScanKpPlus = 78;
    static constexpr u8 kScanUp = 200;
    static constexpr u8 kScanLeft = 203;
    static constexpr u8 kScanRight = 205;
    static constexpr u8 kScanDown = 208;

    explicit EnhancedInputProxy(hal::IInputSource& upstream) noexcept : upstream_(upstream) {}

    void set_in_race(bool in_race) noexcept { in_race_ = in_race; }
    void set_block_legacy_display_keys(bool block) noexcept { block_legacy_display_keys_ = block; }
    void set_settings_open(bool open) noexcept;
    void set_free_cam_active(bool active) noexcept;
    void set_window_active(bool active) noexcept;

    void inject_key_tap(u8 pc_scancode);
    bool has_injected_events() const noexcept { return !injected_.empty(); }
    bool consume_graphics_toggle() noexcept;
    bool consume_settings_toggle() noexcept;
    bool consume_perf_toggle() noexcept;
    bool consume_free_cam_toggle() noexcept;
    bool consume_debug_toggle() noexcept;
    bool consume_screenshot_request() noexcept;

    void poll() override;
    bool pop_key_event(hal::KeyEvent& out) override;
    bool is_key_held(u8 pc_scancode) const noexcept override;
    hal::AnalogAxes axes(u32 device_index) const noexcept override;
    bool quit_requested() const noexcept override { return upstream_.quit_requested(); }

  private:
    hal::IInputSource& upstream_;
    bool in_race_ = false;
    bool block_legacy_display_keys_ = true;
    bool settings_open_ = false;
    bool free_cam_active_ = false;
    bool window_active_ = true;
    bool f1_held_ = false;
    bool graphics_toggle_requested_ = false;
    bool f2_held_ = false;
    bool settings_toggle_requested_ = false;
    bool f3_held_ = false;
    bool perf_toggle_requested_ = false;
    bool f10_held_ = false;
    bool free_cam_toggle_requested_ = false;
    bool f11_held_ = false;
    bool debug_toggle_requested_ = false;
    bool f12_held_ = false;
    bool screenshot_requested_ = false;

    bool core_input_blocked() const noexcept {
        return settings_open_ || free_cam_active_ || !window_active_;
    }
    void release_held_core_keys() noexcept;
    std::array<bool, 256> core_held_{};
    std::array<bool, 256> injected_pressed_batch_{};
    std::deque<hal::KeyEvent> injected_;
    std::deque<hal::KeyEvent> forwarded_;
};

} // namespace rd::enhanced

#endif // RD_ENHANCED_PROXIES_HPP
