#include <rd/ui/ignition_menu.hpp>

#include <algorithm>
#include <cctype>
#include <charconv>
#include <cmath>

namespace rd::ui {
namespace {

constexpr std::size_t kInvalidPage = static_cast<std::size_t>(-1);

bool is_allowed_text_char(const MenuItem& item, char ch) noexcept {
    const unsigned char uch = static_cast<unsigned char>(ch);
    if (item.digits_only) {
        return std::isdigit(uch) != 0;
    }
    if (item.ipv4_filter) {
        return std::isdigit(uch) != 0 || ch == '.';
    }
    return uch >= 32u && uch <= 126u;
}

i32 clamp_step_value(i32 value, i32 lo, i32 hi, i32 step) noexcept {
    if (hi < lo) return lo;
    const i32 s = step > 0 ? step : 1;
    i32 clamped = std::clamp(value, lo, hi);
    if (s > 1) {
        const i32 offset = clamped - lo;
        const i32 snapped = ((offset + s / 2) / s) * s;
        clamped = std::clamp(lo + snapped, lo, hi);
    }
    return clamped;
}

} // namespace

bool MenuItem::has_value_band() const noexcept {
    switch (kind) {
    case MenuItemKind::cycler:
    case MenuItemKind::toggle:
    case MenuItemKind::number_field:
    case MenuItemKind::text_field:
    case MenuItemKind::slider:
    case MenuItemKind::reorderable_toggle:
    case MenuItemKind::key_binder:
        return true;
    case MenuItemKind::subpage:
    case MenuItemKind::action:
    case MenuItemKind::confirm_action:
        return false;
    }
    return false;
}

std::string MenuItem::display_value() const {
    switch (kind) {
    case MenuItemKind::cycler:
        if (options.empty()) return {};
        return options[static_cast<std::size_t>(
            std::clamp<i32>(selected_option, 0, static_cast<i32>(options.size()) - 1))];
    case MenuItemKind::toggle:
    case MenuItemKind::reorderable_toggle:
        return bool_value ? on_label : off_label;
    case MenuItemKind::number_field:
        return std::to_string(int_value);
    case MenuItemKind::slider:
        return std::to_string(int_value) + slider_suffix;
    case MenuItemKind::text_field:
        return text_value.empty() ? placeholder : text_value;
    case MenuItemKind::key_binder:
        return text_value.empty() ? "NONE" : text_value;
    case MenuItemKind::subpage:
    case MenuItemKind::action:
    case MenuItemKind::confirm_action:
        return {};
    }
    return {};
}

f32 MenuItem::slider_normalized() const noexcept {
    if (int_max <= int_min) return 0.0f;
    return std::clamp(static_cast<f32>(int_value - int_min) /
                          static_cast<f32>(int_max - int_min),
                      0.0f, 1.0f);
}

bool MenuPage::uses_two_columns() const noexcept {
    if (two_column) return true;
    for (const auto& item : items) {
        if (item.has_value_band()) return true;
    }
    return false;
}

void IgnitionMenuController::clear() {
    pages_.clear();
    stack_.clear();
    editing_ = false;
    binding_key_ = false;
    edit_buf_.clear();
    in_confirm_ = false;
    confirm_prompt_.clear();
    confirm_action_id_.clear();
    confirm_selected_ = 1;
}

std::size_t IgnitionMenuController::find_page_index(std::string_view id) const noexcept {
    for (std::size_t i = 0; i < pages_.size(); ++i) {
        if (pages_[i].id == id) return i;
    }
    return kInvalidPage;
}

i32 IgnitionMenuController::first_enabled_index(const MenuPage& page, i32 start) const noexcept {
    const i32 n = static_cast<i32>(page.items.size());
    if (n <= 0) return 0;
    const i32 s = std::clamp(start, 0, n - 1);
    for (i32 i = s; i < n; ++i) {
        if (page.items[static_cast<std::size_t>(i)].enabled) return i;
    }
    for (i32 i = 0; i < s; ++i) {
        if (page.items[static_cast<std::size_t>(i)].enabled) return i;
    }
    return 0;
}

void IgnitionMenuController::set_pages(std::vector<MenuPage> pages, std::string_view root_page_id) {
    clear();
    pages_ = std::move(pages);
    if (pages_.empty()) return;
    std::size_t root = find_page_index(root_page_id);
    if (root == kInvalidPage) root = 0;
    stack_.push_back({root, first_enabled_index(pages_[root])});
}

MenuPage* IgnitionMenuController::find_page(std::string_view id) noexcept {
    const std::size_t idx = find_page_index(id);
    return idx == kInvalidPage ? nullptr : &pages_[idx];
}

const MenuPage* IgnitionMenuController::find_page(std::string_view id) const noexcept {
    const std::size_t idx = find_page_index(id);
    return idx == kInvalidPage ? nullptr : &pages_[idx];
}

MenuPage* IgnitionMenuController::current_page() noexcept {
    if (stack_.empty()) return nullptr;
    return &pages_[stack_.back().page_idx];
}

const MenuPage* IgnitionMenuController::current_page() const noexcept {
    if (stack_.empty()) return nullptr;
    return &pages_[stack_.back().page_idx];
}

i32 IgnitionMenuController::selected_index() const noexcept {
    if (in_confirm_) return confirm_selected_;
    if (stack_.empty()) return 0;
    return stack_.back().selected;
}

i32 IgnitionMenuController::max_visible_rows() const noexcept {
    const auto* page = current_page();
    if (page && page->max_visible_rows > 0) return page->max_visible_rows;
    return kMaxVisibleRows;
}

i32 IgnitionMenuController::current_subpage() const noexcept {
    if (in_confirm_) return 0;
    const auto* page = current_page();
    if (!page || page->items.empty()) return 0;
    const i32 max_rows = max_visible_rows();
    return std::clamp<i32>(stack_.back().selected / max_rows, 0, subpage_count() - 1);
}

i32 IgnitionMenuController::subpage_count() const noexcept {
    if (in_confirm_) return 1;
    const auto* page = current_page();
    if (!page || page->items.empty()) return 1;
    const i32 max_rows = max_visible_rows();
    return std::max<i32>(1, (static_cast<i32>(page->items.size()) + max_rows - 1) / max_rows);
}

std::string_view IgnitionMenuController::focused_tooltip() const noexcept {
    if (in_confirm_) return {};
    const auto* page = current_page();
    if (!page || page->items.empty()) return {};
    const i32 sel = selected_index();
    if (sel < 0 || sel >= static_cast<i32>(page->items.size())) return {};
    return page->items[static_cast<std::size_t>(sel)].tooltip;
}

std::string IgnitionMenuController::confirm_prompt_text() const {
    return in_confirm_ ? confirm_prompt_ : std::string{};
}

void IgnitionMenuController::select_index(i32 index) {
    if (in_confirm_) {
        if (index == 0 || index == 1) confirm_selected_ = index;
        return;
    }
    auto* page = current_page();
    if (!page || index < 0 || index >= static_cast<i32>(page->items.size())) return;
    if (!page->items[static_cast<std::size_t>(index)].enabled) return;
    if (editing_ && index != stack_.back().selected) {
        editing_ = false;
        edit_buf_.clear();
    }
    if (binding_key_ && index != stack_.back().selected) {
        binding_key_ = false;
    }
    stack_.back().selected = index;
}

bool IgnitionMenuController::push_page(std::string_view page_id) {
    const std::size_t idx = find_page_index(page_id);
    if (idx == kInvalidPage) return false;
    editing_ = false;
    binding_key_ = false;
    edit_buf_.clear();
    in_confirm_ = false;
    confirm_prompt_.clear();
    confirm_action_id_.clear();
    stack_.push_back({idx, first_enabled_index(pages_[idx])});
    return true;
}

bool IgnitionMenuController::pop_page() {
    editing_ = false;
    binding_key_ = false;
    edit_buf_.clear();
    if (in_confirm_) {
        in_confirm_ = false;
        confirm_prompt_.clear();
        confirm_action_id_.clear();
        return true;
    }
    if (stack_.size() <= 1) return false;
    stack_.pop_back();
    return true;
}

void IgnitionMenuController::move_selection(i32 delta) {
    auto* page = current_page();
    if (!page || page->items.empty()) return;
    const i32 n = static_cast<i32>(page->items.size());
    i32 cur = std::clamp(stack_.back().selected, 0, n - 1);
    for (i32 i = 0; i < n; ++i) {
        cur = (cur + delta + n) % n;
        if (page->items[static_cast<std::size_t>(cur)].enabled) {
            stack_.back().selected = cur;
            return;
        }
    }
}

MenuStepEvent IgnitionMenuController::begin_edit(MenuItem& item) {
    MenuStepEvent ev{};
    editing_ = true;
    if (item.kind == MenuItemKind::number_field) {
        edit_buf_ = std::to_string(item.int_value);
    } else {
        edit_buf_ = item.text_value;
    }
    ev.editing_started = true;
    ev.item_id = item.id;
    ev.sound = MenuSoundEvent::confirm;
    return ev;
}

MenuStepEvent IgnitionMenuController::commit_edit() {
    MenuStepEvent ev{};
    editing_ = false;
    ev.editing_ended = true;
    auto* page = current_page();
    if (!page || stack_.back().selected < 0 ||
        stack_.back().selected >= static_cast<i32>(page->items.size())) {
        edit_buf_.clear();
        return ev;
    }
    auto& item = page->items[static_cast<std::size_t>(stack_.back().selected)];
    ev.item_id = item.id;
    if (item.kind == MenuItemKind::number_field) {
        i32 parsed = 0;
        const char* end = edit_buf_.data() + edit_buf_.size();
        const auto rc = std::from_chars(edit_buf_.data(), end, parsed);
        edit_buf_.clear();
        if (rc.ec != std::errc{} || rc.ptr != end) {
            ev.sound = MenuSoundEvent::error;
            ev.notice_text = "INVALID NUMBER";
            return ev;
        }
        const i32 next = (item.int_min <= item.int_max)
                             ? std::clamp(parsed, item.int_min, item.int_max)
                             : parsed;
        ev.value_changed = (next != item.int_value);
        item.int_value = next;
        ev.sound = MenuSoundEvent::confirm;
        return ev;
    }
    if (item.kind == MenuItemKind::text_field) {
        ev.value_changed = (edit_buf_ != item.text_value);
        item.text_value = edit_buf_;
        edit_buf_.clear();
        ev.sound = MenuSoundEvent::confirm;
        return ev;
    }
    edit_buf_.clear();
    return ev;
}

MenuStepEvent IgnitionMenuController::cancel_edit() {
    MenuStepEvent ev{};
    editing_ = false;
    binding_key_ = false;
    edit_buf_.clear();
    ev.editing_ended = true;
    ev.sound = MenuSoundEvent::confirm;
    return ev;
}

MenuStepEvent IgnitionMenuController::adjust_item(i32 index, i32 delta) {
    MenuStepEvent ev{};
    auto* page = current_page();
    if (!page || index < 0 || index >= static_cast<i32>(page->items.size())) return ev;
    auto& item = page->items[static_cast<std::size_t>(index)];
    if (!item.enabled) {
        ev.sound = MenuSoundEvent::error;
        return ev;
    }
    ev.item_id = item.id;

    switch (item.kind) {
    case MenuItemKind::cycler:
        if (!item.options.empty()) {
            const i32 n = static_cast<i32>(item.options.size());
            const i32 next = ((item.selected_option % n) + n + (delta % n) + n) % n;
            ev.value_changed = (next != item.selected_option);
            item.selected_option = next;
            ev.sound = MenuSoundEvent::move;
        }
        break;
    case MenuItemKind::toggle:
    case MenuItemKind::reorderable_toggle:
        item.bool_value = !item.bool_value;
        ev.value_changed = true;
        ev.sound = MenuSoundEvent::move;
        break;
    case MenuItemKind::number_field:
    case MenuItemKind::slider: {
        const i32 step = item.int_step > 0 ? item.int_step : 1;
        const i32 next = (item.int_min <= item.int_max)
                             ? std::clamp(item.int_value + delta * step, item.int_min, item.int_max)
                             : item.int_value;
        if (next != item.int_value) {
            item.int_value = next;
            ev.value_changed = true;
            ev.sound = MenuSoundEvent::move;
        } else {
            ev.sound = MenuSoundEvent::error;
        }
        break;
    }
    default:
        break;
    }
    return ev;
}

MenuStepEvent IgnitionMenuController::handle_confirm_prompt_command(MenuCommand cmd) {
    MenuStepEvent ev{};
    switch (cmd) {
    case MenuCommand::up:
    case MenuCommand::down:
    case MenuCommand::left:
    case MenuCommand::right:
        confirm_selected_ = (confirm_selected_ == 0) ? 1 : 0;
        ev.sound = MenuSoundEvent::move;
        break;
    case MenuCommand::confirm: {
        const bool accepted = (confirm_selected_ == 0);
        const std::string action = confirm_action_id_;
        in_confirm_ = false;
        confirm_prompt_.clear();
        confirm_action_id_.clear();
        confirm_selected_ = 1;
        ev.page_changed = true;
        ev.sound = MenuSoundEvent::confirm;
        if (accepted) {
            ev.action_triggered = true;
            ev.action_id = action;
            ev.item_id = action;
        }
        break;
    }
    case MenuCommand::back:
        in_confirm_ = false;
        confirm_prompt_.clear();
        confirm_action_id_.clear();
        confirm_selected_ = 1;
        ev.page_changed = true;
        ev.sound = MenuSoundEvent::confirm;
        break;
    default:
        break;
    }
    return ev;
}

MenuStepEvent IgnitionMenuController::handle_command(MenuCommand cmd) {
    MenuStepEvent ev{};
    if (in_confirm_) return handle_confirm_prompt_command(cmd);

    auto* page = current_page();
    if (!page || page->items.empty()) {
        if (cmd == MenuCommand::back) {
            ev.closed = true;
            ev.sound = MenuSoundEvent::confirm;
        }
        return ev;
    }

    if (binding_key_) {
        if (cmd == MenuCommand::back) {
            return cancel_edit();
        }
        return ev;
    }

    if (editing_) {
        switch (cmd) {
        case MenuCommand::backspace:
            if (!edit_buf_.empty()) edit_buf_.pop_back();
            return ev;
        case MenuCommand::confirm:
            return commit_edit();
        case MenuCommand::back:
            return cancel_edit();
        default:
            return ev;
        }
    }

    const i32 sel = std::clamp(stack_.back().selected, 0, static_cast<i32>(page->items.size()) - 1);
    stack_.back().selected = sel;
    auto& item = page->items[static_cast<std::size_t>(sel)];

    switch (cmd) {
    case MenuCommand::up:
        move_selection(-1);
        ev.sound = MenuSoundEvent::move;
        return ev;
    case MenuCommand::down:
        move_selection(1);
        ev.sound = MenuSoundEvent::move;
        return ev;
    case MenuCommand::page_prev:
        if (subpage_count() > 1) {
            const i32 prev = (current_subpage() - 1 + subpage_count()) % subpage_count();
            stack_.back().selected = first_enabled_index(*page, prev * max_visible_rows());
            ev.sound = MenuSoundEvent::move;
        }
        return ev;
    case MenuCommand::page_next:
        if (subpage_count() > 1) {
            const i32 next = (current_subpage() + 1) % subpage_count();
            stack_.back().selected = first_enabled_index(*page, next * max_visible_rows());
            ev.sound = MenuSoundEvent::move;
        }
        return ev;
    case MenuCommand::reorder_up:
        return reorder_item(sel, -1);
    case MenuCommand::reorder_down:
        return reorder_item(sel, 1);
    case MenuCommand::left:
        if (item.kind == MenuItemKind::reorderable_toggle) {
            return reorder_item(sel, -1);
        }
        return adjust_item(sel, -1);
    case MenuCommand::right:
        if (item.kind == MenuItemKind::reorderable_toggle) {
            return reorder_item(sel, 1);
        }
        return adjust_item(sel, 1);
    case MenuCommand::confirm:
        if (!item.enabled) {
            ev.sound = MenuSoundEvent::error;
            return ev;
        }
        ev.item_id = item.id;
        switch (item.kind) {
        case MenuItemKind::subpage:
            if (push_page(item.target_page_id)) {
                ev.page_changed = true;
                ev.sound = MenuSoundEvent::confirm;
            } else {
                ev.sound = MenuSoundEvent::error;
            }
            return ev;
        case MenuItemKind::action:
            ev.action_triggered = true;
            ev.action_id = item.id;
            ev.sound = MenuSoundEvent::confirm;
            return ev;
        case MenuItemKind::confirm_action:
            in_confirm_ = true;
            confirm_prompt_ =
                item.confirm_prompt.empty() ? "ARE YOU SURE?" : item.confirm_prompt;
            confirm_action_id_ = item.id;
            confirm_selected_ = 1; // Safe default: NO
            ev.page_changed = true;
            ev.sound = MenuSoundEvent::confirm;
            return ev;
        case MenuItemKind::cycler:
        case MenuItemKind::toggle:
        case MenuItemKind::reorderable_toggle:
            return adjust_item(sel, 1);
        case MenuItemKind::number_field:
        case MenuItemKind::text_field:
            return begin_edit(item);
        case MenuItemKind::key_binder:
            binding_key_ = true;
            ev.editing_started = true;
            ev.sound = MenuSoundEvent::confirm;
            return ev;
        case MenuItemKind::slider:
            return adjust_item(sel, 1);
        }
        break;
    case MenuCommand::back:
        if (stack_.size() > 1) {
            pop_page();
            ev.page_changed = true;
        } else {
            ev.closed = true;
        }
        ev.sound = MenuSoundEvent::confirm;
        return ev;
    case MenuCommand::backspace:
        return ev;
    }
    return ev;
}

MenuStepEvent IgnitionMenuController::handle_text_char(char ch) {
    MenuStepEvent ev{};
    if (!editing_ || in_confirm_) return ev;
    auto* page = current_page();
    if (!page || stack_.back().selected < 0 ||
        stack_.back().selected >= static_cast<i32>(page->items.size())) {
        return ev;
    }
    const auto& item = page->items[static_cast<std::size_t>(stack_.back().selected)];
    const std::size_t limit = item.max_length > 0 ? item.max_length : 24u;
    if (edit_buf_.size() < limit && is_allowed_text_char(item, ch)) {
        edit_buf_.push_back(ch);
    }
    return ev;
}

MenuStepEvent IgnitionMenuController::handle_key_bind_capture(std::string_view key_name,
                                                              bool conflict) {
    MenuStepEvent ev{};
    if (!binding_key_ || in_confirm_) return ev;
    auto* page = current_page();
    if (!page || stack_.back().selected < 0 ||
        stack_.back().selected >= static_cast<i32>(page->items.size())) {
        binding_key_ = false;
        return ev;
    }
    auto& item = page->items[static_cast<std::size_t>(stack_.back().selected)];
    ev.item_id = item.id;
    if (conflict) {
        ev.sound = MenuSoundEvent::error;
        ev.notice_text = "KEY ALREADY BOUND";
        return ev;
    }
    binding_key_ = false;
    ev.editing_ended = true;
    ev.value_changed = (item.text_value != key_name);
    item.text_value = std::string(key_name);
    ev.sound = MenuSoundEvent::confirm;
    return ev;
}

MenuStepEvent IgnitionMenuController::set_slider_normalized(i32 item_index, f32 t) {
    MenuStepEvent ev{};
    auto* page = current_page();
    if (!page || item_index < 0 || item_index >= static_cast<i32>(page->items.size())) return ev;
    auto& item = page->items[static_cast<std::size_t>(item_index)];
    if (!item.enabled || item.kind != MenuItemKind::slider) {
        ev.sound = MenuSoundEvent::error;
        return ev;
    }
    const f32 tc = std::clamp(t, 0.0f, 1.0f);
    const f32 raw = static_cast<f32>(item.int_min) +
                    tc * static_cast<f32>(item.int_max - item.int_min);
    const i32 next = clamp_step_value(static_cast<i32>(std::lround(raw)),
                                      item.int_min, item.int_max, item.int_step);
    ev.item_id = item.id;
    if (next != item.int_value) {
        item.int_value = next;
        ev.value_changed = true;
        ev.sound = MenuSoundEvent::move;
    }
    return ev;
}

MenuStepEvent IgnitionMenuController::reorder_item(i32 item_index, i32 delta) {
    MenuStepEvent ev{};
    auto* page = current_page();
    if (!page || delta == 0 || item_index < 0 ||
        item_index >= static_cast<i32>(page->items.size())) {
        return ev;
    }
    const i32 step = delta < 0 ? -1 : 1;
    const i32 target = item_index + step;
    if (target < 0 || target >= static_cast<i32>(page->items.size())) {
        ev.sound = MenuSoundEvent::error;
        return ev;
    }
    auto& a = page->items[static_cast<std::size_t>(item_index)];
    auto& b = page->items[static_cast<std::size_t>(target)];
    if (!a.enabled || a.kind != MenuItemKind::reorderable_toggle ||
        b.kind != MenuItemKind::reorderable_toggle) {
        ev.sound = MenuSoundEvent::error;
        return ev;
    }
    ev.item_id = a.id;
    std::swap(a, b);
    if (stack_.back().selected == item_index) {
        stack_.back().selected = target;
    } else if (stack_.back().selected == target) {
        stack_.back().selected = item_index;
    }
    ev.value_changed = true;
    ev.sound = MenuSoundEvent::move;
    return ev;
}

} // namespace rd::ui
