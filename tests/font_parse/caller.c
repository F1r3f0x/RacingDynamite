#include "geputget.h"
#include "mem.h"
#include <stdio.h>
#include <string.h>

__declspec(dllimport) void __stdcall ExitProcess(unsigned long code);
static unsigned char file[2124 + 48];
static int calls;

static GfxSpriteHandle *capture(const GfxSpriteDescriptor *desc, GfxSpriteHandle *handle)
{
    int glyph = calls ? 223 : 0;
    const uint8_t *pixels = (const uint8_t *)desc->words[4];
    if (handle || desc->words[2] != 3)
        ExitProcess(41);
    if (desc->words[1] != 4 + calls || desc->words[3] || desc->words[5] != desc->words[1] ||
        desc->words[6] || desc->words[7] || *pixels != 101 + calls)
        ExitProcess(42);
    if (g_fonts[0].in_use || !g_fonts[0].glyph_present[glyph] || g_fonts[0].widths[223] != 5)
        ExitProcess(43);
    ++calls;
    return calls == 1 ? NULL : (GfxSpriteHandle *)123;
}

int main(void)
{
    FILE *stream;
    Mem_InitPools();
    Mem_InitHandles();
    g_spriteHandleOp = capture;
    memcpy(file, "LFT", 4);
    file[4] = 100;
    file[8] = 17;
    file[10] = 3;
    memset(file + 12, 0xff, 224 * 4);
    memset(file + 12, 0, 4);
    memset(file + 12 + 223 * 4, 0, 4);
    file[12 + 223 * 4] = 24;
    file[1676] = 4;
    file[1676 + 223 * 2] = 5;
    file[2124] = 101;
    file[2124 + 24] = 102;
    stream = fopen("test.lft", "wb");
    if (!stream || fwrite(file, 1, sizeof(file), stream) != sizeof(file) || fclose(stream))
        ExitProcess(44);
    if (Font_Load("test.lft", 33) != 0 || calls != 2 || g_fonts[0].in_use != 1 ||
        !g_fonts[0].glyph_present[0] || g_fonts[0].glyph_handles[0] ||
        g_fonts[0].glyph_handles[223] != (GfxSpriteHandle *)123 || g_fonts[0].height != 17)
        ExitProcess(45);
    return 0;
}
