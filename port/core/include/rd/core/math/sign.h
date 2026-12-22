#pragma once
#include "../../../../../../decomp/include/math3d.h"

// The first Windows x87 comparison tests C0 alone (zero < val or
// unordered). The C fallback of -2 is unreachable with that predicate.
static inline double rd_math_sign(double val) {
    return val != val ? 1.0 : Math_SignDouble(val);
}
