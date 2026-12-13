#ifndef IGNITION_INPUT_DIRECTINPUT_H
#define IGNITION_INPUT_DIRECTINPUT_H

/* Consumed DirectInput 3 ABI, recovered from IGN_WIN.EXE.
 * Uncalled vtable slots remain opaque; this is not a replacement SDK.
 * Evidence: docs/ghidra/windows_input_vc42_abi.md. */
#include <windows.h>
#include <stddef.h>

#pragma pack(push, 4)
typedef struct DIOBJECTDATAFORMAT {
    const GUID *pguid;
    DWORD dwOfs;
    DWORD dwType;
    DWORD dwFlags;
} DIOBJECTDATAFORMAT, *LPDIOBJECTDATAFORMAT;

typedef struct DIDATAFORMAT {
    DWORD dwSize;
    DWORD dwObjSize;
    DWORD dwFlags;
    DWORD dwDataSize;
    DWORD dwNumObjs;
    LPDIOBJECTDATAFORMAT rgodf;
} DIDATAFORMAT;

typedef struct DIPROPHEADER {
    DWORD dwSize;
    DWORD dwHeaderSize;
    DWORD dwObj;
    DWORD dwHow;
} DIPROPHEADER;

typedef struct DIPROPDWORD {
    DIPROPHEADER diph;
    DWORD dwData;
} DIPROPDWORD;

typedef struct DIDEVICEOBJECTDATA {
    DWORD dwOfs;
    DWORD dwData;
    DWORD dwTimeStamp;
    DWORD dwSequence;
} DIDEVICEOBJECTDATA;

typedef struct IDirectInputA IDirectInputA, *LPDIRECTINPUTA;
typedef struct IDirectInputDeviceA IDirectInputDeviceA, *LPDIRECTINPUTDEVICEA;

typedef struct IDirectInputAVtbl {
    void *slot00;
    void *slot04;
    ULONG (WINAPI *Release)(LPDIRECTINPUTA self);
    HRESULT (WINAPI *CreateDevice)(LPDIRECTINPUTA self, const GUID *guid,
        LPDIRECTINPUTDEVICEA *output, void *outer);
} IDirectInputAVtbl;

struct IDirectInputA {
    IDirectInputAVtbl *lpVtbl;
};

typedef struct IDirectInputDeviceAVtbl {
    void *slot00;
    void *slot04;
    ULONG (WINAPI *Release)(LPDIRECTINPUTDEVICEA self);
    void *slot0c;
    void *slot10;
    void *slot14;
    HRESULT (WINAPI *SetProperty)(LPDIRECTINPUTDEVICEA self, const GUID *property,
        const DIPROPHEADER *header);
    HRESULT (WINAPI *Acquire)(LPDIRECTINPUTDEVICEA self);
    HRESULT (WINAPI *Unacquire)(LPDIRECTINPUTDEVICEA self);
    void *slot24;
    HRESULT (WINAPI *GetDeviceData)(LPDIRECTINPUTDEVICEA self, DWORD record_size,
        DIDEVICEOBJECTDATA *records, LPDWORD count, DWORD flags);
    HRESULT (WINAPI *SetDataFormat)(LPDIRECTINPUTDEVICEA self, const DIDATAFORMAT *format);
    void *slot30;
    HRESULT (WINAPI *SetCooperativeLevel)(LPDIRECTINPUTDEVICEA self, HWND window, DWORD flags);
} IDirectInputDeviceAVtbl;

struct IDirectInputDeviceA {
    IDirectInputDeviceAVtbl *lpVtbl;
};
#pragma pack(pop)

/* The original pushes numeric property identifier 1, not a GUID address. */
#define DIPROP_BUFFERSIZE ((const GUID *)1)
HRESULT WINAPI DirectInputCreateA(HINSTANCE instance, DWORD version,
    LPDIRECTINPUTA *output, void *outer);

typedef char InputAbi_Pointer32[(sizeof(void *) == 4) ? 1 : -1];
typedef char InputAbi_Format24[(sizeof(DIDATAFORMAT) == 24) ? 1 : -1];
typedef char InputAbi_Object16[(sizeof(DIOBJECTDATAFORMAT) == 16) ? 1 : -1];
typedef char InputAbi_Header16[(sizeof(DIPROPHEADER) == 16) ? 1 : -1];
typedef char InputAbi_Property20[(sizeof(DIPROPDWORD) == 20) ? 1 : -1];
typedef char InputAbi_Record16[(sizeof(DIDEVICEOBJECTDATA) == 16) ? 1 : -1];
typedef char InputAbi_Objects20[(offsetof(DIDATAFORMAT, rgodf) == 20) ? 1 : -1];
typedef char InputAbi_Data16[(offsetof(DIPROPDWORD, dwData) == 16) ? 1 : -1];
typedef char InputAbi_Create0c[(offsetof(IDirectInputAVtbl, CreateDevice) == 0x0c) ? 1 : -1];
typedef char InputAbi_Release08[(offsetof(IDirectInputDeviceAVtbl, Release) == 0x08) ? 1 : -1];
typedef char InputAbi_Property18[(offsetof(IDirectInputDeviceAVtbl, SetProperty) == 0x18) ? 1 : -1];
typedef char InputAbi_Acquire1c[(offsetof(IDirectInputDeviceAVtbl, Acquire) == 0x1c) ? 1 : -1];
typedef char InputAbi_Unacquire20[(offsetof(IDirectInputDeviceAVtbl, Unacquire) == 0x20) ? 1 : -1];
typedef char InputAbi_Data28[(offsetof(IDirectInputDeviceAVtbl, GetDeviceData) == 0x28) ? 1 : -1];
typedef char InputAbi_Format2c[(offsetof(IDirectInputDeviceAVtbl, SetDataFormat) == 0x2c) ? 1 : -1];
typedef char InputAbi_Cooperative34[(offsetof(IDirectInputDeviceAVtbl, SetCooperativeLevel) == 0x34) ? 1 : -1];

#endif
