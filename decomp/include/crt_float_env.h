#ifndef IGNITION_CRT_FLOAT_ENV_H
#define IGNITION_CRT_FLOAT_ENV_H

typedef char Crt_FloatEnvWordSize[(sizeof(unsigned short) == 2) ? 1 : -1];
typedef char Crt_FloatEnvFlagsSize[(sizeof(unsigned int) == 4) ? 1 : -1];
typedef char Crt_FloatEnvPointerSize[(sizeof(void *) == 4) ? 1 : -1];

enum CrtFloatEnvironmentFlags {
    CrtFpInexact = 0x00000001,
    CrtFpUnderflow = 0x00000002,
    CrtFpOverflow = 0x00000004,
    CrtFpDivideByZero = 0x00000008,
    CrtFpInvalid = 0x00000010,
    CrtFpRoundDown = 0x00000100,
    CrtFpRoundUp = 0x00000200,
    CrtFpRoundChop = 0x00000300,
    CrtFpRoundingMask = 0x00000300,
    CrtFpPrecision53 = 0x00010000,
    CrtFpPrecision24 = 0x00020000,
    CrtFpPrecisionMask = 0x00030000,
    CrtFpInfinity = 0x00040000,
    CrtFpDenormal = 0x00080000
};

unsigned int __cdecl _statusfp(void);
unsigned int __cdecl _clearfp(void);
unsigned int __cdecl _control87(unsigned int value, unsigned int mask);
unsigned int __cdecl _controlfp(unsigned int value, unsigned int mask);
unsigned int __cdecl _abstract_cw(unsigned short hardware);
unsigned short __cdecl _hw_cw(unsigned int flags);
unsigned int __cdecl _abstract_sw(unsigned short hardware);

#endif
