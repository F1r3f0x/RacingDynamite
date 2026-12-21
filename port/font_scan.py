"""Adapt font.c's two text scans to bounded strings and atlas handle IDs."""
from pathlib import Path
from textwrap import dedent, indent
import sys


def generate(font, menu):
    yield '''#include <rd/core/gfx/font_scan.h>
typedef RdFontSlot FontSlot;
typedef struct { int32_t x, y; } Point2D;
enum { MAX_FONTS = 30, FONT_CHARACTER_BASE = 32 };
_Static_assert(sizeof(FontSlot) == 1600 && offsetof(FontSlot, glyph_present) == 30 &&
               offsetof(FontSlot, glyph_handles) == 256 && offsetof(FontSlot, widths) == 1152,
               "font slot layout");
'''
    start = font.index('const double g_fontSpaceFactor')
    yield font[start:font.index('#pragma', start)]
    for source, name, signature in [
        (font, 'int Font_InitSystem(void)', 'rd_font_init(RdFontSlot *g_fonts)'),
        (menu, 'int32_t Menu_InitMenuData(void)', 'rd_font_menu(RdFontSlot *slots)'),
    ]:
        start = source.index('for (i = 0; i < ', source.index(name))
        start = source.rindex('\n', 0, start) + 1
        loop = dedent(source[start:source.index('}', start) + 1])
        yield 'void ' + signature + ' {\n    int i;\n' + indent(loop, '    ') + '\n}'

    for name, signature in [
        ('Font_GetTextWidth', 'rd_font_width(const RdFontSlot *g_fonts, int font_id, const char *text, size_t length, int *error)'),
        ('Font_DrawText', 'rd_font_draw(const RdFontSlot *g_fonts, int font_id, const char *text, size_t length, int x, int y, void *context, RdGlyphDraw draw)'),
    ]:
        start = font.index('{', font.index('int ' + name + '('))
        body = font[start:font.index('\n}', start) + 2]
        # The original walks signed bytes. Never read before the glyph table
        # for non-printable input, or beyond the end of a string_view.
        body = body.replace('strlen(text)', 'length').replace('strlen(*live_text)', 'length')
        body = body.replace('*(volatile int *)&g_fileErrorLine', '*error')
        body = body.replace('/* Signed characters can address bytes before the first glyph. */',
                            '/* Control bytes have no portable glyph. */')
        body = body.replace('*(const volatile uint8_t *)(base + FONT_PRESENCE_BIAS + ch)',
                            'ch < FONT_CHARACTER_BASE ? 0 : font->glyph_present[ch - FONT_CHARACTER_BASE]')
        body = body.replace('*(const volatile int16_t *)(base + FONT_WIDTH_BIAS + ch * 2)',
                            '(int16_t)font->widths[ch - FONT_CHARACTER_BASE]')
        body = body.replace('GfxSpriteHandle *handle;', 'uint32_t handle;')
        body = body.replace('*(GfxSpriteHandle * volatile *)(base + FONT_HANDLE_BIAS + ch * 4)',
                            'font->glyph_handles[ch - FONT_CHARACTER_BASE]')
        body = body.replace('Gfx_DrawDispatch(handle, &position, NULL);',
                            'draw(context, handle, position.x, position.y);')
        body = body.replace(
            'proportional = font->is_proportional;', '(void)discarded;\n    proportional = font->is_proportional;')
        yield 'int ' + signature + '\n' + body


if __name__ == '__main__':
    Path(sys.argv[3]).write_text('\n'.join(generate(Path(sys.argv[1]).read_text(), Path(sys.argv[2]).read_text())) + '\n')
