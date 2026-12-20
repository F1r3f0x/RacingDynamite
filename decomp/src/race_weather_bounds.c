/* Windows per-view weather bounds; original source filename unknown. */
#include "race_weather_bounds.h"
#include "race.h"
#include "platform.h"
#include <stddef.h>

extern int32_t g_CurrentTrackIndex; /* Menu-owned VA 0x00552FC4. */

#pragma pack(push, 1)
typedef struct RaceWeatherRacerView {
    uint8_t opaque_000[0x364];
    int32_t track_position;
} RaceWeatherRacerView;
#pragma pack(pop)
typedef char WeatherPosition364[(offsetof(RaceWeatherRacerView, track_position) == 0x364) ? 1 : -1];

/* Read the active index before the racer base. Both can change between tests. */
#define READ_POSITION() do { \
    offset = (uint32_t)g_ActiveVehicleIndex * 0x484cu; \
    position = ((volatile RaceWeatherRacerView *)(g_pGameRacerStates + offset))->track_position; \
} while (0)

#define SET_VIEW(value) do { \
    if (g_ActiveVehicleIndex == 0) g_WeatherActive[0] = (value); \
    else if (g_ActiveVehicleIndex == 1 && g_IsSplitScreen == 1) g_WeatherActive[1] = (value); \
} while (0)

/* @original Race_UpdateWeatherBounds (IGN_WIN.EXE @ 0x00434580, original source unknown)
 * Test clearing separately even after enabling. A flag can alias the position.
 */
void Race_UpdateWeatherBounds(void)
{
    uint32_t offset;
    int32_t position;
    volatile int32_t *track = &g_CurrentTrackIndex;

    if (g_WeatherType == 1) {
        if (*track == 0) {
            READ_POSITION();
            if (position > 45 && position < 120) SET_VIEW(1);
        }
        if (g_WeatherType == 1 && *track == 0) {
            READ_POSITION();
            if (position <= 45 || position >= 120) SET_VIEW(0);
        }
    }

    /* Unsigned negation leaves INT_MIN negative on the original x86 target. */
    if (g_WeatherType == 3) {
        if (*track == 1) {
            READ_POSITION();
            if (position < 0) position = (int32_t)(0u - (uint32_t)position);
            if (position > 0 && position < 30) SET_VIEW(1);
        }
        if (g_WeatherType == 3 && *track == 1) {
            READ_POSITION();
            if (position < 0) position = (int32_t)(0u - (uint32_t)position);
            if (position <= 0 || position >= 30) SET_VIEW(0);
        }
    }

    if (g_WeatherType == 2) {
        if (*track == 4) {
            READ_POSITION();
            if (position < 0) position = (int32_t)(0u - (uint32_t)position);
            if (position > 28 && position < 100) SET_VIEW(1);
        }
        if (g_WeatherType == 2 && *track == 4) {
            READ_POSITION();
            if (position < 0) position = (int32_t)(0u - (uint32_t)position);
            if (position <= 28 || position >= 100) SET_VIEW(0);
        }
    }
}
