"""Extract the pause and championship branches of Input_PollJoystickControls."""
from pathlib import Path
import sys


def generate(source):
    text = source.read_text()
    edge = text[text.index('#define JOY_EDGE'):text.index('/* Native low-word integer scratch')]
    start = text.index('joystick_pause:\n')
    body = text[text.index('\n', start):text.index('\n}', start)]
    # Leave media access, playback and clearing the portable surface to Engine.
    # The original music mode increment/decrement still runs before playback.
    body = body.replace('Audio_CheckCDMediaPresent();', 'count = tracks(context);')
    body = body.replace('g_cdAudioMediaPresent != 1', 'count < 1')
    body = body.replace('        Audio_InitCDTracks();\n', '')
    body = body.replace('g_cdTrackCount', 'count')
    a = body.index('joystick_choose_track:')
    b = body.index('joystick_pause_ready:')
    body = body[:a] + 'joystick_choose_track:\n        s->change_music = 1;\n    }\n' + body[b:]
    a = body.index('            frame_bytes =')
    b = body.index('    } else if (g_pauseMenuSelection == 1)', a)
    body = body[:a] + '            s->clear = 1;\n        }\n' + body[b:]
    fields = {
        'racePaused': 'paused', 'pauseMenuSelection': 'selection', 'ConfirmationPromptType': 'prompt',
        'lastHotkeyScancode': 'last', 'PlayerCarChoice': 'page', 'raceResultsSelection': 'retry_available',
        'resultsCreditSpendDelay': 'choice', 'ChampionshipCredits': 'credits', 'gameMode': 'mode',
        'MultiplayerMode': 'network', 'TimeTrialActive': 'trial', 'IsAttractDemoMode': 'demo',
        'raceTrialLimitFlag': 'limit', 'joystickDevices[0].axes[0]': 'x', 'joystickDevices[0].axes[1]': 'y',
        'joystickDevices[0].buttons.bytes[0]': 'button', 'inputJoystickPreviousX': 'previous_x',
        'inputJoystickPreviousY': 'previous_y', 'AudioCdTrackMode': 'music', 'ScreenSizeSetting': 'screen_size',
        'raceExitRequested': 'restart', 'racePausePending': 'pending',
    }
    for name, field in fields.items():
        body = body.replace('g_' + name, 's->' + field)
    # Both paths publish current axes into previous before returning.
    return f'''#include "race_joystick.h"
{edge}
void rd_race_joystick(RdRaceJoystick *s, int32_t (*tracks)(void *), void *context)
{{
    int32_t device, value, steering, count;
    int32_t g_inputJoystickAxisX = s->previous_x, g_inputJoystickAxisY = s->previous_y;
{body}
}}
'''


if __name__ == '__main__':
    Path(sys.argv[2]).write_text(generate(Path(sys.argv[1])))
