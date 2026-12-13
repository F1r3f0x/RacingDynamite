#ifndef IGNITION_CRT_ENVIRONMENT_BLOCK_H
#define IGNITION_CRT_ENVIRONMENT_BLOCK_H
#include <stdlib.h>
char *__cdecl __crtGetEnvironmentStringsA(void);
wchar_t *__cdecl __crtGetEnvironmentStringsW(void);
extern int g_crtEnvironmentBackendA, g_crtEnvironmentBackendW;
typedef char Crt_EnvironmentBlockWideSize[(sizeof(wchar_t) == 2) ? 1 : -1];
#endif
