"""Bind menu routes, control actions and timed callbacks to per-menu state."""
from pathlib import Path
import re
import sys

FUNCTIONS = ('Menu_TransitionPage', 'Menu_ProcessControls', 'Menu_ProcessPageKey',
             'Menu_SetViewDistanceA', 'Menu_SetViewDistanceB', 'Gfx_SetViewDistance')


def generate(menu, renderer):
    def body(source, name):
        text = source.read_text()
        start = text.index(name + '(')
        return text[text.index('{', start):text.index('\n}', start) + 2]

    return f'''#include <rd/core/gfx/menu_preview.h>
#include <stddef.h>

#define g_viewDistance (*delay)
int rd_set_view_distance(int32_t *delay, int dist)
{body(renderer, 'Gfx_SetViewDistance')}

#define Gfx_SetViewDistance(dist) rd_set_view_distance(delay, dist)
#define g_menuTransitionTimerA timers[0]
#define g_menuTransitionTimerB timers[1]
static void Menu_SetViewDistanceA(int32_t *delay, double *timers, void *item, uint8_t event)
{body(menu, 'Menu_SetViewDistanceA')}

static void Menu_SetViewDistanceB(int32_t *delay, double *timers, void *item, uint8_t event)
{body(menu, 'Menu_SetViewDistanceB')}

void rd_menu_transition(int32_t *delay, double timers[2], int callback, uint8_t event)
{{
    if (callback == 1) Menu_SetViewDistanceA(delay, timers, NULL, event);
    if (callback == 2) Menu_SetViewDistanceB(delay, timers, NULL, event);
}}
''' + navigation(menu.read_text())


def navigation(text):
    # Each destination indexes a sparse 128-entry pointer table. Resolve it
    # to page numbers instead of embedding Windows pointers in the host build.
    start = text.index('        g_menuConfigurationData.first.pages + 20,')
    table = text[start:text.index('\n    }', start)]
    table = re.sub(r'g_menuConfigurationData.first.pages(?: \+ (\d+))?',
                   lambda m: m[1] or '0', table).replace('NULL', '-1')
    assert len(re.findall(r'-?\d+', table)) == 128
    start = text.index('MenuResourceRoute g_menuResourceRoutes[25][16] =')
    routes = text[start:text.index('\n};', start) + 3]
    start = text.index('    /* Each row holds sixteen pairs')
    match = text[start:text.index('                STATE.selected_route = route;', start)]
    match = match.replace('volatile uint32_t row = STATE.routes;', 'const MenuResourceRoute *row = g_menuResourceRoutes[0];')
    match = match.replace('STATE.depth', 'depth').replace('g_menuSelectionHistory.items[i]', '(uint32_t)history[i]')
    match = match.replace('*(volatile int16_t *)(row + 4u * i)', 'row[i].criterion')
    start = text.index('        if (action == 1 || action == -1 || action == 2 || action == -2)')
    controls = text[start:text.index('        } else if (action == 6)', start)]
    # The selected row and the value pointer are stable during this block.
    controls = re.sub(r'^ +(?:page|table|count_slot|item|value) = .*?;\n', '', controls, flags=re.M)
    controls = controls.replace('VALUE(count_slot)', 'rows').replace('STATE.selected_item', 'selection')
    controls = controls.replace('SELECTED', '(int32_t)selection')
    controls = controls.replace('ITEM(table, selected)->enabled', '((enabled >> selected) & 1u)')
    controls = controls.replace('item->enabled', '((enabled >> selection) & 1u)')
    controls = controls.replace('VALUE(value)', '(*value)').replace('item->', '')
    start = text.index('    current = KEY_CURRENT();\n    page = KEY_PAGE(11);', text.index('int32_t Menu_ProcessPageKey(uint8_t scan'))
    keys = text[start:text.index('        if (action == 6)', start)]
    keys = keys.replace('    current = KEY_CURRENT();\n', '').replace('g_menuPageRuntime.saved_selection', 'selection')
    for slot, page in ((11, 12), (12, 13), (21, 24)):
        keys = keys.replace(f'KEY_PAGE({slot})', str(page))
    keys = keys.replace('g_player1ControlDevice', '(*first)').replace('g_player2ControlDevice', '(*second)')
    keys = keys.replace('g_menuSettingDifficulty', '(*language)').replace('        if (action) {\n            g_menuLanguageFlagsDirty = 1;\n        }\n', '')
    return '''
typedef struct { int16_t criterion, destination; } MenuResourceRoute;
static const ''' + routes + '''
static const int8_t pages[128] = {
''' + table + '''
};

/* A negative result identifies a callback. 25 denotes no matching row. */
int rd_menu_route(int depth, const int32_t history[16]) {
    int32_t route, i;
    uint32_t route_count = sizeof(g_menuResourceRoutes) / sizeof(g_menuResourceRoutes[0]);
    if ((unsigned)depth >= 16) return 25;
''' + match + '''
                int dest = row[depth].destination;
                if (dest < 0) return dest;
                if (dest >= 128 || pages[dest] < 0) return 25;
                return pages[dest];
            }
            if (route + 1 < (int32_t)route_count) row = g_menuResourceRoutes[route + 1];
        }
    }
    return 25;
}

int rd_menu_adjust(int action, uint32_t selection, int rows, uint32_t enabled,
                   int32_t *value, int minimum, int maximum) {
    int32_t old_selection, count, attempts, limit;
    uint32_t selected;
    if (rows < 1 || rows > 8 || selection >= (unsigned)rows) return (int)selection;
''' + controls + '''
        }
    return (int32_t)selection;
}

void rd_menu_key_options(int current, int selection, int action,
                         int32_t *first, int32_t *second, int32_t *language) {
    int page, value;
''' + keys + '''
    }
}
'''


if __name__ == '__main__':
    Path(sys.argv[3]).write_text(generate(Path(sys.argv[1]), Path(sys.argv[2])))
