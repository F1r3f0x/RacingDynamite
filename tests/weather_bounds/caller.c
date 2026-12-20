#include "race_weather_bounds.h"
#include "race.h"

extern int32_t g_CurrentTrackIndex;
static uint8_t cars[2][0x484c];

int main(void)
{
    g_pGameRacerStates = cars[0];
    g_WeatherType = 1;
    g_CurrentTrackIndex = 0;
    g_ActiveVehicleIndex = 0;
    g_WeatherActive[0] = 9;
    g_WeatherActive[1] = 7;
    *(int32_t *)(cars[0] + 0x364) = 46;
    Race_UpdateWeatherBounds();
    if (g_WeatherActive[0] != 1 || g_WeatherActive[1] != 7) return 73;

    g_ActiveVehicleIndex = 1;
    g_WeatherType = 2;
    g_CurrentTrackIndex = 4;
    g_IsSplitScreen = 1;
    *(int32_t *)(cars[1] + 0x364) = -99;
    Race_UpdateWeatherBounds();
    if (g_WeatherActive[1] != 1) return 74;
    *(int32_t *)(cars[1] + 0x364) = -100;
    Race_UpdateWeatherBounds();
    return g_WeatherActive[0] == 1 && g_WeatherActive[1] == 0 ? 0 : 75;
}
