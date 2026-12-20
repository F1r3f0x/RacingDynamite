/* Native caller for Race_UpdateSurfaceVoice (surface voice updater). */
#include <stdint.h>
#include <string.h>
#include "platform.h"
#include "audio.h"
#include "race_surface_voice.h"

extern int32_t g_leaderVehicle4949A4;
extern int32_t g_CurrentTrackIndex;
extern int32_t g_CinematicCameraAngleState;
extern int32_t g_raceSurfaceVoiceRates[9];
extern int32_t g_soundDisabled;
extern int32_t g_soundInitialized;
extern int16_t g_voiceGenerationIds[256];

static uint8_t s_racers[18508 * 2];

int main(void)
{
    memset(s_racers, 0, sizeof(s_racers));
    memset(g_soundVoices, 0, sizeof(g_soundVoices));
    memset(g_voiceGenerationIds, 0, sizeof(g_voiceGenerationIds));
    g_soundDisabled = 0;
    g_soundInitialized = 0;
    g_pGameRacerStates = s_racers;
    g_ActiveVehicleIndex = 0;
    g_leaderVehicle4949A4 = 1;
    g_IsSplitScreen = 0;
    g_SplitScreenMode = 0;
    g_CurrentTrackIndex = 0;
    g_CinematicCameraAngleState = 0;
    g_RaceTimer = 10.0;

    g_voiceGenerationIds[1] = 7;
    g_voiceGenerationIds[2] = 9;
    *(int32_t *)(s_racers + 0x978) = (1 << 16) | 7;
    *(int32_t *)(s_racers + 0x97c) = (2 << 16) | 9;

    /* Test mute path: voice 0 and voice 1 must get frequency 1000, volume 0 */
    *(int32_t *)(s_racers + 0x354) = 1;
    g_soundVoices[1].frequency = 555;
    g_soundVoices[1].volume = 777;
    Race_UpdateSurfaceVoice();
    if (g_soundVoices[1].frequency != 1000 || g_soundVoices[1].volume != 0 ||
        g_soundVoices[2].frequency != 1000 || g_soundVoices[2].volume != 0)
        return 86;

    /* Test active path: selector 0, distance 0 -> factor 1 */
    *(int32_t *)(s_racers + 0x354) = 0;
    *(double *)(s_racers + 0x118) = 2.0;
    *(int32_t *)(s_racers + 0x158) = 0;
    g_raceSurfaceVoiceRates[0] = 2000;
    Race_UpdateSurfaceVoice();
    if (g_soundVoices[1].frequency != 2200 || g_soundVoices[1].volume != 40 ||
        g_soundVoices[2].frequency != 2200 || g_soundVoices[2].volume != 0)
        return 87;

    return 0;
}
