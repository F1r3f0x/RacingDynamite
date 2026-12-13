#ifndef IGNITION_CRT_FMOD_H
#define IGNITION_CRT_FMOD_H
#include "crt_fmod_entry.h"
/* Ordinary stack-argument entry; the other entries use private x87/EBP state. */
#ifdef __cplusplus
extern "C" {
#endif
void __cdecl _CIfmod(void);
#ifdef __cplusplus
}
#endif
void __cdecl Crt_FmodKernel(void);
void __cdecl Crt_IntrinsicReturnZero(void);
/* Code label only:private x87 two-pop return;its+2 alias pops one. */
void __cdecl Crt_IntrinsicReturnOne(void);
void __cdecl Crt_IntrinsicNanSecond(void);
void __cdecl Crt_IntrinsicNanBoth(void);
void __cdecl Crt_IntrinsicReturnIndefinite(void);
void __cdecl Crt_FpremCommon(void);
void __cdecl Crt_AdjustFprem(void);
#pragma pack(push,2)
typedef struct CrtFmodExtended {uint32_t low,high;uint16_t sign_exponent;} CrtFmodExtended;
#pragma pack(pop)
typedef char CrtFmodExtendedSize[(sizeof(CrtFmodExtended)==10)?1:-1];
typedef char CrtFmodExtendedExponent[(offsetof(CrtFmodExtended,sign_exponent)==8)?1:-1];
#endif
