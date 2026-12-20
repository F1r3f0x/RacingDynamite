#ifndef IGNITION_INPUT_RACE_HOTKEYS_H
#define IGNITION_INPUT_RACE_HOTKEYS_H
#include "race.h"
void Input_ProcessRaceHotkeys(void); /* VA0x00420EB0 */
#include "platform.h"
#include "audio.h"
#include "random.h"
#include "race_state_reset.h"
#include "race_countdown.h"
#include "screenshot.h"
#include "crt_float_to_integer.h"
extern volatile int32_t g_raceExitRequested;
extern volatile int32_t g_racePausePending;
extern volatile int32_t g_raceCountdownClearedFlag;
extern volatile int32_t g_raceActiveRacerCount;
extern volatile int32_t g_raceAudioMixEnabled;
extern volatile int32_t g_raceExitFlag;
extern volatile int32_t g_raceCdTrackTable[7];
extern volatile int32_t g_raceScreenSizeShadow;
extern volatile int32_t g_raceResultsSelection;
extern int g_CurrentTrackIndex;
/* Reuse the independently evidenced partial racer layout. */
typedef char InputHotkeyRankOffset[(offsetof(RaceStandingFields,current_standing_rank)==0x39c)?1:-1];
typedef char InputHotkeyFinishOffset[(offsetof(RaceStandingFields,finish_order_group)==0x3a0)?1:-1];
typedef char InputHotkeyQuitOffset[(offsetof(RaceStandingFields,has_quit_or_finished)==0x528)?1:-1];
#endif
