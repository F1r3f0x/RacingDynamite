#include <windows.h>
#include "platform.h"
#include "race.h"
#include "input_race_hotkeys.h"

static void (*volatile hotkeys)(void) = Input_ProcessRaceHotkeys;
static int calls, pitch;
static uint32_t checksum;

static GfxSpriteHandle *capture(const GfxSpriteDescriptor *desc, GfxSpriteHandle *handle)
{
    int word, slot = calls < 17 ? calls : calls + 12;
    if (!desc || (uintptr_t)handle != 101 + slot || ++calls > 37)
        ExitProcess(41);
    if (calls <= 17 && desc->words[5] != pitch)
        ExitProcess(47);
    for (word = 1; word < 8; ++word)
        if (word != 3)
            checksum = (checksum ^ desc->words[word]) * 16777619u;
    return (GfxSpriteHandle *)(uintptr_t)(0xb0000000u + slot);
}

int main(void)
{
    static const int pitches[] = {123, 227, 256};
    /* FNV word folds of the six assigned fields from the Windows runs. */
    static const uint32_t expected[] = {0xa5700344u, 0x780d0839u, 0x71197392u};
    int color, i;
    g_raceHudAssetSourceA = (uint8_t *)0x20000000;
    g_raceHudAssetSourceB = (uint8_t *)0x20100000;
    g_raceHudAssetSourceWideA = (uint8_t *)0x20200000;
    g_raceHudAssetSourceWideB = (uint8_t *)0x20300000;
    g_raceHudAssetSecondarySource = (uint8_t *)0x20400000;
    g_raceHudAssetSecondarySourceStandard = (uint8_t *)0x20500000;
    g_raceHudAssetSecondarySourceWide = (uint8_t *)0x20600000;
    if (hotkeys != Input_ProcessRaceHotkeys)
        return 40;
    g_spriteHandleOp = capture;
    for (color = 0; color < 3; ++color) {
        for (i = 0; i < 49; ++i)
            g_raceHudAssetHandles[i] = (GfxSpriteHandle *)(uintptr_t)(101 + i);
        calls = 0;
        checksum = 2166136261u;
        pitch = pitches[color];
        g_ActiveFontColor = color;
        Race_RebuildHudAssets();
        if (calls != 37 || checksum != expected[color])
            return 42;
        for (i = 0; i < 49; ++i) {
            uint32_t base = (i < 14 || (i >= 17 && i < 29)) ? 101 : 0xb0000000u;
            if ((uintptr_t)g_raceHudAssetHandles[i] != base + i)
                return 43;
        }
    }
    return 0;
}
