#include <windows.h>
#include "platform.h"
#include "race.h"

static void (*volatile stage)(void) = Race_LoadStage3;
static int calls, released, pitch;
static uint32_t checksum;
static int seen[99];

static GfxSpriteHandle *capture(const GfxSpriteDescriptor *desc, GfxSpriteHandle *handle)
{
    int word;
    if (desc) {
        for (word = 1; word < 8; ++word)
            if (word != 3)
                checksum = (checksum ^ desc->words[word]) * 16777619u;
        if (handle || ++calls > 98)
            ExitProcess(41);
        if (calls <= 17 && desc->words[5] != pitch)
            ExitProcess(86);
        if (calls == 93 && (uintptr_t)g_raceHudAlternateHandles[2][0] != 92)
            ExitProcess(42);
        return (GfxSpriteHandle *)(uintptr_t)calls;
    }
    if (!handle || (uintptr_t)handle > 98 || seen[(uintptr_t)handle]++)
        ExitProcess(43);
    ++released;
    return NULL;
}

int main(void)
{
    static const int pitches[] = {123, 227, 256};
    /* FNV word folds of the six assigned fields from the Windows runs. */
    static const uint32_t expected[] = {0xd1e8e873u, 0xad92e58eu, 0x6fd8aa35u};
    int color, i;
    g_raceHudAssetSourceA = (uint8_t *)0x20000000;
    g_raceHudAssetSourceB = (uint8_t *)0x20100000;
    g_raceHudAssetSourceWideA = (uint8_t *)0x20200000;
    g_raceHudAssetSourceWideB = (uint8_t *)0x20300000;
    g_raceHudAssetSecondarySource = (uint8_t *)0x20400000;
    g_raceHudAssetSecondarySourceStandard = (uint8_t *)0x20500000;
    g_raceHudAssetSecondarySourceWide = (uint8_t *)0x20600000;
    g_pSysGfxPic = (uint8_t *)0x20700000;
    g_pSysG2Pic = (uint8_t *)0x20800000;
    g_raceHudAlternateSource = (uint8_t *)0x20900000;
    if (stage != Race_LoadStage3)
        return 40;
    g_spriteHandleOp = capture;
    g_gameResolutionMode = g_ScreenSizeSetting = g_IsSplitScreen = 0;
    for (color = 0; color < 3; ++color) {
        for (i = 1; i <= 98; ++i)
            seen[i] = 0;
        calls = released = 0;
        checksum = 2166136261u;
        pitch = pitches[color];
        g_ActiveFontColor = color;
        g_raceHudLayoutSelectorTable[0] = (color + 1) % 3;
        Race_InitHudAssets();
        if (calls != 98 || g_ActiveFontColor != (color + 1) % 3 ||
            (uintptr_t)g_raceHudAlternateHandles[2][0] != 93)
            return 44;
        if (checksum != expected[color])
            return 46;
        Race_ReleaseHudAssets();
        if (released != 97 || seen[92])
            return 45;
    }
    return 0;
}
