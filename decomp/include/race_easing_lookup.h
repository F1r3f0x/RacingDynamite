#ifndef IGNITION_RACE_EASING_LOOKUP_H
#define IGNITION_RACE_EASING_LOOKUP_H
#include "race.h"
/* ST(0) carries the live extended product; caller-side spills are separate. */
double Race_LookupEasingSample(double fraction);
#endif
