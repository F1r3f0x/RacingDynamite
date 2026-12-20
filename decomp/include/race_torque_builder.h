#ifndef IGNITION_RACE_TORQUE_BUILDER_H
#define IGNITION_RACE_TORQUE_BUILDER_H
#include <stdint.h>
extern const float g_torqueBuilderLeadSlope;
extern const float g_torqueBuilderLeadTwice;
extern const float g_torqueBuilderTwice;
/* Nine DWORD argument slots. y3 is read as a full signed DWORD by the
 * polynomial; only its final endpoint publication narrows to a WORD. */
void Race_BuildTorqueCurve(int32_t x0,int32_t y0,int32_t x1,int32_t y1,
                 int32_t x2,int32_t y2,int32_t x3,int32_t y3,
                 volatile int16_t *output);
#endif
