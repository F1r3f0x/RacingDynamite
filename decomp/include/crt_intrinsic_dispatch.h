#ifndef IGNITION_CRT_INTRINSIC_DISPATCH_H
#define IGNITION_CRT_INTRINSIC_DISPATCH_H
#include "crt_math_error.h"
/* Private EDX/x87/EBP entry contracts; not ordinary void C calls. */
void __cdecl _cintrindisp2(void);
void __cdecl _cintrindisp1(void);
void __cdecl _ctrandisp2(void);
void __cdecl _ctrandisp1(void);
void __cdecl _fload(void);
void __cdecl _trandisp1(void);
void __cdecl _trandisp2(void);
extern const CrtBinary64Pair g_crtIntrinsicScale[6];
extern volatile CrtBinary64Pair g_crtIntrinsicResult;
extern volatile unsigned char g_crtIntrinsicCaller;
#pragma pack(push,2)
typedef struct CrtIntrinsicFrameState {
    unsigned short original_control, working_control, status;
    unsigned char unused[10];
    void *descriptor;
    signed char error;
    unsigned char unused_error;
    CrtMathErrorRecord math_error;
} CrtIntrinsicFrameState;
#pragma pack(pop)
typedef char CrtIntrinsicFrameSize[(sizeof(CrtIntrinsicFrameState)==54)?1:-1];
typedef char CrtIntrinsicWorkingControl[(offsetof(CrtIntrinsicFrameState,working_control)==2)?1:-1];
typedef char CrtIntrinsicStatus[(offsetof(CrtIntrinsicFrameState,status)==4)?1:-1];
typedef char CrtIntrinsicDescriptor[(offsetof(CrtIntrinsicFrameState,descriptor)==16)?1:-1];
typedef char CrtIntrinsicError[(offsetof(CrtIntrinsicFrameState,error)==20)?1:-1];
typedef char CrtIntrinsicMathError[(offsetof(CrtIntrinsicFrameState,math_error)==22)?1:-1];
typedef char CrtIntrinsicScalesSize[(sizeof(g_crtIntrinsicScale)==48)?1:-1];
typedef char CrtIntrinsicResultSize[(sizeof(g_crtIntrinsicResult)==8)?1:-1];
#endif
