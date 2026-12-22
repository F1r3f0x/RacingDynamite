#pragma once

#include <array>
#include <rd/core/input/keyboard.h>
#include <rd/core/hal/input.hpp>
#include <rd/core/input/menu_joystick.h>

namespace rd::input {
struct KeyState {
    bool held = false, pressed = false, repeat = false;
    u32 elapsed = 0;
};
struct Joystick {
    i32 x = 0, y = 0;
    u32 buttons = 0;
};
struct Controls {
    i32 steer = 0, throttle = 0, brake = 0;
    Joystick stick{};
};
struct MenuDevices {
    u32 page = 0;
    std::array<bool, 2> enabled{};
};
class InputState {
  public:
    explicit InputState(u32 now = 0);
    void reopen_keyboard() { rd_keyboard_reopen(&keyboard_); }
    void set_repeat(u32 delay_ms, u32 interval_ms);
    void poll(hal::IInputSource& source, u32 now, MenuDevices menu = {});
    KeyState key(u8 scan) const {
        return {rd_keyboard_held(&keyboard_, scan) != 0, keyboard_.pressed[scan] != 0,
                keyboard_.repeat[scan] != 0, keyboard_.elapsed[scan]};
    }
    bool consume_menu_flag(u8 scan) { return rd_menu_consume_flag(keyboard_.pressed, scan); }
    bool consume_press(u8 scan);
    bool consume_repeat(u8 scan);
    std::span<const u8, 64> history() const { return std::span(keyboard_.characters).first<64>(); }
    bool match_code(std::string_view code);
    Joystick joystick(u32 index) const { return index < devices_.size() ? devices_[index] : Joystick{}; }
    Controls controls(std::array<i32, 2> modes, u32 player, bool auto_accelerate = false,
                      bool reversed = false, bool mirrored = false) const;
    // Call for manual mode 2 only.
    i32 shift_manual(i32 gear);

  private:
    RdKeyboard keyboard_{};
    std::array<Joystick, 2> devices_{};
    RdMenuJoystickLatches menu_latches_{};
    u32 gear_latch_ = 0;
};
} // namespace rd::input
