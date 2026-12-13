/* Authenticated original initialized state; observed span, not an allocation bound. */
#include "input.h"
#include <windows.h>
#include <stddef.h>
extern volatile int32_t g_inputJoystickGearLatch;
typedef char RendererState_g_inputJoystickGearLatch[(sizeof(g_inputJoystickGearLatch)==4) ? 1 : -1];
#pragma data_seg(".ignrend")
int32_t Ignition_InputGearState = 0;
#pragma data_seg()
