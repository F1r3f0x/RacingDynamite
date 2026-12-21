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
constexpr i32 counts[] = {2, 2, 2, 1, 1, 1, 1, 8, 8, 3, 6, 3, 7, 7, 1, 7, 1, 1, 4, 2, 2, 2, 7, 5, 1};
struct Setting {
    i32 page, item, minimum, maximum, initial;
};
constexpr Setting settings[] = {{9, 0, 0, 0, 0},  {9, 1, 0, 1, 1},  {9, 2, 0, 1, 1},    {10, 0, 0, 2, 0},
                                {10, 1, 0, 3, 3}, {10, 2, 0, 1, 0}, {10, 3, 0, 1, 0},   {10, 4, 0, 1, 1},
                                {10, 5, 0, 1, 1}, {11, 0, 0, 1, 1}, {11, 1, 0, 10, 10}, {11, 2, -1, 7, 0},
                                {12, 1, 0, 1, 1}, {12, 2, 0, 3, 0}, {12, 3, 0, 1, 0},   {13, 1, 0, 1, 0},
                                {13, 2, 0, 3, 0}, {13, 3, 0, 1, 0}, {16, 0, 0, 10, 0},  {17, 0, 0, 10, 0},
                                {21, 0, 0, 6, 0}, {21, 1, 0, 1, 0}, {24, 0, 0, 4, 0}};
} // namespace
MenuState::MenuState() {
    selections[11] = 1;
    for (auto s : settings)
        values[s.page][s.item] = s.initial;
}

void MenuState::transition(bool forward) {
    if (!forward) {
        if (depth == 0) {
            exit_requested = true;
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
            break;
        }
    }
    selected_item = selections[active_page];
}

void MenuState::apply_action(i32 action) {
    // Menu_ProcessPageKey suppresses Back on the main page and skips language 1.
    if (active_page == main_menu && action == -6) return;
    // The offline lobby cannot accept a start request.
    if (active_page == lobby) return;
    auto& value = values[active_page][selected_item];
    if ((active_page == 12 || active_page == 13) && selected_item == 2) {
        const auto other = values[25 - active_page][2];
        if (other == 1 || other == 2) {
            if (value == 0 && action == 3) value = 2;
            if (value == 3 && action == -3) value = 1;
        }
    }
    if (active_page == language && ((value == 0 && action == 3) || (value == 2 && action == -3))) value = 1;
    for (auto s : settings) {
        if (s.page != active_page || s.item != selected_item) continue;
        numeric_cache = value;
        if (action == 3) value = value == s.maximum ? s.minimum : value + 1;
        if (action == -3) value = value == s.minimum ? s.maximum : value - 1;
        break;
    }
    if (action == 1 || action == -1) {
        const auto count = counts[active_page];
        do {
            selected_item = (selected_item + count + action) % count;
        } while (active_page == race_mode && selected_item == 0 && !championship_enabled);
        selections[active_page] = selected_item;
    } else if (action == 6) {
        if (active_page == main_menu) championship_enabled = true;
        if (active_page == multiplayer) {
            championship_enabled = selected_item == 0;
            if (!championship_enabled && !selections[race_mode]) selections[race_mode] = 1;
        }
        transition(!(active_page <= 2 && selected_item == 1));
    } else if (action == -6)
        transition(false);
}

void MenuState::process_controls(input::InputState& input) {
    callback = 0;
    // g_menuResourceKeys maps scan codes to signed actions. Consume flags in scan order.
    for (i32 scan = 0; scan < 256; ++scan) {
        if (!input.consume_press(static_cast<u8>(scan))) continue;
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
}
} // namespace rd
