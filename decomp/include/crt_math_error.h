#ifndef IGNITION_CRT_MATH_ERROR_H
#define IGNITION_CRT_MATH_ERROR_H
#include <stddef.h>
#include "crt_binary_math.h"
typedef struct CrtMathFunctionName {
    int operation;
    const char *name;
} CrtMathFunctionName;
typedef struct CrtMathErrorRecord {
    int type;
    const char *name;
    CrtBinary64Words argument1, argument2, result;
} CrtMathErrorRecord;
typedef char CrtMathNameSize[(sizeof(CrtMathFunctionName)==8)?1:-1];
typedef char CrtMathNamePointerOffset[(offsetof(CrtMathFunctionName,name)==4)?1:-1];
typedef char CrtMathRecordSize[(sizeof(CrtMathErrorRecord)==32)?1:-1];
typedef char CrtMathRecordName[(offsetof(CrtMathErrorRecord,name)==4)?1:-1];
typedef char CrtMathRecordArgument1[(offsetof(CrtMathErrorRecord,argument1)==8)?1:-1];
typedef char CrtMathRecordArgument2[(offsetof(CrtMathErrorRecord,argument2)==16)?1:-1];
typedef char CrtMathRecordResult[(offsetof(CrtMathErrorRecord,result)==24)?1:-1];
extern CrtMathFunctionName g_crtMathFunctionNames[27];
extern volatile unsigned int g_crtMathPolicy4BC918;
int __cdecl __errcode(unsigned int flags);
int __cdecl __set_errno(int type);
const char *__cdecl __get_fname(int operation);
int __cdecl Crt_DefaultMathErrorHook(CrtMathErrorRecord *error);
double __cdecl __umatherr(int type,int operation,double argument1,double argument2,
                          double result,unsigned int control);
double __cdecl __handle_qnan1(int operation,double argument,unsigned int control);
double __cdecl __handle_qnan2(int operation,double argument1,double argument2,
                              unsigned int control);
#endif
