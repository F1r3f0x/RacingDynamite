#ifndef IGNITION_CRT_BINARY_MATH_H
#define IGNITION_CRT_BINARY_MATH_H
#include <stddef.h>
typedef struct CrtBinary64Pair {
    unsigned long low, high;
} CrtBinary64Pair;
typedef union CrtBinary64Words {
    double value;
    CrtBinary64Pair words;
    unsigned short halves[4];
    unsigned char bytes[8];
} CrtBinary64Words;
typedef char CrtBinaryMathDoubleSize[(sizeof(double) == 8) ? 1 : -1];
typedef char CrtBinaryMathWordSize[(sizeof(unsigned long) == 4) ? 1 : -1];
typedef char CrtBinaryMathHighOffset[(offsetof(CrtBinary64Pair, high) == 4) ? 1 : -1];
typedef char CrtBinaryMathUnionSize[(sizeof(CrtBinary64Words) == 8) ? 1 : -1];
typedef char CrtBinaryMathWordsOffset[(offsetof(CrtBinary64Words, words) == 0) ? 1 : -1];
typedef char CrtBinaryMathHalfSize[(sizeof(unsigned short) == 2) ? 1 : -1];
double __cdecl __copysign(double number, double sign);
double __cdecl __frnd(double number);
int __cdecl __sptype(double number);
int __cdecl __fpclass(double number);
double __cdecl __set_exp(double number, int exponent);
double __cdecl __decomp(double number, int *exponent);
int __cdecl __d_inttype(double number);
#endif
