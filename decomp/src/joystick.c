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

/* Native unsigned endpoint conversions share one eight-byte scratch slot.
 * All field locations and array strides follow the existing checked types. */
enum {
    Joystick_DeviceStride = sizeof(JoystickDeviceState),
    Joystick_DeviceBytes = sizeof(g_joystickDevices),
    Joystick_PositionStride = sizeof(JOYINFOEX),
    Joystick_PositionBytes = sizeof(g_joystickPositions),
    Joystick_Present = offsetof(JoystickDeviceState, present),
    Joystick_Enabled = offsetof(JoystickDeviceState, enabled),
    Joystick_QueryMode = offsetof(JoystickDeviceState, query_mode),
    Joystick_ButtonCount = offsetof(JoystickDeviceState, button_count),
    Joystick_Axes = offsetof(JoystickDeviceState, axes),
    Joystick_Pov = offsetof(JoystickDeviceState, pov),
    Joystick_Capabilities = offsetof(JoystickDeviceState, capabilities),
    Joystick_Buttons = offsetof(JoystickDeviceState, buttons),
    Joystick_MaxButtons = offsetof(JoystickDeviceState, max_buttons),
    Joystick_ButtonWords = sizeof(JoystickButtons) / sizeof(uint32_t),
    Joystick_AxisBytes = sizeof(int16_t),
    Joystick_SavedRegisters = 3 * sizeof(uint32_t),
    Joystick_ScratchLow = Joystick_SavedRegisters,
    Joystick_ScratchHigh = Joystick_ScratchLow + sizeof(uint32_t),
    Joystick_ScratchBytes = 2 * sizeof(uint32_t),
    Joystick_ScaleElement = sizeof(double),
    Joystick_ScaleRow = 2 * sizeof(double)
};

#define JOYSTICK_WIDE_WORD(value, zero) \
    __asm mov dword ptr [esp + Joystick_ScratchLow], value \
    __asm mov dword ptr [esp + Joystick_ScratchHigh], zero
#define JOYSTICK_WIDE_LOAD \
    __asm fild qword ptr [esp + Joystick_ScratchLow]
#define JOYSTICK_SCALE_STORE(axis, device) do { \
    __asm fsubp st(1), st(0) \
    __asm fdivr qword ptr g_joystickPercentSpan \
    __asm fstp qword ptr [g_joystickScales + axis * Joystick_ScaleRow + device * Joystick_ScaleElement] \
    } while (0)

/* @original Joystick_InitDevices (IGN_WIN.EXE @ 0x004596A0, original source unknown)
 * @fidelity EXACT
 * Native register/fault/x87 schedule; windows_joystick_device_one_schedule.md.
 */
__declspec(naked)
int Joystick_InitDevices(void)
{
    __asm {
        sub esp, Joystick_ScratchBytes
        mov eax, offset g_joystickPositions
        push ebx
        push esi
        push edi
init_position:
        mov dword ptr [eax], Joystick_PositionStride
        add eax, Joystick_PositionStride
        cmp eax, offset g_joystickPositions + Joystick_PositionBytes
        jb short init_position
        xor edx, edx
        xor eax, eax
        mov esi, 4
        mov ebx, 1
init_record:
        lea edi, [g_joystickDevices + edx + Joystick_Buttons]
        mov dword ptr [g_joystickDevices + edx + Joystick_Present], eax
        mov dword ptr [g_joystickDevices + edx + Joystick_Enabled], eax
        mov ecx, Joystick_ButtonWords
        mov dword ptr [g_joystickDevices + edx + Joystick_ButtonCount], esi
        add edx, Joystick_DeviceStride
        cmp edx, Joystick_DeviceBytes
        mov dword ptr [g_joystickDevices + edx + Joystick_QueryMode - Joystick_DeviceStride], ebx
        mov word ptr [g_joystickDevices + edx + Joystick_Axes - Joystick_DeviceStride], ax
        mov word ptr [g_joystickDevices + edx + Joystick_Axes + Joystick_AxisBytes - Joystick_DeviceStride], ax
        mov word ptr [g_joystickDevices + edx + Joystick_Axes + 2 * Joystick_AxisBytes - Joystick_DeviceStride], ax
        mov word ptr [g_joystickDevices + edx + Joystick_Axes + 3 * Joystick_AxisBytes - Joystick_DeviceStride], ax
        mov word ptr [g_joystickDevices + edx + Joystick_Axes + 4 * Joystick_AxisBytes - Joystick_DeviceStride], ax
        mov word ptr [g_joystickDevices + edx + Joystick_Axes + 5 * Joystick_AxisBytes - Joystick_DeviceStride], ax
        mov word ptr [g_joystickDevices + edx + Joystick_Pov - Joystick_DeviceStride], ax
        rep stosd
        jl short init_record
        push SIZE JOYCAPSA
        xor edi, edi
        push offset g_joystickCapabilities
        mov esi, joyGetDevCapsA
        push edi
        call esi
        test eax, eax
        jne init_second_query
        mov eax, g_joystickCapabilities.wCaps
        mov ecx, g_joystickCapabilities.wMaxButtons
        mov word ptr [g_joystickDevices + Joystick_Capabilities], ax
        mov edx, g_joystickCapabilities.wXmax
        mov word ptr [g_joystickDevices + Joystick_MaxButtons], cx
        mov eax, g_joystickCapabilities.wXmin
        mov dword ptr [g_joystickDevices + Joystick_Enabled], edi
    }
    __asm mov dword ptr [esp + Joystick_ScratchLow], edx
    __asm mov dword ptr [g_joystickDevices + Joystick_Present], 1
    __asm mov dword ptr [esp + Joystick_ScratchHigh], edi
    JOYSTICK_WIDE_LOAD
    __asm mov ecx, g_joystickCapabilities.wYmax
    JOYSTICK_WIDE_WORD(eax, edi)
    JOYSTICK_WIDE_LOAD
    __asm mov edx, g_joystickCapabilities.wYmin
    JOYSTICK_WIDE_WORD(ecx, edi)
    JOYSTICK_SCALE_STORE(JOYSTICK_SCALE_X, 0);
    JOYSTICK_WIDE_LOAD
    __asm mov eax, g_joystickCapabilities.wZmax
    JOYSTICK_WIDE_WORD(edx, edi)
    JOYSTICK_WIDE_LOAD
    __asm mov ecx, g_joystickCapabilities.wZmin
    JOYSTICK_WIDE_WORD(eax, edi)
    JOYSTICK_SCALE_STORE(JOYSTICK_SCALE_Y, 0);
    JOYSTICK_WIDE_LOAD
    __asm mov edx, g_joystickCapabilities.wRmax
    JOYSTICK_WIDE_WORD(ecx, edi)
    JOYSTICK_WIDE_LOAD
    __asm mov eax, g_joystickCapabilities.wRmin
    JOYSTICK_WIDE_WORD(edx, edi)
    JOYSTICK_SCALE_STORE(JOYSTICK_SCALE_Z, 0);
    JOYSTICK_WIDE_LOAD
    __asm mov ecx, g_joystickCapabilities.wUmax
    JOYSTICK_WIDE_WORD(eax, edi)
    JOYSTICK_WIDE_LOAD
    __asm mov edx, g_joystickCapabilities.wUmin
    JOYSTICK_WIDE_WORD(ecx, edi)
    JOYSTICK_SCALE_STORE(JOYSTICK_SCALE_R, 0);
    JOYSTICK_WIDE_LOAD
    JOYSTICK_WIDE_WORD(edx, edi)
    JOYSTICK_WIDE_LOAD
    JOYSTICK_SCALE_STORE(JOYSTICK_SCALE_U, 0);
    __asm mov eax, g_joystickCapabilities.wVmax
    __asm mov ecx, g_joystickCapabilities.wVmin
    JOYSTICK_WIDE_WORD(eax, edi)
    JOYSTICK_WIDE_LOAD
    JOYSTICK_WIDE_WORD(ecx, edi)
    JOYSTICK_WIDE_LOAD
    JOYSTICK_SCALE_STORE(JOYSTICK_SCALE_V, 0);
    __asm {
init_second_query:
        push SIZE JOYCAPSA
        push offset g_joystickCapabilities
        push 1
        call esi
        test eax, eax
        jne init_done
        xor ecx, ecx
        mov eax, g_joystickCapabilities.wCaps
        mov word ptr [g_joystickDevices + Joystick_DeviceStride + Joystick_Capabilities], ax
        mov edx, g_joystickCapabilities.wMaxButtons
        mov word ptr [g_joystickDevices + Joystick_DeviceStride + Joystick_MaxButtons], dx
        mov ebx, g_joystickCapabilities.wXmax
        mov eax, g_joystickCapabilities.wXmin
        mov dword ptr [g_joystickDevices + Joystick_DeviceStride + Joystick_Enabled], ecx
        mov dword ptr [g_joystickDevices + Joystick_DeviceStride + Joystick_Present], 1
    }
    JOYSTICK_WIDE_WORD(ebx, ecx)
    JOYSTICK_WIDE_LOAD
    __asm mov edx, g_joystickCapabilities.wYmax
    JOYSTICK_WIDE_WORD(eax, ecx)
    JOYSTICK_WIDE_LOAD
    __asm mov ebx, g_joystickCapabilities.wYmin
    JOYSTICK_WIDE_WORD(edx, ecx)
    JOYSTICK_SCALE_STORE(JOYSTICK_SCALE_X, 1);
    JOYSTICK_WIDE_LOAD
    __asm mov eax, g_joystickCapabilities.wZmax
    JOYSTICK_WIDE_WORD(ebx, ecx)
    JOYSTICK_WIDE_LOAD
    __asm mov edx, g_joystickCapabilities.wZmin
    JOYSTICK_WIDE_WORD(eax, ecx)
    JOYSTICK_SCALE_STORE(JOYSTICK_SCALE_Y, 1);
    JOYSTICK_WIDE_LOAD
    __asm mov ebx, g_joystickCapabilities.wRmax
    JOYSTICK_WIDE_WORD(edx, ecx)
    JOYSTICK_WIDE_LOAD
    __asm mov eax, g_joystickCapabilities.wRmin
    JOYSTICK_WIDE_WORD(ebx, ecx)
    JOYSTICK_SCALE_STORE(JOYSTICK_SCALE_Z, 1);
    JOYSTICK_WIDE_LOAD
    __asm mov edx, g_joystickCapabilities.wUmax
    JOYSTICK_WIDE_WORD(eax, ecx)
    JOYSTICK_WIDE_LOAD
    __asm mov ebx, g_joystickCapabilities.wUmin
    JOYSTICK_WIDE_WORD(edx, ecx)
    JOYSTICK_SCALE_STORE(JOYSTICK_SCALE_R, 1);
    JOYSTICK_WIDE_LOAD
    JOYSTICK_WIDE_WORD(ebx, ecx)
    JOYSTICK_WIDE_LOAD
    JOYSTICK_SCALE_STORE(JOYSTICK_SCALE_U, 1);
    __asm mov eax, g_joystickCapabilities.wVmax
    __asm mov edx, g_joystickCapabilities.wVmin
    JOYSTICK_WIDE_WORD(eax, ecx)
    JOYSTICK_WIDE_LOAD
    JOYSTICK_WIDE_WORD(edx, ecx)
    JOYSTICK_WIDE_LOAD
    JOYSTICK_SCALE_STORE(JOYSTICK_SCALE_V, 1);
    __asm {
init_done:
        mov eax, 1
        pop edi
        mov dword ptr [g_joystickDevices + Joystick_Enabled], 1
        pop esi
        pop ebx
        add esp, Joystick_ScratchBytes
        ret
    }
}

#undef JOYSTICK_WIDE_WORD
#undef JOYSTICK_WIDE_LOAD
#undef JOYSTICK_SCALE_STORE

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
