#include "menu.h"
#include "input_race_hotkeys.h"

typedef union NativeKeyboardByteState {
    unsigned char bytes[256];
    uint32_t words[64];
} NativeKeyboardByteState;
extern volatile NativeKeyboardByteState g_nativeKeyboardHeld;
static int32_t (*volatile dispatcher)(void) = Game_StateDispatcher;

int main(void)
{
    if (dispatcher != Game_StateDispatcher)
        return 40;
    g_racePaused = 0;
    g_racePausePending = 0;
    g_lastHotkeyScancode = 0;
    g_resultsCarPreviewToggle = 0x80;
    g_nativeKeyboardHeld.bytes[0x29] = 1;
    Input_ProcessRaceHotkeys();
    if (g_resultsCarPreviewToggle != 0x81)
        return 47;
    Input_ProcessRaceHotkeys();
    if (g_resultsCarPreviewToggle != 0x81 || g_lastHotkeyScancode != 0x29)
        return 42;
    g_nativeKeyboardHeld.bytes[0x29] = 2;
    Input_ProcessRaceHotkeys();
    if (g_lastHotkeyScancode || g_resultsCarPreviewToggle != 0x81)
        return 43;
    g_nativeKeyboardHeld.bytes[0x9c] = 1;
    g_racePaused = 1;
    g_pauseMenuSelection = 2;
    Input_ProcessRaceHotkeys();
    if (g_ConfirmationPromptType != 1 || g_racePausePending != 1 || g_lastHotkeyScancode != 0x1c)
        return 44;
    g_nativeKeyboardHeld.bytes[0x9c] = 0;
    g_nativeKeyboardHeld.bytes[0x31] = 1;
    Input_ProcessRaceHotkeys();
    return g_ConfirmationPromptType || g_racePausePending || g_lastHotkeyScancode;
}
