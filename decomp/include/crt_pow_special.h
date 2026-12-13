#ifndef IGNITION_CRT_POW_SPECIAL_H
#define IGNITION_CRT_POW_SPECIAL_H
#include "crt_fp_exception.h"
extern CrtFpBitConstant g_crtPowIndefinite;
extern CrtFpBitConstant g_crtPowNegativeZero;
int __cdecl _powhlp(double base,double power,double *result);
typedef char CrtPowConstantSize[(sizeof(CrtFpBitConstant)==8)?1:-1];
#endif
