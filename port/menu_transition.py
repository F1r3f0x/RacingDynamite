"""Build the two menu transition callbacks with per-menu timer and delay slots."""
from pathlib import Path
import sys

FUNCTIONS = ('Menu_SetViewDistanceA', 'Menu_SetViewDistanceB', 'Gfx_SetViewDistance')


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
'''


if __name__ == '__main__':
    Path(sys.argv[3]).write_text(generate(Path(sys.argv[1]), Path(sys.argv[2])))
