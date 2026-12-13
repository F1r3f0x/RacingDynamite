#ifndef IGNITION_CRT_EXTENDED_ARITHMETIC_H
#define IGNITION_CRT_EXTENDED_ARITHMETIC_H

#include "crt_float_convert.h"

/* Raw 96-bit accumulator: least significant DWORD first. This is not the
 * most-significant-word-first mantissa used by the binary output converter. */
typedef struct CrtExtendedInteger {
    CrtMantissaWord words[3];
} CrtExtendedInteger;

void __cdecl Crt_AddExtendedInteger(CrtExtendedInteger *destination,
    const CrtExtendedInteger *source);
void __cdecl Crt_ShiftExtendedIntegerLeft(CrtExtendedInteger *value);
void __cdecl Crt_ShiftExtendedIntegerRight(CrtExtendedInteger *value);
/* Digits are decoded numeric bytes, not ASCII. Zero magnitude does not terminate. */
void __cdecl Crt_DecimalDigitsToExtended(const signed char *digits,
    int digit_count, CrtFloatingExtended *output);

typedef char Crt_ExtendedIntegerSize[(sizeof(CrtExtendedInteger) == 12) ? 1 : -1];
typedef char Crt_ExtendedIntegerWordsOffset[(offsetof(CrtExtendedInteger, words) == 0) ? 1 : -1];

#endif
