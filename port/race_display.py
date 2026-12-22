"""Share display and results controls from Input_ProcessRaceHotkeys."""
from pathlib import Path
import sys



def results(text):
    start = text.index('    else if (g_PlayerCarChoice == 8)')
    end = text.index('\n  }\n', start)
    enter = text[start:end].replace('    else if', '    if', 1)
    first = enter.index('        Race_RecalculateStandings();')
    last = enter.index('\n      }\n      else', first)
    # The engine applies the standings pass and forced finishes to its
    # live racer array after consuming the page request.
    enter = enter[:first] + '        state->settle = 1;' + enter[last:]
    for expression, field in [
        ('((volatile RaceStandingFields *)(void *)g_pGameRacerStates)->finish_order_group', 'first'),
        ('((volatile RaceStandingFields *)(void *)(g_pGameRacerStates + 0x484c))->finish_order_group', 'second'),
        ('*camera', 'state->camera'),
    ]:
        enter = enter.replace(expression, field)
    start = text.index('after_pause_navigation:') + len('after_pause_navigation:\n')
    navigate = text[start:text.index('  if (g_racePausePending != 1)', start)]
    fields = {
        'PlayerCarChoice': 'page', 'raceTrialLimitFlag': 'limit', 'gameMode': 'mode',
        'ConfirmationPromptType': 'prompt', 'ChampionshipCredits': 'credits',
        'raceResultsSelection': 'offer', 'resultsCreditSpendDelay': 'selection',
        'raceExitRequested': 'request', 'TimeTrialActive': 'retry_ticks',
        'IsSplitScreen': 'split', 'raceCountdownClearedFlag': 'cleared',
        'resetRacePosition': 'revealed', 'resetTurbo': 'width',
        'raceActiveRacerCount': 'active', 'NumRacers': 'count',
        'racePaused': 'paused',
    }
    # The earlier functions already bind some of these names.
    macros = '\n'.join(f'#undef g_{name}\n#define g_{name} state->{field}' for name, field in fields.items())
    return f'''
{macros}

void rd_results_enter(RdResultsKeys *state, int32_t first, int32_t second)
{{
{enter}
}}

void rd_results_choose(RdResultsKeys *state, const uint8_t keys[256])
{{
    int held;
{navigate}
}}
'''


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
''' + text[answers:finish] + '\n}\n' + results(text)


if __name__ == '__main__':
    Path(sys.argv[2]).write_text(generate(Path(sys.argv[1])))
