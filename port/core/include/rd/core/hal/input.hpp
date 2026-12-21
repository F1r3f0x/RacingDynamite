#ifndef RD_CORE_HAL_INPUT_HPP
#define RD_CORE_HAL_INPUT_HPP

#include <rd/core/types.hpp>

namespace rd::hal {

struct KeyEvent {
    u8 pc_scancode = 0;
    bool pressed = false;
};

struct AnalogAxes {
    f32 steer = 0.0f;    // -1.0 (left) .. +1.0 (right)
    f32 throttle = 0.0f; // 0.0 .. 1.0
    f32 brake = 0.0f;    // 0.0 .. 1.0
    u32 buttons = 0;
    bool present = false;
};

class IInputSource {
public:
    virtual ~IInputSource() = default;

    virtual void poll() = 0;
    virtual bool pop_key_event(KeyEvent& out) = 0;
    virtual bool is_key_held(u8 pc_scancode) const noexcept = 0;
    virtual AnalogAxes axes(u32 device_index) const noexcept = 0;
    virtual bool quit_requested() const noexcept = 0;
};

} // namespace rd::hal

#endif // RD_CORE_HAL_INPUT_HPP
