#include "color.h"
#include <windows.h>

extern int32_t s_tableOfSquaresStorage[601];

static uint8_t palette[256 * 3];
static const uint8_t first[] = {0, 0, 0, 5, 5, 5, 255, 255, 255};
static const uint8_t second[] = {1, 1, 1, 32, 32, 32, 251, 251, 251, 255, 255, 255};

int main(void)
{
    uint8_t output[14];
    int i, j;
    for (i = 0; i < 256; ++i)
        palette[i * 3] = palette[i * 3 + 1] = palette[i * 3 + 2] = (uint8_t)(255 - i);
    for (i = 0; i < 601; ++i)
        s_tableOfSquaresStorage[i] = 0;
    s_tableOfSquaresStorage[0] = 0x12345678;
    s_tableOfSquaresStorage[600] = 0x76543210;
    g_tableOfSquares = 0;
    output[0] = 0xa5;
    output[13] = 0x5a;

    Color_BuildShadingTableExact(first, 3, second, 4, output + 1, palette, 0x12345678);
    for (i = 0; i < 3; ++i)
        for (j = 0; j < 4; ++j)
            if (output[1 + i * 4 + j] != 255 - (first[3 * i] + second[3 * j]) / 2)
                ExitProcess(42);
    if (output[0] != 0xa5 || output[13] != 0x5a || g_tableOfSquares != &s_tableOfSquaresStorage[300]
            || s_tableOfSquaresStorage[0] != 0x12345678 || s_tableOfSquaresStorage[600] != 0x76543210)
        ExitProcess(43);
    for (i = -299; i <= 299; ++i)
        if (g_tableOfSquares[i] != i * i) ExitProcess(44);
    return 0;
}
