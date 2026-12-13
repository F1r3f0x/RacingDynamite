#ifndef IGNITION_CRT_EXIT_H
#define IGNITION_CRT_EXIT_H
#include <stdint.h>
typedef void (__cdecl *CrtExitCallback)(void);
extern int g_crtExitProcessing;
extern int g_crtExitCompleted;
extern CrtExitCallback *g_crtOnExitBegin;
extern CrtExitCallback *g_crtOnExitEnd;
extern CrtExitCallback g_crtPreTerminationBegin[1];
extern CrtExitCallback g_crtPreTerminationEnd[1];
extern CrtExitCallback g_crtTerminationBegin[1];
extern CrtExitCallback g_crtTerminationEnd[1];
#ifdef __cplusplus
extern "C" {
#endif
void __cdecl exit(int status);
void __cdecl _exit(int status);
void __cdecl _cexit(void);
void __cdecl _c_exit(void);
#ifdef __cplusplus
}
#endif
void __cdecl Crt_DoExit(int status, int quick, int return_mode);
typedef char Crt_ExitCallbackSize[(sizeof(CrtExitCallback) == 4) ? 1 : -1];
typedef char Crt_ExitRangePointerSize[(sizeof(CrtExitCallback *) == 4) ? 1 : -1];
#endif
