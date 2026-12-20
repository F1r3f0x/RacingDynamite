#ifndef IGNITION_CRT_FLOAT_FORMAT_H
#define IGNITION_CRT_FLOAT_FORMAT_H

#include <stdint.h>

void __cdecl Crt_InsertDecimalSeparator(char *buffer);
void __cdecl Crt_TrimTrailingFractionZeros(char *buffer);
char *__cdecl Crt_DispatchFloatFormat(double *value, char *buffer, int format,
    int precision, int uppercase);
char *__cdecl _cftoe_g(double *value, char *buffer, int precision, int uppercase);
char *__cdecl _cftof_g(double *value, char *buffer, int precision);
extern uint8_t volatile g_crtFloatGeneralMode;

typedef char Crt_FloatFormatPointerSize[(sizeof(void *) == 4) ? 1 : -1];
typedef char Crt_FloatFormatDoubleSize[(sizeof(double) == 8) ? 1 : -1];

#endif
