#include "race.h"
#include "platform.h"
#include <string.h>

static uint8_t font[0x546 + 4];

int main(void)
{
    int x, y;
    g_ShowDebugCoords = 1;
    g_pHudFontData525E58 = font;
    g_gameWidth553000 = 128;
    g_CameraPosX = g_CameraPosY = g_CameraPosZ = 0.0;
    g_CameraAngleX = g_CameraAngleY = 0.0;
    font[2] = 2;
    font[4] = 1;
    font[6] = 2;
    font[0x546] = 1;
    font[0x548] = 2;
    font[0x549] = 250;
    memset(g_gameSurfaceBuffer563DB0, 0x55, 128 * 50);
    Race_DrawDebugCoords();
    for (y = 0; y < 50; ++y) {
        int length = y < 30 ? 3 : 10;
        for (x = 0; x < 128; ++x) {
            int expected = 0x55;
            if (x < length * 3) {
                if (y % 10 == 0 && x % 3 == 0)
                    expected = 21;
                if (y % 10 == 1 && x % 3 != 2)
                    expected = x % 3 ? 14 : 22;
            }
            if (g_gameSurfaceBuffer563DB0[y * 128 + x] != expected)
                ExitProcess(41);
        }
    }
    return 0;
}
