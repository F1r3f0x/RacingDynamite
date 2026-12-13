#ifndef IGNITION_CRT_EXTENDED_SCALE_H
#define IGNITION_CRT_EXTENDED_SCALE_H

#include "crt_extended_arithmetic.h"

#pragma pack(push, 2)
typedef struct CrtExtendedRoundingWords {
    uint16_t guard;
    CrtMantissaWord low;
    CrtMantissaWord middle;
    uint16_t high;
} CrtExtendedRoundingWords;
typedef struct CrtExtendedProductWindow {
    CrtMantissaWord value;
} CrtExtendedProductWindow;
#pragma pack(pop)

typedef union CrtExtendedOperand {
    CrtFloatingExtended extended;
    CrtExtendedFields fields;
    CrtExtendedInteger integer;
    uint16_t limbs[6];
} CrtExtendedOperand;

typedef union CrtExtendedProduct {
    CrtExtendedInteger integer;
    uint16_t limbs[6];
    CrtExtendedRoundingWords rounded;
} CrtExtendedProduct;

extern CrtExtendedFields g_crtPositivePowerOfTen[29];
extern CrtExtendedFields g_crtNegativePowerOfTen[29];
void __cdecl Crt_MultiplyExtended(CrtFloatingExtended *left, const CrtFloatingExtended *right);
void __cdecl Crt_ScaleExtendedPowerOfTen(CrtFloatingExtended *value, int power, int use_guard);

typedef char Crt_ExtendedOperandSize[(sizeof(CrtExtendedOperand) == 12) ? 1 : -1];
typedef char Crt_ExtendedProductSize[(sizeof(CrtExtendedProduct) == 12) ? 1 : -1];
typedef char Crt_ExtendedRoundingSize[(sizeof(CrtExtendedRoundingWords) == 12) ? 1 : -1];
typedef char Crt_ExtendedRoundingLow[(offsetof(CrtExtendedRoundingWords, low) == 2) ? 1 : -1];
typedef char Crt_ExtendedRoundingMiddle[(offsetof(CrtExtendedRoundingWords, middle) == 6) ? 1 : -1];
typedef char Crt_ExtendedRoundingHigh[(offsetof(CrtExtendedRoundingWords, high) == 10) ? 1 : -1];
typedef char Crt_ExtendedPositivePowersSize[(sizeof(g_crtPositivePowerOfTen) == 348) ? 1 : -1];
typedef char Crt_ExtendedNegativePowersSize[(sizeof(g_crtNegativePowerOfTen) == 348) ? 1 : -1];

#endif
