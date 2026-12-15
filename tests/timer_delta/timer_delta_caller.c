#include "input_directinput.h"
#include "platform.h"
#include "race.h"
#include "surface.h"

extern LPDIRECTINPUTDEVICEA volatile g_nativeKeyboardDevice;

static IDirectInputDeviceAVtbl keyboard_methods;
static IDirectInputDeviceA keyboard;
static unsigned restores;
static unsigned polls;

static int restore(void)
{
    ++restores;
    return 1;
}

static HRESULT WINAPI read_keys(LPDIRECTINPUTDEVICEA device, DWORD width,
    DIDEVICEOBJECTDATA *records, LPDWORD count, DWORD flags)
{
    if (device != &keyboard || width != sizeof(*records) || flags != 0 ||
        restores != ++polls || *count != 32)
        ExitProcess(40);
    *count = 0;
    return 0;
}

int main(void)
{
    keyboard_methods.GetDeviceData = read_keys;
    keyboard.lpVtbl = &keyboard_methods;
    g_nativeKeyboardDevice = &keyboard;
    g_surfaceRestore = restore;
    g_gameInRace = 1;
    g_raceActivePhase552F18 = 0;
    g_TimeTrialActive = 1;
    g_racePauseElapsedMilliseconds = 12;
    g_timerFrameDeltaAccumulator = 0.0;
    g_timerFrameRateEstimate = -1;
    g_frameRateEstimateSum = 210;
    g_frameRateSampleCount = 99;

    g_nativeLastFrameTime = 27;
    Game_StateDispatcher();
    if (polls != 1 || g_frameRateSampleCount != 99 || g_timerFrameRateEstimate != -1 ||
        g_frameRateEstimateSum != 210 || g_timerFrameDeltaAccumulator != 0.0)
        return 41;

    g_nativeLastFrameTime = 50;
    Game_StateDispatcher();
    if (polls != 2 || g_frameRateSampleCount != 100)
        return 54;
    if (g_timerFrameRateEstimate != 20 || g_frameRateEstimateSum != 230 ||
        g_raceTime553090 < 0.03799 || g_raceTime553090 > 0.03801 ||
        g_racePauseElapsedMilliseconds != 12)
        return 42;

    g_nativeLastFrameTime = 250;
    Game_StateDispatcher();
    if (polls != 3 || g_frameRateSampleCount != 101 || g_timerFrameRateEstimate != 5 ||
        g_frameRateEstimateSum != 235 || g_raceTime553090 < 0.23799 ||
        g_raceTime553090 > 0.23801 || g_timerFrameDeltaAccumulator < 8.999 ||
        g_timerFrameDeltaAccumulator > 9.001)
        return 43;
    return 0;
}
