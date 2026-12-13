#ifndef IGNITION_CRT_ARITHMETIC_H
#define IGNITION_CRT_ARITHMETIC_H

#include <stdint.h>

/* _aulldiv/_aullrem/_alldiv/_allmul service compiler operations, not C call APIs.
 * Four argument DWORDs, EDX:EAX result, RET16 cleanup and undecorated names.
 * See docs/ghidra/windows_crt_unsigned_division_matching.md and
 * docs/ghidra/windows_crt_signed_arithmetic_matching.md.
 */
typedef char Crt_ArithmeticDwordSize[(sizeof(uint32_t) == 4) ? 1 : -1];
typedef char Crt_ArithmeticOperandSize[(sizeof(unsigned __int64) == 8) ? 1 : -1];
typedef char Crt_ArithmeticPointerSize[(sizeof(void *) == 4) ? 1 : -1];

#endif
