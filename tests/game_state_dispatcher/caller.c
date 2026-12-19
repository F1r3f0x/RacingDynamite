/* Native caller for Game_StateDispatcher (0x172b0). */
#include <stdint.h>

extern int32_t Game_StateDispatcher(void);
extern int32_t g_gameMainState;
extern int32_t g_gameMenuState;
extern int32_t g_gameMenuSelected;
extern int32_t g_gameRaceLoadStage;
extern int32_t g_gameInRace;
extern int32_t g_gameFlag563BF4;

int main(void)
{
    int32_t rc;

    g_gameMainState = 0;
    g_gameMenuState = 0;
    g_gameMenuSelected = 0;
    g_gameRaceLoadStage = 0;
    g_gameInRace = 0;
    g_gameFlag563BF4 = 0;
    rc = Game_StateDispatcher();
    if (rc != 0) {
        return 86;
    }
    return 0;
}
