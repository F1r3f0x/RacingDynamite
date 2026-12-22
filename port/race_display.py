"""Share the display shortcuts from Input_ProcessRaceHotkeys."""
from pathlib import Path
import sys


def generate(source):
    text = source.read_text()
    start = text.index('  held = Input_ReadHeldNative(0x58);', text.index('void Input_ProcessRaceHotkeys(void)'))
    end = text.index('  held = Input_ReadHeldNative(1);', start)
    answers = text.index('  if (g_racePausePending != 1)', end)
    finish = text.index('\n}', answers)
    # Accumulate the original requests in order. Linux applies the resulting
    # layout once before drawing, including when multiple keys were held.
    return '''#include "race_display.h"
#define Input_ReadHeldNative(scan) keys[scan]
#define g_gameResolutionMode state->resolution
#define g_ScreenSizeSetting state->size
#define g_raceScreenSizeShadow state->shadow
#define g_lastHotkeyScancode state->last
#define saw_key state->saw
#define Screenshot_SaveTGA() (state->capture = 1)
#define Race_ConfigureScreenResolution() (++state->resolution_changes)
#define Race_InitGraphicsScene() (++state->viewport_changes)
#define Race_SelectHudLayout() (++state->selections)
#define Race_RebuildHudAssets() (++state->rebuilds)

void rd_display_keys(RdDisplayKeys *state, const uint8_t keys[256], double g_RaceTimer)
{
    const double g_inputHotkeyTimer = -1.0;
    double timer;
    int held;
''' + text[start:end] + '''}

#define g_racePausePending state->pending
#define g_ConfirmationPromptType state->prompt
#define g_gameLanguageId state->language
#define g_gameMode state->mode
#define g_MultiplayerMode state->network
#define g_ChampionshipCredits state->credits
#define g_gameNetworkEventCode state->event
#define g_gameQuittingPlayerIndex state->quitting
#define g_gameHostQuitFlag state->quit
#define g_gameHostRestartFlag state->restart
#define g_raceExitRequested state->request
#define g_raceTrialLimitFlag state->limit
#define g_raceExitFlag state->exit_flag
#define g_IsAttractDemoMode state->demo

void rd_confirmation(RdConfirmation *state, const uint8_t keys[256])
{
    const int g_raceActivePhase = 4;
    int held;
''' + text[answers:finish] + '\n}\n'


if __name__ == '__main__':
    Path(sys.argv[2]).write_text(generate(Path(sys.argv[1])))
