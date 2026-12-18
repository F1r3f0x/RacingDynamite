#include "joystick.h"
#include <stddef.h>

volatile JoystickDeviceState g_joystickDevices[2] = {{0}};
extern volatile JOYINFOEX g_joystickPositions[2];
extern volatile double g_joystickScales[JOYSTICK_SCALE_COUNT][2];

#pragma data_seg(".rdata$L2")
/* Immutable percent span, IGN_WIN.EXE VA0x0047AEE0. */
const double g_joystickPercentSpan = 200.0;
const double g_joystickAxisCenter = 100.0; /* VA 0x0047AEE8 */
#pragma data_seg()

typedef char Joystick_Pointer32[(sizeof(void *) == 4) ? 1 : -1];
typedef char Joystick_Int32[(sizeof(int) == 4) ? 1 : -1];
typedef char Joystick_Double64[(sizeof(double) == 8) ? 1 : -1];
typedef char Joystick_State68[(sizeof(JoystickDeviceState) == 68) ? 1 : -1];
typedef char Joystick_Axes16[(offsetof(JoystickDeviceState, axes) == 16) ? 1 : -1];
typedef char Joystick_Pov28[(offsetof(JoystickDeviceState, pov) == 28) ? 1 : -1];
typedef char Joystick_Caps30[(offsetof(JoystickDeviceState, capabilities) == 30) ? 1 : -1];
typedef char Joystick_Buttons32[(offsetof(JoystickDeviceState, buttons) == 32) ? 1 : -1];
typedef char Joystick_MaxButtons64[(offsetof(JoystickDeviceState, max_buttons) == 64) ? 1 : -1];
typedef char Joystick_Caps404[(sizeof(JOYCAPSA) == 404) ? 1 : -1];
typedef char Joystick_CapsX36[(offsetof(JOYCAPSA, wXmin) == 36) ? 1 : -1];
typedef char Joystick_CapsFlags96[(offsetof(JOYCAPSA, wCaps) == 96) ? 1 : -1];
typedef char Joystick_CapsButtons108[(offsetof(JOYCAPSA, wMaxButtons) == 108) ? 1 : -1];
typedef char Joystick_Position52[(sizeof(JOYINFOEX) == 52) ? 1 : -1];

/* @original Joystick_InitDevices (IGN_WIN.EXE @ 0x004596A0, original source unknown)
 * @fidelity ADAPTED
 */
int Joystick_InitDevices(void)
{
    int id, i;
    volatile JoystickDeviceState *device;
    const volatile JOYCAPSA *caps = &g_joystickCapabilities;

    for (id = 0; id < 2; ++id) {
        g_joystickPositions[id].dwSize = sizeof(JOYINFOEX);
    }

    /* A failed query leaves the old capability words and scales intact. */
    for (id = 0; id < 2; ++id) {
        device = &g_joystickDevices[id];
        device->present = 0;
        device->enabled = 0;
        device->button_count = 4;
        device->query_mode = 1;
        device->axes[0] = 0;
        device->axes[1] = 0;
        device->axes[2] = 0;
        device->axes[3] = 0;
        device->axes[4] = 0;
        device->axes[5] = 0;
        device->pov = 0;
        for (i = 0; i < 8; ++i) {
            device->buttons.words[i] = 0;
        }
    }

    for (id = 0; id < 2; ++id) {
        UINT xmax, xmin, ymax, ymin, zmax, zmin, rmax, rmin, umax, umin, vmax, vmin;
        UINT flags, buttons;

        if (joyGetDevCapsA(id, &g_joystickCapabilities, sizeof(JOYCAPSA)) != JOYERR_NOERROR) {
            continue;
        }
        device = &g_joystickDevices[id];
        /* The first query reads ahead before publishing each word. */
        flags = caps->wCaps;
        if (id == 0) {
            buttons = caps->wMaxButtons;
            device->capabilities = (uint16_t)flags;
            xmax = caps->wXmax;
            device->max_buttons = (uint16_t)buttons;
        } else {
            device->capabilities = (uint16_t)flags;
            device->max_buttons = (uint16_t)caps->wMaxButtons;
            xmax = caps->wXmax;
        }
        xmin = caps->wXmin;
        device->enabled = 0;
        device->present = 1;

        /* Read one range ahead through U. Convert before subtraction,
         * including reversed and zero spans. */
        ymax = caps->wYmax;
        ymin = caps->wYmin;
        g_joystickScales[JOYSTICK_SCALE_X][id] =
            g_joystickPercentSpan / ((double)xmax - (double)xmin);
        zmax = caps->wZmax;
        zmin = caps->wZmin;
        g_joystickScales[JOYSTICK_SCALE_Y][id] =
            g_joystickPercentSpan / ((double)ymax - (double)ymin);
        rmax = caps->wRmax;
        rmin = caps->wRmin;
        g_joystickScales[JOYSTICK_SCALE_Z][id] =
            g_joystickPercentSpan / ((double)zmax - (double)zmin);
        umax = caps->wUmax;
        umin = caps->wUmin;
        g_joystickScales[JOYSTICK_SCALE_R][id] =
            g_joystickPercentSpan / ((double)rmax - (double)rmin);
        g_joystickScales[JOYSTICK_SCALE_U][id] =
            g_joystickPercentSpan / ((double)umax - (double)umin);
        vmax = caps->wVmax;
        vmin = caps->wVmin;
        g_joystickScales[JOYSTICK_SCALE_V][id] =
            g_joystickPercentSpan / ((double)vmax - (double)vmin);
    }

    g_joystickDevices[0].enabled = 1;
    return 1;
}

uint32_t g_joystickButtonMasks[32] = {
    0x00000001U, 0x00000002U, 0x00000004U, 0x00000008U,
    0x00000010U, 0x00000020U, 0x00000040U, 0x00000080U,
    0x00000100U, 0x00000200U, 0x00000400U, 0x00000800U,
    0x00001000U, 0x00002000U, 0x00004000U, 0x00008000U,
    0x00010000U, 0x00020000U, 0x00040000U, 0x00080000U,
    0x00100000U, 0x00200000U, 0x00400000U, 0x00800000U,
    0x01000000U, 0x02000000U, 0x04000000U, 0x08000000U,
    0x10000000U, 0x20000000U, 0x40000000U, 0x80000000U
};

static __inline void Joystick_StoreAxis(volatile int16_t *axis, int16_t value)
{
    *axis = value;
    if (value < -100) {
        *axis = -100;
    } else if (value > 100) {
        *axis = 100;
    }
}

/* The poller advances independent byte offsets for device records and scales.
 * The position cursor points to dwFlags, one DWORD after the WinMM record base.
 */
#define POLL_DEVICE(type, member) \
    (*(volatile type *)((uintptr_t)&g_joystickDevices[0].member + device_offset))
#define POLL_POSITION(member) \
    (*(volatile DWORD *)(flags_address + offsetof(JOYINFOEX, member) - offsetof(JOYINFOEX, dwFlags)))
#define POLL_SCALE(axis) \
    (*(volatile double *)((uintptr_t)g_joystickScales[axis] + scale_offset))

/* The native limit cursor advances by a device record for each button,
 * independently of the selected device. Reads beyond the two records
 * are intentional; the mask end supplies the only fixed bound (32).
 */
static __inline void Joystick_PollButtons(unsigned device_offset, uintptr_t flags_address)
{
    volatile uint32_t *mask;
    uint32_t limit_address;
    int button;

    button = 0;
    if (g_joystickDevices[0].button_count > 0) {
        limit_address = (uint32_t)&g_joystickDevices[0].button_count;
        mask = g_joystickButtonMasks;
        do {
            if (mask >= g_joystickButtonMasks + 32) {
                break;
            }
            POLL_DEVICE(uint8_t, buttons.bytes[button]) =
                (uint8_t)((POLL_POSITION(dwButtons) & *mask) != 0);
            limit_address += sizeof(JoystickDeviceState);
            mask++;
            button++;
        } while (*(const volatile int32_t *)limit_address > button);
    }
}

/* @original Joystick_PollDevices (IGN_WIN.EXE @ 0x00459A20, original source unknown)
 * @fidelity EXACT
 */
int Joystick_PollDevices(void)
{
    unsigned device_offset;
    uintptr_t flags_address;
    int scale_offset;

    device_offset = 0;
    flags_address = (uintptr_t)&g_joystickPositions[0].dwFlags;
    for (scale_offset = 0; scale_offset < 2 * (int)sizeof(double);
         flags_address += sizeof(JOYINFOEX), device_offset += sizeof(JoystickDeviceState),
         scale_offset += sizeof(double)) {
        UINT joy_id;
        MMRESULT mmr;
        double scaled;

        if (!POLL_DEVICE(int32_t, present) || !POLL_DEVICE(int32_t, enabled)) {
            continue;
        }

        /* Query mode is sampled before either flag store. */
        if (POLL_DEVICE(int32_t, query_mode) == 1) {
            POLL_POSITION(dwFlags) = JOY_RETURNALL | JOY_USEDEADZONE;
        } else {
            POLL_POSITION(dwFlags) = JOY_RETURNALL | JOY_USEDEADZONE;
            POLL_POSITION(dwFlags) = 0;
        }

        if (scale_offset == 0) {
            joy_id = JOYSTICKID1;
        } else if (scale_offset == sizeof(double)) {
            joy_id = JOYSTICKID2;
        } else {
            return 2;
        }

        mmr = joyGetPosEx(joy_id,
            (LPJOYINFOEX)(flags_address - offsetof(JOYINFOEX, dwFlags)));
        if (mmr != JOYERR_NOERROR) {
            if (mmr == 0xA7) {
                return 5000;
            }
            if (mmr == 0xB) {
                return 5010;
            }
            if (mmr == 6) {
                return 5020;
            }
        }

        scaled = (double)POLL_POSITION(dwXpos) * POLL_SCALE(JOYSTICK_SCALE_X)
            - g_joystickAxisCenter;
        Joystick_StoreAxis(&POLL_DEVICE(int16_t, axes[0]), (int16_t)(int32_t)scaled);

        scaled = (double)POLL_POSITION(dwYpos) * POLL_SCALE(JOYSTICK_SCALE_Y)
            - g_joystickAxisCenter;
        Joystick_StoreAxis(&POLL_DEVICE(int16_t, axes[1]), (int16_t)(int32_t)scaled);

        if (POLL_DEVICE(uint16_t, capabilities) & JOYCAPS_HASZ) {
            scaled = (double)POLL_POSITION(dwZpos) * POLL_SCALE(JOYSTICK_SCALE_Z)
                - g_joystickAxisCenter;
            Joystick_StoreAxis(&POLL_DEVICE(int16_t, axes[2]), (int16_t)(int32_t)scaled);
        }

        if (POLL_DEVICE(uint16_t, capabilities) & JOYCAPS_HASR) {
            scaled = (double)POLL_POSITION(dwRpos) * POLL_SCALE(JOYSTICK_SCALE_R)
                - g_joystickAxisCenter;
            Joystick_StoreAxis(&POLL_DEVICE(int16_t, axes[3]), (int16_t)(int32_t)scaled);
        }

        if (POLL_DEVICE(uint16_t, capabilities) & JOYCAPS_HASU) {
            scaled = (double)POLL_POSITION(dwUpos) * POLL_SCALE(JOYSTICK_SCALE_U)
                - g_joystickAxisCenter;
            Joystick_StoreAxis(&POLL_DEVICE(int16_t, axes[4]), (int16_t)(int32_t)scaled);
        }

        if (POLL_DEVICE(uint16_t, capabilities) & JOYCAPS_HASV) {
            scaled = (double)POLL_POSITION(dwVpos) * POLL_SCALE(JOYSTICK_SCALE_V)
                - g_joystickAxisCenter;
            Joystick_StoreAxis(&POLL_DEVICE(int16_t, axes[5]), (int16_t)(int32_t)scaled);
        }

        if (POLL_DEVICE(uint16_t, capabilities) & JOYCAPS_HASPOV) {
            POLL_DEVICE(uint16_t, pov) = (uint16_t)POLL_POSITION(dwPOV);
        }

        Joystick_PollButtons(device_offset, flags_address);
    }

    return 1;
}

#undef POLL_DEVICE
#undef POLL_POSITION
#undef POLL_SCALE

/* @original Joystick_ShutdownDevices (IGN_WIN.EXE @ 0x00459D30, original source unknown)
 * @fidelity EXACT
 */
int Joystick_ShutdownDevices(void)
{
    return 0;
}
