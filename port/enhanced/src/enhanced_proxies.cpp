#include <rd/enhanced/enhanced_proxies.hpp>

#include <cstring>

namespace rd::enhanced {

bool EnhancedVideoProxy::set_mode(u32 width, u32 height) {
    mode_width_ = width;
    mode_height_ = height;
    return true;
}

void EnhancedVideoProxy::present(const hal::FrameView& frame) {
    if (suppress_race_present_ && in_race_) {
        ++suppressed_count_;
        return;
    }
    if (!frame.palette || frame.width == 0 || frame.height == 0 ||
        frame.pitch_bytes < frame.width ||
        frame.pixels.size() < static_cast<std::size_t>(frame.pitch_bytes) * frame.height) {
        return;
    }
    captured_.width = frame.width;
    captured_.height = frame.height;
    captured_.pixels.resize(static_cast<std::size_t>(frame.width) * frame.height);
    for (u32 y = 0; y < frame.height; ++y) {
        std::memcpy(captured_.pixels.data() + static_cast<std::size_t>(y) * frame.width,
                    frame.pixels.data() + static_cast<std::size_t>(y) * frame.pitch_bytes,
                    frame.width);
    }
    captured_.palette = *frame.palette;
    ++captured_.generation;
    ++present_count_;
    if (on_present_) {
        on_present_(captured_);
    }
}

void EnhancedInputProxy::set_settings_open(bool open) noexcept {
    if (open == settings_open_) return;
    settings_open_ = open;
    if (open) {
        forwarded_.clear();
        for (unsigned code = 1; code < core_held_.size(); ++code) {
            if (core_held_[code]) {
                injected_.push_back({static_cast<u8>(code), false});
            }
        }
    }
}

void EnhancedInputProxy::inject_key_tap(u8 pc_scancode) {
    if (!pc_scancode) return;
    injected_.push_back({pc_scancode, true});
    injected_.push_back({pc_scancode, false});
}

bool EnhancedInputProxy::consume_graphics_toggle() noexcept {
    const bool requested = graphics_toggle_requested_;
    graphics_toggle_requested_ = false;
    return requested;
}

bool EnhancedInputProxy::consume_settings_toggle() noexcept {
    const bool requested = settings_toggle_requested_;
    settings_toggle_requested_ = false;
    return requested;
}

bool EnhancedInputProxy::consume_perf_toggle() noexcept {
    const bool requested = perf_toggle_requested_;
    perf_toggle_requested_ = false;
    return requested;
}

void EnhancedInputProxy::poll() {
    upstream_.poll();
    hal::KeyEvent ev{};
    while (upstream_.pop_key_event(ev)) {
        if (ev.pc_scancode == kScanF1) {
            if (ev.pressed && !f1_held_) {
                graphics_toggle_requested_ = true;
            }
            f1_held_ = ev.pressed;
            continue;
        }
        if (ev.pc_scancode == kScanF2) {
            if (ev.pressed && !f2_held_) {
                settings_toggle_requested_ = true;
            }
            f2_held_ = ev.pressed;
            continue;
        }
        if (ev.pc_scancode == kScanF3) {
            if (ev.pressed && !f3_held_) {
                perf_toggle_requested_ = true;
            }
            f3_held_ = ev.pressed;
            continue;
        }
        if (in_race_ && block_legacy_display_keys_) {
            if (ev.pc_scancode == kScanKpPlus || ev.pc_scancode == kScanKpMinus ||
                ev.pc_scancode == kScanMinus || ev.pc_scancode == kScanEquals) {
                continue;
            }
        }
        if (settings_open_) {
            continue;
        }
        forwarded_.push_back(ev);
    }
}

bool EnhancedInputProxy::pop_key_event(hal::KeyEvent& out) {
    if (!injected_.empty()) {
        const auto& front = injected_.front();
        // rd_keyboard_poll clears press edges if key-down and key-up arrive in
        // the same batch. Defer the matching synthetic release to the next batch.
        if (!front.pressed && injected_pressed_batch_[front.pc_scancode]) {
            injected_pressed_batch_.fill(false);
            return false;
        }
        out = front;
        injected_.pop_front();
        core_held_[out.pc_scancode] = out.pressed;
        if (out.pressed) injected_pressed_batch_[out.pc_scancode] = true;
        return true;
    }
    if (!settings_open_ && !forwarded_.empty()) {
        out = forwarded_.front();
        forwarded_.pop_front();
        core_held_[out.pc_scancode] = out.pressed;
        return true;
    }
    injected_pressed_batch_.fill(false);
    return false;
}

bool EnhancedInputProxy::is_key_held(u8 pc_scancode) const noexcept {
    if (settings_open_) return false;
    return core_held_[pc_scancode];
}

hal::AnalogAxes EnhancedInputProxy::axes(u32 device_index) const noexcept {
    if (settings_open_) return {};
    return upstream_.axes(device_index);
}

} // namespace rd::enhanced
