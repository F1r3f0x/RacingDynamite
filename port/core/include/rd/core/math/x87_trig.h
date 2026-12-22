#pragma once

#include <math.h>

/* Match the range reduction and rounding of the original race arithmetic. */
#if defined(__i386__) || defined(__x86_64__)
static inline long double rd_x87_sin(long double x) {
    __asm__("fsin" : "+t"(x));
    return x;
}

static inline long double rd_x87_cos(long double x) {
    __asm__("fcos" : "+t"(x));
    return x;
}

static inline long double rd_x87_tan(long double x) {
    long double res;
    __asm__("fptan\n\tfstp %%st(0)" : "=t"(res) : "0"(x));
    return res;
}

static inline long double rd_x87_atan(long double x) {
    long double one = 1.0L, res;
    __asm__("fpatan" : "=t"(res) : "0"(one), "u"(x) : "st(1)");
    return res;
}

static inline long double rd_x87_atan2(long double y, long double x) {
    long double res;
    __asm__("fpatan" : "=t"(res) : "0"(x), "u"(y) : "st(1)");
    return res;
}
#else
static inline long double rd_x87_sin(long double x) { return sinl(x); }
static inline long double rd_x87_cos(long double x) { return cosl(x); }
static inline long double rd_x87_tan(long double x) { return tanl(x); }
static inline long double rd_x87_atan(long double x) { return atanl(x); }
static inline long double rd_x87_atan2(long double y, long double x) { return atan2l(y, x); }
#endif
