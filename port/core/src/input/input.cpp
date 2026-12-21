#include <algorithm>
#include <cmath>
#include <rd/core/input/input.hpp>
#include <utility>

namespace rd::input {
namespace {
// Input_QueueCharacterNative uses scan codes, independent of the host layout.
constexpr u8 characters[] = {

    255, 255, 49,  50,  51,  52,  53,  54,  55,  56, 57, 48, 45,  61, 255, 255, 81,  87,  69,  82,  84,
    89,  85,  73,  79,  80,  123, 125, 255, 255, 65, 83, 68, 70,  71, 72,  74,  75,  76,  59,  39,  255,
    255, 92,  90,  88,  67,  86,  66,  78,  77,  44, 46, 47, 255, 42, 255, 32,  255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255, 55,  56, 57, 45, 52,  53, 54,  43,  49,  50,  51,  48,  46};
f32 bounded(f32 value, f32 minimum = 0) {
    return std::isfinite(value) ? std::clamp(value, minimum, 1.f) : 0.f;
}
} // namespace
InputState::InputState(u32 now) : epoch_(now) { history_.fill(255); }
void InputState::set_repeat(u32 delay_ms, u32 interval_ms) {
    delay_ = delay_ms;
    interval_ = interval_ms;
}
bool InputState::consume_press(u8 scan) { return std::exchange(keys_[scan].pressed, false); }
bool InputState::consume_repeat(u8 scan) { return std::exchange(keys_[scan].repeat, false); }

void InputState::poll(hal::IInputSource& source, u32 now, MenuDevices menu) {
    source.poll();
    RdMenuJoystick sticks[2]{};
    for (u32 i = 0; i < devices_.size(); ++i) {
        const auto a = source.axes(i);
        devices_[i] = {static_cast<i32>(100 * bounded(a.steer, -1)),
                       static_cast<i32>(100 * (bounded(a.brake) - bounded(a.throttle))), a.buttons};
        const auto& stick = devices_[i];
        sticks[i] = {a.present, menu.enabled[i], {i16(stick.x), i16(stick.y)},
                     {{u8(stick.buttons & 1), u8((stick.buttons >> 1) & 1)}}};
    }
    if (menu.enabled[0] || menu.enabled[1]) {
        // Menu_Tick publishes synthetic edges before Input_PollNative. They
        // do not type characters or change the physical keyboard's held bits.
        u8 presses[256]{};
        rd_menu_joysticks(sticks, &menu_latches_, menu.page, presses);
        for (unsigned scan : {1, 28, 200, 203, 205, 208})
            if (presses[scan]) keys_[scan].pressed = true;
    }
    // Input_PollNative tests signed time after unsigned wrap and emits at most one repeat.
    for (auto& key : keys_) {
        if (!key.held) continue;
        key.elapsed += now - epoch_;
        if (static_cast<i32>(key.elapsed) >= static_cast<i32>(delay_ + interval_)) {
            key.repeat = true;
            key.elapsed -= interval_;
        }
    }
    epoch_ = now;
    hal::KeyEvent event;
    for (int i = 0; i < 32 && source.pop_key_event(event); ++i) {
        const u8 scan = event.pc_scancode;
        auto& key = keys_[scan];
        if (!event.pressed) {
            key = {};
            continue;
        }
        if (!key.held) key.pressed = true;
        key.held = true;
        if (!key.elapsed) key.repeat = true;
        if (scan < std::size(characters)) {
            history_[cursor_] = history_[cursor_ + 32] = characters[scan];
            cursor_ = (cursor_ + 1) % 32;
        }
    }
}

bool InputState::match_code(std::string_view code) {
    code = code.substr(0, code.find('\0'));
    const auto matches = [](u8 ch, u8 wanted) {
        if (wanted >= 'a' && wanted <= 'z') wanted -= 32;
        return ch == wanted;
    };
    if (std::search(history_.begin(), history_.end(), code.begin(), code.end(), matches) == history_.end())
        return false;
    history_.fill(255);
    return true;
}

Controls InputState::controls(std::array<i32, 2> modes, u32 player, bool auto_accelerate, bool reversed,
                              bool mirrored) const {
    if (player >= modes.size() || modes[player] < 1 || modes[player] > 3) return {};
    const auto paired = [](i32 mode) { return mode == 1 || mode == 3; };
    const auto stick = devices_[paired(modes[0]) && paired(modes[1]) ? player : 0];
    const auto magnitude = static_cast<i32>(100. - 100. * std::cos(stick.x * 0.01 * 1.5707963267949));
    Controls out;
    out.stick = stick;
    out.steer = stick.x < 0 ? -magnitude : magnitude;
    if (reversed != mirrored) out.steer = -out.steer;
    if (modes[player] == 3) {
        out.throttle = (stick.buttons & 1) ? 100 : 0;
        out.brake = (stick.buttons & 2) ? 100 : 0;
    } else {
        out.throttle = std::max(0, -stick.y);
        out.brake = std::max(0, stick.y);
    }
    if (auto_accelerate && !out.brake) out.throttle = 100;
    return out;
}

i32 InputState::shift_manual(i32 gear) {
    const auto buttons = devices_[0].buttons & 3u;
    if ((buttons & 2) && gear_latch_ != 2 && gear > 0) {
        gear_latch_ = 2;
        --gear;
    }
    if ((buttons & 1) && gear_latch_ != 1 && gear < 2) {
        gear_latch_ = 1;
        ++gear;
    }
    if (!buttons) gear_latch_ = 0;
    return gear;
}
} // namespace rd::input
