#ifndef IGNITION_CRT_FLOAT_RAW_H
#define IGNITION_CRT_FLOAT_RAW_H

#include "crt_float_env.h"

typedef char Crt_RawFloatSignedWordSize[(sizeof(short) == 2) ? 1 : -1];
typedef char Crt_RawFloatResultSize[(sizeof(int) == 4) ? 1 : -1];

int __cdecl _statfp(void);
int __cdecl _clrfp(void);
int __cdecl _ctrlfp(unsigned int value, unsigned int mask);

#endif
