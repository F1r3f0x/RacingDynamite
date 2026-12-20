#include "race.h"

/* Storage stays in the canonical race data owner. */
extern const volatile double g_raceEasingInputScale;
extern const volatile double g_raceEasingOutputScale;
extern int32_t g_raceEasingSamples[201];

/* @original Race_LookupEasingSample (IGN_WIN.EXE @ 0x004358E0, original source unknown)
 * @fidelity EXACT
 */
double Race_LookupEasingSample(double fraction)
{
    int32_t value;
    value = g_raceEasingSamples[(int32_t)(fraction * g_raceEasingInputScale)];
    return (double)value * g_raceEasingOutputScale;
}

/* Check the shared public declaration after the original C definition. */
#include "race_easing_lookup.h"
