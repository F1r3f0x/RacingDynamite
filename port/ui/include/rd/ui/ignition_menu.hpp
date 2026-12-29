#ifndef RD_UI_IGNITION_MENU_HPP
#define RD_UI_IGNITION_MENU_HPP

#include <rd/core/types.hpp>

#include <array>
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace rd::ui {

enum class MenuHitZone : u8 {
    none = 0,
    full,
    label,
    value_left,
    value_right,
};

struct MenuHitResult {
    i32 item_index = -1;
    MenuHitZone zone = MenuHitZone::none;
    f32 slider_t = 0.0f;
};

// Maps 1:1 to retail Ignition menu SFX slots via Engine::play_menu_sound(slot, 65000, 22000):
// confirm -> 0, move -> 1, error -> 2.
enum class MenuSoundEvent : u8 {
    none = 0,
    move = 1,
    confirm = 2,
    error = 3,
};

constexpr int menu_sound_slot(MenuSoundEvent ev) noexcept {
    switch (ev) {
    case MenuSoundEvent::confirm: return 0;
    case MenuSoundEvent::move: return 1;
    case MenuSoundEvent::error: return 2;
    case MenuSoundEvent::none: break;
    }
    return -1;
}

enum class MenuItemKind : u8 {
    subpage = 0,
    action,
    confirm_action,
    cycler,
    toggle,
    number_field,
    text_field,
    slider,
    reorderable_toggle,
    key_binder,
};

enum class MenuCommand : u8 {
    up = 0,
    down,
    left,
    right,
    confirm,
    back,
    backspace,
    page_prev,
    page_next,
    reorder_up,
    reorder_down,
};

struct MenuStepEvent {
    bool page_changed = false;
    bool value_changed = false;
    bool action_triggered = false;
    bool closed = false;
    bool editing_started = false;
    bool editing_ended = false;
    std::string action_id;
    std::string item_id;
    MenuSoundEvent sound = MenuSoundEvent::none;
    std::string notice_text;
};

struct MenuItem {
    std::string id;
    std::string label;
    std::string tooltip;
    MenuItemKind kind = MenuItemKind::action;
    bool enabled = true;

    // Navigation / confirmation
    std::string target_page_id;
    std::string confirm_prompt;

    // cycler
    std::vector<std::string> options;
    i32 selected_option = 0;

    // toggle / reorderable_toggle
    bool bool_value = false;
    std::string on_label = "ON";
    std::string off_label = "OFF";

    // number_field / slider
    i32 int_value = 0;
    i32 int_min = 0;
    i32 int_max = 100;
    i32 int_step = 1;
    std::string slider_suffix;

    // text_field / key_binder
    std::string text_value;
    std::string placeholder;
    std::size_t max_length = 24;
    bool digits_only = false;
    bool ipv4_filter = false;

    bool has_value_band() const noexcept;
    std::string display_value() const;
    f32 slider_normalized() const noexcept;
};

struct MenuTableRow {
    std::array<std::string, 3> cells;
};

struct MenuPage {
    std::string id;
    std::string title;
    std::string top_banner;
    std::string header_label;
    std::string header_value;
    std::string bottom_banner;
    std::vector<std::string> info_lines;
    std::vector<MenuTableRow> table_rows;
    std::string footer_hint;
    bool two_column = false;
    bool show_logo = true;
    i32 max_visible_rows = 0;
    i32 min_right_col_width = 0;
    i32 custom_left_x = 0;
    i32 custom_base_y = 0;
    i32 table_base_y = 0;
    std::vector<MenuItem> items;
    // Retail labels are already encoded for .LFT (e.g. Swedish 'b' is Ä).
    bool retail_font_bytes = false;

    bool uses_two_columns() const noexcept;
};

class IgnitionMenuController {
  public:
    static constexpr i32 kMaxVisibleRows = 6;

    void clear();
    void set_pages(std::vector<MenuPage> pages, std::string_view root_page_id);

    MenuPage* find_page(std::string_view id) noexcept;
    const MenuPage* find_page(std::string_view id) const noexcept;
    const MenuPage* current_page() const noexcept;
    MenuPage* current_page() noexcept;

    i32 stack_depth() const noexcept { return static_cast<i32>(stack_.size()); }
    i32 selected_index() const noexcept;
    i32 max_visible_rows() const noexcept;
    i32 current_subpage() const noexcept;
    i32 subpage_count() const noexcept;
    i32 confirm_selected_index() const noexcept { return confirm_selected_; }
    std::string_view focused_tooltip() const noexcept;

    bool is_editing() const noexcept { return editing_; }
    bool is_binding_key() const noexcept { return binding_key_; }
    const std::string& edit_buffer() const noexcept { return edit_buf_; }
    bool in_confirm_prompt() const noexcept { return in_confirm_; }
    std::string confirm_prompt_text() const;
    std::string confirm_action_id() const { return confirm_action_id_; }

    void select_index(i32 index);
    bool push_page(std::string_view page_id);
    bool pop_page();

    MenuStepEvent handle_command(MenuCommand cmd);
    MenuStepEvent handle_text_char(char ch);
    MenuStepEvent handle_key_bind_capture(std::string_view key_name, bool conflict);
    MenuStepEvent set_slider_normalized(i32 item_index, f32 t);
    MenuStepEvent reorder_item(i32 item_index, i32 delta);

  private:
    struct StackEntry {
        std::size_t page_idx = 0;
        i32 selected = 0;
    };

    std::vector<MenuPage> pages_;
    std::vector<StackEntry> stack_;

    bool editing_ = false;
    bool binding_key_ = false;
    std::string edit_buf_;

    bool in_confirm_ = false;
    std::string confirm_prompt_;
    std::string confirm_action_id_;
    i32 confirm_selected_ = 1; // Default to NO (index 1)

    std::size_t find_page_index(std::string_view id) const noexcept;
    i32 first_enabled_index(const MenuPage& page, i32 start = 0) const noexcept;
    void move_selection(i32 delta);
    MenuStepEvent adjust_item(i32 index, i32 delta);
    MenuStepEvent begin_edit(MenuItem& item);
    MenuStepEvent commit_edit();
    MenuStepEvent cancel_edit();
    MenuStepEvent handle_confirm_prompt_command(MenuCommand cmd);
};

} // namespace rd::ui

#endif // RD_UI_IGNITION_MENU_HPP
