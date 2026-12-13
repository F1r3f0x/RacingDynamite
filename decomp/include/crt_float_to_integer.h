#ifndef IGNITION_CRT_FLOAT_TO_INTEGER_H
#define IGNITION_CRT_FLOAT_TO_INTEGER_H

/* Compiler-private ST(0) input, signed64 EDX:EAX result, ordinary RET.
 * This is not an ordinary C value-argument API. */
typedef char Crt_FtolWordSize[(sizeof(unsigned short) == 2) ? 1 : -1];
typedef char Crt_FtolResultSize[(sizeof(__int64) == 8) ? 1 : -1];
#ifdef __cplusplus
extern "C" {
#endif
__int64 __cdecl _ftol(void);
#ifdef __cplusplus
}
#endif

#endif
