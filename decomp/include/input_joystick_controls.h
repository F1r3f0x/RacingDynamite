#ifndef IGNITION_INPUT_JOYSTICK_CONTROLS_H
#define IGNITION_INPUT_JOYSTICK_CONTROLS_H
#include "input_vehicle_controls.h"
#include "input_race_hotkeys.h"
#include "game_saved_settings.h"
#include "race_network_state.h"
#include "joystick.h"
extern volatile int32_t g_inputJoystickGearLatch; /* VA0049499C */
extern volatile int32_t g_inputJoystickAxisX; /* VA004949CC */
extern volatile int32_t g_inputJoystickAxisY; /* VA004949D0 */
extern volatile int32_t g_inputJoystickPreviousX; /* VA004949D4 */
extern volatile int32_t g_inputJoystickPreviousY; /* VA004949D8 */
extern volatile int32_t g_raceTrackStyle563CE8; /* VA00563CE8, race-owned */
typedef struct InputJoystickCoordinates {
    volatile float x, z;
} InputJoystickCoordinates;
typedef char InputJoystickZ4[(offsetof(InputJoystickCoordinates, z) == 4) ? 1 : -1];
typedef union InputJoystickScratch {
    InputVehiclePointers pointers;
    volatile uint32_t words[2];
    volatile int32_t integer;
    InputJoystickCoordinates coordinates;
} InputJoystickScratch;
typedef char InputJoystickScratch8[(sizeof(InputJoystickScratch) == 8) ? 1 : -1];
void Input_PollJoystickControls(void);
#endif
