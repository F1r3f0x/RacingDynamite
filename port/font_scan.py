"""Adapt font.c's font lifecycle and text scans to bounded strings and atlas handle IDs."""
from pathlib import Path
from textwrap import dedent, indent
import sys
import re

FUNCTIONS = ('Game_InitFonts', 'Game_InitResources', 'Font_InitSystem', 'Font_Unload', 'Font_Shutdown', 'Font_Parse',
             'Font_Load', 'Font_GetTextWidth', 'Font_DrawText')


def lifecycle(font):
    def body(name):
        start = font.index('{', font.index('int ' + name + '('))
        return (font[start:font.index('\n}', start)+2]
                .replace('g_fontSystemInitialized', '(*rt->initialized)')
                .replace('g_fileErrorLine', '(*rt->error)')
                .replace('g_fonts', 'rt->slots'))

    # Native contexts own their slots and atlas. Registration and release of
    # Windows process cleanup callbacks are handled by the engine lifetime.
    init = body('Font_InitSystem')
    init = init[:init.index('    g_fontSubsystemHandle')] + init[init.index('    for (i ='):]
    yield 'int rd_font_init(RdFontRuntime *rt) ' + init
    unload = body('Font_Unload').replace('Gfx_HandleOpDispatch(0, ', 'rt->release(rt->context, ')
    yield 'int rd_font_unload(RdFontRuntime *rt, int font_id) ' + unload
    shutdown = body('Font_Shutdown').replace('    Mem_ReleaseHandleId(g_fontSubsystemHandle);', '')
    yield 'int rd_font_shutdown(RdFontRuntime *rt) ' + shutdown.replace('Font_Unload(i)', 'rd_font_unload(rt, i)')

    yield '''#include <string.h>
#include <rd/core/math/x87_trig.h>
enum { FONT_STATE_SIGNATURE_BYTES = 4 };
static const char g_fontFileSignature[] = "LFT";
typedef struct { intptr_t words[8]; } GfxSpriteDescriptor;'''
    end = font.index('} FontFileHeader;') + len('} FontFileHeader;')
    yield font[font.rindex('typedef struct {', 0, end):end]
    yield '''_Static_assert(sizeof(FontFileHeader) == 2124, "LFT header");
static uint32_t publish(RdFontRuntime *rt, const GfxSpriteDescriptor *desc,
                        const uint8_t *buffer, size_t size) {
    int32_t w = desc->words[1], h = desc->words[2];
    size_t start = (size_t)desc->words[4];
    const uint8_t *pixels = NULL;
    if (start >= sizeof(FontFileHeader) && start <= size &&
        (w <= 0 || h <= 0 || (size_t)w * h <= size - start))
        pixels = buffer + start;
    return rt->create(rt->context, w, h, desc->words[5], pixels);
}'''
    parse = body('Font_Parse')
    parse = parse.replace('const volatile FontFileHeader *header = (const volatile FontFileHeader *)buffer;',
                          'FontFileHeader storage;\n    const FontFileHeader *header = &storage;')
    parse = parse.replace('uintptr_t pixels = (uintptr_t)buffer +', 'intptr_t pixels =')
    parse = parse.replace('Font_InitSystem();', '''rd_font_init(rt);
    if (size < sizeof(storage)) {
        *rt->error = 1050;
        return -1;
    }
    memcpy(&storage, buffer, sizeof(storage));''')
    parse = parse.replace('glyph_handles[i] = NULL;', 'glyph_handles[i] = 0;')
    parse = parse.replace('Gfx_HandleOpDispatch(&descriptor, NULL)', 'publish(rt, &descriptor, buffer, size)')
    yield 'int rd_font_parse(RdFontRuntime *rt, const uint8_t *buffer, size_t size) ' + parse
    # FileService supplies the buffer and releases it after the call.
    load = body('Font_Load')
    yield '''int rd_font_load(RdFontRuntime *rt, const uint8_t *buffer, size_t size) {
    ''' + load[load.index('if (buffer'):load.index('    /*')] + '''    return rd_font_parse(rt, buffer, size);
}'''


def generate(font, menu):
    yield '''#include <rd/core/gfx/font_scan.h>
typedef RdFontSlot FontSlot;
typedef struct { int32_t x, y; } Point2D;
enum { MAX_FONTS = 30, FONT_GLYPH_COUNT = 224, FONT_CHARACTER_BASE = 32 };
_Static_assert(sizeof(FontSlot) == 1600 && offsetof(FontSlot, glyph_present) == 30 &&
               offsetof(FontSlot, glyph_handles) == 256 && offsetof(FontSlot, widths) == 1152,
               "font slot layout");
'''
    start = font.index('const double g_fontSpaceFactor')
    yield font[start:font.index('#pragma', start)]
    yield from lifecycle(font)
    start = menu.index('for (i = 0; i < ', menu.index('int32_t Menu_InitMenuData(void)'))
    start = menu.rindex('\n', 0, start) + 1
    loop = dedent(menu[start:menu.index('}', start) + 1])
    yield 'void rd_font_menu(RdFontSlot *slots) {\n    int i;\n' + indent(loop, '    ') + '\n}'

    # Windows uses signed bytes for character indices. Low indices can read
    # the slot header or the preceding slot. Keep those reads inside the
    # context's font array, even when the Windows index is negative.
    yield '''
static uint32_t slot_read(const FontSlot *slots, int id, int offset, size_t bytes) {
    uint32_t value = 0;
    if (offset < 0) {
        if (!id) return 0;
        --id;
        offset += (int)sizeof(FontSlot);
    }
    memcpy(&value, (const uint8_t *)&slots[id] + offset, bytes);
    return value;
}
'''
    for name, signature in [
        ('Font_GetTextWidth', 'rd_font_width(const RdFontSlot *g_fonts, int font_id, const char *text, size_t length, int *error)'),
        ('Font_DrawText', 'rd_font_draw(const RdFontSlot *g_fonts, int font_id, const char *text, size_t length, int x, int y, void *context, RdGlyphDraw draw)'),
    ]:
        start = font.index('{', font.index('int ' + name + '('))
        body = font[start:font.index('\n}', start) + 2]
        body = body.replace('strlen(text)', 'length').replace('strlen(*live_text)', 'length')
        body = body.replace('*(volatile int *)&g_fileErrorLine', '*error')
        # Preserve the binary64 factor but keep the product in x87 precision
        # until truncation. At height 20, rounding to double changes 6 to 7.
        body = body.replace('double space = height *', 'rd_ext80_t space = (rd_ext80_t)height *')
        body = body.replace('*(const volatile uint8_t *)(base + FONT_PRESENCE_BIAS + ch)',
                            'slot_read(g_fonts, font_id, (int)offsetof(FontSlot, glyph_present) + ch - FONT_CHARACTER_BASE, 1)')
        body = body.replace('*(const volatile int16_t *)(base + FONT_WIDTH_BIAS + ch * 2)',
                            '(int16_t)slot_read(g_fonts, font_id, (int)offsetof(FontSlot, widths) + (ch - FONT_CHARACTER_BASE) * 2, 2)')
        body = body.replace('GfxSpriteHandle *handle;', 'uint32_t handle;')
        body = body.replace('*(GfxSpriteHandle * volatile *)(base + FONT_HANDLE_BIAS + ch * 4)',
                            'slot_read(g_fonts, font_id, (int)offsetof(FontSlot, glyph_handles) + (ch - FONT_CHARACTER_BASE) * 4, 4)')
        body = body.replace('Gfx_DrawDispatch(handle, &position, NULL);',
                            'draw(context, handle, position.x, position.y);')
        body = body.replace(
            'proportional = font->is_proportional;', '(void)discarded;\n    proportional = font->is_proportional;')
        yield 'int ' + signature + '\n' + body


def system_assets(resources, platform, race):
    yield '#include "startup_text.h"'
    start = resources.index('GameStartupText g_gameStartupText =')
    yield resources[start:resources.index('\n};', start)+3]
    start = resources.index('    loaded = File_LoadToMemory(')
    fonts = resources[start:resources.index('\n}', start)]
    # Return failures to the engine instead of terminating the host process.
    for field, kind in [('pictureFile', 'SHEET'), ('secondPictureFile', 'PODIUM'), ('paletteFile', 'PALETTE')]:
        begin = fonts.index('    loaded =') if kind != 'PALETTE' else fonts.index('    sprintf(')
        end = fonts.index('    }', begin) + 5
        fonts = fonts[:begin] + f'    if (!load(context, RD_SYSTEM_{kind}, g_systemFontText.{field})) return 0;' + fonts[end:]
    fonts = re.sub(r'Font_Load\(([^,]+), 0\)', r'load(context, RD_SYSTEM_FONT, \1)', fonts)
    fonts = fonts.replace('g_SystemFonts', 'ids').replace('        uint32_t slot_offset;\n', '')
    # Windows writes through ID -1 before reporting failure. Keep all stores
    # in the supplied slot table and report the failing position instead.
    fonts = fonts[:fonts.index('        /* Preserve')]
    for field in ('is_proportional', 'extra_spacing'):
        assert f'&g_fonts[0].{field} + slot_offset) = 1;' in resources
    yield '''int rd_system_fonts(RdFontSlot *slots, int32_t ids[8], RdSystemLoad load, void *context) {
    int i;
''' + fonts + '''        if ((unsigned)font_id >= MAX_FONTS) return -1 - i;
        slots[font_id].is_proportional = 1;
        slots[font_id].extra_spacing = 1;
    }
    return 1;
}'''
    table = re.search(r'int32_t g_sysGfxSpriteTableData\[4\] = [^;]+;', race)[0]
    start = platform.index('    for (row_offset =', platform.index('int32_t Game_InitResources(void)'))
    lookup = platform[start:platform.index('    g_spriteRenderLookup =', start)]
    start = platform.index('    for (i = 0; i < 4; i++)', platform.index('    Game_InitFonts();'))
    art = platform[start:platform.index('    Menu_InitBackground();', start)]
    art = art.replace('uint8_t * volatile *picture', 'const uint8_t **picture').replace('uint8_t *pixels;', 'const uint8_t *pixels;')
    art = art.replace('g_pSysGfxSpriteTable', 'g_sysGfxSpriteTableData')
    for dest, idx in [('g_gameSysGfxHandles[i]', 'i'), ('g_gameMouseCursorHandle', '4')]:
        art = art.replace(dest + ' = (int32_t)(uintptr_t)Gfx_HandleOpDispatch((const GfxSpriteDescriptor *)&desc, 0);',
                          f'sprites[{idx}] = desc;')
    yield '''void rd_system_art(uint8_t *g_pGameColorLookup, const uint8_t *g_pSysGfxPic, RdSystemSprite sprites[5]) {
    int32_t row, row_offset, col, i;
    RdSystemSprite desc;
    static const ''' + table + '\n' + lookup + art + '}'


if __name__ == '__main__':
    font, menu, resources, platform, race = (Path(arg).read_text() for arg in sys.argv[1:6])
    Path(sys.argv[6]).write_text('#ifdef __cplusplus\n#define _Static_assert static_assert\n#endif\n' + '\n'.join((*generate(font, menu), *system_assets(resources, platform, race))) + '\n')
