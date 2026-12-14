#include "color.h"
#include "platform.h"

static uint8_t palette[768] = {160, 160, 160, 212, 212, 180, 96, 96, 96};
static uint8_t gray[3] = {180, 180, 180};

int main(void)
{
    uint8_t result[2] = {0xee, 0xdd};
    Color_BuildShadingTableBanded(gray, 1, gray, 1, result, palette, 0xabcdefff);
    /* Exactly 2048 is close enough. Gray 160 is closer but outside band 3. */
    if (g_paletteBands[0][0] != 3 || result[0] != 1)
        ExitProcess(41);
    if (g_paletteBands[0][253] != -1 || g_paletteBands[3][0] != 1 ||
        g_paletteBands[3][1] != -1 || result[1] != 0xdd ||
        g_paletteChromaticityRed[1] != 89 || g_paletteChromaticityGreen[3] != 85)
        ExitProcess(42);
    return 0;
}