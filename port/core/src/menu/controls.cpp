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

void MenuState::transition(bool forward) {
    if (!forward) {
        if (depth == 0) {
            callback = 1;
            return;
        }
        active_page = page_history[--depth];
    } else {
        if (depth + 1 >= static_cast<i32>(page_history.size())) return;
        for (const auto& route : routes) {
            i32 i = 0;
            for (; i <= depth; ++i) {
                auto criterion = route[i].criterion;
                if (criterion && criterion != selections[page_history[i]] + 1) break;
            }
            if (i <= depth) continue;
            auto dest = route[depth].destination;
            if (dest < 0) {
                callback = -dest;
                return;
            }
            page_history[++depth] = dest;
            active_page = dest;
            // Menu_DrawPageFrame resets each confirmation to No while off-page.
            if (dest <= 2) selections[dest] = 1;
            break;
        }
    }
    selected_item = selections[active_page];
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

void MenuState::apply_action(i32 action) {
    // Menu_ProcessPageKey suppresses Back on the main page and skips language 1.
    if (active_page == main_menu && action == -6) return;
    // The offline lobby cannot accept a start request.
    if (active_page == lobby) return;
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
    constexpr std::string_view names[] = {
        "BANARNE", "SURMULE", "SLASKTRATT", "FILMJOLK", "SKUNK", "SVINPOLE", "STRINGS"};
    for (std::size_t i = 0; i < codes.size(); ++i) {
        if (!input.match_code(names[i])) continue;
        codes[i] = !codes[i];
        sound_events.emplace_back(0, 65000);
        break;
    }
    if (codes[1]) difficulty_limit_ = 3;
    if (codes[2]) {
        available_cars = int(car_map.size());
        for (int i = 0; i < available_cars; ++i) car_map[i] = i;
    }
}

void MenuState::process_controls(input::InputState& input, i32 steps) {
    callback = 0;
    sound_events.clear();
    // Only the first unlocked substep can consume this frame's press flags.
    while (steps > 0 && !rd_preview_step(&control_delay)) --steps;
    if (steps <= 0) return;
    // g_menuResourceKeys maps scan codes to signed actions. Consume flags in scan order.
    for (i32 scan = 0; scan < 256; ++scan) {
        // Both reset callbacks write scan 1 after that slot has been
        // consumed. Merge it with any physical Escape on the next poll.
        bool pressed = input.consume_press(static_cast<u8>(scan));
        if (scan == 1 && reset_back_) {
            reset_back_ = false;
            pressed = true;
        }
        if (!pressed) continue;
        poll_codes(input);
        const bool enter = scan == 28 || scan == 156;
        const bool back = scan == 1 || (scan == 14 && !editing_name && !binding_key);
        const bool horizontal = scan == 203 || scan == 205;
        if (active_page == 9 && !selected_item && !difficulty_limit_ && horizontal) {
            sound_events.emplace_back(2, 65000);
            continue;
        }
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
                if (editing_name)
                    name = draft_name;
                else
                    draft_name = name;
                editing_name = !editing_name;
                continue;
            }
            if (editing_name) {
                // Menu_ProcessControls uses the physical scan table and replaces
                // the final character when all three positions are occupied.
                constexpr char chars[] = "  1234567890-=  "
                                         "QWERTYUIOP{}  AS"
                                         "DFGHJKL;'  \\ZXCV"
                                         "BNM,./ *        "
                                         "       789-456+1"
                                         "230.";
                static_assert(sizeof(chars) == 85);
                int length = 0;
                while (length < 3 && draft_name[length]) ++length;
                if (scan == 1)
                    editing_name = false;
                else if (scan == 14 && length)
                    draft_name[length - 1] = 0;
                else if (scan < 84 && (chars[scan] != ' ' || scan == 57)) {
                    if (length == 3) --length;
                    draft_name[length] = chars[scan];
                    draft_name[length + 1] = 0;
                }
                continue;
            }
        }
        if (active_page == 16 && scan != 1 && scan != 14 && scan != 28 && scan != 156 &&
            scan != 200 && scan != 203 && scan != 205 && scan != 208) {
            constexpr int directions[] = {-3, 3, -1, 1};
            for (int i = 0; i < 4; ++i)
                if (scan == settings_.key_bindings[1][i]) {
                    sound_events.push_back(1);
                    apply_action(directions[i]);
                    break;
                }
            continue;
        }
        switch (scan) {
        case 1:
        case 14: apply_action(-6); break;
        case 28:
        case 156: apply_action(6); break;
        case 200: apply_action(-1); break;
        case 203: apply_action(-3); break;
        case 205: apply_action(3); break;
        case 208: apply_action(1); break;
        }
    }
    if (callback == 1 || callback == 2) {
        rd_menu_transition(&control_delay, transition_timers.data(), callback, 6);
        pending_callback = callback;
    }
    // A press can start a new delay before the remaining substeps run.
    while (--steps > 0 && control_delay > 0) rd_preview_step(&control_delay);
}
} // namespace rd
