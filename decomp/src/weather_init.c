/* Original Windows weather initialization; original source filename unknown. */
#include "weather_init.h"
#include "race.h"
#include "mem.h"
#include "log.h"
#include "crt_exit.h"
#include <stddef.h>

extern int32_t g_CurrentTrackIndex;

extern volatile uint32_t g_weatherTick563CF4; /* VA 0x00563CF4. */
extern int32_t * volatile g_weatherMesh563C30; /* VA 0x00563C30. */
extern volatile LisaObjectDescriptor * volatile g_weatherDescriptors553030; /* VA 0x00553030. */
extern volatile uint32_t g_weatherWords563D28[2]; /* VA 0x00563D28. */
extern volatile uint32_t g_weatherWords563D38[2]; /* VA 0x00563D38. */
extern volatile uint32_t g_weatherWords525E30[4]; /* VA 0x00525E30. */
extern volatile int32_t g_weatherVoices525E50[2]; /* VA 0x00525E50; observed two-viewport view. */

typedef char Weather_DescriptorSize[(sizeof(LisaObjectDescriptor) == 32) ? 1 : -1];
typedef char Weather_PositionOffset[(offsetof(LisaObjectDescriptor, position_x) == 4) ? 1 : -1];

/* Original writable text at498F78; the final three bytes are opaque zeros. */
typedef struct WeatherErrorText {
    char unsupported_cameras[48];
    char create_failure[33];
    uint8_t opaque_zero[3];
} WeatherErrorText;
WeatherErrorText g_weatherErrorText = {
    "Error, does not support more than 2 cameras!!!\n",
    "Error while creating the weather", {0,0,0}
};
enum { WEATHER_TEXT_CREATE=offsetof(WeatherErrorText,create_failure),
    WEATHER_OBJECT_BYTES=sizeof(LisaObjectDescriptor),
    WEATHER_X=offsetof(LisaObjectDescriptor,position_x),
    WEATHER_Y=offsetof(LisaObjectDescriptor,position_y), WEATHER_Z=offsetof(LisaObjectDescriptor,position_z),
    WEATHER_PX=offsetof(LisaObjectDescriptor,parameter_x), WEATHER_PY=offsetof(LisaObjectDescriptor,parameter_y),
    WEATHER_PZ=offsetof(LisaObjectDescriptor,parameter_z) };
typedef char WeatherTextSize[(sizeof(WeatherErrorText)==84) ? 1 : -1];
typedef char WeatherTextUnsupported[(offsetof(WeatherErrorText,unsupported_cameras)==0 && sizeof(((WeatherErrorText *)0)->unsupported_cameras)==48) ? 1 : -1];
typedef char WeatherTextCreate[(WEATHER_TEXT_CREATE==48 && sizeof(((WeatherErrorText *)0)->create_failure)==33) ? 1 : -1];
typedef char WeatherTextOpaque[(offsetof(WeatherErrorText,opaque_zero)==81 && sizeof(((WeatherErrorText *)0)->opaque_zero)==3) ? 1 : -1];
typedef char WeatherPositions[(WEATHER_X==4 && WEATHER_Y==8 && WEATHER_Z==12) ? 1 : -1];
typedef char WeatherParameters[(WEATHER_PX==16 && WEATHER_PY==20 && WEATHER_PZ==24) ? 1 : -1];

/* @original Race_InitWeather (IGN_WIN.EXE @ 0x0041CEA0) */
void Race_InitWeather(void)
{
    enum { OBJECTS_PER_VIEW = 9, VIEW_BYTES = OBJECTS_PER_VIEW * sizeof(LisaObjectDescriptor) };
    volatile int32_t first_track = *(volatile int32_t *)&g_CurrentTrackIndex;
    int32_t type, view;
    uint32_t index = 0;
    volatile int32_t *voice;

    g_weatherTick563CF4 = 0;
    g_WeatherType = 0;
    if (first_track == 0)
        g_WeatherType = 1;
    if (*(volatile int32_t *)&g_CurrentTrackIndex == 4)
        g_WeatherType = 2;
    if (*(volatile int32_t *)&g_CurrentTrackIndex == 1)
        g_WeatherType = 3;

    type = g_WeatherType;
    if (type == 1 || type == 2) {
        int32_t *secondary;
        volatile int32_t views;
        volatile uint32_t requested, charge, total;
        LisaObjectDescriptor *allocated;
        volatile LisaObjectDescriptor *volatile published;

        /* Both meshes are allocated even for one viewport. Only the
         * descriptors contribute to the original allocation counter. */
        g_pRainMesh_P2 = (int32_t *)Mem_Calloc(g_variable55307C, 40000u);
        secondary = (int32_t *)Mem_Calloc(g_variable55307C, 40000u);
        views = g_WeatherViewportCount;
        g_weatherMesh563C30 = secondary;
        for (view = 0; view < views; ++view) {
            volatile int32_t *mesh = view ? g_weatherMesh563C30 : g_pRainMesh_P2;
            mesh[0] = 0;
            mesh[1] = 0;
            views = g_WeatherViewportCount;
        }
        requested = (uint32_t)g_WeatherViewportCount * VIEW_BYTES;
        allocated = (LisaObjectDescriptor *)Mem_Calloc(g_variable55307C, requested);
        charge = (uint32_t)g_WeatherViewportCount * VIEW_BYTES;
        total = (uint32_t)RACE_LIVE_ALLOCATION_BYTES;
        g_weatherDescriptors553030 = allocated;
        published = g_weatherDescriptors553030;
        RACE_LIVE_ALLOCATION_BYTES = (int32_t)(total + charge);
        if (!published)
            Mem_FatalOutOfMemory();

        for (view = 0; view < g_WeatherViewportCount; ++view) {
            int32_t i;
            for (i = 0; i < OBJECTS_PER_VIEW; ++i, ++index) {
                volatile int32_t x, y, z;

                if (view > 1) {
                    Log_Printf(g_weatherErrorText.unsupported_cameras);
                    exit(1);
                } else {
                    int32_t *volatile mesh = view ? g_weatherMesh563C30 : g_pRainMesh_P2;
                    if (Lisa_CreateDynamicObject(g_weatherDescriptors553030 + index,
                            (const LisaObjectMesh *)mesh, (void *)2, 200, 0, 1000, 0) == -1) {
                        Log_Printf(g_weatherErrorText.create_failure);
                        exit(1);
                    }
                }
                /* Both viewports start from the first racer's position. */
                x = (int32_t)(__int64)((volatile double *)g_pGameRacerStates)[0];
                g_weatherDescriptors553030[index].position_x = x;
                y = (int32_t)(__int64)((volatile double *)g_pGameRacerStates)[1];
                g_weatherDescriptors553030[index].position_y = y;
                z = (int32_t)(__int64)((volatile double *)g_pGameRacerStates)[2];
                g_weatherDescriptors553030[index].position_z = z;
                g_weatherDescriptors553030[index].parameter_x = 0;
                g_weatherDescriptors553030[index].parameter_y = 0;
                g_weatherDescriptors553030[index].parameter_z = 0;
                Lisa_MoveDynamicObject(g_weatherDescriptors553030 + index);
            }
        }
        g_weatherWords563D28[0] = 0;
        g_weatherWords563D28[1] = 0;
        g_weatherWords563D38[0] = 0;
        g_weatherWords563D38[1] = 0;
        g_WeatherActive[0] = 0;
        g_WeatherActive[1] = 0;
        g_weatherWords525E30[0] = 0;
        g_weatherWords525E30[2] = 0;
        g_weatherWords525E30[1] = 0;
        g_weatherWords525E30[3] = 0;
    }

    type = g_WeatherType;
    if (type == 1 || type == 2 || type == 3) {
        voice = g_weatherVoices525E50;
        for (view = 0; view < g_WeatherViewportCount; ++view, ++voice) {
            if (g_WeatherType == 1)
                *voice = Race_PlaySpatialSound(1, 0, 0, -1, 0, 0, 0, 0.0f, 0.0f);
            if (g_WeatherType == 3)
                *voice = Race_PlaySpatialSound(1, 0, 2, -1, 0, 0, 0, 0.0f, 0.0f);
        }
    }
}
