#include <stdint.h>
#include "input_joystick_controls.h"
#include "joystick.h"
#include "race.h"

static uint8_t s_players[256];
static uint8_t s_racers[0x5000];
static uint8_t s_configs[256];

int main(void)
{
    int i;

    for (i = 0; i < (int)sizeof(s_players); ++i) s_players[i] = 0;
    for (i = 0; i < (int)sizeof(s_racers); ++i) s_racers[i] = 0;
    for (i = 0; i < (int)sizeof(s_configs); ++i) s_configs[i] = 0;
    for (i = 0; i < (int)sizeof(g_joystickDevices[0]); ++i) ((uint8_t *)&g_joystickDevices[0])[i] = 0;

    g_pGamePlayers = s_players;
    g_pGameRacerStates = s_racers;
    g_pVehicleConfigs = s_configs;
    g_ActiveVehicleIndex = 0;
    g_racePaused = 1;
    g_PlayerCarChoice = 0;
    g_pauseMenuSelection = 0;
    g_inputJoystickAxisX = 0;
    g_inputJoystickAxisY = 0;
    g_inputJoystickPreviousX = 0;
    g_inputJoystickPreviousY = 0;
    g_joystickDevices[0].axes[1] = 80;

    Input_PollJoystickControls();
    if (g_inputJoystickPreviousY != -1) return 86;
    return 0;
}
