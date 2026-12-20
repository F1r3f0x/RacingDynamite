#include "race.h"
#include "mem.h"
#include <string.h>

extern void Race_LoadTexturePages(void);
extern volatile uint32_t g_raceTrackTextureBytes;
extern uint8_t * volatile g_raceTrackTexture;
extern uint8_t * volatile g_raceCarsTexture;
extern uint8_t * volatile g_raceLightTexture;
extern uint8_t * volatile g_raceSmokeTexture;
extern uint8_t * volatile g_raceDarkSmokeTexture;
extern uint8_t * volatile g_raceBoomTexture;
extern uint8_t * volatile g_raceExSmokeTexture;
extern uint8_t * volatile g_raceDivSpriteTexture;
extern uint8_t * volatile g_raceTextureEnd;

int main(void)
{
    uint8_t *pages[8];
    unsigned i;

    Mem_InitPools();
    Mem_InitHandles();
    g_raceMemoryPool = Mem_CreatePool("Texture pages");
    strcpy(g_currentTrackDir, "TEST");
    strcpy(g_currentTrackBaseName, "01");
    RACE_LIVE_ALLOCATION_BYTES = 0;
    Race_LoadTexturePages();
    if (RACE_LIVE_ALLOCATION_BYTES != 0x9ffff) return 86;
    pages[0] = g_raceTrackTexture;
    pages[1] = g_raceCarsTexture;
    pages[2] = g_raceLightTexture;
    pages[3] = g_raceSmokeTexture;
    pages[4] = g_raceDarkSmokeTexture;
    pages[5] = g_raceBoomTexture;
    pages[6] = g_raceExSmokeTexture;
    pages[7] = g_raceDivSpriteTexture;
    if (g_raceTrackTextureBytes != 65536 || ((uintptr_t)pages[0] & 65535)) return 2;
    for (i = 0; i < 8; ++i) {
        if (pages[i] != pages[0] + 65536*i) return 3;
        if (pages[i][0] != i+1 || pages[i][i] != i+1 || pages[i][i+1]) return 4;
    }
    return g_raceTextureEnd != pages[0] + 8*65536;
}
