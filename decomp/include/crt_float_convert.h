#ifndef IGNITION_CRT_FLOAT_CONVERT_H
#define IGNITION_CRT_FLOAT_CONVERT_H

#include "crt_float_input.h"
#include <stddef.h>

typedef unsigned long CrtMantissaWord;

/* On-disk extended significand: low guard word, low/high DWORDs, sign/exponent. */
#pragma pack(push, 2)
typedef struct CrtExtendedFields {
    uint16_t guard;
    CrtMantissaWord low;
    CrtMantissaWord high;
    uint16_t sign_exponent;
} CrtExtendedFields;
#pragma pack(pop)

typedef struct CrtBinaryFormat {
    int upper_exponent;
    int lower_exponent;
    int precision;
    int shift;
    int bits;
    int bias;
} CrtBinaryFormat;

extern CrtBinaryFormat g_crtBinaryDoubleFormat;
extern CrtBinaryFormat g_crtBinarySingleFormat;
int __cdecl Crt_AddMantissaWord(CrtMantissaWord left, CrtMantissaWord right, CrtMantissaWord *result);
int __cdecl Crt_ZeroMantissaTail(const CrtMantissaWord *mantissa, int bit);
int __cdecl Crt_IncrementMantissa(CrtMantissaWord *mantissa, int bit);
int __cdecl Crt_RoundMantissa(CrtMantissaWord *mantissa, int bit);
void __cdecl Crt_CopyMantissa(CrtMantissaWord *destination, const CrtMantissaWord *source);
void __cdecl Crt_ClearMantissa(CrtMantissaWord *mantissa);
int __cdecl Crt_IsZeroMantissa(const CrtMantissaWord *mantissa);
void __cdecl Crt_ShiftMantissaRight(CrtMantissaWord *mantissa, int shift);
int __cdecl Crt_ConvertExtendedCore(const CrtExtendedFields *value, void *output,
    const CrtBinaryFormat *format);
int __cdecl Crt_ConvertExtendedDouble(const CrtFloatingExtended *value, void *output);
int __cdecl Crt_ConvertExtendedSingle(const CrtFloatingExtended *value, void *output);

typedef char Crt_MantissaWordSize[(sizeof(CrtMantissaWord) == 4) ? 1 : -1];
typedef char Crt_ExtendedFieldsSize[(sizeof(CrtExtendedFields) == 12) ? 1 : -1];
typedef char Crt_ExtendedLowOffset[(offsetof(CrtExtendedFields, low) == 2) ? 1 : -1];
typedef char Crt_ExtendedHighOffset[(offsetof(CrtExtendedFields, high) == 6) ? 1 : -1];
typedef char Crt_ExtendedExponentOffset[(offsetof(CrtExtendedFields, sign_exponent) == 10) ? 1 : -1];
typedef char Crt_BinaryFormatSize[(sizeof(CrtBinaryFormat) == 24) ? 1 : -1];

#endif
