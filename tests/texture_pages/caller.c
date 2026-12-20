#include "race.h"
#include "mem.h"
#include <string.h>

extern void Race_LoadTexturePages(void);
extern volatile uint32_t g_raceTrackTextureBytes54F974;
extern uint8_t * volatile g_raceTrackTexture5530F0;
extern uint8_t * volatile g_raceCarsTexture5530F4;
extern uint8_t * volatile g_raceLightTexture5530FC;
extern uint8_t * volatile g_raceSmokeTexture553100;
extern uint8_t * volatile g_raceDarkSmokeTexture553104;
extern uint8_t * volatile g_raceBoomTexture553108;
extern uint8_t * volatile g_raceExSmokeTexture55310C;
extern uint8_t * volatile g_raceDivSpriteTexture5530F8;
extern uint8_t * volatile g_raceTextureEnd553110;

int main(void)
{
    uint8_t *pages[8];
    unsigned i;

    Mem_InitPools();
    Mem_InitHandles();
    g_variable55307C = Mem_CreatePool("Texture pages");
    strcpy(g_variable553790, "TEST");
    strcpy(g_variable552F40, "01");
    RACE_LIVE_ALLOCATION_BYTES = 0;
    Race_LoadTexturePages();
    if (RACE_LIVE_ALLOCATION_BYTES != 0x9ffff) return 86;
    pages[0] = g_raceTrackTexture5530F0;
    pages[1] = g_raceCarsTexture5530F4;
    pages[2] = g_raceLightTexture5530FC;
    pages[3] = g_raceSmokeTexture553100;
    pages[4] = g_raceDarkSmokeTexture553104;
    pages[5] = g_raceBoomTexture553108;
    pages[6] = g_raceExSmokeTexture55310C;
    pages[7] = g_raceDivSpriteTexture5530F8;
    if (g_raceTrackTextureBytes54F974 != 65536 || ((uintptr_t)pages[0] & 65535)) return 2;
    for (i = 0; i < 8; ++i) {
        if (pages[i] != pages[0] + 65536*i) return 3;
        if (pages[i][0] != i+1 || pages[i][i] != i+1 || pages[i][i+1]) return 4;
    }
    return g_raceTextureEnd553110 != pages[0] + 8*65536;
}
