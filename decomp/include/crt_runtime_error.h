#ifndef IGNITION_CRT_RUNTIME_ERROR_H
#define IGNITION_CRT_RUNTIME_ERROR_H
#include <stdint.h>
#include <stddef.h>
#include <windows.h>

typedef void (__cdecl *CrtRuntimeExit)(int);
typedef void (__cdecl *CrtRuntimeBanner)(void);
typedef int (WINAPI *CrtRuntimeMessageBox)(HWND, LPCSTR, LPCSTR, UINT);
typedef HWND (WINAPI *CrtRuntimeActiveWindow)(void);
typedef HWND (WINAPI *CrtRuntimeActivePopup)(HWND);
typedef struct CrtRuntimeMessage {
    uint32_t code;
    const char *text;
} CrtRuntimeMessage;
typedef struct CrtRuntimeMessageFields {
    CrtRuntimeMessage entries[18];
    CrtRuntimeBanner banner;
    const char *alias_text;
} CrtRuntimeMessageFields;
typedef union CrtRuntimeMessageStorage {
    CrtRuntimeMessageFields fields;
    CrtRuntimeMessage probes[19];
} CrtRuntimeMessageStorage;
extern CrtRuntimeExit g_crtRuntimeExit;
extern int g_crtRuntimeErrorMode;
extern CrtRuntimeMessageStorage g_crtRuntimeMessages;
extern CrtRuntimeMessageBox g_crtRuntimeMessageBox;
extern CrtRuntimeActiveWindow g_crtRuntimeActiveWindow;
extern CrtRuntimeActivePopup g_crtRuntimeActivePopup;
void __cdecl _amsg_exit(int code);
void __cdecl _FF_MSGBANNER(void);
void __cdecl _NMSG_WRITE(int code);
int __cdecl __crtMessageBoxA(const char *text, const char *caption, unsigned int type);
typedef char Crt_RuntimeMessageSize[(sizeof(CrtRuntimeMessage) == 8) ? 1 : -1];
typedef char Crt_RuntimeMessageText[(offsetof(CrtRuntimeMessage, text) == 4) ? 1 : -1];
typedef char Crt_RuntimeBannerOffset[(offsetof(CrtRuntimeMessageFields, banner) == 144) ? 1 : -1];
typedef char Crt_RuntimeAliasOffset[(offsetof(CrtRuntimeMessageFields, alias_text) == 148) ? 1 : -1];
typedef char Crt_RuntimeProbeSize[(sizeof(CrtRuntimeMessageStorage) == 152) ? 1 : -1];
#endif
