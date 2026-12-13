#ifndef IGNITION_JOYSTICK_H
#define IGNITION_JOYSTICK_H

#include <windows.h>
#include <mmsystem.h>
#include <stdint.h>

typedef union JoystickButtons {
    uint8_t bytes[32];
    uint32_t words[8];
} JoystickButtons;

typedef struct JoystickDeviceState {
    int32_t present;
    int32_t enabled;
    int32_t query_mode; /* 1 selects JOY_RETURNALL | JOY_USEDEADZONE. */
    int32_t button_count;
    int16_t axes[6]; /* X, Y, Z, R, U, V, in percent units. */
    uint16_t pov;
    uint16_t capabilities;
    JoystickButtons buttons;
    uint16_t max_buttons;
    uint16_t reserved_42; /* Untouched by the verified initializer. */
} JoystickDeviceState;

enum JoystickScaleAxis {
    JOYSTICK_SCALE_R, JOYSTICK_SCALE_X, JOYSTICK_SCALE_Y,
    JOYSTICK_SCALE_Z, JOYSTICK_SCALE_U, JOYSTICK_SCALE_V,
    JOYSTICK_SCALE_COUNT
};

extern volatile JoystickDeviceState g_joystickDevices[2]; /* VA0x004BA9F0 */
extern JOYCAPSA g_joystickCapabilities; /* VA0x0050F5A8 */
extern volatile JOYINFOEX g_joystickPositions[2]; /* VA0x0050F740 */
extern volatile double g_joystickScales[JOYSTICK_SCALE_COUNT][2]; /* VA0x0050F548 */
extern uint32_t g_joystickButtonMasks[32]; /* VA0x004BAA78 */

int Joystick_InitDevices(void); /* VA0x004596A0 */
int Joystick_PollDevices(void); /* VA0x00459A20 */
int Joystick_ShutdownDevices(void); /* VA0x00459D30 */

#endif
