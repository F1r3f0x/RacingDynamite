#include <rd/enhanced/enhanced_in_game_menu.hpp>

#include <rd/core/gfx/menu_records.h>
#include <rd/core/gfx/menu_widgets.h>
#include <rd/enhanced/enhanced_proxies.hpp>

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

namespace rd::enhanced {
namespace {

bool is_supported_page(i32 page) noexcept {
    // Pages 0..23 are rendered through IgnitionMenuRenderer (Phase 1 + Phase 2).
    // Page 24 (Language Selection flags) and idle credits remain on HdInGameMenuRenderer.
    return page >= 0 && page <= 23;
}

} // namespace

MenuWipe menu_wipe_for_frame(MenuWipe current, const EngineContext& ctx, bool can_start) noexcept {
    if (ctx.game.in_race || ctx.game.race_load_stage) return MenuWipe::none;
    if (current == MenuWipe::startup) {
        return ctx.menu.active_page == 23 ? current : MenuWipe::none;
    }
    if (current != MenuWipe::pending_startup || ctx.game.menu_state != 1 ||
        ctx.menu.active_page == 24) return current;

    // Menu controls work during the intro fade. Leaving Main then skips the
    // startup wipe even if we return before the first HD frame.
    if (ctx.menu.active_page != 23) return MenuWipe::none;
    if (ctx.intro.elapsed != 0.0) return current;
    return can_start ? MenuWipe::startup : MenuWipe::none;
}

u8 PendingMenuAction::next_scan(const MenuState& menu, bool injection_pending) noexcept {
    if (page < 0) return 0;
    if (menu.active_page != page || menu.pending_callback || menu.editing_name ||
        menu.binding_key || menu.opening_timer > 0.0 || menu.motion.conflict || steps_left <= 0) {
        *this = {};
        return 0;
    }
    if (injection_pending || menu.control_delay != 0) return 0;
    if (row >= 0 && menu.selected_item != row) {
        --steps_left;
        return menu.selected_item < row ? EnhancedInputProxy::kScanDown : EnhancedInputProxy::kScanUp;
    }
    const u8 action = scan;
    *this = {};
    return action;
}

bool EnhancedInGameMenu::supports_page(const EngineContext& ctx) noexcept {
    if (ctx.game.menu_state != 1 || ctx.game.in_race != 0 || ctx.intro.elapsed != 0.0) {
        return false;
    }
    if (!ctx.menu_graphics.ready) return false;
    const i32 page = ctx.menu.active_page;
    if (rd_menu_layers(page, ctx.intro.elapsed) == 0) return false;
    if (!is_supported_page(page)) return false;

    const i32 lang = std::clamp<i32>(ctx.menu.values[24][0], 0, 5);
    RdCredits credits{};
    if (rd_menu_credits(&credits, ctx.menu.idle_time, lang) != 0) {
        return false;
    }
    return true;
}

bool EnhancedInGameMenu::sync(const EngineContext& ctx) {
    if (!supports_page(ctx)) return false;

    const auto& m = ctx.menu;
    const auto& g = ctx.menu_graphics;
    const i32 page_id = m.active_page;
    const i32 lang = std::clamp<i32>(m.values[24][0], 0, 5);
    const i32 layers = rd_menu_layers(page_id, ctx.intro.elapsed);

    active_page_ = page_id;
    show_logo_ = (layers & RD_MENU_LOGO) != 0;
    show_corners_ = (layers & RD_MENU_CORNERS) != 0;
    conflict_ = (m.motion.conflict != 0);

    wave_active_ = false;
    wave_progress_ = 0.0f;
    if (m.opening_timer > 0.0) {
        wave_active_ = true;
        wave_progress_ = static_cast<f32>(rd_menu_opening_progress(m.opening_timer));
    } else if (m.pending_callback > 0 && m.pending_callback <= 2) {
        wave_active_ = true;
        wave_progress_ = static_cast<f32>(std::max(
            0.0, (28.8 - m.transition_timers[static_cast<std::size_t>(m.pending_callback - 1)]) *
                         1.7361111111111112 -
                     10.0));
    }

    active_notice_.clear();
    for (int i = 0; i < 10; ++i) {
        if (m.notices.timeout[i] > 0.0 && m.notices.text[i][0] != '\0') {
            active_notice_ = m.notices.text[i];
            break;
        }
    }

    rd::ui::MenuPage page{};
    page.id = "retail";
    page.retail_font_bytes = true;
    page.show_logo = show_logo_;
    page.max_visible_rows = 8;

    if (conflict_) {
        if (const char* msg = rd_menu_message(lang, 0)) {
            page.info_lines.emplace_back(msg);
        }
        page.footer_hint = " ";
        ctrl_.set_pages({std::move(page)}, "retail");
        return true;
    }

    if (page_id >= 3 && page_id <= 6) {
        const int first = page_id < 5 ? 30 : 40;
        const int count = page_id < 5 ? 4 : 5;
        for (int i = 0; i < count; ++i) {
            if (const char* msg = rd_menu_message(lang, first + i)) {
                page.info_lines.emplace_back(msg);
            }
        }
        page.footer_hint = "PRESS ANY KEY";
        ctrl_.set_pages({std::move(page)}, "retail");
        return true;
    }

    if (page_id == 19) {
        rd::ui::MenuItem host{};
        host.id = "host";
        host.label = "HOST";
        host.kind = rd::ui::MenuItemKind::action;

        rd::ui::MenuItem join{};
        join.id = "join";
        join.label = "JOIN";
        join.kind = rd::ui::MenuItemKind::action;

        page.items = {std::move(host), std::move(join)};
        page.footer_hint = "ARROWS / MOUSE: SELECT   ENTER: OK   ESC: BACK";
        ctrl_.set_pages({std::move(page)}, "retail");
        ctrl_.select_index(m.selected_item);
        return true;
    }

    if (page_id == 16 || page_id == 17) {
        if (m.selections[23] == 1 && !m.selections[20]) {
            if (const char* msg = rd_menu_message(lang, 5 + 17 - page_id)) {
                page.footer_hint = msg;
            }
        }
        if (page.footer_hint.empty()) {
            page.footer_hint = "LEFT/RIGHT OR CLICK: CAR   ENTER: SELECT   ESC: BACK";
        }
        ctrl_.set_pages({std::move(page)}, "retail");
        return true;
    }

    if (page_id == 14) {
        const auto& settings = m.saved_settings();
        if (const char* title = rd_menu_message(lang, 7)) {
            page.top_banner = title;
        }
        if (const char* label = rd_menu_message(lang, 8)) {
            page.header_label = label;
        }
        if (const char* trk = rd_lobby_track(settings.track_index)) {
            page.header_value = trk;
        }
        const auto& session = m.session;
        const char* status_msg = nullptr;
        if (!session.stage) {
            status_msg =
                rd_menu_message(lang, session.mode == 4 ? 11 : (session.peers ? 10 : 12));
        } else if (session.stage == 1 && session.mode == 4) {
            status_msg = rd_menu_message(lang, 12);
        }
        if (!session.stage && session.mode == 3 && session.peers > 0 && status_msg) {
            rd::ui::MenuItem start_item{};
            start_item.id = "start_race";
            start_item.label = status_msg;
            start_item.kind = rd::ui::MenuItemKind::action;
            page.items.push_back(std::move(start_item));
            page.custom_base_y = 294;
            page.footer_hint = "ENTER OR CLICK: START RACE   ESC: LEAVE LOBBY";
        } else {
            if (status_msg) page.bottom_banner = status_msg;
            page.footer_hint = "ESC: LEAVE LOBBY";
        }
        ctrl_.set_pages({std::move(page)}, "retail");
        return true;
    }

    const auto& settings = m.saved_settings();
    RdWidgetPage input{};
    input.fonts = ctx.fonts.system_fonts.data();
    input.lookup = g.lookup.data();
    input.language = lang;
    input.page = page_id;
    input.selected = m.selected_item;
    input.courses = m.course_count();
    input.championship = m.championship_enabled;
    input.width = 320;
    input.height = 200;
    input.center = 1;
    input.time = static_cast<i32>(ctx.platform.last_frame_time_ms);
    input.editing = m.editing_name ? 1 : (m.binding_key ? 3 : 0);
    std::copy(m.values[static_cast<std::size_t>(page_id)].begin(),
              m.values[static_cast<std::size_t>(page_id)].end(), input.values);
    if (page_id == 7 || page_id == 8) {
        std::copy(settings.key_bindings[static_cast<std::size_t>(page_id - 7)].begin(),
                  settings.key_bindings[static_cast<std::size_t>(page_id - 7)].end(), input.keys);
    }
    if (page_id == 12 || page_id == 13) {
        const auto& pname =
            (page_id == 12) ? settings.player1_custom_name : settings.player2_custom_name;
        std::copy(pname.begin(), pname.end(), input.name);
        std::copy(m.draft_name.begin(), m.draft_name.end(), input.draft);
    }

    RdWidgetLayer widgets{};
    if (!rd_menu_widgets(&input, &widgets)) {
        return false;
    }

    struct RawRow {
        std::string label;
        bool has_secondary = false;
        std::string value;
    };
    std::vector<RawRow> rows;
    rows.reserve(static_cast<std::size_t>(std::max<i32>(0, widgets.rows)));
    for (int i = 0; i < widgets.count; ++i) {
        const auto& cap = widgets.captions[i];
        const std::string text = cap.text ? std::string(cap.text) : std::string{};
        if (cap.secondary == 0) {
            rows.push_back({text, false, {}});
        } else if (!rows.empty()) {
            rows.back().has_secondary = true;
            rows.back().value = text;
        }
    }

    bool any_two_col = false;
    page.items.reserve(rows.size());
    for (i32 r = 0; r < static_cast<i32>(rows.size()); ++r) {
        const auto& rr = rows[static_cast<std::size_t>(r)];
        rd::ui::MenuItem it{};
        it.id = "row_" + std::to_string(r);
        it.label = rr.label;
        if (page_id == 15) {
            it.enabled = (r < m.course_count());
        } else {
            it.enabled = !(page_id == 18 && r == 0 && !m.championship_enabled);
        }

        if (page_id == 7 || page_id == 8) {
            it.kind = rd::ui::MenuItemKind::key_binder;
            if (m.binding_key && r == m.selected_item) {
                it.text_value = rr.value.empty() ? "PRESS KEY" : rr.value;
            } else {
                it.text_value = rr.value;
            }
            any_two_col = true;
        } else if ((page_id == 12 || page_id == 13) && r == 0) {
            it.kind = rd::ui::MenuItemKind::text_field;
            it.text_value = rr.value;
            any_two_col = true;
        } else if (rr.has_secondary) {
            it.kind = rd::ui::MenuItemKind::cycler;
            it.options = {rr.value};
            it.selected_option = 0;
            any_two_col = true;
        } else {
            it.kind = rd::ui::MenuItemKind::action;
        }
        page.items.push_back(std::move(it));
    }

    page.two_column = any_two_col;
    page.min_right_col_width = any_two_col ? 110 : 0;

    if (page_id == 15) {
        page.custom_left_x = 42;
        page.custom_base_y = 122;
    } else if (page_id == 21) {
        const i32 trk = std::clamp<i32>(m.values[21][0], 0, 6);
        const i32 mode = std::clamp<i32>(m.values[21][1], 0, 1);
        const auto& scores = settings.track_records[static_cast<std::size_t>(trk)]
                                                   [static_cast<std::size_t>(mode)];
        RdRecordLayer records{};
        rd_record_layer(&records, reinterpret_cast<const char*>(&scores.names), scores.times.data());
        page.table_rows.reserve(5u);
        for (int r = 0; r < 5; ++r) {
            rd::ui::MenuTableRow trow{};
            trow.cells[0] = records.captions[r * 3 + 0].text;
            trow.cells[1] = records.captions[r * 3 + 1].text;
            trow.cells[2] = records.captions[r * 3 + 2].text;
            page.table_rows.push_back(std::move(trow));
        }
        page.custom_base_y = 96;
        page.table_base_y = 154;
        page.min_right_col_width = 130;
    }

    if (page_id <= 2) {
        if (const char* msg = rd_menu_message(lang, 47 + page_id)) {
            page.top_banner = msg;
        }
    }

    if (m.binding_key) {
        page.footer_hint = "PRESS KEY   ESC: CANCEL";
    } else if (m.editing_name) {
        page.footer_hint = "TYPE NAME   ENTER: OK   ESC: CANCEL";
    } else if (page_id == 15) {
        page.footer_hint = "ARROWS / MOUSE: SELECT   ENTER: RACE   ESC: BACK";
    } else if (page_id == 21) {
        page.footer_hint = "UP/DN: FIELD   LEFT/RIGHT: TRACK / MODE   ESC: BACK";
    } else if (page_id == 23) {
        page.footer_hint = "ARROWS / MOUSE: SELECT   ENTER: OK";
    } else if (any_two_col) {
        page.footer_hint = "ARROWS / MOUSE: SELECT   LEFT/RIGHT: CHANGE   ESC: BACK";
    } else {
        page.footer_hint = "ARROWS / MOUSE: SELECT   ENTER: OK   ESC: BACK";
    }

    ctrl_.set_pages({std::move(page)}, "retail");
    ctrl_.select_index(m.selected_item);
    return true;
}

bool EnhancedInGameMenu::item_enabled(i32 index) const noexcept {
    const auto* page = ctrl_.current_page();
    if (!page || index < 0 || index >= static_cast<i32>(page->items.size())) return false;
    return page->items[static_cast<std::size_t>(index)].enabled;
}

u8 EnhancedInGameMenu::click_action_scancode(i32 item_index, bool value_left_half) const noexcept {
    const auto* page = ctrl_.current_page();
    if (!page || item_index < 0 || item_index >= static_cast<i32>(page->items.size())) return 0;
    const auto& it = page->items[static_cast<std::size_t>(item_index)];
    if (!it.enabled) return 0;
    switch (it.kind) {
    case rd::ui::MenuItemKind::cycler:
    case rd::ui::MenuItemKind::toggle:
        return value_left_half ? EnhancedInputProxy::kScanLeft : EnhancedInputProxy::kScanRight;
    case rd::ui::MenuItemKind::action:
    case rd::ui::MenuItemKind::subpage:
    case rd::ui::MenuItemKind::confirm_action:
    case rd::ui::MenuItemKind::key_binder:
    case rd::ui::MenuItemKind::text_field:
    case rd::ui::MenuItemKind::number_field:
        return EnhancedInputProxy::kScanEnter;
    default:
        return 0;
    }
}

u8 EnhancedInGameMenu::hit_test_car_select_click(i32 canvas_x, i32 canvas_y, i32 canvas_w,
                                                 i32 canvas_h, f32 fb_x, f32 fb_y) noexcept {
    if (canvas_w <= 0 || canvas_h <= 0) return 0;
    const f32 lx = ((fb_x - static_cast<f32>(canvas_x)) / static_cast<f32>(canvas_w)) * 480.0f;
    const f32 ly = ((fb_y - static_cast<f32>(canvas_y)) / static_cast<f32>(canvas_h)) * 360.0f;
    if (ly < 190.0f || ly > 332.0f) return 0;
    if (lx >= 48.0f && lx < 176.0f) return EnhancedInputProxy::kScanLeft;
    if (lx >= 176.0f && lx <= 304.0f) return EnhancedInputProxy::kScanEnter;
    if (lx > 304.0f && lx <= 432.0f) return EnhancedInputProxy::kScanRight;
    return 0;
}

} // namespace rd::enhanced
