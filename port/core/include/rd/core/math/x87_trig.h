#pragma once

/* Match the range reduction and rounding of the original race arithmetic.
 * On x86/x86-64 hardware x87 is the default (RD_USE_SOFT_EXT80=0).
 * On ARM and other architectures (or when -DRD_SOFT_EXT80=ON is selected)
 * the portable IEEE-754 binary80 software implementation is used so all
 * platforms produce identical 80-bit extended-precision results.
 */
#ifndef RD_USE_SOFT_EXT80
#if (defined(__i386__) || defined(__x86_64__)) && defined(__LDBL_MANT_DIG__) && (__LDBL_MANT_DIG__ == 64)
#define RD_USE_SOFT_EXT80 0
#else
#define RD_USE_SOFT_EXT80 1
#endif
#endif

#if RD_USE_SOFT_EXT80
#include <rd/core/math/ext80.hpp>

typedef rd::SoftExt80 rd_ext80_t;
#define RD_EXT80(x) rd::SoftExt80(x)

static inline rd_ext80_t rd_x87_fabs(rd_ext80_t x) { return rd::ext80_fabs(x); }
static inline rd_ext80_t rd_x87_sqrt(rd_ext80_t x) { return rd::ext80_sqrt(x); }
static inline rd_ext80_t rd_x87_ceil(rd_ext80_t x) { return rd::ext80_ceil(x); }
static inline rd_ext80_t rd_x87_floor(rd_ext80_t x) { return rd::ext80_floor(x); }
static inline rd_ext80_t rd_x87_sin(rd_ext80_t x) { return rd::ext80_sin(x); }
static inline rd_ext80_t rd_x87_cos(rd_ext80_t x) { return rd::ext80_cos(x); }
static inline rd_ext80_t rd_x87_tan(rd_ext80_t x) { return rd::ext80_tan(x); }
static inline rd_ext80_t rd_x87_atan(rd_ext80_t x) { return rd::ext80_atan(x); }
static inline rd_ext80_t rd_x87_atan2(rd_ext80_t y, rd_ext80_t x) { return rd::ext80_atan2(y, x); }
static inline rd_ext80_t rd_x87_asin(rd_ext80_t x) { return rd::ext80_asin(x); }
#else
#include <math.h>

typedef long double rd_ext80_t;
#define RD_EXT80(x) ((long double)(x))

static inline rd_ext80_t rd_x87_fabs(rd_ext80_t x) { return fabsl(x); }
static inline rd_ext80_t rd_x87_ceil(rd_ext80_t x) { return ceill(x); }
static inline rd_ext80_t rd_x87_floor(rd_ext80_t x) { return floorl(x); }
static inline rd_ext80_t rd_x87_asin(rd_ext80_t x) { return asinl(x); }

#if defined(__i386__) || defined(__x86_64__)
static inline rd_ext80_t rd_x87_sqrt(rd_ext80_t x) {
    __asm__("fsqrt" : "+t"(x));
    return x;
}

static inline rd_ext80_t rd_x87_sin(rd_ext80_t x) {
    __asm__("fsin" : "+t"(x));
    return x;
}

static inline rd_ext80_t rd_x87_cos(rd_ext80_t x) {
    __asm__("fcos" : "+t"(x));
    return x;
}

static inline rd_ext80_t rd_x87_tan(rd_ext80_t x) {
    long double res;
    __asm__("fptan\n\tfstp %%st(0)" : "=t"(res) : "0"(x));
    return res;
}

static inline rd_ext80_t rd_x87_atan(rd_ext80_t x) {
    long double one = 1.0L, res;
    __asm__("fpatan" : "=t"(res) : "0"(one), "u"(x) : "st(1)");
    return res;
}

static inline rd_ext80_t rd_x87_atan2(rd_ext80_t y, rd_ext80_t x) {
    long double res;
    __asm__("fpatan" : "=t"(res) : "0"(x), "u"(y) : "st(1)");
    return res;
}
#else
static inline rd_ext80_t rd_x87_sqrt(rd_ext80_t x) { return sqrtl(x); }
static inline rd_ext80_t rd_x87_sin(rd_ext80_t x) { return sinl(x); }
static inline rd_ext80_t rd_x87_cos(rd_ext80_t x) { return cosl(x); }
static inline rd_ext80_t rd_x87_tan(rd_ext80_t x) { return tanl(x); }
static inline rd_ext80_t rd_x87_atan(rd_ext80_t x) { return atanl(x); }
static inline rd_ext80_t rd_x87_atan2(rd_ext80_t y, rd_ext80_t x) { return atan2l(y, x); }
#endif
#endif
