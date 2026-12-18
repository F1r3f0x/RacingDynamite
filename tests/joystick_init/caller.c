#include "joystick.h"
#include <string.h>

int main(void)
{
    int id, i;
    volatile JoystickDeviceState *d;

    memset((void *)g_joystickDevices, 0xa5, sizeof(g_joystickDevices));
    if (Joystick_InitDevices() != 1)
        return 40;
    for (id = 0; id < 2; ++id) {
        d = &g_joystickDevices[id];
        if (d->enabled != (id == 0))
            return 86;
        if (g_joystickPositions[id].dwSize != sizeof(JOYINFOEX) ||
            d->query_mode != 1 || d->button_count != 4 || d->pov ||
            d->reserved_42 != 0xa5a5 || (unsigned)d->present > 1)
            return 41;
        for (i = 0; i < 6; ++i)
            if (d->axes[i])
                return 42;
        for (i = 0; i < 32; ++i)
            if (d->buttons.bytes[i])
                return 43;
    }
    return 0;
}
