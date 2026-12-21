#include <algorithm>
#include <cmath>
#include <rd/core/input/input.hpp>

namespace rd::input {
namespace {
f32 bounded(f32 value, f32 minimum = 0) {
    return std::isfinite(value) ? std::clamp(value, minimum, 1.f) : 0.f;
}
} // namespace
InputState::InputState(u32 now) {
    rd_keyboard_reset_callbacks(&keyboard_);
    keyboard_.epoch = now;
    set_repeat(400, 50);
    std::fill_n(keyboard_.characters, 64, u8(255));
}
void InputState::set_repeat(u32 delay_ms, u32 interval_ms) {
    keyboard_.delay = delay_ms;
    keyboard_.interval = interval_ms;
}
bool InputState::consume_press(u8 scan) { return rd_keyboard_press(&keyboard_, scan); }
bool InputState::consume_repeat(u8 scan) { return rd_keyboard_repeat(&keyboard_, scan); }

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
        rd_menu_joysticks(sticks, &menu_latches_, menu.page, keyboard_.pressed);
    }
    RdKeyRecord records[32];
    hal::KeyEvent event;
    int count = 0;
    while (count < 32 && source.pop_key_event(event))
        records[count++] = {event.pc_scancode, event.pressed ? 0x80u : 0u};
    rd_keyboard_poll(&keyboard_, now, records, count);
}

bool InputState::match_code(std::string_view code) {
    code = code.substr(0, code.find('\0'));
    if (code.size() > 64) return false;
    char text[65]{};
    std::copy(code.begin(), code.end(), text);
    return rd_keyboard_match(&keyboard_, text) >= 0;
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
