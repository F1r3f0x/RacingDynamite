#ifndef IGNITION_CRT_FLOAT_INPUT_H
#define IGNITION_CRT_FLOAT_INPUT_H

#include "crt_float_format.h"

/* Opaque12-byte extended-format payload; these adapters do not inspect fields. */
typedef struct CrtFloatingExtended {
    uint32_t words[3];
} CrtFloatingExtended;

int __cdecl Crt_IsDoubleNonNegativeOrUnordered(const double *value);
void __cdecl Crt_ParseFloatOrDoubleBits(int is_double, void *destination, const char *number);
int __cdecl Crt_ParseFloatingDouble(void *destination, const char *number);
int __cdecl Crt_ParseFloatingSingle(void *destination, const char *number);

typedef char Crt_ExtendedPayloadSize[(sizeof(CrtFloatingExtended) == 12) ? 1 : -1];
typedef char Crt_SinglePayloadSize[(sizeof(uint32_t) == 4) ? 1 : -1];
typedef char Crt_InputFloatSize[(sizeof(float) == 4) ? 1 : -1];

#endif
