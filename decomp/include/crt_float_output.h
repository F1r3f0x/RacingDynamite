#ifndef IGNITION_CRT_FLOAT_OUTPUT_H
#define IGNITION_CRT_FLOAT_OUTPUT_H
#include "crt_extended_scale.h"

typedef struct CrtBinary64Bits {
    uint32_t low, high;
} CrtBinary64Bits;
typedef struct CrtExtended80Bits {
    uint32_t low, high;
    uint16_t sign_exponent, untouched;
} CrtExtended80Bits;
typedef struct CrtDecimalOutput {
    int16_t decimal_point;
    signed char sign;
    uint8_t length;
    char digits[22];
} CrtDecimalOutput;
typedef struct CrtFloatingDigits {
    int32_t sign, decimal_point, status;
    char *mantissa;
} CrtFloatingDigits;
extern CrtDecimalOutput g_crtDecimalOutput;
extern CrtFloatingDigits g_crtFloatingOutput;
extern const char g_crtQuietNaNText[7], g_crtInfinityText[6];
extern const char g_crtIndefiniteText[6], g_crtSignalingNaNText[7];
void __cdecl Crt_Binary64ToExtended80(CrtExtended80Bits *output, const CrtBinary64Bits *input);
int __cdecl Crt_FormatExtendedDigits(CrtExtended80Bits value, int precision,
    int flags, CrtDecimalOutput *output);
CrtFloatingDigits *__cdecl _fltout(double value);
typedef char Crt_OutputBinarySize[(sizeof(CrtBinary64Bits) == 8) ? 1 : -1];
typedef char Crt_OutputExtendedSize[(sizeof(CrtExtended80Bits) == 12) ? 1 : -1];
typedef char Crt_OutputExponentOffset[(offsetof(CrtExtended80Bits, sign_exponent) == 8) ? 1 : -1];
typedef char Crt_OutputUntouchedOffset[(offsetof(CrtExtended80Bits, untouched) == 10) ? 1 : -1];
typedef char Crt_OutputDecimalSize[(sizeof(CrtDecimalOutput) == 26) ? 1 : -1];
typedef char Crt_OutputSignOffset[(offsetof(CrtDecimalOutput, sign) == 2) ? 1 : -1];
typedef char Crt_OutputLengthOffset[(offsetof(CrtDecimalOutput, length) == 3) ? 1 : -1];
typedef char Crt_OutputDigitsOffset[(offsetof(CrtDecimalOutput, digits) == 4) ? 1 : -1];
typedef char Crt_OutputPublicSize[(sizeof(CrtFloatingDigits) == 16) ? 1 : -1];
typedef char Crt_OutputMantissaOffset[(offsetof(CrtFloatingDigits, mantissa) == 12) ? 1 : -1];
#endif
