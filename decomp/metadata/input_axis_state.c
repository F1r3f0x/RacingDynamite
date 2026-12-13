/* Authenticated original initialized state; observed span, not an allocation bound. */
#include "input.h"
#include <windows.h>
#include <stddef.h>
extern volatile int32_t g_inputJoystickAxisX;
extern volatile int32_t g_inputJoystickAxisY;
extern volatile int32_t g_inputJoystickPreviousX;
extern volatile int32_t g_inputJoystickPreviousY;
typedef char RendererState_g_inputJoystickAxisX[(sizeof(g_inputJoystickAxisX)==4) ? 1 : -1];
typedef char RendererState_g_inputJoystickAxisY[(sizeof(g_inputJoystickAxisY)==4) ? 1 : -1];
typedef char RendererState_g_inputJoystickPreviousX[(sizeof(g_inputJoystickPreviousX)==4) ? 1 : -1];
typedef char RendererState_g_inputJoystickPreviousY[(sizeof(g_inputJoystickPreviousY)==4) ? 1 : -1];
typedef struct InputAxisState { int32_t x, y, previous_x, previous_y; } InputAxisState;
typedef char InputAxisLayout[(sizeof(InputAxisState)==16 && offsetof(InputAxisState,y)==4 && offsetof(InputAxisState,previous_x)==8 && offsetof(InputAxisState,previous_y)==12)?1:-1];
#pragma data_seg(".ignrend")
InputAxisState Ignition_InputAxisState = {0};
#pragma data_seg()
