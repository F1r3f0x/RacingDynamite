#include <rd/ui/focus_manager.hpp>

#include <algorithm>

namespace rd::ui {

void StickRepeater::reset() noexcept {
    x_ = AxisState{};
    y_ = AxisState{};
}

void StickRepeater::step_axis(AxisState& state, f32 value, f32 dt, UiNavAction neg_act,
                              UiNavAction pos_act, std::vector<UiNavAction>& out_actions) {
    const i32 dir = (value <= -deadzone) ? -1 : ((value >= deadzone) ? 1 : 0);
    if (dir == 0) {
        state.dir = 0;
        state.timer = 0.0f;
        state.repeating = false;
        return;
    }

    const UiNavAction act = (dir < 0) ? neg_act : pos_act;
    if (dir != state.dir) {
        state.dir = dir;
        state.timer = 0.0f;
        state.repeating = false;
        out_actions.push_back(act);
        return;
    }

    if (dt <= 0.0f) return;
    state.timer += dt;
    if (!state.repeating) {
        if (state.timer >= initial_delay) {
            state.timer -= initial_delay;
            state.repeating = true;
            out_actions.push_back(act);
        }
    }
    if (state.repeating && repeat_interval > 0.0f) {
        while (state.timer >= repeat_interval) {
            state.timer -= repeat_interval;
            out_actions.push_back(act);
        }
    }
}

void StickRepeater::update(f32 axis_x, f32 axis_y, f32 dt_seconds,
                           std::vector<UiNavAction>& out_actions) {
    step_axis(x_, axis_x, dt_seconds, UiNavAction::left, UiNavAction::right, out_actions);
    step_axis(y_, axis_y, dt_seconds, UiNavAction::up, UiNavAction::down, out_actions);
}

void FocusManager::set_items(std::span<const FocusItem> items) {
    items_.assign(items.begin(), items.end());
    reconcile_focus();
}

void FocusManager::begin_items() {
    items_.clear();
}

void FocusManager::add_item(const FocusItem& item) {
    items_.push_back(item);
}

void FocusManager::end_items() {
    reconcile_focus();
}

i32 FocusManager::find_index_by_id(u32 id) const noexcept {
    if (id == 0) return -1;
    for (std::size_t i = 0; i < items_.size(); ++i) {
        if (items_[i].id == id) return static_cast<i32>(i);
    }
    return -1;
}

i32 FocusManager::first_enabled_index() const noexcept {
    for (std::size_t i = 0; i < items_.size(); ++i) {
        if (items_[i].enabled) return static_cast<i32>(i);
    }
    return -1;
}

i32 FocusManager::step_enabled(i32 from_index, i32 delta) const noexcept {
    const i32 n = static_cast<i32>(items_.size());
    if (n <= 0) return -1;
    if (from_index < 0 || from_index >= n) {
        return first_enabled_index();
    }
    const i32 step = (delta >= 0) ? 1 : -1;
    for (i32 i = 1; i <= n; ++i) {
        const i32 cand = ((from_index + step * i) % n + n) % n;
        if (items_[static_cast<std::size_t>(cand)].enabled) {
            return cand;
        }
    }
    return -1;
}

void FocusManager::reconcile_focus() noexcept {
    if (focused_id_ != 0) {
        const i32 idx = find_index_by_id(focused_id_);
        if (idx >= 0 && items_[static_cast<std::size_t>(idx)].enabled) {
            focused_idx_ = idx;
            return;
        }
    }
    if (focused_idx_ >= 0 && focused_idx_ < static_cast<i32>(items_.size()) &&
        items_[static_cast<std::size_t>(focused_idx_)].enabled) {
        focused_id_ = items_[static_cast<std::size_t>(focused_idx_)].id;
        return;
    }
    const i32 first = first_enabled_index();
    focused_idx_ = first;
    focused_id_ = (first >= 0) ? items_[static_cast<std::size_t>(first)].id : 0u;
}

void FocusManager::set_focused_index(i32 index) {
    if (index < 0 || index >= static_cast<i32>(items_.size())) return;
    if (!items_[static_cast<std::size_t>(index)].enabled) return;
    focused_idx_ = index;
    focused_id_ = items_[static_cast<std::size_t>(index)].id;
}

void FocusManager::set_focused_id(u32 id) {
    const i32 idx = find_index_by_id(id);
    if (idx >= 0 && items_[static_cast<std::size_t>(idx)].enabled) {
        focused_idx_ = idx;
        focused_id_ = id;
    }
}

FocusUpdateResult FocusManager::process(const UiInputFrame& input,
                                        const std::function<bool(u32)>& is_pointer_over) {
    FocusUpdateResult res{};
    reconcile_focus();
    const u32 initial_focused = focused_id_;

    auto move_focus = [&](i32 delta) {
        const i32 next = step_enabled(focused_idx_, delta);
        if (next >= 0 && next != focused_idx_) {
            focused_idx_ = next;
            focused_id_ = items_[static_cast<std::size_t>(next)].id;
        }
    };

    for (const UiNavAction act : input.actions) {
        switch (act) {
        case UiNavAction::up:
        case UiNavAction::tab_prev:
            move_focus(-1);
            break;
        case UiNavAction::down:
        case UiNavAction::tab_next:
            move_focus(+1);
            break;
        case UiNavAction::left:
            if (focused_idx_ >= 0 &&
                items_[static_cast<std::size_t>(focused_idx_)].accepts_horizontal) {
                res.horizontal_delta -= 1;
            } else if (horizontal_moves_focus_) {
                move_focus(-1);
            }
            break;
        case UiNavAction::right:
            if (focused_idx_ >= 0 &&
                items_[static_cast<std::size_t>(focused_idx_)].accepts_horizontal) {
                res.horizontal_delta += 1;
            } else if (horizontal_moves_focus_) {
                move_focus(+1);
            }
            break;
        case UiNavAction::confirm:
            if (focused_idx_ >= 0 && items_[static_cast<std::size_t>(focused_idx_)].enabled) {
                res.activated_id = focused_id_;
            }
            break;
        case UiNavAction::back:
            res.back_pressed = true;
            break;
        default:
            break;
        }
    }

    if (is_pointer_over) {
        i32 hit_enabled_idx = -1;
        for (std::size_t i = 0; i < items_.size(); ++i) {
            if (!items_[i].enabled || items_[i].id == 0) continue;
            if (is_pointer_over(items_[i].id)) {
                hit_enabled_idx = static_cast<i32>(i);
                break;
            }
        }
        hovered_id_ =
            (hit_enabled_idx >= 0) ? items_[static_cast<std::size_t>(hit_enabled_idx)].id : 0u;

        if (hit_enabled_idx >= 0) {
            if (input.mouse_moved || input.mouse_pressed) {
                focused_idx_ = hit_enabled_idx;
                focused_id_ = items_[static_cast<std::size_t>(hit_enabled_idx)].id;
            }
            if (input.mouse_pressed) {
                res.activated_id = focused_id_;
            }
        } else if (input.mouse_pressed) {
            res.clicked_outside = true;
        }
    } else {
        hovered_id_ = 0u;
    }

    res.focus_changed = (focused_id_ != initial_focused);
    return res;
}

} // namespace rd::ui
