#ifndef RD_ENHANCED_SETTINGS_MENU_HPP
#define RD_ENHANCED_SETTINGS_MENU_HPP

#include <rd/enhanced/enhanced_config.hpp>

#include <string>

namespace rd::enhanced {

enum class SettingsRow {
    display_mode = 0,
    resolution_preset,
    custom_width,
    custom_height,
    aspect_mode,
    hud_scale,
    fps_limit,
    vsync,
    interpolation,
    menu_filter,
    menu_backdrop_aspect,
    classic_resolution,
    repair_track_seams,
    perf_overlay,
    apply,
    reset_defaults,
    back,
    count,
};

enum class MenuInput {
    up,
    down,
    left,
    right,
    confirm,
    cancel,
    backspace,
};

struct MenuStepResult {
    bool live_apply = false;
    bool save_requested = false;
    bool close_requested = false;
};

class EnhancedSettingsMenu {
  public:
    void open(const EnhancedConfig& current);

    MenuStepResult handle_input(MenuInput input);
    MenuStepResult handle_digit(char digit);
    void select_row(int index);

    bool editing_number() const noexcept { return editing_number_; }
    int selected_row() const noexcept { return selected_; }
    int row_count() const noexcept { return static_cast<int>(SettingsRow::count); }
    bool row_enabled(int index) const noexcept;
    std::string row_label(int index) const;
    std::string row_value(int index) const;
    bool row_has_arrows(int index) const noexcept;
    bool dirty() const noexcept { return dirty_; }
    void mark_saved() noexcept { dirty_ = false; }

    const EnhancedConfig& working_config() const noexcept { return cfg_; }

  private:
    EnhancedConfig cfg_{};
    int selected_ = 0;
    bool dirty_ = false;
    bool editing_number_ = false;
    std::string edit_buf_;
    int preset_index_ = 0;

    int compute_preset_index(const EnhancedConfig& cfg) const noexcept;
    void apply_preset(int idx) noexcept;
    MenuStepResult adjust_row(int index, int delta);
    void begin_number_edit();
    MenuStepResult commit_number_edit();
    void move_selection(int delta);
};

} // namespace rd::enhanced

#endif // RD_ENHANCED_SETTINGS_MENU_HPP
