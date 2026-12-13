#ifndef IGNITION_CRT_FP_EXCEPTION_H
#define IGNITION_CRT_FP_EXCEPTION_H
#include <stddef.h>
#include <FPIEEE.H>
#include "crt_binary_math.h"
typedef union CrtFpExceptionControl {
    unsigned int bits;
    struct { unsigned int rounding:2, precision:3, operation:12, reserved:15; } field;
} CrtFpExceptionControl;
typedef union CrtFpExceptionFlags {
    unsigned int bits;
    struct { unsigned int inexact:1, underflow:1, overflow:1, divide:1, invalid:1, reserved:27; } field;
} CrtFpExceptionFlags;
typedef union CrtFpExceptionAttributes {
    unsigned int bits;
    struct { unsigned int valid:1, format:4, reserved:27; } field;
} CrtFpExceptionAttributes;
typedef union CrtFpExceptionPayload {
    unsigned long words[4];
    double binary64;
} CrtFpExceptionPayload;
typedef struct CrtFpExceptionValue {
    CrtFpExceptionPayload payload;
    CrtFpExceptionAttributes attributes;
    unsigned int padding;
} CrtFpExceptionValue;
typedef struct CrtFpExceptionRecord {
    CrtFpExceptionControl control;
    CrtFpExceptionFlags cause, enable, status;
    CrtFpExceptionValue operand1, operand2, result;
} CrtFpExceptionRecord;
typedef union CrtFpBitConstant { CrtBinary64Pair words; double value; } CrtFpBitConstant;
typedef char CrtFpControlSize[(sizeof(CrtFpExceptionControl)==4)?1:-1];
typedef char CrtFpFlagsSize[(sizeof(CrtFpExceptionFlags)==4)?1:-1];
typedef char CrtFpAttributesSize[(sizeof(CrtFpExceptionAttributes)==4)?1:-1];
typedef char CrtFpPayloadSize[(sizeof(CrtFpExceptionPayload)==16)?1:-1];
typedef char CrtFpValueSize[(sizeof(CrtFpExceptionValue)==24)?1:-1];
typedef char CrtFpValueAttributes[(offsetof(CrtFpExceptionValue,attributes)==16)?1:-1];
typedef char CrtFpRecordSize[(sizeof(CrtFpExceptionRecord)==88)?1:-1];
typedef char CrtFpRecordCause[(offsetof(CrtFpExceptionRecord,cause)==4)?1:-1];
typedef char CrtFpRecordEnable[(offsetof(CrtFpExceptionRecord,enable)==8)?1:-1];
typedef char CrtFpRecordStatus[(offsetof(CrtFpExceptionRecord,status)==12)?1:-1];
typedef char CrtFpRecordOperand1[(offsetof(CrtFpExceptionRecord,operand1)==16)?1:-1];
typedef char CrtFpRecordOperand2[(offsetof(CrtFpExceptionRecord,operand2)==40)?1:-1];
typedef char CrtFpRecordResult[(offsetof(CrtFpExceptionRecord,result)==64)?1:-1];
typedef char CrtFpBitConstantSize[(sizeof(CrtFpBitConstant)==8)?1:-1];
typedef char CrtFpSdkRecordSize[(sizeof(_FPIEEE_RECORD)==sizeof(CrtFpExceptionRecord))?1:-1];
typedef char CrtFpSdkValueSize[(sizeof(_FPIEEE_VALUE)==sizeof(CrtFpExceptionValue))?1:-1];
typedef char CrtFpSdkOperand1[(offsetof(_FPIEEE_RECORD,Operand1)==16)?1:-1];
typedef char CrtFpSdkOperand2[(offsetof(_FPIEEE_RECORD,Operand2)==40)?1:-1];
typedef char CrtFpSdkResult[(offsetof(_FPIEEE_RECORD,Result)==64)?1:-1];
extern CrtFpBitConstant g_crtFpOverflowInfinity, g_crtFpOverflowMaximum;
int __cdecl __handle_exc(unsigned int flags,double *value,unsigned int control);
void __cdecl __raise_exc(CrtFpExceptionRecord *record,unsigned int *control,
    unsigned int flags,int operation,const double *argument,double *value);
double __cdecl __except1(unsigned int flags,int operation,double argument,
    double result,unsigned int control);
double __cdecl __except2(unsigned int flags,int operation,double argument1,
    double argument2,double result,unsigned int control);
#endif
