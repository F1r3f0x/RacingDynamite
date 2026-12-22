// Exercise private functions from the same generated unit used by the game.
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

static void *nodes[100];
static size_t live;

static void checked_free(void *node) {
    assert(live && nodes[--live] == node);
    free(node);
}

#define free checked_free
#include "menu_panels.c"
#undef free
#undef Menu_FillSpan

int main(void) {
    unsigned char tile[1024], pixels[4096];
    init_colors();
    assert(fwrite(g_menuCharRemapTable, 1, 256, stdout) == 256);
    for (size_t i = 0; i < sizeof(tile); ++i) tile[i] = (unsigned char)i;
    surface_bytes = sizeof(pixels);
    g_menuDrawSurface = pixels;
    int kind, a, b, c, d;
    while (scanf("%d%d%d%d%d", &kind, &a, &b, &c, &d) == 5) {
        if (kind == 0) {
            assert(a >= 0 && a <= 100);
            Menu_ClearBackgroundNodes();
            for (int i = 0; i < a; ++i) {
                int x, y, w, offset, flags;
                assert(scanf("%d%d%d%d%d", &x, &y, &w, &offset, &flags) == 5);
                MenuBackgroundNode **tail = g_menuBackgroundNodeTail;
                assert(!*tail);
                Menu_AddBackgroundNode(x, y, w, offset, flags);
                MenuBackgroundNode *node = *tail;
                assert(node && !node->next && g_menuBackgroundNodeTail == &node->next);
                assert(node->x == x && node->y == y && node->x_end == x+w);
                assert(node->field_c == offset && node->flags == flags);
                nodes[live++] = node;
            }
            MenuBackgroundNode *node = g_menuBackgroundStorage.head;
            for (size_t i = 0; i < live; ++i, node = node->next) assert(node == nodes[i]);
            assert(!node);
            Menu_ClearBackgroundNodes();
            assert(!live && !g_menuBackgroundStorage.head);
            assert(g_menuBackgroundNodeTail == &g_menuBackgroundStorage.head);
            continue;
        }
        memset(pixels, 0x5a, sizeof(pixels));
        if (kind == 1) {
            g_menuSpanRemapMode = a;
            assert(b <= 2048);
            Menu_FillSpan(pixels + 2048, b, (uint8_t)c);
        } else {
            g_menuGlyphRemapUpper = a;
            g_menuGlyphRemapLower = b;
            assert(c > 0 && c <= 53);
            Menu_DrawGlyph(tile, c, 19, 2048, d);
        }
        if (fwrite(pixels, 1, sizeof(pixels), stdout) != sizeof(pixels)) return 1;
    }
    return !feof(stdin);
}
