#include <stdint.h>
#include "platform.h"
#include "race.h"
#include "race_weather_geometry.h"
#include "surface.h"

extern volatile int32_t g_weatherVoices525E50[2];
extern void Race_UpdateWeatherGeometry(void);

static int noop_set_palette(const unsigned char *rgb) { (void)rgb; return 0; }

static uint8_t s_racers[0x484c];
static uint32_t s_rain[64];
static uint32_t s_snow[64];
static uint8_t s_col[1024];

int main(void)
{
    int i;
    for (i = 0; i < (int)sizeof(s_racers); ++i) s_racers[i] = 0;
    for (i = 0; i < 64; ++i) { s_rain[i] = 0; s_snow[i] = 0; }
    for (i = 0; i < (int)sizeof(s_col); ++i) s_col[i] = 0;

    g_surfaceSetPalette = noop_set_palette;
    g_pTrackCOL = s_col;
    g_pGameRacerStates = s_racers;
    g_pRainMesh_P2 = (int32_t *)s_rain;
    g_weatherMesh563C30 = (int32_t *)s_snow;
    g_WeatherType = 1;
    g_WeatherViewportCount = 0;
    g_IsSplitScreen = 0;
    g_RaceTimer = 200.0;
    *(int32_t *)(s_racers + 0x528) = 1;
    s_rain[1] = 4;
    s_snow[1] = 2;

    Race_UpdateWeatherGeometry();
    if (s_rain[1] != 0 || s_snow[1] != 0) {
        return 86;
    }
    return 0;
}
