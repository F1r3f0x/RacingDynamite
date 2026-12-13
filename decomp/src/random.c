#include "random.h"

#include <stdint.h>
#include <stddef.h>
#include "crt_random.h"
#include "log.h"

#pragma pack(push, 4)
typedef struct RandomNativeLimits {
    double scale;
    float zero;
} RandomNativeLimits;
#pragma pack(pop)

typedef char RandomDouble64[(sizeof(double) == 8) ? 1 : -1];
typedef char RandomFloat32[(sizeof(float) == 4) ? 1 : -1];
typedef char RandomLimits12[(sizeof(RandomNativeLimits) == 12) ? 1 : -1];
typedef char RandomZero08[(offsetof(RandomNativeLimits, zero) == 8) ? 1 : -1];

extern const volatile RandomNativeLimits g_randomNativeLimits;
extern char g_randomRangeMessage[14];

/*
 * @original Random_GetUnitFloat (IGN_WIN.EXE @ 0x00446180, unknown original source)
 * @fidelity EXACT
 */
float Random_GetUnitFloat(void) {
    int32_t random_value;
    float unit_value;

    random_value = Crt_Random() & 0x3FFF;
    unit_value = (float)((double)random_value * g_randomNativeLimits.scale);
    /* The native upper bound is a signed binary32 word comparison. */
    if (unit_value < g_randomNativeLimits.zero || *(int32_t *)&unit_value > 0x3f800000) {
        Log_Printf(g_randomRangeMessage);
    }
    return unit_value;
}

/* Original read-only numeric cells VA47AD50..47AD5C and writable message. */
const volatile RandomNativeLimits g_randomNativeLimits = {1.0 / 16384.0, 0.0f};
char g_randomRangeMessage[14] = "FLUM SLUMP!!\n";
