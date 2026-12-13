#ifndef IGNITION_CRT_INTEGER_INPUT_H
#define IGNITION_CRT_INTEGER_INPUT_H
long __cdecl atol(const char *text);
int __cdecl atoi(const char *text);
__int64 __cdecl _atoi64(const char *text);
typedef char Crt_IntegerInputWideSize[(sizeof(__int64)==8)?1:-1];
typedef char Crt_IntegerInputLongSize[(sizeof(long) == 4) ? 1 : -1];
typedef char Crt_IntegerInputIntSize[(sizeof(int) == 4) ? 1 : -1];
#endif
