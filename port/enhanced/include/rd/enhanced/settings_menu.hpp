#ifndef RD_ENHANCED_SETTINGS_MENU_HPP
#define RD_ENHANCED_SETTINGS_MENU_HPP

#include <rd/enhanced/enhanced_config.hpp>
#include <rd/ui/ignition_menu.hpp>

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace rd::enhanced {

// Legacy row identifiers retained for callers/tests referencing logical settings items.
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
    page_prev,
    page_next,
};

struct PackMenuEntry {
    std::string id;
    std::string display_name;
    bool from_profile = false;
    bool cli_override = false;
    std::size_t override_count = 0;
};

struct TrackOverrideMenuEntry {
    std::string id;
    std::string display_name;
    i32 base_track = 0;
    bool is_fixed = false;
    bool auto_mounted = false;
};

struct CarOverrideMenuEntry {
    std::string selector;
    std::string display_name;
    i32 base_slot = -1;
    bool auto_mounted = false;
};

struct MenuStepResult {
    bool live_apply = false;
    bool save_requested = false;
    bool close_requested = false;
    bool page_changed = false;
    bool classic_graphics_changed = false;
    bool debug_overlay_changed = false;
    bool packs_changed = false;
    bool reload_packs_requested = false;
    bool track_overrides_changed = false;
    bool car_overrides_changed = false;
    rd::ui::MenuSoundEvent sound = rd::ui::MenuSoundEvent::none;
    std::string notice_text;
};

class EnhancedSettingsMenu {
  public:
    void open(const EnhancedConfig& current, bool classic_graphics = false,
              bool debug_overlay = false, std::vector<PackMenuEntry> available_packs = {},
              std::vector<TrackOverrideMenuEntry> available_tracks = {},
              std::vector<CarOverrideMenuEntry> available_cars = {},
              bool tfx_available = false);
    void set_available_packs(std::vector<PackMenuEntry> available_packs);
    void set_available_tracks(std::vector<TrackOverrideMenuEntry> available_tracks);
    void set_available_cars(std::vector<CarOverrideMenuEntry> available_cars);

    MenuStepResult handle_input(MenuInput input);
    MenuStepResult handle_digit(char digit);
    MenuStepResult handle_char(char ch);
    MenuStepResult handle_mouse_click(const rd::ui::MenuHitResult& hit);
    void select_row(int index);
    bool enter_page(std::string_view page_id);

    const rd::ui::IgnitionMenuController& controller() const noexcept { return ctrl_; }
    std::string_view current_page_id() const noexcept;

    bool editing_number() const noexcept { return ctrl_.is_editing(); }
    int selected_row() const noexcept { return ctrl_.selected_index(); }
    int row_count() const noexcept;
    bool row_enabled(int index) const noexcept;
    std::string row_label(int index) const;
    std::string row_value(int index) const;
    bool row_has_arrows(int index) const noexcept;
    bool dirty() const noexcept { return dirty_; }
    void mark_saved() noexcept { dirty_ = false; }

    const EnhancedConfig& working_config() const noexcept { return cfg_; }
    bool classic_graphics() const noexcept { return classic_graphics_; }
    bool debug_overlay() const noexcept { return debug_overlay_; }
    void sync_session_flags(bool classic_graphics, bool debug_overlay) noexcept;

  private:
    EnhancedConfig cfg_{};
    bool classic_graphics_ = false;
    bool debug_overlay_ = false;
    bool tfx_available_ = false;
    bool dirty_ = false;
    int preset_index_ = 0;
    std::vector<PackMenuEntry> available_packs_;
    std::vector<TrackOverrideMenuEntry> available_tracks_;
    std::vector<CarOverrideMenuEntry> available_cars_;
    rd::ui::IgnitionMenuController ctrl_;

    int compute_preset_index(const EnhancedConfig& cfg) const noexcept;
    void apply_preset(int idx) noexcept;
    rd::ui::MenuPage build_asset_packs_page() const;
    rd::ui::MenuPage build_custom_tracks_page() const;
    rd::ui::MenuPage build_custom_cars_page() const;
    void build_pages();
    void sync_items_from_config();
    void sync_enabled_packs_from_page();
    MenuStepResult apply_event(const rd::ui::MenuStepEvent& ev);
};

} // namespace rd::enhanced

#endif // RD_ENHANCED_SETTINGS_MENU_HPP
