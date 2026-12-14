#include "race.h"
#include "menu.h"
#include "surface.h"
#include "platform.h"
#include "lisa3d.h"
#include "geputget.h"

#include "input_race_hotkeys.h"

typedef union NativeKeyboardByteState {
    unsigned char bytes[256];
    uint32_t words[64];
} NativeKeyboardByteState;
extern volatile NativeKeyboardByteState g_nativeKeyboardHeld;

static uint32_t configs[2][50];
static uint8_t track[776], lookup[3];
static uint32_t commands[3];
static int32_t rain[2] = { 0, 100 };
static int calls, rebuilds;

static int rebuild(void)
{
    if (rebuilds != g_gameResolutionMode || calls != 2 * rebuilds)
        ExitProcess(41);
    if (g_nativeSurfaceBitDepth != 8 || g_nativeBackbufferCount != 1)
        ExitProcess(49);
    ++rebuilds;
    return 1;
}

static int palette(const unsigned char *rgb)
{
    int mode = calls / 2;
    int i;

    if (mode >= 3 || mode != g_gameResolutionMode || rebuilds != mode + 1)
        ExitProcess(42);
    if (!(calls++ & 1)) {
        int distance = mode == 0 ? 164 : (mode == 1 ? 425 : 550);
        for (i = 0; i < 2; ++i) {
            if (configs[i][22] != (mode == 0 ? 200 : distance) || configs[i][23] != distance ||
                configs[i][24] || configs[i][25] != (mode == 0 ? 0x40390000 : 0x40240000))
                ExitProcess(50);
        }
        if (rgb != track + 8)
            ExitProcess(43);
        g_pActiveTAB = lookup + mode;
        g_lisaDrawCommands = commands + mode;
        return -1;
    }
    if (g_menuRasterContext.lookup != lookup + mode ||
        g_menuRasterContext.command_list != (int32_t)(uintptr_t)(commands + mode))
        ExitProcess(44);
    if (rgb != g_raceFadedPalette4CD8A8)
        ExitProcess(45);
    for (i = 0; i < 768; ++i) {
        int value = track[8 + i];
        int target = (i % 3 == 2) ? 49 : 34;
        if (rgb[i] != value + (target - value) / 2)
            ExitProcess(46);
    }
    /* Exercise all three modes during a single resolution change. */
    if (mode < 2)
        g_gameResolutionMode = mode + 1;
    return 0;
}

static int configure(unsigned char *pixels, int stride, int width, int height, unsigned int option)
{
    if (calls != 6 || rebuilds != 3 || width != 800 || height != 600 || stride != 800 || option != 8)
        ExitProcess(47);
    ExitProcess(0);
    return 0;
}

int main(void)
{
    int i;
    if (g_raceResolutionRainFactors[0] != 0.02 || g_raceResolutionRainFactors[1] != 0.5 ||
        g_nativeSurfaceWidth != 640 || g_nativeSurfaceHeight != 480 ||
        g_nativeSurfaceBitDepth != 8 || g_nativeBackbufferCount != 1)
        return 51;
    if (g_pTrackCOL || g_pActiveTAB || g_lisaDrawCommands ||
        g_menuRasterContext.right != 319 || g_menuRasterContext.bottom != 199)
        return 52;
    for (i = 0; i < 768; ++i)
        if (g_raceFadedPalette4CD8A8[i])
            return 53;
    for (i = 0; i < sizeof(track); ++i)
        track[i] = (uint8_t)(i * 137 + 23);
    g_pTrackCOL = track;
    g_NumRacers = 2;
    g_pVehicleConfigs = (uint8_t *)configs;
    g_gameResolutionMode = 1;
    g_variable563C18 = g_IsSplitScreen = 0;
    g_nativeKeyboardHeld.bytes[0x4a] = 1;
    g_WeatherActive[0] = g_WeatherViewportCount = g_WeatherType = 1;
    g_pRainMesh_P2 = rain;
    g_surfaceRebuild = rebuild;
    g_surfaceSetPalette = palette;
    g_spriteConfigure = configure;
    Input_ProcessRaceHotkeys();
    return 48;
}
