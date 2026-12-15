#include "race.h"
#include "platform.h"

static int32_t viewport[19];

int MirrorFixture(void)
{
    int row, column;
    uint8_t *frame = g_gameSurfaceBuffer563DB0;
    g_gameWidth553000 = 16;
    g_pGamePlayers = (uint8_t *)viewport;
    viewport[0x2c / 4] = 1;
    viewport[0x30 / 4] = 1;
    viewport[0x34 / 4] = 8;
    viewport[0x38 / 4] = 3;
    for (row = 0; row < 4; ++row)
        for (column = 0; column < 16; ++column)
            frame[row * 16 + column] = (uint8_t)(row * 16 + column);
    Race_MirrorViewportH(0);
    for (row = 0; row < 4; ++row) {
        for (column = 0; column < 16; ++column) {
            int expected = (row == 1 || row == 2) && column >= 1 && column < 8 ? 8 - column : column;
            if (frame[row * 16 + column] != row * 16 + expected)
                return 67;
        }
    }
    return 0;
}

int main(void)
{
    return MirrorFixture();
}
