#ifndef RD_ENHANCED_ENHANCED_IN_GAME_MENU_HPP
#define RD_ENHANCED_ENHANCED_IN_GAME_MENU_HPP

#include <rd/core/context.hpp>
#include <rd/core/types.hpp>
#include <rd/ui/ignition_menu.hpp>

#include <string>
#include <string_view>

namespace rd::enhanced {

enum class MenuWipe { pending_startup, startup, toggle, none };

MenuWipe menu_wipe_for_frame(MenuWipe current, const EngineContext& ctx, bool can_start) noexcept;

// The core polls controls only after its repeat delay. Hold one action for
// the current page, including direct actions with no highlighted row.
struct PendingMenuAction {
    i32 page = -1;
    i32 row = -1;
    u8 scan = 0;
    i32 steps_left = 10;

    u8 next_scan(const MenuState& menu, bool injection_pending) noexcept;
};

// Headless read-only adapter projecting retail rd_core in-game menu pages (Phase 1: list,
// option, key-binding, player-name, confirmation, and info pages) into IgnitionMenuController
// so Enhanced Graphics renders them through IgnitionMenuRenderer (480x360) with mouse support
// while keeping rd_core as the single source of truth for F1 Original toggling & localization.
class EnhancedInGameMenu {
  public:
    static bool supports_page(const EngineContext& ctx) noexcept;

    bool sync(const EngineContext& ctx);

    const rd::ui::IgnitionMenuController& controller() const noexcept { return ctrl_; }
    i32 active_page() const noexcept { return active_page_; }
    bool show_logo() const noexcept { return show_logo_; }
    bool show_corners() const noexcept { return show_corners_; }
    bool wave_active() const noexcept { return wave_active_; }
    f32 wave_progress() const noexcept { return wave_progress_; }
    std::string_view active_notice() const noexcept { return active_notice_; }
    bool is_info_page() const noexcept { return active_page_ >= 3 && active_page_ <= 6; }
    bool is_lobby_page() const noexcept { return active_page_ == 14; }
    bool is_track_select_page() const noexcept { return active_page_ == 15; }
    bool is_car_select_page() const noexcept { return active_page_ == 16 || active_page_ == 17; }
    bool is_conflict() const noexcept { return conflict_; }

    bool item_enabled(i32 index) const noexcept;
    u8 click_action_scancode(i32 item_index, bool value_left_half) const noexcept;
    static u8 hit_test_car_select_click(i32 canvas_x, i32 canvas_y, i32 canvas_w, i32 canvas_h,
                                        f32 fb_x, f32 fb_y) noexcept;

  private:
    rd::ui::IgnitionMenuController ctrl_;
    i32 active_page_ = -1;
    bool show_logo_ = true;
    bool show_corners_ = true;
    bool wave_active_ = false;
    f32 wave_progress_ = 0.0f;
    bool conflict_ = false;
    std::string active_notice_;
};

} // namespace rd::enhanced

#endif // RD_ENHANCED_ENHANCED_IN_GAME_MENU_HPP
