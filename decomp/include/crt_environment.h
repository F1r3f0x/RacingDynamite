#ifndef IGNITION_CRT_ENVIRONMENT_H
#define IGNITION_CRT_ENVIRONMENT_H
#include <stdlib.h>
#include <stddef.h>
extern char **g_crtEnvironment;
extern wchar_t **g_crtWideEnvironment;
int __cdecl _setenvp(void);
typedef char Crt_EnvironmentPointerSize[(sizeof(char *) == 4) ? 1 : -1];
typedef char Crt_EnvironmentWideSize[(sizeof(wchar_t) == 2) ? 1 : -1];
#endif
