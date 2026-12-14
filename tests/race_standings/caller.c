#include "menu.h"
#include "input_race_hotkeys.h"

typedef union NativeKeyboardByteState {
    unsigned char bytes[256];
    uint32_t words[64];
} NativeKeyboardByteState;
extern volatile NativeKeyboardByteState g_nativeKeyboardHeld;

static uint8_t racers[3][0x484c];

int main(void)
{
    int i;
    int ranks[] = {3, 1, 2};
    g_NumRacers = 3;
    g_pGameRacerStates = racers[0];
    g_TrackSplineCount = 400;
    g_raceOrderingElapsedTime5285D8 = 250.0;
    g_raceOrderingResetState5530E0 = 123;
    g_gameMode527F6C = 0;
    g_racePaused = 0;
    g_PlayerCarChoice = 3;
    g_variable563C18 = 0;
    g_nativeKeyboardHeld.bytes[0x1c] = 1;
    ((RaceStandingFields *)racers[0])->current_road_node_index = 100;
    ((RaceStandingFields *)racers[1])->current_road_node_index = -91;
    ((RaceStandingFields *)racers[2])->current_road_node_index = 91;

    Input_ProcessRaceHotkeys();
    if (g_PlayerCarChoice != 4 || g_raceOrderingResetState5530E0 != 0)
        ExitProcess(41);
    for (i = 0; i < 3; ++i) {
        RaceStandingFields *racer = (RaceStandingFields *)racers[i];
        if (racer->current_standing_rank != ranks[i] || racer->finish_order_group != ranks[i] ||
            racer->has_quit_or_finished != 1)
            ExitProcess(42);
    }
    return 0;
}
