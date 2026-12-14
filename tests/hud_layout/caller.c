#include "race.h"
#include "platform.h"

static int selected, calls;
static const int32_t *positions[] = {
    g_raceHudPositionCompact, g_raceHudPositionStandard, g_raceHudPositionWide
};

static GfxSpriteHandle *capture(const GfxSpriteDescriptor *desc, GfxSpriteHandle *handle)
{
    if (g_ActiveFontColor != selected || g_SpeedoPosition != positions[selected])
        ExitProcess(41);
    if (g_raceHudFontLayoutIndex527F2C != 7 || !desc || handle)
        ExitProcess(42);
    if (!calls && desc->words[5] != 123)
        ExitProcess(43);
    ++calls;
    return NULL;
}

int main(void)
{
    g_gameResolutionMode = 1;
    g_ScreenSizeSetting = 2;
    g_IsSplitScreen = 1;
    g_spriteHandleOp = capture;
    for (selected = 0; selected < 3; ++selected) {
        g_ActiveFontColor = 0;
        g_SpeedoPosition = NULL;
        g_raceHudLayoutSelectorTable[13] = selected;
        calls = 0;
        Race_InitHudAssets();
        if (calls < 50)
            ExitProcess(44);
    }
    return 0;
}
