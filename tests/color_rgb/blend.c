#include "color.h"
#include <windows.h>

static uint8_t palette[256 * 3];
static uint8_t output[65536 + 2];
static const int alphas[] = {0, 64, 128, 256};

int main(void)
{
    unsigned int a;
    int i, j, alpha;
    for (i = 0; i < 256; ++i)
        palette[i * 3] = palette[i * 3 + 1] = palette[i * 3 + 2] = (uint8_t)i;
    output[0] = 0xa5;
    output[65537] = 0x5a;
    for (a = 0; a < sizeof(alphas) / sizeof(alphas[0]); ++a) {
        alpha = alphas[a];
        Color_BuildBlendTable(palette, output + 1, alpha);
        for (i = 0; i < 256; ++i)
            for (j = 0; j < 256; ++j)
                if (output[1 + i * 256 + j] != (j * alpha + i * (256 - alpha)) / 256)
                    ExitProcess(42);
        for (i = 0; i < 256; ++i)
            for (j = 0; j < 3; ++j)
                if (palette[i * 3 + j] != (uint8_t)i)
                    ExitProcess(16);
        if (output[0] != 0xa5 || output[65537] != 0x5a) ExitProcess(15);
    }
    return 0;
}
