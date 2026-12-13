#ifndef IGNITION_CRT_LONG_DOUBLE_INPUT_H
#define IGNITION_CRT_LONG_DOUBLE_INPUT_H
#include "crt_float_convert.h"
#pragma pack(push,2)
typedef struct CrtLongDouble80 {
    CrtMantissaWord low,high;
    uint16_t sign_exponent;
} CrtLongDouble80;
#pragma pack(pop)
int __cdecl Crt_ConvertExtendedLongDouble(const CrtFloatingExtended *value,
    CrtLongDouble80 *output);
int __cdecl Crt_ParseFloatingLongDouble(CrtLongDouble80 *output,const char *text);
int __cdecl Crt_StringToLongDouble(CrtLongDouble80 *output,char **end,
    const char *text,int use_guard);
typedef char CrtLongDoubleSize[(sizeof(CrtLongDouble80)==10)?1:-1];
typedef char CrtLongDoubleHigh[(offsetof(CrtLongDouble80,high)==4)?1:-1];
typedef char CrtLongDoubleExponent[(offsetof(CrtLongDouble80,sign_exponent)==8)?1:-1];
#endif
