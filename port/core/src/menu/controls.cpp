#include <rd/core/gfx/menu_widgets.h>
#include "settings.hpp"
#include <rd/core/input/menu_reset.h>
#include <algorithm>
#include <rd/core/context.hpp>

namespace rd {
namespace {
// Menu_InitConfiguration page order. Destinations are resolved through first.table.
// Zero matches any selection. Negative destinations dispatch a resource callback.
struct Step {
    i32 criterion = -1, destination = -1;
};
constexpr Step routes[25][16] = {
    {{0, 23}, {1, 18}, {1, 17}, {0, -2}},
    {{0, 23}, {1, 18}, {2, 17}, {0, 15}, {0, -2}},
    {{0, 23}, {1, 18}, {3, 17}, {0, 15}, {0, -2}},
    {{0, 23}, {1, 18}, {4, 17}, {0, 15}, {0, -2}},
    {{0, 23}, {2, 20}, {1, 18}, {1, 17}, {0, 16}, {0, -2}},
    {{0, 23}, {2, 20}, {1, 18}, {2, 17}, {0, 16}, {0, 15}, {0, -2}},
    {{0, 23}, {2, 20}, {1, 18}, {3, 17}, {0, 16}, {0, 15}, {0, -2}},
    {{0, 23}, {2, 20}, {1, 18}, {4, 17}, {0, 16}, {0, 15}, {0, -2}},
    {{0, 23}, {2, 20}, {2, 19}, {1, 18}, {2, 17}, {0, 15}, {0, 14}, {0, -2}},
    {{0, 23}, {2, 20}, {2, 19}, {1, 18}, {3, 17}, {0, 15}, {0, 14}, {0, -2}},
    {{0, 23}, {2, 20}, {2, 19}, {1, 18}, {4, 17}, {0, 15}, {0, 14}, {0, -2}},
    {{0, 23}, {2, 20}, {2, 19}, {2, 17}, {0, 14}},
    {{0, 23}, {3, 22}, {1, 9}},
    {{0, 23}, {3, 22}, {2, 10}},
    {{0, 23}, {3, 22}, {3, 11}},
    {{0, 23}, {3, 22}, {4, 12}, {5, 7}},
    {{0, 23}, {3, 22}, {4, 12}, {6, 3}},
    {{0, 23}, {3, 22}, {4, 12}, {7, 5}},
    {{0, 23}, {3, 22}, {5, 13}, {5, 8}},
    {{0, 23}, {3, 22}, {5, 13}, {6, 4}},
    {{0, 23}, {3, 22}, {5, 13}, {7, 6}},
    {{0, 23}, {3, 22}, {6, 1}, {1, -4}},
    {{0, 23}, {3, 22}, {7, 2}, {1, -5}},
    {{0, 23}, {4, 21}},
    {{0, 23}, {5, 0}, {1, -1}},
};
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
    preview_timer = preview_direction = preview_slot = key_conflict = 0;
    idle_time = opening_timer = 0;
    transition_timers = {};
    page_history = {language};
    selection_history = {};
    binding_key = editing_name = reset_back_ = false;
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
        for (const auto& route : routes) {
            i32 i = 0;
            for (; i <= depth; ++i) {
                auto criterion = route[i].criterion;
                if (criterion && criterion != selection_history[i] + 1) break;
            }
            if (i <= depth) continue;
            auto dest = route[depth].destination;
            if (dest < 0) {
                save_preview();
                callback = -dest;
                return;
            }
            previous_page = active_page;
            page_history[++depth] = dest;
            active_page = dest;
            // Menu_DrawPageFrame resets each confirmation to No while off-page.
            if (dest <= 2) selections[dest] = 1;
            break;
        }
    }
    previous_selection = selected_item = selections[active_page];
    preview_timer = preview_direction = 0;
}

// Menu_Tick runs the fractional step too, even on a short display frame.
void MenuState::advance_preview(double delta) {
    const int steps = 1 + int(delta);
    if (key_conflict && (key_conflict += 27 * steps) > 1100) key_conflict = 0;
    if (!preview_timer) return;
    const int swap = active_page == 15 ? 200 : 160;
    for (int i = 0; i < steps; ++i) {
        preview_timer += 27;
        if (preview_timer >= swap && preview_timer < swap + 27)
            preview_slot = active_page == 15 ? selected_item : values[active_page][0];
        if (preview_timer >= 400) {
            preview_timer = preview_direction = 0;
            break;
        }
    }
}

void MenuState::apply_action(i32 action, hal::INetworkTransport* network) {
    // Resource item callbacks precede navigation, even for Back or arrows.
    if (active_page == multiplayer && selected_item == 1) {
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
    if ((active_page == 16 || active_page == 17) && (action == 3 || action == -3)) {
        if (!preview_timer) preview_slot = value;
        preview_timer = 1;
        rd_set_view_distance(&control_delay, 400);
        preview_direction = action < 0 ? -1 : 1;
    }
    if ((active_page == 12 || active_page == 13) && selected_item == 2) {
        const auto other = values[25 - active_page][2];
        if (other == 1 || other == 2) {
            if (value == 0 && action == 3) value = 2;
            if (value == 3 && action == -3) value = 1;
        }
    }
    if (active_page == language && value == 5 && action == 3) value = 4;
    if (active_page == language && ((value == 0 && action == 3) || (value == 2 && action == -3))) value = 1;
    for (auto s : settings) {
        if (s.page != active_page || s.item != selected_item) continue;
        numeric_cache = value;
        if (active_page == 11 && selected_item == 2) s.maximum = cd_track_limit;
        if (active_page == 16 || active_page == 17) s.maximum = available_cars - 1;
        if (active_page == 9 && selected_item == 0) s.maximum = difficulty_limit_;
        if (action == 3) value = value == s.maximum ? s.minimum : value + 1;
        if (action == -3) value = value == s.minimum ? s.maximum : value - 1;
        break;
    }
    if (action == 1 || action == -1) {
        if (active_page == 15 && !preview_timer) {
            preview_slot = selected_item;
            preview_timer = 1;
        }
        const auto count = active_page == 15 ? course_count() : counts[active_page];
        do {
            selected_item = (selected_item + count + action) % count;
        } while (active_page == race_mode && selected_item == 0 && !championship_enabled);
        selections[active_page] = selected_item;
        if (active_page == 15 && preview_timer > 200) preview_slot = selected_item;
    } else if (action == 6) {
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
    } state{*this, input, network, intro};
    rd_preview_controls(delta, &control_delay, [](void* ptr) {
        auto& s = *static_cast<Poll*>(ptr);
        s.menu.poll_controls(s.keys, s.network, s.intro);
    }, &state);
    if (active_page == 19 && session.pending) {
        selected_item = session.pending - 1;
        session.pending = 0;
        transition(true);
    }
    save_preview();
}

void MenuState::poll_controls(input::InputState& input, hal::INetworkTransport* network, double* intro) {
    // g_menuResourceKeys maps scan codes to signed actions. Consume flags in scan order.
    for (i32 scan = 0; scan < 256; ++scan) {
        // Reset and setup callbacks write scan 1 after that slot has been
        // consumed. Merge it with any physical Escape on the next poll.
        bool pressed = input.consume_menu_flag(static_cast<u8>(scan));
        // Menu_Tick writes the Enter edge before Menu_UpdateVehiclePreview.
        if (scan == 28 && returning_from_race && active_page == language) pressed = true;
        if (scan == 1 && reset_back_) {
            reset_back_ = false;
            pressed = true;
        }
        if (!pressed) continue;
        save_preview();
        poll_codes(input);
        if (rd_menu_wake(&idle_time, intro)) continue;
        const bool enter = scan == 28 || scan == 156;
        const bool back = scan == 1 || (scan == 14 && !editing_name && !binding_key);
        const bool horizontal = scan == 203 || scan == 205;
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
            else if (horizontal || scan == 200 || scan == 208) sound_events.push_back(1);
        }
        if (binding_key) {
            // Menu_ProcessPageKey checks both drivers before the editor consumes
            // a scan. The reserved keys stay in capture mode.
            if (scan == 1 || scan == 12 || scan == 13 || scan == 25 || (scan >= 59 && scan <= 68) ||
                scan == 74 || scan == 78 || scan == 87 || scan == 88)
                continue;
            auto& target = settings_.key_bindings[active_page - 7][selected_item];
            bool conflict = false;
            for (auto& driver : settings_.key_bindings)
                for (auto& mapped : driver)
                    if (&mapped != &target && mapped == scan) conflict = true;
            if (conflict) {
                sound_events.emplace_back(2, 65000);
                key_conflict = 1;
                rd_set_view_distance(&control_delay, 1100);
                continue;
            }
            key_conflict = 0;
            target = static_cast<u8>(scan);
            binding_key = false;
            continue;
        }
        if (enter && (active_page == 7 || active_page == 8)) {
            binding_key = true;
            continue;
        }
        if ((active_page == 12 || active_page == 13) && selected_item == 0) {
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
        if (active_page == 16 && scan != 1 && scan != 14 && scan != 28 && scan != 156 &&
            scan != 200 && scan != 203 && scan != 205 && scan != 208) {
            constexpr int directions[] = {-3, 3, -1, 1};
            for (int i = 0; i < 4; ++i)
                if (scan == settings_.key_bindings[1][i]) {
                    sound_events.push_back(1);
                    apply_action(directions[i], network);
                    break;
                }
            continue;
        }
        switch (scan) {
        case 1:
        case 14: apply_action(-6, network); break;
        case 28:
        case 156:
            // Menu_ToggleScreenModeCallback reacquires the keyboard on both
            // sides of setup. The modal dialog owns all intervening events.
            if (active_page == multiplayer && selected_item == 1) input.reopen_keyboard();
            apply_action(6, network);
            break;
        case 200: apply_action(-1, network); break;
        case 203: apply_action(-3, network); break;
        case 205: apply_action(3, network); break;
        case 208: apply_action(1, network); break;
        }
    }
    if (!pending_callback && (callback == 1 || callback == 2)) {
        rd_menu_transition(&control_delay, transition_timers.data(), callback, 6);
        pending_callback = callback;
    }
}
} // namespace rd
