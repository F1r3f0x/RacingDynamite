#ifndef IGNITION_RACE_VEHICLE_CAMERA_H
#define IGNITION_RACE_VEHICLE_CAMERA_H
#include <stdint.h>
typedef union RaceCameraValue { double value; uint32_t words[2]; } RaceCameraValue;
typedef char RaceCameraValue8[(sizeof(RaceCameraValue) == 8) ? 1 : -1];
extern const volatile double g_raceCameraFinishDelay;
extern const volatile double g_raceCameraTimerSentinel;
extern const volatile double g_raceCameraSpeedLimit;
extern const volatile double g_raceSmoothingTimeScale;
extern const volatile double g_raceSmoothingResponse;
extern const volatile double g_raceSmoothingBlend;
extern const volatile double g_raceSmoothingBase;
extern const volatile double g_raceSmoothingNumerator;
extern const volatile double g_raceSmoothingZero;
extern const volatile double g_raceSmoothingHalf;
#endif
