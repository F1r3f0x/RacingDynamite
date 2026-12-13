/* Verified Windows keyboard input. Reconstruction module input.c;
 * original translation-unit filename unknown. See windows_input_module.md.
 * State types are private; validation exports are explicit in the harness. */
#include "input.h"
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif
char *_strupr(char *str);
char *strstr(const char *haystack, const char *needle);
#ifdef __cplusplus
}
#endif

typedef union NativeCharacterRing {
    unsigned char bytes[64];
    uint32_t words[16];
} NativeCharacterRing;

typedef union NativeKeyboardByteState {
    unsigned char bytes[256];
    uint32_t words[64];
} NativeKeyboardByteState;

/* Windows input callback state. Both words are loader-zeroed .data tail. */
extern InputKeyEventCallback volatile g_inputKeyEventCallback; /* VA 0x0050DE14 */
extern InputPollCallback volatile g_inputPollCallback;         /* VA 0x0050E678 */

/*
 * @original Input_ResetCallbacks (IGN_WIN.EXE @ 0x00455AB0, inferred input.c)
 * @fidelity EXACT
 */
void Input_ResetCallbacks(void) {
    g_inputKeyEventCallback = 0;
    g_inputPollCallback = 0;
}

/* Native DirectInput lifecycle implementation. */
#include "input_directinput.h"
#include <mmsystem.h>
extern LPDIRECTINPUTA volatile g_nativeDirectInput; /* VA 0x0050DF60 */
extern LPDIRECTINPUTDEVICEA volatile g_nativeKeyboardDevice; /* VA 0x0050E26C */
extern volatile int32_t g_nativeKeyboardAcquired; /* VA 0x0050E270 */
extern volatile uint32_t g_nativeInputTimerActive; /* VA 0x004BA65C */
extern volatile UINT g_nativeInputTimerId; /* VA 0x004BA658 */

/*
 * @original Input_ShutdownNative (IGN_WIN.EXE @ 0x00455E20, inferred input.c)
 * @fidelity EXACT
 */
int Input_ShutdownNative(void) {
    LPDIRECTINPUTDEVICEA keyboard;
    LPDIRECTINPUTA input;

    if (g_nativeKeyboardAcquired != 0) {
        keyboard = g_nativeKeyboardDevice;
        keyboard->lpVtbl->Unacquire(keyboard);
        g_nativeKeyboardAcquired = 0;
    }
    if (g_nativeKeyboardDevice != 0) {
        keyboard = g_nativeKeyboardDevice;
        keyboard->lpVtbl->Release(keyboard);
        g_nativeKeyboardDevice = 0;
    }
    if (g_nativeDirectInput != 0) {
        input = g_nativeDirectInput;
        input->lpVtbl->Release(input);
        g_nativeDirectInput = 0;
    }
    if (g_nativeInputTimerActive != 0) {
        timeKillEvent(g_nativeInputTimerId);
    }
    return 1;
}

/* Retain the complete original DirectInput GUID span, including unused records.
 * Typed GUID records have no instruction payload or invented padding. */
/* VA 0x00479448: CLSID_DirectInput. */
const GUID g_nativeCLSID_DirectInput = {
    0x25e609e0, 0xb259, 0x11cf, {0xbf, 0xc7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00}
};
/* VA 0x00479458: CLSID_DirectInputDevice. */
const GUID g_nativeCLSID_DirectInputDevice = {
    0x25e609e1, 0xb259, 0x11cf, {0xbf, 0xc7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00}
};
/* VA 0x00479468: IID_IDirectInputA. */
const GUID g_nativeIID_IDirectInputA = {
    0x89521360, 0xaa8a, 0x11cf, {0xbf, 0xc7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00}
};
/* VA 0x00479478: IID_IDirectInputW. */
const GUID g_nativeIID_IDirectInputW = {
    0x89521361, 0xaa8a, 0x11cf, {0xbf, 0xc7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00}
};
/* VA 0x00479488: IID_IDirectInputDeviceA. */
const GUID g_nativeIID_IDirectInputDeviceA = {
    0x5944e680, 0xc92e, 0x11cf, {0xbf, 0xc7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00}
};
/* VA 0x00479498: IID_IDirectInputDeviceW. */
const GUID g_nativeIID_IDirectInputDeviceW = {
    0x5944e681, 0xc92e, 0x11cf, {0xbf, 0xc7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00}
};
/* VA 0x004794A8: GUID_XAxis. */
const GUID g_nativeGUID_XAxis = {
    0xa36d02e0, 0xc9f3, 0x11cf, {0xbf, 0xc7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00}
};
/* VA 0x004794B8: GUID_YAxis. */
const GUID g_nativeGUID_YAxis = {
    0xa36d02e1, 0xc9f3, 0x11cf, {0xbf, 0xc7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00}
};
/* VA 0x004794C8: GUID_ZAxis. */
const GUID g_nativeGUID_ZAxis = {
    0xa36d02e2, 0xc9f3, 0x11cf, {0xbf, 0xc7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00}
};
/* VA 0x004794D8: GUID_RzAxis. */
const GUID g_nativeGUID_RzAxis = {
    0xa36d02e3, 0xc9f3, 0x11cf, {0xbf, 0xc7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00}
};
/* VA 0x004794E8: GUID_Slider. */
const GUID g_nativeGUID_Slider = {
    0xa36d02e4, 0xc9f3, 0x11cf, {0xbf, 0xc7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00}
};
/* VA 0x004794F8: Legacy record; semantic name unresolved. */
const GUID g_nativeInputGuidA36D02E5 = {
    0xa36d02e5, 0xc9f3, 0x11cf, {0xbf, 0xc7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00}
};
/* VA 0x00479508: GUID_Button. */
const GUID g_nativeGUID_Button = {
    0xa36d02f0, 0xc9f3, 0x11cf, {0xbf, 0xc7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00}
};
/* VA 0x00479518: GUID_Key. */
const GUID g_nativeKeyGuid = {
    0x55728220, 0xd33c, 0x11cf, {0xbf, 0xc7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00}
};
/* VA 0x00479528: GUID_POV. */
const GUID g_nativeGUID_POV = {
    0xa36d02f2, 0xc9f3, 0x11cf, {0xbf, 0xc7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00}
};
/* VA 0x00479538: GUID_SysMouse. */
const GUID g_nativeGUID_SysMouse = {
    0x6f1d2b60, 0xd5a0, 0x11cf, {0xbf, 0xc7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00}
};
/* VA 0x00479548: GUID_SysKeyboard. */
const GUID g_nativeKeyboardDeviceGuid = {
    0x6f1d2b61, 0xd5a0, 0x11cf, {0xbf, 0xc7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00}
};
#pragma data_seg(".kbdf")
#define NATIVE_KEY_FORMAT(index) {&g_nativeKeyGuid, index, 0x8000000cu | ((index) << 8), 0}
const DIOBJECTDATAFORMAT g_nativeKeyboardObjects[256] = {
    NATIVE_KEY_FORMAT(0u), NATIVE_KEY_FORMAT(1u), NATIVE_KEY_FORMAT(2u), NATIVE_KEY_FORMAT(3u), NATIVE_KEY_FORMAT(4u), NATIVE_KEY_FORMAT(5u), NATIVE_KEY_FORMAT(6u), NATIVE_KEY_FORMAT(7u),
    NATIVE_KEY_FORMAT(8u), NATIVE_KEY_FORMAT(9u), NATIVE_KEY_FORMAT(10u), NATIVE_KEY_FORMAT(11u), NATIVE_KEY_FORMAT(12u), NATIVE_KEY_FORMAT(13u), NATIVE_KEY_FORMAT(14u), NATIVE_KEY_FORMAT(15u),
    NATIVE_KEY_FORMAT(16u), NATIVE_KEY_FORMAT(17u), NATIVE_KEY_FORMAT(18u), NATIVE_KEY_FORMAT(19u), NATIVE_KEY_FORMAT(20u), NATIVE_KEY_FORMAT(21u), NATIVE_KEY_FORMAT(22u), NATIVE_KEY_FORMAT(23u),
    NATIVE_KEY_FORMAT(24u), NATIVE_KEY_FORMAT(25u), NATIVE_KEY_FORMAT(26u), NATIVE_KEY_FORMAT(27u), NATIVE_KEY_FORMAT(28u), NATIVE_KEY_FORMAT(29u), NATIVE_KEY_FORMAT(30u), NATIVE_KEY_FORMAT(31u),
    NATIVE_KEY_FORMAT(32u), NATIVE_KEY_FORMAT(33u), NATIVE_KEY_FORMAT(34u), NATIVE_KEY_FORMAT(35u), NATIVE_KEY_FORMAT(36u), NATIVE_KEY_FORMAT(37u), NATIVE_KEY_FORMAT(38u), NATIVE_KEY_FORMAT(39u),
    NATIVE_KEY_FORMAT(40u), NATIVE_KEY_FORMAT(41u), NATIVE_KEY_FORMAT(42u), NATIVE_KEY_FORMAT(43u), NATIVE_KEY_FORMAT(44u), NATIVE_KEY_FORMAT(45u), NATIVE_KEY_FORMAT(46u), NATIVE_KEY_FORMAT(47u),
    NATIVE_KEY_FORMAT(48u), NATIVE_KEY_FORMAT(49u), NATIVE_KEY_FORMAT(50u), NATIVE_KEY_FORMAT(51u), NATIVE_KEY_FORMAT(52u), NATIVE_KEY_FORMAT(53u), NATIVE_KEY_FORMAT(54u), NATIVE_KEY_FORMAT(55u),
    NATIVE_KEY_FORMAT(56u), NATIVE_KEY_FORMAT(57u), NATIVE_KEY_FORMAT(58u), NATIVE_KEY_FORMAT(59u), NATIVE_KEY_FORMAT(60u), NATIVE_KEY_FORMAT(61u), NATIVE_KEY_FORMAT(62u), NATIVE_KEY_FORMAT(63u),
    NATIVE_KEY_FORMAT(64u), NATIVE_KEY_FORMAT(65u), NATIVE_KEY_FORMAT(66u), NATIVE_KEY_FORMAT(67u), NATIVE_KEY_FORMAT(68u), NATIVE_KEY_FORMAT(69u), NATIVE_KEY_FORMAT(70u), NATIVE_KEY_FORMAT(71u),
    NATIVE_KEY_FORMAT(72u), NATIVE_KEY_FORMAT(73u), NATIVE_KEY_FORMAT(74u), NATIVE_KEY_FORMAT(75u), NATIVE_KEY_FORMAT(76u), NATIVE_KEY_FORMAT(77u), NATIVE_KEY_FORMAT(78u), NATIVE_KEY_FORMAT(79u),
    NATIVE_KEY_FORMAT(80u), NATIVE_KEY_FORMAT(81u), NATIVE_KEY_FORMAT(82u), NATIVE_KEY_FORMAT(83u), NATIVE_KEY_FORMAT(84u), NATIVE_KEY_FORMAT(85u), NATIVE_KEY_FORMAT(86u), NATIVE_KEY_FORMAT(87u),
    NATIVE_KEY_FORMAT(88u), NATIVE_KEY_FORMAT(89u), NATIVE_KEY_FORMAT(90u), NATIVE_KEY_FORMAT(91u), NATIVE_KEY_FORMAT(92u), NATIVE_KEY_FORMAT(93u), NATIVE_KEY_FORMAT(94u), NATIVE_KEY_FORMAT(95u),
    NATIVE_KEY_FORMAT(96u), NATIVE_KEY_FORMAT(97u), NATIVE_KEY_FORMAT(98u), NATIVE_KEY_FORMAT(99u), NATIVE_KEY_FORMAT(100u), NATIVE_KEY_FORMAT(101u), NATIVE_KEY_FORMAT(102u), NATIVE_KEY_FORMAT(103u),
    NATIVE_KEY_FORMAT(104u), NATIVE_KEY_FORMAT(105u), NATIVE_KEY_FORMAT(106u), NATIVE_KEY_FORMAT(107u), NATIVE_KEY_FORMAT(108u), NATIVE_KEY_FORMAT(109u), NATIVE_KEY_FORMAT(110u), NATIVE_KEY_FORMAT(111u),
    NATIVE_KEY_FORMAT(112u), NATIVE_KEY_FORMAT(113u), NATIVE_KEY_FORMAT(114u), NATIVE_KEY_FORMAT(115u), NATIVE_KEY_FORMAT(116u), NATIVE_KEY_FORMAT(117u), NATIVE_KEY_FORMAT(118u), NATIVE_KEY_FORMAT(119u),
    NATIVE_KEY_FORMAT(120u), NATIVE_KEY_FORMAT(121u), NATIVE_KEY_FORMAT(122u), NATIVE_KEY_FORMAT(123u), NATIVE_KEY_FORMAT(124u), NATIVE_KEY_FORMAT(125u), NATIVE_KEY_FORMAT(126u), NATIVE_KEY_FORMAT(127u),
    NATIVE_KEY_FORMAT(128u), NATIVE_KEY_FORMAT(129u), NATIVE_KEY_FORMAT(130u), NATIVE_KEY_FORMAT(131u), NATIVE_KEY_FORMAT(132u), NATIVE_KEY_FORMAT(133u), NATIVE_KEY_FORMAT(134u), NATIVE_KEY_FORMAT(135u),
    NATIVE_KEY_FORMAT(136u), NATIVE_KEY_FORMAT(137u), NATIVE_KEY_FORMAT(138u), NATIVE_KEY_FORMAT(139u), NATIVE_KEY_FORMAT(140u), NATIVE_KEY_FORMAT(141u), NATIVE_KEY_FORMAT(142u), NATIVE_KEY_FORMAT(143u),
    NATIVE_KEY_FORMAT(144u), NATIVE_KEY_FORMAT(145u), NATIVE_KEY_FORMAT(146u), NATIVE_KEY_FORMAT(147u), NATIVE_KEY_FORMAT(148u), NATIVE_KEY_FORMAT(149u), NATIVE_KEY_FORMAT(150u), NATIVE_KEY_FORMAT(151u),
    NATIVE_KEY_FORMAT(152u), NATIVE_KEY_FORMAT(153u), NATIVE_KEY_FORMAT(154u), NATIVE_KEY_FORMAT(155u), NATIVE_KEY_FORMAT(156u), NATIVE_KEY_FORMAT(157u), NATIVE_KEY_FORMAT(158u), NATIVE_KEY_FORMAT(159u),
    NATIVE_KEY_FORMAT(160u), NATIVE_KEY_FORMAT(161u), NATIVE_KEY_FORMAT(162u), NATIVE_KEY_FORMAT(163u), NATIVE_KEY_FORMAT(164u), NATIVE_KEY_FORMAT(165u), NATIVE_KEY_FORMAT(166u), NATIVE_KEY_FORMAT(167u),
    NATIVE_KEY_FORMAT(168u), NATIVE_KEY_FORMAT(169u), NATIVE_KEY_FORMAT(170u), NATIVE_KEY_FORMAT(171u), NATIVE_KEY_FORMAT(172u), NATIVE_KEY_FORMAT(173u), NATIVE_KEY_FORMAT(174u), NATIVE_KEY_FORMAT(175u),
    NATIVE_KEY_FORMAT(176u), NATIVE_KEY_FORMAT(177u), NATIVE_KEY_FORMAT(178u), NATIVE_KEY_FORMAT(179u), NATIVE_KEY_FORMAT(180u), NATIVE_KEY_FORMAT(181u), NATIVE_KEY_FORMAT(182u), NATIVE_KEY_FORMAT(183u),
    NATIVE_KEY_FORMAT(184u), NATIVE_KEY_FORMAT(185u), NATIVE_KEY_FORMAT(186u), NATIVE_KEY_FORMAT(187u), NATIVE_KEY_FORMAT(188u), NATIVE_KEY_FORMAT(189u), NATIVE_KEY_FORMAT(190u), NATIVE_KEY_FORMAT(191u),
    NATIVE_KEY_FORMAT(192u), NATIVE_KEY_FORMAT(193u), NATIVE_KEY_FORMAT(194u), NATIVE_KEY_FORMAT(195u), NATIVE_KEY_FORMAT(196u), NATIVE_KEY_FORMAT(197u), NATIVE_KEY_FORMAT(198u), NATIVE_KEY_FORMAT(199u),
    NATIVE_KEY_FORMAT(200u), NATIVE_KEY_FORMAT(201u), NATIVE_KEY_FORMAT(202u), NATIVE_KEY_FORMAT(203u), NATIVE_KEY_FORMAT(204u), NATIVE_KEY_FORMAT(205u), NATIVE_KEY_FORMAT(206u), NATIVE_KEY_FORMAT(207u),
    NATIVE_KEY_FORMAT(208u), NATIVE_KEY_FORMAT(209u), NATIVE_KEY_FORMAT(210u), NATIVE_KEY_FORMAT(211u), NATIVE_KEY_FORMAT(212u), NATIVE_KEY_FORMAT(213u), NATIVE_KEY_FORMAT(214u), NATIVE_KEY_FORMAT(215u),
    NATIVE_KEY_FORMAT(216u), NATIVE_KEY_FORMAT(217u), NATIVE_KEY_FORMAT(218u), NATIVE_KEY_FORMAT(219u), NATIVE_KEY_FORMAT(220u), NATIVE_KEY_FORMAT(221u), NATIVE_KEY_FORMAT(222u), NATIVE_KEY_FORMAT(223u),
    NATIVE_KEY_FORMAT(224u), NATIVE_KEY_FORMAT(225u), NATIVE_KEY_FORMAT(226u), NATIVE_KEY_FORMAT(227u), NATIVE_KEY_FORMAT(228u), NATIVE_KEY_FORMAT(229u), NATIVE_KEY_FORMAT(230u), NATIVE_KEY_FORMAT(231u),
    NATIVE_KEY_FORMAT(232u), NATIVE_KEY_FORMAT(233u), NATIVE_KEY_FORMAT(234u), NATIVE_KEY_FORMAT(235u), NATIVE_KEY_FORMAT(236u), NATIVE_KEY_FORMAT(237u), NATIVE_KEY_FORMAT(238u), NATIVE_KEY_FORMAT(239u),
    NATIVE_KEY_FORMAT(240u), NATIVE_KEY_FORMAT(241u), NATIVE_KEY_FORMAT(242u), NATIVE_KEY_FORMAT(243u), NATIVE_KEY_FORMAT(244u), NATIVE_KEY_FORMAT(245u), NATIVE_KEY_FORMAT(246u), NATIVE_KEY_FORMAT(247u),
    NATIVE_KEY_FORMAT(248u), NATIVE_KEY_FORMAT(249u), NATIVE_KEY_FORMAT(250u), NATIVE_KEY_FORMAT(251u), NATIVE_KEY_FORMAT(252u), NATIVE_KEY_FORMAT(253u), NATIVE_KEY_FORMAT(254u), NATIVE_KEY_FORMAT(255u)
};
#undef NATIVE_KEY_FORMAT
const DIDATAFORMAT g_nativeKeyboardFormat = {
    24, 16, 2, 256, 256, (LPDIOBJECTDATAFORMAT)g_nativeKeyboardObjects
};
#pragma data_seg()
extern HINSTANCE volatile g_nativeWindowInstance;
extern HWND volatile g_nativeWindow;
extern volatile uint32_t g_nativeLastFrameTime; /* VA49373C, platform-owned shared clock */
extern volatile int32_t g_nativeRepeatDelay; /* VA50DF64 */
extern volatile int32_t g_nativeRepeatInterval; /* VA50E274 */
extern volatile uint32_t g_nativeRepeatEpoch; /* VA50E268 */
extern volatile NativeCharacterRing g_nativeCharacterQueue; /* VA50DE18 */
extern volatile unsigned char *volatile g_nativeCharacterQueueCursor; /* VA50DE10 */
extern volatile unsigned char g_nativeCharacterQueueEnd; /* VA50DE58 */
extern volatile NativeKeyboardByteState g_nativeKeyboardHeld; /* VA50DE60 */
extern volatile NativeKeyboardByteState g_nativeKeyboardPressEvents; /* VA50DF68 */
extern volatile unsigned char g_nativeKeyboardPressEdges[256]; /* VA50E068, consumed press edges */
extern volatile unsigned char g_nativeKeyboardPressLatch[256]; /* VA50E168, press latch until release */
extern volatile uint32_t g_nativeRepeatCounters[256]; /* VA50E278 */

/* Checked views of the original local area and late caller slots; no backing. */
typedef struct NativeInputInitializationFrame {
    DWORD saved_edi;
    DIPROPDWORD property;
    GUID keyboard_guid;
    void *return_address;
    int32_t repeat_delay;
    int32_t repeat_interval;
} NativeInputInitializationFrame;
typedef char native_init_frame_size[(sizeof(NativeInputInitializationFrame)==52)?1:-1];
typedef char native_init_frame_property[(offsetof(NativeInputInitializationFrame,property)==4)?1:-1];
typedef char native_init_frame_guid[(offsetof(NativeInputInitializationFrame,keyboard_guid)==24)?1:-1];
typedef char native_init_frame_return[(offsetof(NativeInputInitializationFrame,return_address)==40)?1:-1];
typedef char native_init_frame_arguments[(offsetof(NativeInputInitializationFrame,repeat_delay)==44 && offsetof(NativeInputInitializationFrame,repeat_interval)==48)?1:-1];

/* @original Input_InitNative (IGN_WIN.EXE @ 0x00455AC0, inferred input.c)
 * @fidelity EXACT
 */
/* Preserve native operand/fault order, API publication, inherited-DF REP and
 * interleaved byte/word clears. See windows_input_initialization_matching.md. */
__declspec(naked)
int Input_InitNative(int32_t repeat_delay, int32_t repeat_interval) {
    enum {
        INIT_AREA = sizeof(DIPROPDWORD) + sizeof(GUID),
        INIT_GUID = offsetof(NativeInputInitializationFrame, keyboard_guid),
        INIT_PROPERTY = offsetof(NativeInputInitializationFrame, property),
        INIT_PROP_SIZE = INIT_PROPERTY + offsetof(DIPROPDWORD, diph) + offsetof(DIPROPHEADER, dwSize),
        INIT_PROP_HEADER = INIT_PROPERTY + offsetof(DIPROPDWORD, diph) + offsetof(DIPROPHEADER, dwHeaderSize),
        INIT_PROP_OBJECT = INIT_PROPERTY + offsetof(DIPROPDWORD, diph) + offsetof(DIPROPHEADER, dwObj),
        INIT_PROP_HOW = INIT_PROPERTY + offsetof(DIPROPDWORD, diph) + offsetof(DIPROPHEADER, dwHow),
        INIT_PROP_DATA = INIT_PROPERTY + offsetof(DIPROPDWORD, dwData),
        INIT_DELAY = offsetof(NativeInputInitializationFrame, repeat_delay),
        INIT_INTERVAL = offsetof(NativeInputInitializationFrame, repeat_interval),
        INIT_GUID_WORD = sizeof(DWORD),
        INIT_PROPERTY_BYTES = sizeof(DIPROPDWORD),
        INIT_HEADER_BYTES = sizeof(DIPROPHEADER),
        INIT_CREATE_DEVICE = offsetof(IDirectInputAVtbl, CreateDevice),
        INIT_FORMAT = offsetof(IDirectInputDeviceAVtbl, SetDataFormat),
        INIT_COOPERATIVE = offsetof(IDirectInputDeviceAVtbl, SetCooperativeLevel),
        INIT_SET_PROPERTY = offsetof(IDirectInputDeviceAVtbl, SetProperty),
        INIT_ACQUIRE = offsetof(IDirectInputDeviceAVtbl, Acquire),
        INIT_CHARACTER_WORDS = sizeof(g_nativeCharacterQueue.words) / sizeof(DWORD),
        INIT_KEYBOARD_WORDS = sizeof(g_nativeKeyboardHeld.words) / sizeof(DWORD),
        INIT_KEYBOARD_BYTES = sizeof(g_nativeKeyboardPressEdges)
    };
    __asm {
        mov eax, dword ptr g_nativeKeyboardDeviceGuid
        sub esp, INIT_AREA
        mov ecx, offset g_nativeKeyboardDeviceGuid
        push edi
        lea edx, [esp+INIT_GUID]
        mov [edx], eax
        mov eax, [ecx+INIT_GUID_WORD]
        mov dword ptr [esp+INIT_PROP_SIZE], INIT_PROPERTY_BYTES
        mov dword ptr [esp+INIT_PROP_HEADER], INIT_HEADER_BYTES
        mov [edx+INIT_GUID_WORD], eax
        mov eax, [ecx+INIT_GUID_WORD*2]
        mov ecx, [ecx+INIT_GUID_WORD*3]
        mov [edx+INIT_GUID_WORD*2], eax
        xor eax, eax
        mov [edx+INIT_GUID_WORD*3], ecx
        push eax
        mov edx, g_nativeWindowInstance
        mov [esp+INIT_PROP_OBJECT+4], eax
        push offset g_nativeDirectInput
        mov [esp+INIT_PROP_HOW+8], eax
        push 300h
        mov dword ptr [esp+INIT_PROP_DATA+12], 32
        push edx
        call DirectInputCreateA
        test eax, eax
        je input_init_created
        xor eax, eax
        pop edi
        add esp, INIT_AREA
        ret
input_init_created:
        lea eax, [esp+INIT_GUID]
        push 0
        push offset g_nativeKeyboardDevice
        mov ecx, g_nativeDirectInput
        push eax
        push ecx
        mov eax, [ecx]
        call dword ptr [eax+INIT_CREATE_DEVICE]
        test eax, eax
        je input_init_device
        xor eax, eax
        pop edi
        add esp, INIT_AREA
        ret
input_init_device:
        push offset g_nativeKeyboardFormat
        mov eax, g_nativeKeyboardDevice
        push eax
        mov eax, [eax]
        call dword ptr [eax+INIT_FORMAT]
        test eax, eax
        je input_init_format
        xor eax, eax
        pop edi
        add esp, INIT_AREA
        ret
input_init_format:
        push 6
        mov eax, g_nativeWindow
        push eax
        mov ecx, g_nativeKeyboardDevice
        push ecx
        mov eax, [ecx]
        call dword ptr [eax+INIT_COOPERATIVE]
        test eax, eax
        je input_init_cooperative
        xor eax, eax
        pop edi
        add esp, INIT_AREA
        ret
input_init_cooperative:
        lea eax, [esp+INIT_PROPERTY]
        mov ecx, g_nativeKeyboardDevice
        push eax
        push 1
        push ecx
        mov eax, [ecx]
        call dword ptr [eax+INIT_SET_PROPERTY]
        test eax, eax
        je input_init_property
        xor eax, eax
        pop edi
        add esp, INIT_AREA
        ret
input_init_property:
        mov eax, g_nativeKeyboardDevice
        push eax
        mov eax, [eax]
        call dword ptr [eax+INIT_ACQUIRE]
        mov g_nativeKeyboardAcquired, 1
        test eax, eax
        jge input_init_acquired
        mov g_nativeKeyboardAcquired, 0
input_init_acquired:
        mov edi, offset g_nativeCharacterQueue
        mov eax, -1
        mov ecx, INIT_CHARACTER_WORDS
        xor edx, edx
        mov g_nativeCharacterQueueCursor, offset g_nativeCharacterQueue
        rep stosd
        mov edi, offset g_nativeKeyboardPressEvents
        xor eax, eax
        mov ecx, INIT_KEYBOARD_WORDS
        mov byte ptr g_nativeCharacterQueueEnd, dl
        rep stosd
        mov edi, offset g_nativeKeyboardHeld
        mov ecx, INIT_KEYBOARD_WORDS
        rep stosd
input_init_key:
        mov byte ptr g_nativeKeyboardPressEdges[edx], al
        mov dword ptr g_nativeRepeatCounters[edx*4], eax
        mov byte ptr g_nativeKeyboardPressLatch[edx], al
        inc edx
        cmp edx, INIT_KEYBOARD_BYTES
        jl input_init_key
        mov eax, [esp+INIT_DELAY]
        mov ecx, [esp+INIT_INTERVAL]
        mov edx, g_nativeLastFrameTime
        mov g_nativeRepeatDelay, eax
        xor eax, eax
        pop edi
        add esp, INIT_AREA
        mov g_nativeRepeatInterval, ecx
        mov g_nativeRepeatEpoch, edx
        mov g_nativeInputTimerActive, eax
        mov g_nativeInputTimerId, eax
        mov eax, 1
        ret
    }
}

extern unsigned char g_nativeCharacterMap[84];

typedef char native_input_record_size[(sizeof(DIDEVICEOBJECTDATA) == 16) ? 1 : -1];
typedef char native_input_data_slot[(offsetof(IDirectInputDeviceAVtbl, GetDeviceData) == 0x28) ? 1 : -1];
typedef char native_character_ring_size[(sizeof(NativeCharacterRing) == 64) ? 1 : -1];

/* @original Input_DispatchKeyNative (IGN_WIN.EXE @ 0x004560C0, inferred input.c)
 * @fidelity EXACT */
void Input_DispatchKeyNative(int pressed, int scan_code) {
    InputKeyEventCallback callback;

    callback = g_inputKeyEventCallback;
    if (callback != 0) {
        callback(pressed, scan_code);
    }
}

/* @original Input_QueueCharacterNative (IGN_WIN.EXE @ 0x004560E0, inferred input.c)
 * @fidelity EXACT */
void Input_QueueCharacterNative(int unused, int scan_code) {
    unsigned char character;

    (void)unused;
    if (scan_code > 83) {
        return;
    }
    /* Poll supplies a masked scan code. Negative standalone indices are
     * unchecked. Indices -8 through -1 read the two timer words. */
    character = *(const unsigned char *)((uintptr_t)g_nativeCharacterMap + (uintptr_t)scan_code);
    *g_nativeCharacterQueueCursor = character;
    g_nativeCharacterQueueCursor[32] = character;
    ++g_nativeCharacterQueueCursor;
    if (g_nativeCharacterQueueCursor == g_nativeCharacterQueue.bytes + 32) {
        g_nativeCharacterQueueCursor = g_nativeCharacterQueue.bytes;
    }
}

/* @original Input_MatchCheatCode (IGN_WIN.EXE @ 0x00456120, inferred input.c)
 * @fidelity EXACT */
char *Input_MatchCheatCode(char *code) {
    char *match;

    code = _strupr(code);
    match = strstr((const char *)g_nativeCharacterQueue.bytes, code);
    if (match != 0) {
        int index;
        for (index = 0; index < 16; ++index) {
            g_nativeCharacterQueue.words[index] = 0xffffffffu;
        }
    }
    return match;
}

/* Checked native local/saved-register view, without backing storage. */
typedef struct NativeInputPollFrame {
    DWORD saved_ebp;
    DWORD saved_edi;
    DWORD saved_esi;
    DWORD saved_ebx;
    volatile DWORD count;
    DIDEVICEOBJECTDATA records[32];
} NativeInputPollFrame;
typedef char native_poll_frame_size[(sizeof(NativeInputPollFrame)==532)?1:-1];
typedef char native_poll_frame_count[(offsetof(NativeInputPollFrame,count)==16)?1:-1];
typedef char native_poll_frame_records[(offsetof(NativeInputPollFrame,records)==20)?1:-1];

/* @original Input_PollNative (IGN_WIN.EXE @ 0x00455EF0, inferred input.c)
 * @fidelity EXACT */
/* Preserve pointer walk, volatile reloads, local aliases and partial faults.
 * See windows_input_poll_matching.md for complete-unit C trials/evidence. */
__declspec(naked)
void Input_PollNative(void) {
    enum {
        POLL_LOCAL_AREA = sizeof(DWORD) + sizeof(((NativeInputPollFrame *)0)->records),
        POLL_COUNT = offsetof(NativeInputPollFrame, count),
        POLL_RECORDS = offsetof(NativeInputPollFrame, records),
        POLL_RECORD_BYTES = sizeof(DIDEVICEOBJECTDATA),
        POLL_RECORD_LIMIT = sizeof(((NativeInputPollFrame *)0)->records) / sizeof(DIDEVICEOBJECTDATA),
        POLL_DATA_SLOT = offsetof(IDirectInputDeviceAVtbl, GetDeviceData),
        POLL_ACQUIRE_SLOT = offsetof(IDirectInputDeviceAVtbl, Acquire),
        POLL_COUNTER_BYTES = sizeof(g_nativeRepeatCounters),
        POLL_COUNTER_WORD = sizeof(g_nativeRepeatCounters[0]),
        POLL_RECORD_OFFSET = offsetof(DIDEVICEOBJECTDATA, dwOfs),
        POLL_RECORD_DATA = offsetof(DIDEVICEOBJECTDATA, dwData)
    };
    __asm {
        sub esp, POLL_LOCAL_AREA
        xor eax, eax
        mov edx, offset g_nativeRepeatCounters
        push ebx
        push esi
        mov ebx, 1
        mov dword ptr [esp+POLL_COUNT-8], POLL_RECORD_LIMIT
        push edi
        push ebp
input_poll_repeat:
        cmp byte ptr g_nativeKeyboardHeld[eax], bl
        jne input_poll_next_repeat
        mov ecx, [edx]
        mov esi, g_nativeRepeatDelay
        sub ecx, g_nativeRepeatEpoch
        add esi, g_nativeRepeatInterval
        add ecx, g_nativeLastFrameTime
        mov [edx], ecx
        cmp esi, ecx
        jg input_poll_next_repeat
        sub ecx, g_nativeRepeatInterval
        mov byte ptr g_nativeKeyboardPressEvents[eax], bl
        mov [edx], ecx
input_poll_next_repeat:
        add edx, POLL_COUNTER_WORD
        inc eax
        cmp edx, offset g_nativeRepeatCounters+POLL_COUNTER_BYTES
        jb input_poll_repeat
        lea eax, [esp+POLL_COUNT]
        push 0
        lea ecx, [esp+POLL_RECORDS+4]
        push eax
        push ecx
        mov edx, g_nativeKeyboardDevice
        mov eax, [edx]
        push POLL_RECORD_BYTES
        push edx
        call dword ptr [eax+POLL_DATA_SLOT]
        cmp eax, 8007001eh
        jne input_poll_result
        mov g_nativeKeyboardAcquired, 0
        mov eax, g_nativeKeyboardDevice
        push eax
        mov ebx, [eax]
        call dword ptr [ebx+POLL_ACQUIRE_SLOT]
        test eax, eax
        jl input_poll_return
        mov g_nativeKeyboardAcquired, 1
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, POLL_LOCAL_AREA
        ret
input_poll_result:
        test eax, eax
        je input_poll_records
        cmp eax, 1
        jne input_poll_epoch
input_poll_records:
        xor ebx, ebx
        xor esi, esi
        cmp [esp+POLL_COUNT], ebx
        jle input_poll_epoch
        lea edi, [esp+POLL_RECORDS]
        mov ebp, 80h
input_poll_record:
        mov eax, [edi+POLL_RECORD_OFFSET]
        and eax, 0ffh
        test [edi+POLL_RECORD_DATA], ebp
        je input_poll_release
        mov byte ptr g_nativeKeyboardHeld[eax], 1
        cmp byte ptr g_nativeKeyboardPressLatch[eax], bl
        jne input_poll_latched
        mov byte ptr g_nativeKeyboardPressEdges[eax], 1
        mov byte ptr g_nativeKeyboardPressLatch[eax], 1
input_poll_latched:
        cmp dword ptr g_nativeRepeatCounters[eax*4], ebx
        jne input_poll_dispatch_press
        mov byte ptr g_nativeKeyboardPressEvents[eax], 1
input_poll_dispatch_press:
        push eax
        push 1
        call Input_DispatchKeyNative
        add esp, 8
        mov eax, [edi+POLL_RECORD_OFFSET]
        and eax, 0ffh
        push eax
        push 1
        call Input_QueueCharacterNative
        jmp input_poll_next_record
input_poll_release:
        push eax
        mov byte ptr g_nativeKeyboardHeld[eax], bl
        push ebx
        mov byte ptr g_nativeKeyboardPressEdges[eax], bl
        mov byte ptr g_nativeKeyboardPressLatch[eax], bl
        mov byte ptr g_nativeKeyboardPressEvents[eax], bl
        mov dword ptr g_nativeRepeatCounters[eax*4], ebx
        call Input_DispatchKeyNative
input_poll_next_record:
        add esp, 8
        add edi, POLL_RECORD_BYTES
        inc esi
        cmp esi, [esp+POLL_COUNT]
        jl input_poll_record
input_poll_epoch:
        mov eax, g_nativeLastFrameTime
        mov g_nativeRepeatEpoch, eax
input_poll_return:
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, POLL_LOCAL_AREA
        ret
    }
}

/* @original Input_TimerCallbackNative (IGN_WIN.EXE @ 0x00456160, inferred input.c)
 * @fidelity EXACT */
void __stdcall Input_TimerCallbackNative(unsigned int timer_id, unsigned int message,
        unsigned long user, unsigned long value1, unsigned long value2) {
    InputPollCallback callback;

    (void)timer_id;
    (void)message;
    (void)user;
    (void)value1;
    (void)value2;
    Input_PollNative();
    callback = g_inputPollCallback;
    if (callback != 0) {
        callback();
    }
}

extern volatile uint32_t g_nativeInputPeriod; /* VA0x0050E67C, loader-zero .data tail */

/* Checked timed-call view; no backing. Same local area, three caller slots. */
typedef struct NativeInputTimedInitializationFrame {
    DWORD saved_edi;
    DIPROPDWORD property;
    GUID keyboard_guid;
    void *return_address;
    uint32_t period;
    int32_t repeat_delay;
    int32_t repeat_interval;
} NativeInputTimedInitializationFrame;
typedef char native_timed_init_frame_size[(sizeof(NativeInputTimedInitializationFrame)==56)?1:-1];
typedef char native_timed_init_frame_property[(offsetof(NativeInputTimedInitializationFrame,property)==4)?1:-1];
typedef char native_timed_init_frame_guid[(offsetof(NativeInputTimedInitializationFrame,keyboard_guid)==24)?1:-1];
typedef char native_timed_init_frame_return[(offsetof(NativeInputTimedInitializationFrame,return_address)==40)?1:-1];
typedef char native_timed_init_frame_arguments[(offsetof(NativeInputTimedInitializationFrame,period)==44 && offsetof(NativeInputTimedInitializationFrame,repeat_delay)==48 && offsetof(NativeInputTimedInitializationFrame,repeat_interval)==52)?1:-1];

/* @original Input_InitTimedNative (IGN_WIN.EXE @ 0x00455C60, inferred input.c)
 * @fidelity EXACT */
/* Preserve API/fault order and timer publication, including failed timer's
 * active flag. See windows_input_timed_initialization_matching.md. */
__declspec(naked)
int Input_InitTimedNative(uint32_t period, int32_t repeat_delay, int32_t repeat_interval) {
    enum {
        INIT_AREA = sizeof(DIPROPDWORD) + sizeof(GUID),
        INIT_GUID = offsetof(NativeInputTimedInitializationFrame, keyboard_guid),
        INIT_PROPERTY = offsetof(NativeInputTimedInitializationFrame, property),
        INIT_PROP_SIZE = INIT_PROPERTY + offsetof(DIPROPDWORD, diph) + offsetof(DIPROPHEADER, dwSize),
        INIT_PROP_HEADER = INIT_PROPERTY + offsetof(DIPROPDWORD, diph) + offsetof(DIPROPHEADER, dwHeaderSize),
        INIT_PROP_OBJECT = INIT_PROPERTY + offsetof(DIPROPDWORD, diph) + offsetof(DIPROPHEADER, dwObj),
        INIT_PROP_HOW = INIT_PROPERTY + offsetof(DIPROPDWORD, diph) + offsetof(DIPROPHEADER, dwHow),
        INIT_PROP_DATA = INIT_PROPERTY + offsetof(DIPROPDWORD, dwData),
        INIT_PERIOD = offsetof(NativeInputTimedInitializationFrame, period),
        INIT_DELAY = offsetof(NativeInputTimedInitializationFrame, repeat_delay),
        INIT_INTERVAL = offsetof(NativeInputTimedInitializationFrame, repeat_interval),
        INIT_GUID_WORD = sizeof(DWORD),
        INIT_PROPERTY_BYTES = sizeof(DIPROPDWORD),
        INIT_HEADER_BYTES = sizeof(DIPROPHEADER),
        INIT_CREATE_DEVICE = offsetof(IDirectInputAVtbl, CreateDevice),
        INIT_FORMAT = offsetof(IDirectInputDeviceAVtbl, SetDataFormat),
        INIT_COOPERATIVE = offsetof(IDirectInputDeviceAVtbl, SetCooperativeLevel),
        INIT_SET_PROPERTY = offsetof(IDirectInputDeviceAVtbl, SetProperty),
        INIT_ACQUIRE = offsetof(IDirectInputDeviceAVtbl, Acquire),
        INIT_CHARACTER_WORDS = sizeof(g_nativeCharacterQueue.words) / sizeof(DWORD),
        INIT_KEYBOARD_WORDS = sizeof(g_nativeKeyboardHeld.words) / sizeof(DWORD),
        INIT_KEYBOARD_BYTES = sizeof(g_nativeKeyboardPressEdges)
    };
    __asm {
        mov eax, dword ptr g_nativeKeyboardDeviceGuid
        sub esp, INIT_AREA
        mov ecx, offset g_nativeKeyboardDeviceGuid
        push edi
        lea edx, [esp+INIT_GUID]
        mov [edx], eax
        mov eax, [ecx+INIT_GUID_WORD]
        mov dword ptr [esp+INIT_PROP_SIZE], INIT_PROPERTY_BYTES
        mov dword ptr [esp+INIT_PROP_HEADER], INIT_HEADER_BYTES
        mov [edx+INIT_GUID_WORD], eax
        mov eax, [ecx+INIT_GUID_WORD*2]
        mov ecx, [ecx+INIT_GUID_WORD*3]
        mov [edx+INIT_GUID_WORD*2], eax
        xor eax, eax
        mov [edx+INIT_GUID_WORD*3], ecx
        push eax
        mov edx, g_nativeWindowInstance
        mov [esp+INIT_PROP_OBJECT+4], eax
        push offset g_nativeDirectInput
        mov [esp+INIT_PROP_HOW+8], eax
        push 300h
        mov dword ptr [esp+INIT_PROP_DATA+12], 32
        push edx
        call DirectInputCreateA
        test eax, eax
        je input_timed_created
        xor eax, eax
        pop edi
        add esp, INIT_AREA
        ret
input_timed_created:
        lea eax, [esp+INIT_GUID]
        push 0
        push offset g_nativeKeyboardDevice
        mov ecx, g_nativeDirectInput
        push eax
        push ecx
        mov eax, [ecx]
        call dword ptr [eax+INIT_CREATE_DEVICE]
        test eax, eax
        je input_timed_device
        xor eax, eax
        pop edi
        add esp, INIT_AREA
        ret
input_timed_device:
        push offset g_nativeKeyboardFormat
        mov eax, g_nativeKeyboardDevice
        push eax
        mov eax, [eax]
        call dword ptr [eax+INIT_FORMAT]
        test eax, eax
        je input_timed_format
        xor eax, eax
        pop edi
        add esp, INIT_AREA
        ret
input_timed_format:
        push 6
        mov eax, g_nativeWindow
        push eax
        mov ecx, g_nativeKeyboardDevice
        push ecx
        mov eax, [ecx]
        call dword ptr [eax+INIT_COOPERATIVE]
        test eax, eax
        je input_timed_cooperative
        xor eax, eax
        pop edi
        add esp, INIT_AREA
        ret
input_timed_cooperative:
        lea eax, [esp+INIT_PROPERTY]
        mov ecx, g_nativeKeyboardDevice
        push eax
        push 1
        push ecx
        mov eax, [ecx]
        call dword ptr [eax+INIT_SET_PROPERTY]
        test eax, eax
        je input_timed_property
        xor eax, eax
        pop edi
        add esp, INIT_AREA
        ret
input_timed_property:
        mov eax, g_nativeKeyboardDevice
        push eax
        mov eax, [eax]
        call dword ptr [eax+INIT_ACQUIRE]
        mov g_nativeKeyboardAcquired, 1
        test eax, eax
        jge input_timed_acquired
        mov g_nativeKeyboardAcquired, 0
input_timed_acquired:
        mov edi, offset g_nativeCharacterQueue
        mov eax, -1
        mov ecx, INIT_CHARACTER_WORDS
        xor edx, edx
        mov g_nativeCharacterQueueCursor, offset g_nativeCharacterQueue
        rep stosd
        mov edi, offset g_nativeKeyboardPressEvents
        xor eax, eax
        mov ecx, INIT_KEYBOARD_WORDS
        mov byte ptr g_nativeCharacterQueueEnd, dl
        rep stosd
        mov edi, offset g_nativeKeyboardHeld
        mov ecx, INIT_KEYBOARD_WORDS
        rep stosd
input_timed_key:
        mov byte ptr g_nativeKeyboardPressEdges[edx], al
        mov dword ptr g_nativeRepeatCounters[edx*4], eax
        mov byte ptr g_nativeKeyboardPressLatch[edx], al
        inc edx
        cmp edx, INIT_KEYBOARD_BYTES
        jl input_timed_key
        mov eax, [esp+INIT_DELAY]
        mov ecx, [esp+INIT_INTERVAL]
        mov edx, g_nativeLastFrameTime
        mov g_nativeRepeatDelay, eax
        mov eax, [esp+INIT_PERIOD]
        push TIME_PERIODIC
        push 0
        mov g_nativeRepeatInterval, ecx
        push offset Input_TimerCallbackNative
        mov g_nativeInputPeriod, eax
        push eax
        mov g_nativeRepeatEpoch, edx
        mov g_nativeInputTimerActive, 1
        push eax
        call dword ptr [timeSetEvent]
        pop edi
        mov g_nativeInputTimerId, eax
        cmp eax, 1
        sbb eax, eax
        add esp, INIT_AREA
        inc eax
        ret
    }
}

/* @original Input_ShutdownNativeEntry (IGN_WIN.EXE @ 0x00455EA0, inferred input.c)
 * @fidelity EXACT */
int Input_ShutdownNativeEntry(void) {
    Input_ShutdownNative();
    return 1;
}

/* @original Input_ReinitializeNative (IGN_WIN.EXE @ 0x00455EB0, inferred input.c)
 * @fidelity EXACT */
__declspec(naked)
int Input_ReinitializeNative(void) {
    /* Native load/CMP/PUSH order and EDX period preserve partial-fault state;
     * see windows_input_timed.md for the complete-unit C trials. */
    __asm {
        mov eax, dword ptr [g_nativeRepeatInterval]
        mov ecx, dword ptr [g_nativeRepeatDelay]
        cmp dword ptr [g_nativeInputTimerActive], 0
        push eax
        push ecx
        je ordinary_init
        mov edx, dword ptr [g_nativeInputPeriod]
        push edx
        call Input_InitTimedNative
        add esp, 12
        mov eax, 1
        ret
ordinary_init:
        call Input_InitNative
        add esp, 8
        mov eax, 1
        ret
    }
}

/* @original Input_ReadHeldNative (IGN_WIN.EXE @ 0x00456070, inferred input.c)
 * @fidelity EXACT */
int Input_ReadHeldNative(int scan_code) {
    return g_nativeKeyboardHeld.bytes[(unsigned char)scan_code];
}

/* @original Input_ConsumePressNative (IGN_WIN.EXE @ 0x00456080, inferred input.c)
 * @fidelity EXACT */
int Input_ConsumePressNative(int scan_code) {
    unsigned char index;

    index = (unsigned char)scan_code;
    if (g_nativeKeyboardPressEdges[index] != 0) {
        g_nativeKeyboardPressEdges[index] = 0;
        return 1;
    }
    return 0;
}

/* @original Input_ConsumeRepeatNative (IGN_WIN.EXE @ 0x004560A0, inferred input.c)
 * @fidelity EXACT */
int Input_ConsumeRepeatNative(int scan_code) {
    unsigned char index;

    index = (unsigned char)scan_code;
    if (g_nativeKeyboardPressEvents.bytes[index] != 0) {
        g_nativeKeyboardPressEvents.bytes[index] = 0;
        return 1;
    }
    return 0;
}

/* End native DirectInput lifecycle implementation. */

#include "input_race_hotkeys.h"
/* Authenticated immutable1.0 cell479A28 used by the original x87 calculation. */
const double g_inputHotkeyOne = 1.0;
/* @original Input_ProcessRaceHotkeys (IGN_WIN.EXE @ 0x00420EB0, original source unknown) */
void Input_ProcessRaceHotkeys(void)

{
  int saw_key;
  int held;
  uint32_t whole_words,frame_bytes;
  int32_t racer_index,racer_offset;
  uint32_t *clear_words;
  __int64 converted;
  saw_key = 0;
  held = Input_ReadHeldNative(0x19);
  if (held == 1) {
    saw_key = 1;
    if (g_variable563C18 != 0x19) {
      g_racePaused = g_racePaused ^ 1;
      if (((g_racePaused != 0) && (g_variable5DAFF8 == 1)) && (g_MultiplayerMode == 2)) {
        Audio_SilenceOutputThunk();
      }
      Timer_GetDeltaTime();
      g_pauseMenuSelection = 0;
      g_ConfirmationPromptType = 0;
      if (((g_racePaused == 0) && (g_ScreenSizeSetting != 0)) &&
         (frame_bytes = (uint32_t)g_gameWidth553000 * (uint32_t)g_gameHeight563C10, 0 < (int)frame_bytes)) {
        clear_words = (uint32_t *)(void *)g_gameSurfaceBuffer563DB0;
        for (whole_words = frame_bytes >> 2; whole_words != 0; whole_words = whole_words - 1) {
          *clear_words = 0;
          clear_words = clear_words + 1;
        }
        for (frame_bytes = frame_bytes & 3; frame_bytes != 0; frame_bytes = frame_bytes - 1) {
          *(uint8_t *)clear_words = 0;
          clear_words = (uint32_t *)((uintptr_t)clear_words + 1u);
        }
      }
    }
    g_variable563C18 = 0x19;
  }
  held = Input_ReadHeldNative(0x58);
  if ((held == 1) && (saw_key = 1, g_variable563C18 != 0x58)) {
    g_variable563C18 = 0x58;
    Screenshot_SaveTGA();
  }
  held = Input_ReadHeldNative(0x4e);
  if ((held == 1) && (saw_key = 1, g_variable563C18 != 0x4e)) {
    g_variable563C18 = 0x4e;
    g_gameResolutionMode = (int32_t)((uint32_t)g_gameResolutionMode + (uint32_t)(1));
    if (g_gameResolutionMode < 3) {
      Race_ConfigureScreenResolution();
      Race_SelectHudLayout();
      Race_RebuildHudAssets();
    }
    else {
      g_gameResolutionMode = 2;
    }
  }
  held = Input_ReadHeldNative(0x4a);
  if ((held == 1) && (saw_key = 1, g_variable563C18 != 0x4a)) {
    g_variable563C18 = 0x4a;
    g_gameResolutionMode = (int32_t)((uint32_t)g_gameResolutionMode + (uint32_t)(-1));
    if (g_gameResolutionMode < 0) {
      g_gameResolutionMode = 0;
    }
    else {
      Race_ConfigureScreenResolution();
      Race_SelectHudLayout();
      Race_RebuildHudAssets();
    }
  }
  held = Input_ReadHeldNative(0xd);
  if (((held == 1) && (saw_key = 1, g_variable563C18 != 0xd)) &&
     (g_RaceTimer == -1.0)) {
    g_variable563C18 = 0xd;
    g_ScreenSizeSetting = (int32_t)((uint32_t)g_ScreenSizeSetting + (uint32_t)(-1));
    if (g_ScreenSizeSetting < 0) {
      g_ScreenSizeSetting = 0;
    }
    else {
      Race_InitGraphicsScene();
      Race_SelectHudLayout();
      Race_RebuildHudAssets();
    }
    g_raceScreenSizeShadow563C6C = g_ScreenSizeSetting;
  }
  held = Input_ReadHeldNative(0xc);
  if (((held == 1) && (saw_key = 1, g_variable563C18 != 0xc)) &&
     (g_RaceTimer == -1.0)) {
    g_variable563C18 = 0xc;
    g_ScreenSizeSetting = (int32_t)((uint32_t)g_ScreenSizeSetting + (uint32_t)(1));
    if (g_ScreenSizeSetting < 4) {
      Race_InitGraphicsScene();
      Race_SelectHudLayout();
      Race_RebuildHudAssets();
    }
    else {
      g_ScreenSizeSetting = 3;
    }
    g_raceScreenSizeShadow563C6C = g_ScreenSizeSetting;
  }
  held = Input_ReadHeldNative(1);
  if (held == 1) {
    saw_key = 1;
    if (g_ConfirmationPromptType == 0) {
      if (g_variable5285C8 == 1) {
        g_variable527F70 = 2;
        g_raceTrialLimitFlag563C60 = 1;
      }
      else if (g_variable563C18 != 1) {
        g_racePaused = g_racePaused ^ 1;
        g_ConfirmationPromptType = 0;
        g_pauseMenuSelection = 0;
        if (((g_racePaused != 0) && (g_variable5DAFF8 == 1)) && (g_MultiplayerMode == 2)) {
          Audio_SilenceOutputThunk();
        }
        Timer_GetDeltaTime();
        if (((g_racePaused == 0) && (g_ScreenSizeSetting != 0)) &&
           (frame_bytes = (uint32_t)g_gameWidth553000 * (uint32_t)g_gameHeight563C10, 0 < (int)frame_bytes)) {
          clear_words = (uint32_t *)(void *)g_gameSurfaceBuffer563DB0;
          for (whole_words = frame_bytes >> 2; whole_words != 0; whole_words = whole_words - 1) {
            *clear_words = 0;
            clear_words = clear_words + 1;
          }
          for (frame_bytes = frame_bytes & 3; frame_bytes != 0; frame_bytes = frame_bytes - 1) {
            *(uint8_t *)clear_words = 0;
            clear_words = (uint32_t *)((uintptr_t)clear_words + 1u);
          }
        }
      }
    }
    else {
      g_ConfirmationPromptType = 0;
      g_variable5285C8 = 0;
    }
    g_variable563C18 = 1;
  }
  held = Input_ReadHeldNative(0x1c);
  if (((held == 1) ||
      (held = Input_ReadHeldNative(0x9c), held == 1)) &&
     (saw_key = 1, g_variable563C18 != 0x1c)) {
    g_variable563C18 = 0x1c;
    if (g_racePaused == 1) {
      if (g_pauseMenuSelection == 0) {
        g_racePaused = 0;
        if ((g_ScreenSizeSetting != 0) && (frame_bytes = (uint32_t)g_gameWidth553000 * (uint32_t)g_gameHeight563C10, 0 < (int)frame_bytes)) {
          clear_words = (uint32_t *)(void *)g_gameSurfaceBuffer563DB0;
          for (whole_words = frame_bytes >> 2; whole_words != 0; whole_words = whole_words - 1) {
            *clear_words = 0;
            clear_words = clear_words + 1;
          }
          for (frame_bytes = frame_bytes & 3; frame_bytes != 0; frame_bytes = frame_bytes - 1) {
            *(uint8_t *)clear_words = 0;
            clear_words = (uint32_t *)((uintptr_t)clear_words + 1u);
          }
        }
      }
      else if (g_pauseMenuSelection == 1) {
        if ((((g_gameMode527F6C != 0) || (0 < g_ChampionshipCredits)) || (g_TimeTrialActive != 0)) ||
           (g_IsAttractDemoMode != 0)) {
          g_ConfirmationPromptType = 2;
          g_variable5285C8 = 1;
        }
      }
      else if (g_pauseMenuSelection == 2) {
        g_ConfirmationPromptType = 1;
        g_variable5285C8 = 1;
      }
    }
    else if (g_PlayerCarChoice == 8) {
      g_variable527F70 = 0;
      g_raceTrialLimitFlag563C60 = 1;
    }
    else if (((g_PlayerCarChoice == 7) && (g_raceTrialLimitFlag563C60 == 0)) &&
            ((g_gameMode527F6C == 0 && (g_ConfirmationPromptType == 0)))) {
      if (g_raceResultsSelection563D68 == 1) {
        if ((g_ChampionshipCredits < 1) || (g_resetWord54F988 != 0)) {
          g_variable527F70 = 0;
          g_raceTrialLimitFlag563C60 = 1;
        }
        else if (g_TimeTrialActive == 0) {
          g_variable527F70 = 1;
          g_TimeTrialActive = 1;
          g_ChampionshipCredits = (int32_t)((uint32_t)g_ChampionshipCredits + (uint32_t)(-1));
        }
      }
      else {
        g_variable527F70 = 0;
        g_raceTrialLimitFlag563C60 = 1;
      }
    }
    else if (((g_PlayerCarChoice == 5) && (g_raceTrialLimitFlag563C60 == 0)) && (g_gameMode527F6C == 0)) {
      if (g_raceResultsSelection563D68 == 1) {
        g_variable527F70 = 1;
        g_raceTrialLimitFlag563C60 = 1;
      }
      else if (g_IsSplitScreen == 0) {
        g_PlayerCarChoice = 6;
      }
      else {
        g_PlayerCarChoice = 8;
      }
    }
    else if ((g_PlayerCarChoice == 3) && (g_gameMode527F6C == 0)) {
      if ((((volatile RaceStandingFields *)(void *)g_pGameRacerStates)->finish_order_group < 4) ||
         ((g_IsSplitScreen == 1 && (((volatile RaceStandingFields *)(void *)(g_pGameRacerStates + 0x484c))->finish_order_group < 4)))) {
        g_resetRacePosition54F9D0 = g_NumRacers + -1;
        g_CinematicCameraAngleState = (int32_t)((uint32_t)g_CinematicCameraAngleState + (uint32_t)(1));
        g_variable553070 = 0;
        g_PlayerCarChoice = 4;
        g_resetTurbo5DB038 = 0x13f;
        if (3 < g_CinematicCameraAngleState) {
          g_CinematicCameraAngleState = 0;
        }
        Race_RecalculateStandings();
        racer_offset = 0;
        racer_index = 0;
        if (0 < g_NumRacers) {
          do {
            if (((volatile RaceStandingFields *)(void *)(g_pGameRacerStates + (uint32_t)racer_offset))->has_quit_or_finished == 0) {
              ((volatile RaceStandingFields *)(void *)(g_pGameRacerStates + (uint32_t)racer_offset))->has_quit_or_finished = 1;
              ((volatile RaceStandingFields *)(void *)(g_pGameRacerStates + (uint32_t)racer_offset))->finish_order_group =
                   ((volatile RaceStandingFields *)(void *)(g_pGameRacerStates + (uint32_t)racer_offset))->current_standing_rank;
            }
            racer_offset = (int32_t)((uint32_t)racer_offset + 0x484cu);
            racer_index = (int32_t)((uint32_t)racer_index + 1u);
          } while (racer_index < g_NumRacers);
        }
      }
      else {
        g_PlayerCarChoice = 6;
      }
    }
    else if ((g_PlayerCarChoice == 1) && (g_gameMode527F6C == 0)) {
      g_variable553070 = 0;
      g_PlayerCarChoice = 2;
      g_variable553280 = 6;
      g_CinematicCameraAngleState = (int32_t)((uint32_t)g_CinematicCameraAngleState + (uint32_t)(1));
      if (3 < g_CinematicCameraAngleState) {
        g_CinematicCameraAngleState = 0;
      }
    }
  }
  held = Input_ReadHeldNative(0xf);
  if ((((held == 1) && (saw_key = 1, g_variable563C18 != 0xf)) &&
      (g_variable563C18 = 0xf, g_raceTrialLimitFlag563C60 == 0)) &&
     (g_CinematicCameraAngleState = g_CinematicCameraAngleState + 1, 3 < g_CinematicCameraAngleState)) {
    g_CinematicCameraAngleState = 0;
  }
  held = Input_ReadHeldNative(0x29);
  if ((held == 1) && (saw_key = 1, g_variable563C18 != 0x29)) {
    g_variable563C18 = 0x29;
    g_resetWord54F978 = g_resetWord54F978 ^ 1;
  }
  if ((g_racePaused == 1) && (g_ConfirmationPromptType == 0)) {
    held = Input_ReadHeldNative(200);
    if (held == 1) {
      saw_key = 1;
      if (g_variable563C18 != 200) {
        g_variable563C18 = 200;
        g_pauseMenuSelection = (int32_t)((uint32_t)g_pauseMenuSelection + (uint32_t)(-1));
        if (g_pauseMenuSelection < 0) {
          g_pauseMenuSelection = 3;
        }
        if (g_MultiplayerMode == 4) {
          if (g_pauseMenuSelection != 1) goto after_pause_navigation;
          g_pauseMenuSelection = 0;
        }
        if ((g_pauseMenuSelection == 1) &&
           ((((g_TimeTrialActive == 1 || (g_IsAttractDemoMode == 1)) || (g_ChampionshipCredits < 1)) ||
            (5 < g_PlayerCarChoice)))) {
          g_pauseMenuSelection = 0;
        }
      }
    }
    else {
      held = Input_ReadHeldNative(0xd0);
      if (held == 1) {
        saw_key = 1;
        if (g_variable563C18 != 0xd0) {
          g_variable563C18 = 0xd0;
          g_pauseMenuSelection = (int32_t)((uint32_t)g_pauseMenuSelection + (uint32_t)(1));
          if (3 < g_pauseMenuSelection) {
            g_pauseMenuSelection = 0;
          }
          if (g_MultiplayerMode == 4) {
            if (g_pauseMenuSelection != 1) goto after_pause_navigation;
            g_pauseMenuSelection = 2;
          }
          if ((g_pauseMenuSelection == 1) &&
             (((g_TimeTrialActive == 1 || (g_IsAttractDemoMode == 1)) ||
              ((g_ChampionshipCredits < 1 || (5 < g_PlayerCarChoice)))))) {
            g_pauseMenuSelection = 2;
          }
        }
      }
      else {
        held = Input_ReadHeldNative(0xcb);
        if (held == 1) {
          saw_key = 1;
          if (((g_variable563C18 != 0xcb) && (g_variable563C18 = 0xcb, g_pauseMenuSelection == 3)) &&
             (Audio_CheckCDMediaPresent(), g_cdAudioMediaPresent == 1)) {
            Audio_InitCDTracks();
            if (-1 < g_AudioCdTrackMode) {
              g_AudioCdTrackMode = (int32_t)((uint32_t)g_AudioCdTrackMode + (uint32_t)(-1));
            }
            if (g_AudioCdTrackMode == 0) {
              g_CurrentCdTrackNumber = *(volatile int32_t *)(uintptr_t)((uint32_t)(uintptr_t)g_raceCdTrackTable497EB8 + (uint32_t)g_CurrentTrackIndex * 4u);
              if (g_cdTrackCount < g_CurrentCdTrackNumber) {
                g_CurrentCdTrackNumber = g_cdTrackCount;
              }
            }
            else {
              if (g_AudioCdTrackMode != -1) goto choose_fixed_music;
              /* Original ST(0) computation; C float temporary would round early. */
              __asm {call Random_GetUnitFloat}
              __asm {fild g_cdTrackCount}
              __asm {fmulp st(1),st(0)}
              __asm {fadd g_inputHotkeyOne}
              converted = _ftol();
              g_CurrentCdTrackNumber = (int)converted;
            }
            goto play_music;
          }
        }
        else {
          held = Input_ReadHeldNative(0xcd);
          if ((((held == 1) && (saw_key = 1, g_variable563C18 != 0xcd)) &&
              (g_variable563C18 = 0xcd, g_pauseMenuSelection == 3)) && (Audio_CheckCDMediaPresent(), g_cdAudioMediaPresent == 1)) {
            Audio_InitCDTracks();
            if (g_AudioCdTrackMode < g_cdTrackCount) {
              g_AudioCdTrackMode = (int32_t)((uint32_t)g_AudioCdTrackMode + (uint32_t)(1));
            }
            if (g_AudioCdTrackMode == 0) {
              g_CurrentCdTrackNumber = *(volatile int32_t *)(uintptr_t)((uint32_t)(uintptr_t)g_raceCdTrackTable497EB8 + (uint32_t)g_CurrentTrackIndex * 4u);
              if (g_cdTrackCount < g_CurrentCdTrackNumber) {
                g_CurrentCdTrackNumber = g_cdTrackCount;
              }
            }
            else if (g_AudioCdTrackMode == -1) {
              /* Original ST(0) computation; C float temporary would round early. */
              __asm {call Random_GetUnitFloat}
              __asm {fild g_cdTrackCount}
              __asm {fmulp st(1),st(0)}
              __asm {fadd g_inputHotkeyOne}
              converted = _ftol();
              g_CurrentCdTrackNumber = (int)converted;
            }
            else {
choose_fixed_music:
              g_CurrentCdTrackNumber = g_AudioCdTrackMode;
            }
play_music:
            saw_key = 1;
            Audio_PlayCDTrack(g_CurrentCdTrackNumber);
          }
        }
      }
    }
  }
after_pause_navigation:
  if (((g_PlayerCarChoice == 7) && (g_ConfirmationPromptType == 0)) &&
     ((g_racePaused == 0 && ((g_raceTrialLimitFlag563C60 == 0 && (g_gameMode527F6C == 0)))))) {
    held = Input_ReadHeldNative(200);
    if ((held == 1) && (saw_key = 1, g_variable563C18 != 200)) {
      g_variable563C18 = 200;
      g_resetWord54F988 = (int32_t)((uint32_t)g_resetWord54F988 + (uint32_t)(-1));
      if ((int32_t)g_resetWord54F988 < 0) {
        g_resetWord54F988 = 1;
      }
    }
    held = Input_ReadHeldNative(0xd0);
    if ((held == 1) && (saw_key = 1, g_variable563C18 != 0xd0)) {
      g_variable563C18 = 0xd0;
      g_resetWord54F988 = (int32_t)((uint32_t)g_resetWord54F988 + (uint32_t)(1));
      if (1 < (int32_t)g_resetWord54F988) {
        g_resetWord54F988 = 0;
      }
    }
  }
  if (g_variable5285C8 != 1) goto finish_hotkeys;
  held = Input_ReadHeldNative(0x15);
  if ((((((held == 1) && (g_gameLanguageId == 0)) ||
        ((held = Input_ReadHeldNative(0x24), held == 1 && (g_gameLanguageId == 1))))
       || ((held = Input_ReadHeldNative(0x1f), held == 1 && (g_gameLanguageId == 2))
          )) || ((held = Input_ReadHeldNative(0x1f), held == 1 &&
                 (g_gameLanguageId == 3)))) ||
     (((held = Input_ReadHeldNative(0x24), held == 1 && (g_gameLanguageId == 4)) ||
      ((held = Input_ReadHeldNative(0x18), held == 1 && (g_gameLanguageId == 5))))))
  {
    if ((1 < g_raceActivePhase552F18) && (g_raceActivePhase552F18 < 4)) {
      g_raceExitFlag563D88 = 1;
    }
    if (g_ConfirmationPromptType == 0) {
      if (g_MultiplayerMode == 3) {
        g_gameNetworkEventCode = 0x65;
        g_gameHostRestartFlag = 1;
        saw_key = 1;
      }
      else {
        saw_key = 1;
        g_variable527F70 = 1;
        g_raceTrialLimitFlag563C60 = 1;
      }
    }
    else if (g_ConfirmationPromptType == 2) {
      g_variable527F70 = 1;
      if (g_MultiplayerMode == 3) {
        g_gameNetworkEventCode = 0x65;
      }
      if (g_gameMode527F6C == 0) {
        g_IsAttractDemoMode = 1;
        g_ChampionshipCredits = (int32_t)((uint32_t)g_ChampionshipCredits + (uint32_t)(-1));
      }
      else if (g_MultiplayerMode != 3) {
confirmation_set_exit:
        g_raceExitFlag563D88 = 1;
      }
    }
    else if (g_ConfirmationPromptType == 1) {
      g_variable527F70 = 0;
      if (g_MultiplayerMode == 3) {
        g_gameNetworkEventCode = 100;
      }
      else {
        if (g_MultiplayerMode != 4) goto confirmation_set_exit;
        g_gameNetworkEventCode = 0x66;
        g_gameQuittingPlayerIndex = 0;
      }
    }
  }
  held = Input_ReadHeldNative(0x31);
  if ((held == 1) && (g_variable563C18 != 0x31)) {
    if (g_ConfirmationPromptType == 0) {
      if (g_MultiplayerMode == 3) {
        g_gameNetworkEventCode = 100;
        g_gameHostQuitFlag = 1;
        saw_key = 1;
      }
      else {
        g_variable527F70 = 2;
        g_raceTrialLimitFlag563C60 = 1;
        saw_key = 1;
      }
    }
    else {
      g_ConfirmationPromptType = 0;
      g_variable5285C8 = 0;
    }
  }
finish_hotkeys:
  if (!saw_key) {
    g_variable563C18 = 0;
  }
  return;
}

/* Authenticated game descendants use their native ABIs. Both vehicle-input
 * parents and the complete control sink now have production source. */
extern void __cdecl sub_00421BC0(void);
extern void __cdecl sub_00441390(void);
extern void __cdecl sub_00442030(uint32_t first, uint32_t second,
    int32_t third, int32_t fourth);
extern uint8_t * volatile g_pGamePlayers;

/* Native dispatch frame and the sole observed player field. The12-byte
 * prefix is a view, not an allocation extent; original record stride is76. */
typedef struct InputTickPlayerPrefix {
    uint8_t opaque[8];
    int32_t device;
} InputTickPlayerPrefix;
typedef struct InputTickFrame {
    uint32_t saved_ebx;
    void *return_address;
} InputTickFrame;
enum {
    IT_DEVICE=offsetof(InputTickPlayerPrefix,device),IT_WORD=sizeof(uint32_t),
    IT_CONTROL_ARGUMENT_BYTES=4*sizeof(int32_t)
};
typedef char InputTickNativeLayout[(sizeof(InputTickPlayerPrefix)==12 && IT_DEVICE==8 &&
    sizeof(InputTickFrame)==8 && offsetof(InputTickFrame,saved_ebx)==0 &&
    offsetof(InputTickFrame,return_address)==4 && IT_WORD==4 && sizeof(void *)==4 &&
    (1+2*(1+8))*IT_WORD==76 && IT_CONTROL_ARGUMENT_BYTES==16) ? 1 : -1];

/* @original sub_00420E60 (IGN_WIN.EXE @ 0x00420E60, original source unknown)
 * @fidelity EXACT
 * Native EBX save, ordered globals/player read and call/return exception after
 * complete-owner C trials; see windows_input_tick_dispatch_schedule.md.
 * No padding, instruction arrays, new backing or address correspondences.
 */
__declspec(naked)
void sub_00420E60(void)
{
    __asm {
        push ebx
        mov eax, dword ptr [g_racePaused]
        test eax, eax
        jne input_tick_paused
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        mov eax, dword ptr [g_pGamePlayers]
        lea edx, [ecx+ecx*8]
        lea ecx, [ecx+edx*2]
        mov ebx, dword ptr [eax+ecx*IT_WORD+IT_DEVICE]
        test ebx, ebx
        jle input_tick_keyboard
        call sub_00441390
input_tick_keyboard:
        call sub_00421BC0
        pop ebx
        ret
input_tick_paused:
        push 0
        push 0
        push 0
        push 0
        call sub_00442030
        add esp, IT_CONTROL_ARGUMENT_BYTES
        pop ebx
        ret
    }
}

#include "input_vehicle_controls.h"
extern double Math_SignDouble(double value);
const volatile double g_inputVehicleHeadingBias = 1.5707963267949; /* VA00479A30 */
const volatile double g_inputVehicleEarlyTime = 0.25; /* VA00479A38 */
#define KEYBOARD_PLAYER() do { \
    offset = (uint32_t)g_ActiveVehicleIndex * 76u; \
    players_word = (uint32_t)g_pGamePlayers; \
    player = (volatile uint8_t *)(players_word + offset); \
} while (0)
#define KEYBOARD_RACER() do { \
    offset = (uint32_t)g_ActiveVehicleIndex * 0x484cu; \
    racer = (volatile uint8_t *)((uint32_t)g_pGameRacerStates + offset); \
} while (0)
#define KEYBOARD_WORD(p, n) (*(volatile int32_t *)((p) + (n)))
#define KEYBOARD_BYTE(p, n) (*(const volatile uint8_t *)((p) + (n)))
#define KEYBOARD_KEY(n) do { \
    KEYBOARD_PLAYER(); \
    key = Input_ReadHeldNative((int32_t)((players_word & 0xffffff00u) | KEYBOARD_BYTE(player, n))); \
} while (0)
#define KEYBOARD_HEADING() \
    scratch.pointers.racer = (uint32_t)racer; \
    node = KEYBOARD_WORD(racer, 0x364); \
    if (node < 0) { \
        absolute_node = 0u - (uint32_t)node; \
        scratch.pointers.heading = (uint32_t)*(void * const volatile *)&g_pTrackRoadSequence + absolute_node * 24u + 16u; \
    } else { \
        scratch.pointers.heading = (uint32_t)*(void * const volatile *)&g_pTrackRoadSequence + (uint32_t)node * 24u + 4u; \
    } \
    __asm { mov ecx, scratch.pointers.racer } \
    __asm { mov eax, scratch.pointers.heading } \
    __asm { fld qword ptr [eax] } \
    __asm { fsub qword ptr g_inputVehicleHeadingBias } \
    __asm { fstp qword ptr [ecx + 0x9a8] }

/* @original sub_00421BC0 (IGN_WIN.EXE @ 0x00421BC0, original source unknown)
 * @fidelity EXACT
 */
void sub_00421BC0(void)
{
    volatile uint8_t *player, *racer;
    uint32_t players_word, offset, absolute_node;
    int32_t key, node, first, second, binding, value;
    InputVehicleScratch scratch;

    first = 0;
    second = 0;
    KEYBOARD_PLAYER();
    if (KEYBOARD_WORD(player, 8) != 0) goto keyboard_gears;
    key = Input_ReadHeldNative((int32_t)(((uint32_t)player & 0xffffff00u) | KEYBOARD_BYTE(player, 0x1e)));
    if (key == 1) first = 100;
    KEYBOARD_KEY(0x1f);
    if (key == 1) second = 100;
    KEYBOARD_KEY(0x1c);
    if (key == 1) {
        KEYBOARD_PLAYER();
        KEYBOARD_WORD(player, 0x24) = KEYBOARD_BYTE(player, 0x1c);
        KEYBOARD_RACER();
        KEYBOARD_HEADING();
        KEYBOARD_RACER();
        KEYBOARD_WORD(racer, 0x9a4) = 50;
        KEYBOARD_RACER();
        KEYBOARD_WORD(racer, 0x344) = -100;
    }
    KEYBOARD_KEY(0x1d);
    if (key == 1) {
        KEYBOARD_PLAYER();
        KEYBOARD_WORD(player, 0x24) = KEYBOARD_BYTE(player, 0x1d);
        KEYBOARD_RACER();
        KEYBOARD_HEADING();
        KEYBOARD_RACER();
        KEYBOARD_WORD(racer, 0x9a4) = -50;
        KEYBOARD_RACER();
        KEYBOARD_WORD(racer, 0x344) = 100;
    }
    KEYBOARD_KEY(0x1c);
    if (key == 0) {
        KEYBOARD_KEY(0x1d);
        if (key == 0) {
            KEYBOARD_RACER();
            scratch.number = (double)KEYBOARD_WORD(racer, 0x9a4);
            value = (int32_t)(scratch.number - Math_SignDouble(scratch.number));
            KEYBOARD_WORD(racer, 0x9a4) = value;
            KEYBOARD_RACER();
            KEYBOARD_WORD(racer, 0x344) = 0;
        }
    }
    KEYBOARD_PLAYER();
    if (KEYBOARD_WORD(player, 0x18) == 1 && second == 0) first = 100;
    KEYBOARD_RACER();
    if (KEYBOARD_WORD(racer, 0x558) > 0) {
        value = KEYBOARD_WORD(racer, 0x344);
        KEYBOARD_WORD(racer, 0x344) = (int32_t)(0u - (uint32_t)value);
    }
    KEYBOARD_KEY(0x22);
    if (key == 1) {
        KEYBOARD_RACER();
        if (KEYBOARD_WORD(racer, 0x354) == 0 && KEYBOARD_WORD(racer, 0x35c) == 0 &&
            KEYBOARD_WORD(racer, 0x358) == 0) {
            KEYBOARD_WORD(racer, 0x52c) = 1;
            goto keyboard_action_ready;
        }
    }
    KEYBOARD_RACER();
    KEYBOARD_WORD(racer, 0x52c) = 0;
keyboard_action_ready:
    KEYBOARD_RACER();
    scratch.pointers.racer = (uint32_t)racer;
    __asm {
        mov ecx, scratch.pointers.racer
        fld qword ptr [ecx + 0x3a4]
        fcomp qword ptr g_inputVehicleEarlyTime
        fnstsw ax
        test ah, 1
        jz keyboard_action_checked
    }
    if (KEYBOARD_WORD(racer, 0x52c) == 1 && KEYBOARD_WORD(racer, 0x530) == 0 &&
        KEYBOARD_WORD(racer, 0x53c) == 0) KEYBOARD_WORD(racer, 0x52c) = 2;
keyboard_action_checked:
    KEYBOARD_RACER();
    if (KEYBOARD_WORD(racer, 0x5a4) == 0) {
        KEYBOARD_KEY(0x23);
        if (key == 1) {
            KEYBOARD_RACER();
            KEYBOARD_WORD(racer, 0x5a4) = 1;
            goto keyboard_controls_ready;
        }
    }
    KEYBOARD_RACER();
    if (KEYBOARD_WORD(racer, 0x5a4) == 1) {
        KEYBOARD_KEY(0x23);
        if (key == 0) {
            KEYBOARD_RACER();
            KEYBOARD_WORD(racer, 0x5a4) = 0;
        }
    }
keyboard_controls_ready:
    KEYBOARD_RACER();
    value = KEYBOARD_WORD(racer, 0x52c);
    binding = KEYBOARD_WORD(racer, 0x344);
    sub_00442030((uint32_t)first, (uint32_t)second, binding, value);
keyboard_gears:
    KEYBOARD_KEY(0x20);
    if (key == 1) {
        KEYBOARD_PLAYER();
        scratch.integer = KEYBOARD_WORD(player, 0x28);
        binding = KEYBOARD_BYTE(player, 0x20);
        if (scratch.integer != binding && KEYBOARD_WORD(player, 12) == 0) {
            KEYBOARD_WORD(player, 0x28) = binding;
            KEYBOARD_RACER();
            value = KEYBOARD_WORD(racer, 0x27c);
            if (value < 2) KEYBOARD_WORD(racer, 0x27c) = (int32_t)((uint32_t)value + 1u);
        }
    }
    KEYBOARD_KEY(0x21);
    if (key == 1) {
        KEYBOARD_PLAYER();
        scratch.integer = KEYBOARD_WORD(player, 0x28);
        binding = KEYBOARD_BYTE(player, 0x21);
        if (scratch.integer != binding && KEYBOARD_WORD(player, 12) == 0) {
            KEYBOARD_WORD(player, 0x28) = binding;
            KEYBOARD_RACER();
            value = KEYBOARD_WORD(racer, 0x27c);
            if (value > 0) KEYBOARD_WORD(racer, 0x27c) = (int32_t)((uint32_t)value - 1u);
        }
    }
    KEYBOARD_KEY(0x21);
    if (key == 0) {
        KEYBOARD_KEY(0x20);
        if (key == 0) {
            KEYBOARD_PLAYER();
            KEYBOARD_WORD(player, 0x28) = 0;
        }
    }
    KEYBOARD_PLAYER();
    if (KEYBOARD_WORD(player, 12) == 1) {
        KEYBOARD_RACER();
        if (KEYBOARD_WORD(racer, 0x27c) != 0) sub_00444E20(g_ActiveVehicleIndex);
    }
    KEYBOARD_RACER();
    value = KEYBOARD_WORD(racer, 0x52c);
    KEYBOARD_WORD(racer, 0x530) = value;
}
#undef KEYBOARD_HEADING
#undef KEYBOARD_KEY
#undef KEYBOARD_WORD
#undef KEYBOARD_BYTE
#undef KEYBOARD_RACER
#undef KEYBOARD_PLAYER

#include "input_joystick_controls.h"
extern volatile int32_t g_inputJoystickGearLatch;
extern volatile int32_t g_inputJoystickAxisX;
extern volatile int32_t g_inputJoystickAxisY;
extern volatile int32_t g_inputJoystickPreviousX;
extern volatile int32_t g_inputJoystickPreviousY;
const volatile double g_inputJoystickAxisScale = 0.01; /* VA0047A9C0 */
const volatile double g_inputJoystickAngleScale = 1.5707963267949; /* VA0047A9C8 */
const volatile double g_inputJoystickNegativeSpan = -100.0; /* VA0047A9D0 */
const volatile double g_inputJoystickPositiveSpan = 100.0; /* VA0047A9D8 */
const volatile double g_inputJoystickEarlyTime = 0.25; /* VA0047A9E0 */
const volatile double g_inputJoystickTrackBias = 1.0; /* VA0047A9E8 */
#define JOY_WORD(p,n) (*(volatile int32_t *)((p)+(n)))
#define JOY_PLAYER() do { \
    player = (volatile uint8_t *)((uint32_t)g_pGamePlayers + (uint32_t)g_ActiveVehicleIndex * 76u); \
} while (0)
#define JOY_RACER() do { \
    scratch.pointers.racer = (uint32_t)g_pGameRacerStates + (uint32_t)g_ActiveVehicleIndex * 0x484cu; \
} while (0)
#define JOY_RACER_PTR ((volatile uint8_t *)scratch.pointers.racer)
#define JOY_AXIS(n) (*(const volatile int16_t *)((uint32_t)g_joystickDevices + joy_offset + 16u + (n)*2u))
#define JOY_BUTTON(n) (*(const volatile uint8_t *)((uint32_t)g_joystickDevices + joy_offset + 32u + (n)))
/* Keep the native repeated reads and threshold inclusivity at -25/+25. */
#define JOY_EDGE(AXIS,CURRENT,PREVIOUS,LABEL) do { \
    if ((AXIS) >= 25 && (PREVIOUS) == 0) (CURRENT) = -1; \
    if ((AXIS) > -25) goto LABEL##_upper; \
    if ((PREVIOUS) == 0) (CURRENT) = 1; \
    if ((AXIS) < -25) goto LABEL##_done; \
LABEL##_upper: \
    if ((AXIS) > 25) goto LABEL##_done; \
    if ((PREVIOUS) != 0) (CURRENT) = 0; \
LABEL##_done: ; \
} while (0)
/* Native low-word integer scratch and live X conversion, with nine outgoing slots. */
#define JOY_GEAR_SOUND() \
    scratch.pointers.heading = scratch.pointers.racer; \
    __asm { mov ecx, scratch.pointers.racer } \
    __asm { fld qword ptr [ecx + 0x50] } \
    __asm { call _ftol } \
    __asm { mov scratch.integer, eax } \
    __asm { mov ecx, scratch.pointers.heading } \
    __asm { fld qword ptr [ecx + 0x48] } \
    __asm { fild scratch.integer } \
    __asm { fstp scratch.coordinates.z } \
    __asm { call _ftol } \
    __asm { mov scratch.integer, eax } \
    __asm { fild scratch.integer } \
    __asm { fstp scratch.coordinates.x } \
    (void)Race_PlaySpatialSound(0, 4, 2, 0, 0xd000, 22000, 0, scratch.coordinates.x, scratch.coordinates.z)

/* @original sub_00441390 (IGN_WIN.EXE @ 0x00441390, original source unknown)
 * @fidelity EXACT
 */
void sub_00441390(void)
{
    volatile uint8_t *player;
    uint32_t joy_offset, frame_bytes, whole_words;
    uint32_t *clear_words;
    int32_t first, second, steering, device, value;
    InputJoystickScratch scratch;

    first = 0;
    second = 0;
    joy_offset = 0;
    Joystick_PollDevices();
    if (g_racePaused != 0 || g_PlayerCarChoice != 0) goto joystick_pause;
    player = (volatile uint8_t *)g_pGamePlayers;
    scratch.words[1] = (uint32_t)JOY_WORD(player, 8);
    if (scratch.words[1] == 1 || scratch.words[1] == 3) {
        player = (volatile uint8_t *)g_pGamePlayers;
        value = JOY_WORD(player, 0x54);
        if ((value == 1 || value == 3) && g_ActiveVehicleIndex == 1) joy_offset = 68;
    }
    scratch.integer = JOY_AXIS(0);
    if (scratch.integer >= 0) {
        __asm { fild scratch.integer }
        __asm { fmul g_inputJoystickAxisScale }
        __asm { fmul g_inputJoystickAngleScale }
        __asm { fcos }
        __asm { fmul g_inputJoystickNegativeSpan }
        __asm { fadd g_inputJoystickPositiveSpan }
    } else {
        __asm { fild scratch.integer }
        __asm { fmul g_inputJoystickAxisScale }
        __asm { fmul g_inputJoystickAngleScale }
        __asm { fcos }
        __asm { fmul g_inputJoystickPositiveSpan }
        __asm { fsub g_inputJoystickPositiveSpan }
    }
    steering = (int32_t)_ftol();
    JOY_PLAYER();
    device = JOY_WORD(player, 8);
    if (device == 1) {
        value = JOY_AXIS(1);
        if (value <= 0) first = -value;
    } else if (device == 2) first = -(int32_t)JOY_AXIS(1);
    else if (device == 3) first = (int32_t)(int8_t)JOY_BUTTON(0) * 100;
    if (first < 0) first = 0;
    if (device == 1) {
        value = JOY_AXIS(1);
        if (value > 0) second = value;
    } else if (device == 2) second = JOY_AXIS(1);
    else if (device == 3) second = (int32_t)(int8_t)JOY_BUTTON(1) * 100;
    if (second < 0) second = 0;
    if (g_IsSplitScreen == 0 && g_ActiveVehicleIndex == 0) goto joystick_actions;
    if (g_IsSplitScreen != 1 || (g_ActiveVehicleIndex != 0 && g_ActiveVehicleIndex != 1)) goto joystick_previous;
    if ((int32_t)scratch.words[1] > 0) {
        player = (volatile uint8_t *)g_pGamePlayers;
        if (JOY_WORD(player, 0x54) == 0) goto joystick_actions;
    }
    if (scratch.words[1] == 0) {
        player = (volatile uint8_t *)g_pGamePlayers;
        if (JOY_WORD(player, 0x54) > 0) goto joystick_actions;
    }
    if (scratch.words[1] != 3) goto joystick_previous;
    player = (volatile uint8_t *)g_pGamePlayers;
    if (JOY_WORD(player, 0x54) != 3) goto joystick_previous;
joystick_actions:
    if (device <= 0) goto joystick_previous;
    if (device == 3) goto joystick_axis_actions;
    if (JOY_BUTTON(0) != 1) goto joystick_button_clear_action;
    JOY_RACER();
    if (JOY_WORD(JOY_RACER_PTR, 0x354) == 0 && JOY_WORD(JOY_RACER_PTR, 0x35c) == 0 && JOY_WORD(JOY_RACER_PTR, 0x358) == 0) {
        JOY_WORD(JOY_RACER_PTR, 0x52c) = 1;
        goto joystick_button_action_ready;
    }
joystick_button_clear_action:
    JOY_RACER();
    JOY_WORD(JOY_RACER_PTR, 0x52c) = 0;
joystick_button_action_ready:
    JOY_RACER();
    __asm {
        mov ecx, scratch.pointers.racer
        fld qword ptr [ecx + 0x3a4]
        fcomp g_inputJoystickEarlyTime
        fnstsw ax
        test ah, 1
        jz joystick_button_early_done
    }
    if (JOY_WORD(JOY_RACER_PTR, 0x52c) == 1 && JOY_WORD(JOY_RACER_PTR, 0x530) == 0 && JOY_WORD(JOY_RACER_PTR, 0x53c) == 0) JOY_WORD(JOY_RACER_PTR, 0x52c) = 2;
joystick_button_early_done:
    value = JOY_BUTTON(1);
    if (value == 1) {
        JOY_RACER();
        if (JOY_WORD(JOY_RACER_PTR, 0x5a4) == 0) {
            JOY_WORD(JOY_RACER_PTR, 0x5a4) = 1;
            goto joystick_previous;
        }
    }
    if (value == 0) {
        JOY_RACER();
        if (JOY_WORD(JOY_RACER_PTR, 0x5a4) == 1) JOY_WORD(JOY_RACER_PTR, 0x5a4) = 0;
    }
    goto joystick_previous;
joystick_axis_actions:
    if (JOY_AXIS(1) >= -50) goto joystick_axis_clear_action;
    JOY_RACER();
    if (JOY_WORD(JOY_RACER_PTR, 0x354) == 0 && JOY_WORD(JOY_RACER_PTR, 0x35c) == 0 && JOY_WORD(JOY_RACER_PTR, 0x358) == 0) {
        JOY_WORD(JOY_RACER_PTR, 0x52c) = 1;
        goto joystick_axis_action_ready;
    }
joystick_axis_clear_action:
    JOY_RACER();
    JOY_WORD(JOY_RACER_PTR, 0x52c) = 0;
joystick_axis_action_ready:
    JOY_RACER();
    __asm {
        mov ecx, scratch.pointers.racer
        fld qword ptr [ecx + 0x3a4]
        fcomp g_inputJoystickEarlyTime
        fnstsw ax
        test ah, 1
        jz joystick_axis_early_done
    }
    if (JOY_WORD(JOY_RACER_PTR, 0x52c) == 1 && JOY_WORD(JOY_RACER_PTR, 0x530) == 0 && JOY_WORD(JOY_RACER_PTR, 0x53c) == 0) JOY_WORD(JOY_RACER_PTR, 0x52c) = 2;
joystick_axis_early_done:
    value = JOY_AXIS(1);
    if (value > 50) {
        JOY_RACER();
        if (JOY_WORD(JOY_RACER_PTR, 0x5a4) == 0) {
            JOY_WORD(JOY_RACER_PTR, 0x5a4) = 1;
            goto joystick_previous;
        }
    }
    if (value < 50) {
        JOY_RACER();
        if (JOY_WORD(JOY_RACER_PTR, 0x5a4) == 1) JOY_WORD(JOY_RACER_PTR, 0x5a4) = 0;
    }
joystick_previous:
    JOY_RACER();
    value = JOY_WORD(JOY_RACER_PTR, 0x52c);
    JOY_WORD(JOY_RACER_PTR, 0x530) = value;
    JOY_PLAYER();
    if (JOY_WORD(player, 12) != 0 || JOY_WORD(player, 8) != 2) goto joystick_automatic;
    if (g_joystickDevices[0].buttons.bytes[1] == 1 && g_inputJoystickGearLatch != 2) {
        JOY_RACER();
        value = JOY_WORD(JOY_RACER_PTR, 0x27c);
        if (value > 0) {
            g_inputJoystickGearLatch = 2;
            JOY_WORD(JOY_RACER_PTR, 0x27c) = (int32_t)((uint32_t)value - 1u);
            if (g_ActiveVehicleIndex == 0 || (g_IsSplitScreen == 1 && g_ActiveVehicleIndex == 1)) {
                JOY_RACER();
                JOY_GEAR_SOUND();
            }
        }
    }
    if (g_joystickDevices[0].buttons.bytes[0] == 1 && g_inputJoystickGearLatch != 1) {
        JOY_RACER();
        value = JOY_WORD(JOY_RACER_PTR, 0x27c);
        if (value < 2) {
            g_inputJoystickGearLatch = 1;
            JOY_WORD(JOY_RACER_PTR, 0x27c) = (int32_t)((uint32_t)value + 1u);
            if (g_ActiveVehicleIndex == 0 || (g_IsSplitScreen == 1 && g_ActiveVehicleIndex == 1)) {
                JOY_RACER();
                JOY_GEAR_SOUND();
            }
        }
    }
    if (g_joystickDevices[0].buttons.bytes[0] != 1 && g_joystickDevices[0].buttons.bytes[1] != 1) g_inputJoystickGearLatch = 0;
joystick_automatic:
    JOY_PLAYER();
    if (JOY_WORD(player, 12) == 1) {
        JOY_RACER();
        if (JOY_WORD(JOY_RACER_PTR, 0x27c) != 0) sub_00444E20(g_ActiveVehicleIndex);
    }
    JOY_PLAYER();
    if (JOY_WORD(player, 0x18) == 1 && second == 0) first = 100;
    JOY_RACER();
    if (JOY_WORD(JOY_RACER_PTR, 0x558) > 0) steering = (int32_t)(0u - (uint32_t)steering);
    if (g_raceTrackStyle563CE8 == 3) steering = (int32_t)(0u - (uint32_t)steering);
    value = JOY_WORD(JOY_RACER_PTR, 0x52c);
    sub_00442030((uint32_t)first, (uint32_t)second, steering, value);
    goto joystick_results;
joystick_pause:
    if (g_racePaused != 1) goto joystick_results;
    JOY_EDGE(g_joystickDevices[0].axes[0],g_inputJoystickAxisX,g_inputJoystickPreviousX,pause_x);
    JOY_EDGE(g_joystickDevices[0].axes[1],g_inputJoystickAxisY,g_inputJoystickPreviousY,pause_y);
    if (g_inputJoystickAxisY == 1 && g_inputJoystickPreviousY == 0) {
        value = (int32_t)((uint32_t)g_pauseMenuSelection - 1u);
        g_pauseMenuSelection = value;
        if (value < 0) g_pauseMenuSelection = 3;
        if (g_MultiplayerMode == 4 && g_pauseMenuSelection == 1) g_pauseMenuSelection = 0;
    } else if (g_inputJoystickAxisY == -1 && g_inputJoystickPreviousY == 0) {
        value = (int32_t)((uint32_t)g_pauseMenuSelection + 1u);
        g_pauseMenuSelection = value;
        if (value > 3) g_pauseMenuSelection = 0;
        if (g_MultiplayerMode == 4 && g_pauseMenuSelection == 1) g_pauseMenuSelection = 2;
    } else if (g_inputJoystickAxisX == 1 && g_inputJoystickPreviousX == 0) {
        Audio_CheckCDMediaPresent();
        if (g_cdAudioMediaPresent != 1) goto joystick_pause_ready;
        Audio_InitCDTracks();
        value = g_AudioCdTrackMode;
        if (value > -1) g_AudioCdTrackMode = (int32_t)((uint32_t)value - 1u);
        goto joystick_choose_track;
    } else if (g_inputJoystickAxisX == -1 && g_inputJoystickPreviousX == 0) {
        Audio_CheckCDMediaPresent();
        if (g_cdAudioMediaPresent != 1) goto joystick_pause_ready;
        Audio_InitCDTracks();
        value = g_cdTrackCount;
        device = g_AudioCdTrackMode;
        if (device < value) g_AudioCdTrackMode = (int32_t)((uint32_t)device + 1u);
joystick_choose_track:
        if (g_AudioCdTrackMode == 0) {
            device = g_CurrentTrackIndex;
            value = g_cdTrackCount;
            steering = *(const volatile int32_t *)((uint32_t)g_raceCdTrackTable497EB8 + (uint32_t)device * 4u);
            g_CurrentCdTrackNumber = steering;
            if (steering > value) g_CurrentCdTrackNumber = value;
        } else if (g_AudioCdTrackMode == -1) {
            __asm { call Random_GetUnitFloat }
            __asm { fild g_cdTrackCount }
            __asm { fmulp st(1),st(0) }
            __asm { fadd g_inputJoystickTrackBias }
            g_CurrentCdTrackNumber = (int32_t)_ftol();
        } else g_CurrentCdTrackNumber = g_AudioCdTrackMode;
        Audio_PlayCDTrack(g_CurrentCdTrackNumber);
    }
joystick_pause_ready:
    device = g_inputJoystickAxisX;
    value = g_inputJoystickAxisY;
    steering = g_joystickDevices[0].buttons.bytes[0];
    g_inputJoystickPreviousX = device;
    g_inputJoystickPreviousY = value;
    if (steering != 1) goto joystick_results;
    if (g_pauseMenuSelection == 0) {
        g_racePaused = 0;
        if (g_ScreenSizeSetting != 0) {
            frame_bytes = (uint32_t)g_gameWidth553000 * (uint32_t)g_gameHeight563C10;
            if ((int32_t)frame_bytes > 0) {
                clear_words = (uint32_t *)(void *)g_gameSurfaceBuffer563DB0;
                for (whole_words = frame_bytes >> 2; whole_words != 0; whole_words--) *clear_words++ = 0;
                for (frame_bytes &= 3u; frame_bytes != 0; frame_bytes--) {
                    *(uint8_t *)clear_words = 0;
                    clear_words = (uint32_t *)((uint32_t)clear_words + 1u);
                }
            }
        }
    } else if (g_pauseMenuSelection == 1) {
        if (g_gameMode527F6C != 0 || g_ChampionshipCredits > 0 || g_TimeTrialActive != 0 || g_IsAttractDemoMode != 0) {
            g_ConfirmationPromptType = 2;
            g_variable5285C8 = 1;
        }
    } else if (g_pauseMenuSelection == 2) {
        g_ConfirmationPromptType = 1;
        g_variable5285C8 = 1;
    }
joystick_results:
    if (g_PlayerCarChoice != 7) return;
    if (g_racePaused == 0) {
        if (g_raceTrialLimitFlag563C60 != 0) return;
        if (g_gameMode527F6C == 0) {
            JOY_EDGE(g_joystickDevices[0].axes[1],g_inputJoystickAxisY,g_inputJoystickPreviousY,results_y);
            if (g_inputJoystickAxisY == 1 && g_inputJoystickPreviousY == 0 && g_variable563C18 != 200) {
                g_variable563C18 = 200;
                value = (int32_t)(g_resetWord54F988 - 1u);
                g_resetWord54F988 = (uint32_t)value;
                if (value < 0) g_resetWord54F988 = 1;
            }
            if (g_inputJoystickAxisY == -1 && g_inputJoystickPreviousY == 0 && g_variable563C18 != 208) {
                g_variable563C18 = 208;
                value = (int32_t)(g_resetWord54F988 + 1u);
                g_resetWord54F988 = (uint32_t)value;
                if (value > 1) g_resetWord54F988 = 0;
            }
            device = g_inputJoystickAxisX;
            value = g_inputJoystickAxisY;
            g_inputJoystickPreviousX = device;
            g_inputJoystickPreviousY = value;
        }
    }
    if (g_raceTrialLimitFlag563C60 != 0 || g_gameMode527F6C != 0 || g_joystickDevices[0].buttons.bytes[0] != 1 || g_raceResultsSelection563D68 != 1) return;
    if (g_ChampionshipCredits > 0 && g_resetWord54F988 == 0) {
        if (g_TimeTrialActive == 0) {
            g_variable527F70 = 1;
            g_TimeTrialActive = 1;
            g_ChampionshipCredits = (int32_t)((uint32_t)g_ChampionshipCredits - 1u);
            return;
        }
    } else if (g_TimeTrialActive == 0) {
        g_variable527F70 = 0;
        g_raceTrialLimitFlag563C60 = 1;
    }
}
#undef JOY_GEAR_SOUND
#undef JOY_EDGE
#undef JOY_BUTTON
#undef JOY_AXIS
#undef JOY_RACER
#undef JOY_RACER_PTR
#undef JOY_PLAYER
#undef JOY_WORD

/* Original seven-byte version text and its trailing zero cell. */
#pragma data_seg(".data$KC")
char g_inputVersion[8] = "1.00.0";
#pragma data_seg()

/* Original US keyboard translation, including literal 0xff entries. */
#pragma data_seg(".data$KE")
unsigned char g_nativeCharacterMap[84] = {
    255,255,49,50,51,52,53,54,55,56,57,48,45,61,255,255,
    81,87,69,82,84,89,85,73,79,80,123,125,255,255,65,83,
    68,70,71,72,74,75,76,59,39,255,255,92,90,88,67,86,
    66,78,77,44,46,47,255,42,255,32,255,255,255,255,255,255,
    255,255,255,255,255,255,255,55,56,57,45,52,53,54,43,49,
    50,51,48,46
};
#pragma data_seg()
