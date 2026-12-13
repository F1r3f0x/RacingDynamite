#ifndef IGNITION_CRT_FP_STATUS_RAISE_H
#define IGNITION_CRT_FP_STATUS_RAISE_H
#include <stddef.h>
#pragma pack(push,2)
typedef struct CrtFpCanonical80 {
    unsigned long significand_low;
    unsigned long significand_high;
    unsigned short exponent_sign;
} CrtFpCanonical80;
#pragma pack(pop)
typedef char CrtFpCanonical80Size[(sizeof(CrtFpCanonical80)==10)?1:-1];
typedef char CrtFpCanonical80High[(offsetof(CrtFpCanonical80,significand_high)==4)?1:-1];
typedef char CrtFpCanonical80Exponent[(offsetof(CrtFpCanonical80,exponent_sign)==8)?1:-1];
typedef char CrtFpCanonicalHalfSize[(sizeof(unsigned short)==2)?1:-1];
typedef char CrtFpRaiseDoubleSize[(sizeof(double)==8)?1:-1];
typedef char CrtFpCanonicalWordSize[(sizeof(unsigned long)==4)?1:-1];
extern CrtFpCanonical80 g_crtFpHuge1041;
extern CrtFpCanonical80 g_crtFpTiny4095;
#pragma pack(push,4)
typedef struct CrtFpRaiseScratch {
    unsigned long invalid;
    double rounded;
} CrtFpRaiseScratch;
#pragma pack(pop)
typedef char CrtFpRaiseScratchSize[(sizeof(CrtFpRaiseScratch)==12)?1:-1];
typedef char CrtFpRaiseScratchRounded[(offsetof(CrtFpRaiseScratch,rounded)==4)?1:-1];
typedef char CrtFpRaiseFlagSize[(sizeof(unsigned int)==4)?1:-1];
void __cdecl Crt_RaiseRawFpStatus(unsigned int flags);
#endif
