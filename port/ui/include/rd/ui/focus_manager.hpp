#ifndef RD_UI_FOCUS_MANAGER_HPP
#define RD_UI_FOCUS_MANAGER_HPP

#include <rd/core/types.hpp>

#include <functional>
#include <span>
#include <string>
#include <vector>

namespace rd::ui {

enum class UiNavAction : u8 {
    none = 0,
    up,
    down,
    left,
    right,
    tab_next,
    tab_prev,
    confirm,
    back,
    backspace,
    delete_key,
    home,
    end,
};

struct UiInputFrame {
    std::vector<UiNavAction> actions;
    std::string text_input;
    f32 mouse_x = -1.0f;
    f32 mouse_y = -1.0f;
    bool mouse_moved = false;
    bool mouse_down = false;
    bool mouse_pressed = false;
    bool mouse_released = false;
    f32 wheel_x = 0.0f;
    f32 wheel_y = 0.0f;
    f32 dt_seconds = 1.0f / 60.0f;
    bool quit_requested = false;
    bool gamepad_connected = false;
    bool alt_f4 = false;

    void clear_frame_edges() {
        actions.clear();
        text_input.clear();
        mouse_moved = false;
        mouse_pressed = false;
        mouse_released = false;
        wheel_x = 0.0f;
        wheel_y = 0.0f;
        quit_requested = false;
        alt_f4 = false;
    }
};

class StickRepeater {
  public:
    f32 deadzone = 0.5f;
    f32 initial_delay = 0.38f;
    f32 repeat_interval = 0.11f;

    void update(f32 axis_x, f32 axis_y, f32 dt_seconds, std::vector<UiNavAction>& out_actions);
    void reset() noexcept;

  private:
    struct AxisState {
        i32 dir = 0;
        f32 timer = 0.0f;
        bool repeating = false;
    };

    void step_axis(AxisState& state, f32 value, f32 dt, UiNavAction neg_act, UiNavAction pos_act,
                   std::vector<UiNavAction>& out_actions);

    AxisState x_{};
    AxisState y_{};
};

struct FocusItem {
    u32 id = 0;
    bool enabled = true;
    bool accepts_horizontal = false;
    bool accepts_text = false;
};

struct FocusUpdateResult {
    bool focus_changed = false;
    u32 activated_id = 0;
    i32 horizontal_delta = 0;
    bool back_pressed = false;
    bool clicked_outside = false;
};

class FocusManager {
  public:
    void set_items(std::span<const FocusItem> items);
    void begin_items();
    void add_item(const FocusItem& item);
    void end_items();

    void set_focused_index(i32 index);
    void set_focused_id(u32 id);
    void set_horizontal_moves_focus(bool enable) noexcept { horizontal_moves_focus_ = enable; }

    i32 focused_index() const noexcept { return focused_idx_; }
    u32 focused_id() const noexcept { return focused_id_; }
    u32 hovered_id() const noexcept { return hovered_id_; }
    bool is_focused(u32 id) const noexcept { return id != 0 && focused_id_ == id; }
    bool is_hovered(u32 id) const noexcept { return id != 0 && hovered_id_ == id; }
    std::span<const FocusItem> items() const noexcept { return items_; }

    FocusUpdateResult process(const UiInputFrame& input,
                              const std::function<bool(u32)>& is_pointer_over = nullptr);

  private:
    i32 find_index_by_id(u32 id) const noexcept;
    i32 first_enabled_index() const noexcept;
    i32 step_enabled(i32 from_index, i32 delta) const noexcept;
    void reconcile_focus() noexcept;

    std::vector<FocusItem> items_;
    i32 focused_idx_ = -1;
    u32 focused_id_ = 0;
    u32 hovered_id_ = 0;
    bool horizontal_moves_focus_ = false;
};

} // namespace rd::ui

#endif // RD_UI_FOCUS_MANAGER_HPP
