/* Authenticated original initialized state; observed span, not an allocation bound. */
#include "input.h"
#include <windows.h>
#include <stddef.h>
extern volatile UINT g_nativeInputTimerId;
extern volatile uint32_t g_nativeInputTimerActive;
typedef char RendererState_g_nativeInputTimerId[(sizeof(g_nativeInputTimerId)==4) ? 1 : -1];
typedef char RendererState_g_nativeInputTimerActive[(sizeof(g_nativeInputTimerActive)==4) ? 1 : -1];
typedef struct InputTimerState { UINT identifier; uint32_t active; } InputTimerState;
typedef char InputTimerLayout[(sizeof(InputTimerState)==8 && offsetof(InputTimerState,active)==4)?1:-1];
#pragma data_seg(".ignrend")
InputTimerState Ignition_InputTimerState = {0};
#pragma data_seg()
