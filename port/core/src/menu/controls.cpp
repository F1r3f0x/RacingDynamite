#include <rd/core/gfx/menu_widgets.h>
#include "settings.hpp"
#include <rd/core/input/menu_reset.h>
#include <algorithm>
#include <rd/core/context.hpp>

namespace rd {
namespace {
constexpr i32 lobby = 14, race_mode = 18, multiplayer = 20, main_menu = 23, language = 24;
using menu_data::counts;
using menu_data::settings;
} // namespace

void MenuState::save_preview() {
    rd_preview_save(&preview_state, page_history.data(), selection_history.data(), active_page,
                    previous_page, depth, selected_item, previous_selection,
                    binding_key ? 3 : editing_name ? 1 : 0);
}

// Menu_InitConfiguration restores the saved choices, but resets the main
// selection and Menu_InitVehiclePreview always starts at the language root.
void MenuState::reset_navigation() {
    active_page = previous_page = language;
    selected_item = previous_selection = selections[main_menu] = 0;
    depth = callback = pending_callback = control_delay = 0;
    motion = {};
    motion.single = motion.dual = -1;
    preview_slot = 0;
    idle_time = opening_timer = 0;
    transition_timers = {};
    page_history = {language};
    selection_history = {};
    binding_key = editing_name = reset_back_ = pending_track_right = false;
    // Rebuild the difficulty widget from earned progress. Active codes
    // reapply their limits on the next poll, including automatic Enter.
    difficulty_limit_ = int(settings_.menu_setting_player_count);
    lobby_initialized_ = false;
    returning_from_race = true;
    save_preview();
}

void MenuState::transition(bool forward) {
    selection_history[depth] = selected_item;
    selections[active_page] = selected_item;
    if (!forward) {
        if (depth == 0) {
            callback = 1;
            return;
        }
        previous_page = active_page;
        active_page = page_history[--depth];
        selections[active_page] = selection_history[depth];
    } else {
        if (depth + 1 >= static_cast<i32>(page_history.size())) return;
        const auto dest = rd_menu_route(depth, selection_history.data());
        if (dest == 25) return;
        if (dest < 0) {
            save_preview();
            callback = -dest;
            return;
        }
        previous_page = active_page;
        page_history[++depth] = dest;
        active_page = dest;
    }
    previous_selection = selected_item = selections[active_page];
    if (const u32 locked = locked_rows(active_page)) {
        const auto rows = counts[active_page];
        const u32 enabled = ((1u << rows) - 1u) & ~locked;
        if (enabled && !(enabled & (1u << selected_item))) {
            for (i32 r = 0; r < rows; ++r) {
                if (enabled & (1u << r)) {
                    selected_item = previous_selection = selections[active_page] = r;
                    break;
                }
            }
        }
    }
    if (active_page == 15) motion.track_dirty = 1;
    if (active_page == 16 || active_page == 17) motion.car_dirty = 1;
    rd_menu_motion_enter(&motion, active_page, selections[23], selections[20]);
}

void MenuState::advance_preview(double delta) {
    rd_menu_motion_step(&motion, active_page, delta);
}

void MenuState::apply_action(i32 action, hal::INetworkTransport* network) {
    // Resource item callbacks precede navigation, even for Back or arrows.
    if (active_page == multiplayer && selected_item == 1 && !(locked_rows(active_page) & (1u << 1))) {
        using Transport = hal::INetworkTransport;
        static constexpr RdSessionOps ops{
            [](void* ctx) { if (ctx) static_cast<Transport*>(ctx)->close_session(); },
            [](void* ctx) { return ctx ? int(static_cast<Transport*>(ctx)->setup_session()) : 0; },
            [](void* ctx) { if (ctx) static_cast<Transport*>(ctx)->poll_players(); },
        };
        lobby_initialized_ = false;
        session.ready = session.racers = session.peers = 0;
        if (rd_menu_session(&session, u8(action), &ops, network)) reset_back_ = true;
    }
    // Menu_ProcessPageKey suppresses Back on the main page and skips language 1.
    if (active_page == main_menu && action == -6) return;
    if (active_page == lobby && (action != 6 || session.mode != 3 || session.peers <= 0)) return;
    auto& value = values[active_page][selected_item];
    if (active_page == 15 && !motion.track) preview_slot = selected_item;
    if ((active_page == 16 || active_page == 17) && !motion.car) preview_slot = value;
    rd_menu_motion_key(&motion, active_page, action, &control_delay);
    rd_menu_key_options(active_page, selected_item, action, &values[12][2], &values[13][2],
                        &values[language][0]);
    const auto rows = counts[active_page];
    u32 enabled = (1u << rows) - 1;
    if (active_page == 15) enabled = (1u << course_count()) - 1;
    if (active_page == race_mode && !championship_enabled) enabled &= ~1u;
    enabled &= ~locked_rows(active_page);
    for (auto s : settings) {
        if (s.page != active_page || s.item != selected_item) continue;
        numeric_cache = value;
        if (active_page == 11 && selected_item == 2) s.maximum = cd_track_limit;
        if (active_page == 16 || active_page == 17) s.maximum = available_cars - 1;
        if (active_page == 9 && selected_item == 0) s.maximum = difficulty_limit_;
        if ((enabled & (1u << selected_item)) &&
            ((action >= 3 && action <= 5) || (action <= -3 && action >= -5)))
            rd_menu_adjust(action, selected_item, rows, enabled, &value, s.minimum, s.maximum);
        break;
    }
    if (action == 1 || action == -1 || action == 2 || action == -2) {
        selected_item = rd_menu_adjust(action, selected_item, rows, enabled, &value, 0, 0);
        selections[active_page] = selected_item;
    } else if (action == 6) {
        if (!(enabled & (1u << selected_item))) return;
        if (active_page == language) configure_cars();
        if (active_page == main_menu) championship_enabled = true;
        if (active_page == multiplayer) {
            championship_enabled = selected_item == 0;
            if (!championship_enabled && !selections[race_mode]) selections[race_mode] = 1;
        }
        transition(!(active_page <= 2 && selected_item == 1));
        if (callback == 4) {
            // Restore in place. The original leaves records, name tails and
            // other bytes outside the default writes intact.
            auto image = export_settings();
            reset_back_ = rd_menu_restore(image.data(), 6);
            read_defaults(image);
            configure_cars();
        } else if (callback == 5) {
            reset_back_ = rd_menu_reset_ghosts(ghost_reset_order.data(), 6);
        }
    } else if (action == -6)
        transition(false);
}

// Menu_UpdateCheatCodes runs once for each consumed key. The first match
// clears the character history. Turning off a code leaves the widget limits.
void MenuState::poll_codes(input::InputState& input) {
    RdMenuLimits limits{difficulty_limit_, available_cars, {available_cars - 1, available_cars - 1}, 0, 0};
    struct Poll {
        input::InputState& input;
        MenuState& menu;
    } poll{input, *this};
    rd_menu_codes(&limits, codes.data(), car_map.data(), &poll,
                  [](void* ptr, const char* name) { return int(static_cast<Poll*>(ptr)->input.match_code(name)); },
                  [](void* ptr, int slot, int volume) {
                      static_cast<Poll*>(ptr)->menu.sound_events.emplace_back(u8(slot), volume);
                  });
    motion.track_dirty |= limits.preview_dirty;
    motion.redraw |= limits.redraw;
    difficulty_limit_ = limits.limit;
    available_cars = limits.count;
}

void MenuState::process_controls(input::InputState& input, double delta, hal::INetworkTransport* network,
                                 double* intro) {
    callback = 0;
    sound_events.clear();
    struct Poll {
        MenuState& menu;
        input::InputState& keys;
        hal::INetworkTransport* network;
        double* intro;
        std::array<u8, 256> actions{};
    } state{*this, input, network, intro};
    // The original changes the key table at draw time, once between frames.
    rd_menu_actions(state.actions.data(), active_page, editing_name || binding_key, settings_.key_bindings[1].data());
    rd_preview_controls(delta, &control_delay, &preview_steps, [](void* ptr) {
        auto& s = *static_cast<Poll*>(ptr);
        s.menu.poll_controls(s.keys, s.network, s.intro, s.actions);
    }, &state);
    if (active_page == 19 && session.pending) {
        selected_item = session.pending - 1;
        session.pending = 0;
        transition(true);
    }
    save_preview();
}

void MenuState::poll_controls(input::InputState& input, hal::INetworkTransport* network, double* intro,
                              const std::array<u8, 256>& actions) {
    // g_menuResourceKeys maps scan codes to signed actions. Consume flags in scan order.
    for (i32 scan = 0; scan < 256; ++scan) {
        // Reset and setup callbacks write scan 1 after that slot has been
        // consumed. Merge it with any physical Escape on the next poll.
        bool pressed = input.consume_menu_flag(static_cast<u8>(scan));
        // Menu_Tick writes the Enter edge before Menu_UpdateVehiclePreview.
        if (scan == 28 && returning_from_race && active_page == language) pressed = true;
        if (scan == 0xcd && pending_track_right) {
            pending_track_right = false;
            pressed = true;
        }
        if (scan == 1 && reset_back_) {
            reset_back_ = false;
            pressed = true;
        }
        if (!pressed) continue;
        save_preview();
        poll_codes(input);
        if (rd_menu_wake(&idle_time, intro, &motion.redraw)) continue;
        const int action = i8(actions[scan]);
        if (active_page != lobby || (action == 6 && session.mode == 3 && session.peers > 0))
            rd_menu_key_redraw(&motion.redraw, action, editing_name || binding_key);
        const bool enter = action == 6;
        const bool back = action == -6;
        const bool horizontal = action == -3 || action == 3;
        if (preview_state.saved_current_page == 9 && !preview_state.saved_selection &&
            !difficulty_limit_ && horizontal) {
            sound_events.emplace_back(2, 65000);
            continue;
        }
        if (active_page == lobby && back && network && network->active()) {
            network->close_session();
            session = {};
            reset_navigation();
            return;
        }
        if (active_page == lobby && (!enter || session.mode != 3 || session.peers <= 0)) continue;
        previous_selection = selected_item;
        if (active_page != language) {
            if (enter || back) sound_events.push_back(0);
            else if (horizontal || action == -1 || action == 1) sound_events.push_back(1);
        }
        if (binding_key) {
            auto& keys = settings_.key_bindings;
            const int driver = active_page - 7;
            const int result = rd_menu_bind(keys[driver].data(), keys[1 - driver].data(), selected_item, u8(scan));
            if (result < 0) {
                sound_events.emplace_back(2, 65000);
                motion.conflict = 1;
                rd_set_view_distance(&control_delay, 1100);
                continue;
            }
            // Both reserved and accepted keys end this poll. Later edges
            // belong to the next poll, even when capture has just ended.
            binding_key = result == 0;
            return;
        }
        const bool item_locked = (locked_rows(active_page) & (1u << selected_item)) != 0;
        if (enter && !item_locked && (active_page == 7 || active_page == 8)) {
            binding_key = true;
            continue;
        }
        if ((active_page == 12 || active_page == 13) && selected_item == 0 && (!item_locked || editing_name)) {
            auto& name = active_page == 12 ? settings_.player1_custom_name : settings_.player2_custom_name;
            if (enter) {
                if (editing_name) {
                    // Menu_ProcessControls copies only through the terminator.
                    auto end = std::find(draft_name.begin(), draft_name.end(), '\0');
                    if (end != draft_name.end()) ++end;
                    std::copy(draft_name.begin(), end, name.begin());
                } else {
                    draft_name = name;
                    draft_name.back() = 0;
                }
                editing_name = !editing_name;
                continue;
            }
            if (editing_name) {
                if (scan == 1)
                    editing_name = false;
                else
                    rd_edit_player_name(draft_name.data(), scan);
                continue;
            }
        }
        // The modal setup dialog owns all intervening keyboard events.
        if (enter && !item_locked && active_page == multiplayer && selected_item == 1) input.reopen_keyboard();
        if (action) apply_action(action, network);
    }
    if (!pending_callback && (callback == 1 || callback == 2)) {
        rd_menu_transition(&control_delay, transition_timers.data(), callback, 6);
        pending_callback = callback;
    }
}
} // namespace rd
