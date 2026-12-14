#include "geputget.h"
#include <windows.h>

void Gfx_BuildResourceColorCube(const uint8_t *palette, uint8_t *output);

extern int32_t g_resourceSquareSpan[599];
extern int32_t *volatile g_resourceSquareTable;

static uint8_t palette[256 * 3];
static uint8_t initialized[32768 + 2];

int main(void)
{
    unsigned int i, index, level;
    uint8_t *output = &initialized[1];

    if (g_resourceSquareTable != 0)
        ExitProcess(41);
    initialized[0] = 0xA7;
    initialized[sizeof(initialized) - 1] = 0xD9;
    Gfx_BuildResourceColorCube(palette, output);
    for (i = 0; i < 32768; ++i) {
        if (output[i] != 0)
            ExitProcess(42);
    }
    if (initialized[0] != 0xA7 || initialized[sizeof(initialized) - 1] != 0xD9)
        ExitProcess(43);

    if (g_resourceSquareTable != &g_resourceSquareSpan[299])
        ExitProcess(46);
    /* The cube's second call must leave the already-centered table alone.
     * The last positive entry is outside all differences used by this cube. */
    g_resourceSquareTable[299] = 7;
    for (i = 0; i < 256; ++i) {
        palette[3 * i] = (uint8_t)i;
        palette[3 * i + 1] = (uint8_t)i;
        palette[3 * i + 2] = (uint8_t)i;
    }
    Gfx_BuildResourceColorCube(palette, output);
    for (i = 0; i < 32768; ++i) {
        unsigned int red = (i / 1024u) * 8u;
        unsigned int green = ((i / 32u) % 32u) * 8u;
        unsigned int blue = (i % 32u) * 8u;
        level = (red + green + blue + 1u) / 3u;
        if (output[i] != level)
            ExitProcess(44);
    }
    if (g_resourceSquareTable[299] != 7)
        ExitProcess(47);
    for (index = 0; index < 32; ++index) {
        i = index * (1024u + 32u + 1u);
        if (output[i] != index * 8u)
            ExitProcess(45);
    }
    return 0;
}
