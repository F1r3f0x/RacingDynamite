/* Original Windows race sound initialization; original filename unknown. */
#include "race_sound_init.h"
#include "race.h"
#include "platform.h"
#include "file.h"
#include "mem.h"
#include "log.h"
#include "crt_exit.h"
#include <stddef.h>
#include <stdio.h>

extern volatile int32_t g_raceSetting527F20, g_raceSetting54F958;
extern volatile int32_t g_raceSetting601668;

extern volatile SoundInitConfig g_raceSoundInit5530D0; /* VA005530D0. */
extern volatile int32_t g_raceOptionalVoice603AD8; /* VA00603AD8. */
#include "race_asset_paths.h"

/* Observed fields only; this does not declare the full 0x484c-byte racer ABI. */
#pragma pack(push, 1)
typedef struct RaceSoundRacerView {
    uint8_t opaque_000[0x48];
    double wheel_x;
    double wheel_z;
    uint8_t opaque_058[0x650 - 0x58];
    int32_t engine_voices[2];
    uint8_t curves[4][200];
    int32_t surface_voices[2];
} RaceSoundRacerView;
#pragma pack(pop)
typedef char SoundInitConfig12[(sizeof(SoundInitConfig) == 12) ? 1 : -1];
typedef char SoundInitVoiceWord8[(offsetof(SoundInitConfig, max_voices) == 8) ? 1 : -1];
typedef char SoundRacerX48[(offsetof(RaceSoundRacerView, wheel_x) == 0x48) ? 1 : -1];
typedef char SoundRacerZ50[(offsetof(RaceSoundRacerView, wheel_z) == 0x50) ? 1 : -1];
typedef char SoundEngine650[(offsetof(RaceSoundRacerView, engine_voices) == 0x650) ? 1 : -1];
typedef char SoundCurves658[(offsetof(RaceSoundRacerView, curves) == 0x658) ? 1 : -1];
typedef char SoundSurface978[(offsetof(RaceSoundRacerView, surface_voices) == 0x978) ? 1 : -1];
#define SOUND_RACER(offset) ((volatile RaceSoundRacerView *)(void *)(g_pGameRacerStates + (offset)))
#define LOAD_BANK(format, directory, bank, group) do { \
    sprintf(path, (format), (directory)); \
    if (Audio_LoadSampleGroup(path, (bank), (group)) == 0) { \
        Log_Printf("Error while loading sound\n"); exit(1); \
    } \
} while (0)

/* @original Race_InitSoundSystem (IGN_WIN.EXE @ 0x0041F9B0, original source unknown) */
void Race_InitSoundSystem(void)
{
    char path[100];
    volatile int32_t channels, voices;
    int32_t index, car, result, x, z;
    uint32_t player_offset, racer_offset, byte;
    volatile uint8_t *curves;
    uint8_t value;
    float source_x, source_z;
    volatile RaceSoundRacerView *racer;

    /* Sample both settings before publishing either config field. */
    channels = g_raceSetting527F20;
    voices = g_raceSetting54F958;
    g_raceSoundInit5530D0.channels = channels;
    g_raceSoundInit5530D0.max_voices = (int16_t)voices;
    g_raceSoundInit5530D0.latency_ticks = 10;
    if (Audio_InitSoundSystem((const SoundInitConfig *)(const void *)&g_raceSoundInit5530D0) == 0) {
        Log_Printf("Error while initiating sound\n"); exit(1);
    }
    LOAD_BANK("%sSOUND\\ROLL", g_raceGeneralAssetDirectory, 0, 0);
    LOAD_BANK("%sSOUND\\SKID", g_raceGeneralAssetDirectory, 0, 1);
    LOAD_BANK("%sSOUND\\COLL", g_raceGeneralAssetDirectory, 0, 2);
    LOAD_BANK("%sSOUND\\BOOST", g_raceGeneralAssetDirectory, 0, 3);
    LOAD_BANK("%sSOUND\\DIV", g_raceGeneralAssetDirectory, 0, 4);
    LOAD_BANK("LEVELS\\%sSOUND", g_variable553790, 1, 0);

    /* The car choice can change during the group load. Read it again
     * before constructing the curve path. */
    index = 0;
    player_offset = racer_offset = 0;
    while (index < *(volatile int32_t *)&g_NumRacers) {
        car = *(volatile int32_t *)(g_pGamePlayers + player_offset);
        sprintf(path, "%s%s\\SOUND", g_raceCarAssetDirectory, g_raceCarDirectories494A70[car]);
        if (Audio_LoadSampleGroup(path, 2, index) == 0) {
            Log_Printf("Error while loading sound\n"); exit(1);
        }
        car = *(volatile int32_t *)(g_pGamePlayers + player_offset);
        sprintf(path, "%s%s\\SOUND\\ENGINE.INF", g_raceCarAssetDirectory, g_raceCarDirectories494A70[car]);
        curves = (volatile uint8_t *)File_LoadToMemory(path);
        if (curves == NULL) { Log_Printf("Error while loading %s\n", path); exit(1); }
        for (byte = 0; byte < 200u; ++byte) {
            value = curves[byte];
            SOUND_RACER(racer_offset)->curves[0][byte] = value;
            value = curves[byte + 200u];
            SOUND_RACER(racer_offset)->curves[1][byte] = value;
            value = curves[byte + 400u];
            SOUND_RACER(racer_offset)->curves[2][byte] = value;
            value = curves[byte + 600u];
            SOUND_RACER(racer_offset)->curves[3][byte] = value;
        }
        racer_offset += 0x484cu;
        player_offset += 0x4cu;
        ++index;
        Mem_Free(0, (void *)curves);
    }
    Audio_InitSoundRequest((SoundRequest *)(void *)&g_raceSpatialSoundRequest);
    Audio_SetMasterVolume((int32_t)((uint32_t)g_raceSetting601668 * 655u));

    /* Engine handles use the pre-call racer. Surface handles use the
     * live racer pointer after each sound request. */
    index = 0;
    racer_offset = 0;
    while (index < *(volatile int32_t *)&g_NumRacers) {
        racer = SOUND_RACER(racer_offset);
        z = (int32_t)racer->wheel_z;
        source_z = (float)z;
        x = (int32_t)racer->wheel_x;
        source_x = (float)x;
        result = Race_PlaySpatialSound(2, index, 0, -1, 0x10000, 5000, 0, source_x, source_z);
        racer->engine_voices[0] = result;
        racer = SOUND_RACER(racer_offset);
        z = (int32_t)racer->wheel_z;
        source_z = (float)z;
        x = (int32_t)racer->wheel_x;
        source_x = (float)x;
        result = Race_PlaySpatialSound(2, index, 1, -1, 0x10000, 5000, 0, source_x, source_z);
        racer->engine_voices[1] = result;
        result = Race_PlaySpatialSound(0, 0, 0, -1, 0, 5000, 0, 0.0f, 0.0f);
        SOUND_RACER(racer_offset)->surface_voices[0] = result;
        result = Race_PlaySpatialSound(0, 0, 1, -1, 0, 5000, 0, 0.0f, 0.0f);
        SOUND_RACER(racer_offset)->surface_voices[1] = result;
        racer_offset += 0x484cu;
        ++index;
    }
    if (g_raceOrderingModeFlag553068 == 1) {
        g_raceOptionalVoice603AD8 = Race_PlaySpatialSound(0, 4, 4, -1, 0x5000, 22000, 0, 5000.0f, 5000.0f);
    }
}
#undef LOAD_BANK
#undef SOUND_RACER
