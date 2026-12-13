/* Native scalar utility math; original source filename unknown. */
#include "math3d.h"
extern const volatile double g_mathRadiansBoundary;
extern const volatile double g_mathRadiansPeriod;

/* @original Math_NormalizeAngleRadians (IGN_WIN.EXE @ 0x00446330, original source unknown)
 * @fidelity EXACT
 * Definition placement and the ordinary period view retain both x87 loops
 * without intermediate binary64 spills. Numeric storage stays canonical.
 * See docs/ghidra/windows_scalar_c_recovery.md.
 */
double Math_NormalizeAngleRadians(double angle)
{
    if (angle < 0.0) {
        do {
            angle = angle + (*(const double *)&g_mathRadiansPeriod);
        } while (angle < g_mathRadiansBoundary);
    }
    while (angle >= (*(const double *)&g_mathRadiansPeriod)) {
        angle -= (*(const double *)&g_mathRadiansPeriod);
    }
    return angle;
}

const volatile double g_mathSignZero = 0.0; /* VA0047AD68 */
const volatile double g_mathSignPositive = 1.0; /* VA0047AD70 */
const volatile double g_mathSignNegative = -1.0; /* VA0047AD78 */
const volatile double g_mathSignFallback = -2.0; /* VA0047AD80 */

/*
 * @original Math_SignDouble (IGN_WIN.EXE @ 0x004461D0, original source unknown)
 * @fidelity EXACT
 */
double Math_SignDouble(double val) {
    if (val > 0.0) {
        return g_mathSignPositive;
    }
    if (val == 0.0) {
        return g_mathSignZero;
    }
    if (val < 0.0) {
        return g_mathSignNegative;
    }
    return g_mathSignFallback;
}

/*
 * @original Math_SignInt (IGN_WIN.EXE @ 0x00446220, original source unknown)
 * @fidelity EXACT
 */
int32_t Math_SignInt(int32_t val) {
    if (val > 0) {
        return 1;
    }
    if (val == 0) {
        return 0;
    }
    return (val < 0) - 2;
}

const volatile double g_mathDegreesBoundary = 0.0; /* VA0047AD88 */
const volatile double g_mathRadiansBoundary = 0.0; /* VA0047AD98 */

/*
 * @original Math_NormalizeAngleDegrees (IGN_WIN.EXE @ 0x004462D0, original source unknown)
 * @fidelity EXACT
 */
double Math_NormalizeAngleDegrees(double angle) {
    if (angle < 0.0) {
        do {
            angle += 360.0;
        } while (angle < g_mathDegreesBoundary);
    }
    while (angle >= 360.0) {
        angle -= 360.0;
    }
    return angle;
}

const volatile double g_mathWrapBoundary = 0.0; /* VA0047ADA8 */
const volatile double g_mathRadiansPeriod = 6.2831853071796; /* VA0047ADA0 */



/* Preserve the established target-width assertions for the stack ABI. */
typedef char Scalar_Binary64Size[(sizeof(double) == 8) ? 1 : -1];
typedef char Scalar_WordSize[(sizeof(unsigned int) == 4) ? 1 : -1];

/* @original Math_WrapRange (IGN_WIN.EXE @ 0x00446390, original source unknown)
 * @fidelity EXACT
 * Keep the repeated negative test, extended accumulator and unordered entry.
 * See docs/ghidra/windows_scalar_c_recovery.md.
 */
double Math_WrapRange(double val, double range)
{
    if (val < 0.0) {
        if (val < 0.0) {
            do {
                val = range + val;
            } while (val < g_mathWrapBoundary);
        }
    } else {
        if (!(range > val)) {
            do {
                val -= range;
            } while (val >= range);
        }
    }
    return val;
}
