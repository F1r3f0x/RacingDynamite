#ifndef IGNITION_CRT_87_EXCEPTION_H
#define IGNITION_CRT_87_EXCEPTION_H
#include "crt_fp_exception.h"
#include "crt_math_error.h"
void __cdecl _87except(int operation,CrtMathErrorRecord *error,
    const unsigned short *control_word);
typedef char Crt87ControlWordSize[(sizeof(unsigned short)==2)?1:-1];
#endif
