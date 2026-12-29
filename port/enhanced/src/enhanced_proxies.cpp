#include <rd/enhanced/enhanced_proxies.hpp>

#include <rd/core/context.hpp>

#include <cstring>

namespace rd::enhanced {

bool EnhancedVideoProxy::can_skip_race_raster(const EngineContext& ctx) noexcept {
    // LisaSystem::finish_scene advances the simulation RNG during texture
    // sampling. Keep those passes, including after a new batch of mipmaps.
    return ctx.lisa.textures.touch_iteration == 0 && !ctx.platform.race_paused &&
           !ctx.world.raster.display_dirty && ctx.world.settings.screen_size == 0 &&
           ctx.world.replay.ghost.records.empty();
}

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

void EnhancedInputProxy::release_held_core_keys() noexcept {
    forwarded_.clear();
    injected_.clear();
    injected_pressed_batch_.fill(false);
    for (unsigned code = 1; code < core_held_.size(); ++code) {
        if (core_held_[code]) {
            injected_.push_back({static_cast<u8>(code), false});
        }
    }
}

void EnhancedInputProxy::set_window_active(bool active) noexcept {
    if (!active && !core_input_blocked()) release_held_core_keys();
    window_active_ = active;
}

void EnhancedInputProxy::set_settings_open(bool open) noexcept {
    if (open == settings_open_) return;
    const bool was_blocked = core_input_blocked();
    settings_open_ = open;
    if (!was_blocked && core_input_blocked()) {
        release_held_core_keys();
    }
}

void EnhancedInputProxy::set_free_cam_active(bool active) noexcept {
    if (active == free_cam_active_) return;
    const bool was_blocked = core_input_blocked();
    free_cam_active_ = active;
    if (!was_blocked && core_input_blocked()) {
        release_held_core_keys();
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

bool EnhancedInputProxy::consume_free_cam_toggle() noexcept {
    const bool requested = free_cam_toggle_requested_;
    free_cam_toggle_requested_ = false;
    return requested;
}

bool EnhancedInputProxy::consume_debug_toggle() noexcept {
    const bool requested = debug_toggle_requested_;
    debug_toggle_requested_ = false;
    return requested;
}

bool EnhancedInputProxy::consume_screenshot_request() noexcept {
    const bool requested = screenshot_requested_;
    screenshot_requested_ = false;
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
        if (ev.pc_scancode == kScanF10) {
            if (ev.pressed && !f10_held_) {
                free_cam_toggle_requested_ = true;
            }
            f10_held_ = ev.pressed;
            continue;
        }
        if (ev.pc_scancode == kScanF11) {
            if (ev.pressed && !f11_held_) {
                debug_toggle_requested_ = true;
            }
            f11_held_ = ev.pressed;
            continue;
        }
        if (ev.pc_scancode == kScanF12) {
            if (ev.pressed && !f12_held_) {
                screenshot_requested_ = true;
            }
            f12_held_ = ev.pressed;
            continue;
        }
        if (in_race_ && block_legacy_display_keys_) {
            if (ev.pc_scancode == kScanKpPlus || ev.pc_scancode == kScanKpMinus ||
                ev.pc_scancode == kScanMinus || ev.pc_scancode == kScanEquals) {
                continue;
            }
        }
        if (core_input_blocked()) {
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
    if (!core_input_blocked() && !forwarded_.empty()) {
        out = forwarded_.front();
        forwarded_.pop_front();
        core_held_[out.pc_scancode] = out.pressed;
        return true;
    }
    injected_pressed_batch_.fill(false);
    return false;
}

bool EnhancedInputProxy::is_key_held(u8 pc_scancode) const noexcept {
    if (core_input_blocked()) return false;
    return core_held_[pc_scancode];
}

hal::AnalogAxes EnhancedInputProxy::axes(u32 device_index) const noexcept {
    if (core_input_blocked()) return {};
    return upstream_.axes(device_index);
}

} // namespace rd::enhanced
