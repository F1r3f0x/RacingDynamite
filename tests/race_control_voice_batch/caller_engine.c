/* Native caller for Race_UpdateEngineVoice (engine and optional ghost voice update). */
#include <stdint.h>
#include <string.h>
#include "platform.h"
#include "audio.h"

extern void Race_UpdateEngineVoice(void);
extern int32_t g_leaderVehicle4949A4;
extern int32_t g_CurrentTrackIndex;
extern int32_t g_CinematicCameraAngleState;
extern int32_t g_raceOptionalVoice603AD8;
extern uint8_t * volatile g_ghostDescriptors525E40;
extern int32_t g_soundDisabled;
extern int32_t g_soundInitialized;
extern int16_t g_voiceGenerationIds[256];

static uint8_t s_racers[18508 * 2];
static uint8_t s_ghost[64];

int main(void)
{
    memset(s_racers, 0, sizeof(s_racers));
    memset(s_ghost, 0, sizeof(s_ghost));
    memset(g_soundVoices, 0, sizeof(g_soundVoices));
    memset(g_voiceGenerationIds, 0, sizeof(g_voiceGenerationIds));
    g_soundDisabled = 0;
    g_soundInitialized = 0;
    g_pGameRacerStates = s_racers;
    g_ghostDescriptors525E40 = s_ghost;
    g_ActiveVehicleIndex = 0;
    g_leaderVehicle4949A4 = 1;
    g_IsSplitScreen = 0;
    g_SplitScreenMode = 0;
    g_CurrentTrackIndex = 0;
    g_CinematicCameraAngleState = 0;
    g_RaceTimer = 10.0;
    g_raceOrderingModeFlag553068 = 0;
    g_gameMode527F6C = 0;
    g_raceOptionalVoice603AD8 = 0;

    g_voiceGenerationIds[1] = 7;
    g_voiceGenerationIds[2] = 9;
    *(int32_t *)(s_racers + 0x650) = (1 << 16) | 7;
    *(int32_t *)(s_racers + 0x654) = (2 << 16) | 9;

    *(double *)(s_racers + 0x288) = 200.0; /* clamped to 199 */
    *(int8_t *)(s_racers + 0x658 + 199) = 5;
    *(int8_t *)(s_racers + 0x658 + 198) = 1;
    *(int8_t *)(s_racers + 0x71f + 199) = 40;
    *(int8_t *)(s_racers + 0x7e8 + 199) = 2;
    *(int8_t *)(s_racers + 0x8af + 199) = 30;

    Race_UpdateEngineVoice();
    if (g_soundVoices[1].frequency != 23000) {
        return 86;
    }
    if (g_soundVoices[2].frequency != 21200) {
        return 87;
    }
    return 0;
}
