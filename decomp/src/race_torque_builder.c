/* Complete original three-segment torque polynomial; filename unproven. */
#include "race_torque_builder.h"
#include <limits.h>

typedef char TorqueBuilderScalarWidths[(sizeof(int32_t)==4 && sizeof(float)==4 && sizeof(int16_t)==2 && CHAR_BIT==8)?1:-1];
const float g_torqueBuilderLeadSlope=1.2f; /* VA004793C8 */
const float g_torqueBuilderLeadTwice=2.4f; /* VA004793CC */
const float g_torqueBuilderTwice=2.0f; /* VA004793D0 */

/* @original Race_BuildTorqueCurve (IGN_WIN.EXE @ 0x00411DC0, original source unknown)
 * Interior tangents span two intervals. The original rounds the tangents
 * and polynomial coefficients to float before evaluating the samples.
 */
void Race_BuildTorqueCurve(int32_t x0, int32_t y0, int32_t x1, int32_t y1,
                 int32_t x2, int32_t y2, int32_t x3, int32_t y3,
                 volatile int16_t *output)
{
    uint32_t x[4], y[4], width, square, delta;
    volatile float tangent[4], cubic[3], quadratic[3], base[3];
    double sum, weighted;
    int segment, sample;

    x[0] = x0; x[1] = x1; x[2] = x2; x[3] = x3;
    y[0] = y0; y[1] = y1; y[2] = y2; y[3] = y3;
    tangent[0] = *(const volatile float *)&g_torqueBuilderLeadSlope;
    tangent[1] = (float)((double)(int32_t)(y[2] - y[0]) / (int32_t)(x[2] - x[0]));
    tangent[2] = (float)((double)(int32_t)(y[3] - y[1]) / (int32_t)(x[3] - x[1]));
    tangent[3] = 0;

    /* Keep the integer differences and powers modulo 2^32 until x87 load. */
    for (segment = 0; segment < 3; ++segment) {
        width = x[segment + 1] - x[segment];
        square = width * width;
        delta = y[segment + 1] - y[segment];
        sum = (double)tangent[segment] + tangent[segment + 1];
        weighted = segment == 0 ? *(const volatile float *)&g_torqueBuilderLeadTwice :
            (double)tangent[segment] * *(const volatile float *)&g_torqueBuilderTwice;
        weighted += tangent[segment + 1];
        cubic[segment] = (float)((sum * (int32_t)width + (int32_t)(0u - 2u * delta)) /
                                 (int32_t)(square * width));
        quadratic[segment] = (float)(((int32_t)(3u * delta) - weighted * (int32_t)width) /
                                     (int32_t)square);
        base[segment] = (float)(int32_t)y[segment];
    }

    for (segment = 0; segment < 3; ++segment) {
        width = x[segment + 1] - x[segment];
        for (sample = 0; sample < (int32_t)width; ++sample) {
            double value = (((double)cubic[segment] * sample + quadratic[segment]) *
                            sample + tangent[segment]) * sample + base[segment];
            *output++ = (int16_t)(int32_t)value;
        }
    }
    *output = (int16_t)y3;
}
