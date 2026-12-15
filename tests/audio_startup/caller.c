#include "audio.h"

extern HWND volatile g_nativeSurfaceWindow;

int main(void)
{
    static const SoundInitConfig config = {4, 1, 4, 0};
    HWND window = CreateWindowExA(0, "STATIC", "Mixer verification", WS_POPUP,
        0, 0, 32, 32, NULL, NULL, GetModuleHandleA(NULL), NULL);
    int result = 0;

    if (!window)
        return 70;
    g_nativeSurfaceWindow = window;
    g_soundInitialized = -1;
    if (!Audio_InitSoundSystem(&config) || g_soundDisabled || g_soundInitialized != 1) {
        DestroyWindow(window);
        return 71;
    }

    if (g_dsIsPlaying != 1 || g_dsInitialized != 1)
        result = 77;
    else if (g_mixerMaxVoices != 4 || !g_mixerVolumeTable || !g_mixerScratchRaw ||
        ((uintptr_t)g_mixerVolumeTable & 511u) ||
        g_mixerStepDivisor != (g_mixerSampleRate * 256) / g_mixerSamplesPerTick ||
        g_mixerMonoOrLeftBuffer != g_mixerScratchRaw ||
        g_mixerSurroundBuffer != g_mixerMonoOrLeftBuffer + 2 * g_mixerSamplesPerTick)
        result = 72;
    else if (g_mixerRightBuffer != g_mixerMonoOrLeftBuffer + g_mixerSamplesPerTick)
        result = 76;
    else if (g_mixerVolumeTable[256] != 0 || g_mixerVolumeTable[258] != 1)
        result = 75;

    if (Audio_ShutdownSoundSystem() != 1 || g_soundInitialized != -1)
        return 73;
    DestroyWindow(window);
    return result;
}
