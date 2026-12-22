"""Compile menu.c's linked panel renderer with bounded native surface access."""
from pathlib import Path
import sys

FUNCTIONS = ('Menu_InitBackground', 'Menu_FreeBackgroundNodes', 'Menu_ClearBackgroundNodes',
             'Menu_AddBackgroundNode', 'Menu_DrawGlyph', 'Menu_FillSpan', 'Menu_DrawBackgroundNode', 'Menu_DrawBackground')


def generate(source):
    text = source.read_text()

    def function(name):
        start = text.index('void ' + name + '(')
        return 'static ' + text[start:text.index('\n}', start) + 2] + '\n'

    yield '''#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <rd/core/gfx/menu_panels.h>

typedef struct MenuBackgroundNode {
    int32_t x, x_end, y, field_c, flags;
    struct MenuBackgroundNode *next;
} MenuBackgroundNode;

static _Thread_local struct { MenuBackgroundNode *head; } g_menuBackgroundStorage;
static _Thread_local MenuBackgroundNode **g_menuBackgroundNodeTail;
static _Thread_local const uint8_t *g_menuBackgroundBuffer;
static _Thread_local uint8_t *g_menuDrawSurface;
static _Thread_local int32_t g_menuDrawPitch, g_menuSpanRemapMode;
static _Thread_local int32_t g_menuGlyphRemapUpper, g_menuGlyphRemapLower;
static _Thread_local uint8_t g_menuCharRemapTable[256];
static _Thread_local ptrdiff_t surface_bytes;
'''
    # The VFS supplies the DAT bytes. Keep the original palette and translation loops.
    init = function('Menu_InitBackground')
    yield 'static void init_colors(void) {\n    int i;'
    yield init[init.index('    signed char remapPairs'):init.index('    g_menuBackgroundStorage.head')]
    yield init[init.index('    for (i = 0; i < 256; i++)'):]

    yield function('Menu_FreeBackgroundNodes')
    yield function('Menu_ClearBackgroundNodes')
    yield function('Menu_AddBackgroundNode').replace('    node->x = x;', '''    if (!node) return;
    node->x = x;''')
    yield function('Menu_FillSpan')

    # Windows uses linear offsets even when the right edge crosses a scanline.
    # Delay forming pointers until the offset lies within the native allocation.
    yield '''static void span(ptrdiff_t offset, int32_t width, uint8_t color) {
    if (offset >= surface_bytes || offset + width <= 0) return;
    if (offset < 0) {
        width += (int32_t)offset;
        offset = 0;
    }
    if (offset + width > surface_bytes) width = (int32_t)(surface_bytes - offset);
    Menu_FillSpan(g_menuDrawSurface + offset, width, color);
}
'''
    glyph = function('Menu_DrawGlyph')
    glyph = glyph.replace('uint8_t *dst, int32_t dst_pitch', 'ptrdiff_t dst, int32_t dst_pitch')
    glyph = glyph.replace('uint32_t source = (uint32_t)(uintptr_t)src', 'uintptr_t source = (uintptr_t)src')
    glyph = glyph.replace('uint32_t destination = (uint32_t)(uintptr_t)dst;', 'ptrdiff_t destination = dst;')
    glyph = glyph.replace('volatile uint8_t *out = (volatile uint8_t *)(uintptr_t)destination;',
                          'volatile uint8_t *out = g_menuDrawSurface;')
    yield glyph.replace('if (color)\n                out[x]', '''if (color && destination + x >= 0 && destination + x < surface_bytes)
                out[destination + x]''')

    yield r'''#define MENU_PIXEL(n, dx, dy) \
    (((ptrdiff_t)(n)->y * 19 + (n)->field_c + (dy)) * g_menuDrawPitch + (int32_t)(dx))
#define Menu_FillSpan span'''
    yield text[text.index('#define MENU_TILE('):text.index('/* @original Menu_DrawBackgroundNode')]
    yield function('Menu_DrawBackgroundNode')
    yield function('Menu_DrawBackground')
    yield '''
int rd_draw_panels(uint8_t *dest, ptrdiff_t bytes, int pitch, const uint8_t *tiles,
                   const RdMenuPanel *panels, size_t count) {
    init_colors();
    g_menuBackgroundNodeTail = &g_menuBackgroundStorage.head;
    for (size_t i = 0; i < count; ++i) {
        const RdMenuPanel *p = panels + i;
        MenuBackgroundNode **tail = g_menuBackgroundNodeTail;
        Menu_AddBackgroundNode(p->x, p->cell, p->width, p->offset, p->alternate);
        if (!*tail) {
            Menu_ClearBackgroundNodes();
            return 0;
        }
    }
    g_menuBackgroundBuffer = tiles;
    surface_bytes = bytes;
    Menu_DrawBackground(dest, pitch);
    Menu_ClearBackgroundNodes();
    g_menuBackgroundBuffer = NULL;
    g_menuDrawSurface = NULL;
    return 1;
}
'''


if __name__ == '__main__':
    Path(sys.argv[2]).write_text('\n'.join(generate(Path(sys.argv[1]))))
