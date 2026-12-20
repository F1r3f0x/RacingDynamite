#ifndef IGNITION_RACE_LINE_MATH_H
#define IGNITION_RACE_LINE_MATH_H
#include <stddef.h>
#include <stdint.h>
#pragma pack(push, 4)
typedef struct RaceLineAccumulator { int32_t count, sum_x, sum_y; } RaceLineAccumulator;
typedef struct RaceLineArguments {
    double x0, y0, x1, y1, x2, y2, x3, y3;
    RaceLineAccumulator *result;
} RaceLineArguments;
typedef struct RaceLineFrame { double scratch, first_slope; } RaceLineFrame;
#pragma pack(pop)
extern const double g_raceLineEpsilon;
void Race_TestSegmentIntersection(double x0, double y0, double x1, double y1,
                 double x2, double y2, double x3, double y3, RaceLineAccumulator *result);
typedef char RaceLineAccumulator12[(sizeof(RaceLineAccumulator)==12 && offsetof(RaceLineAccumulator,sum_x)==4 && offsetof(RaceLineAccumulator,sum_y)==8)?1:-1];
typedef char RaceLineArguments68[(sizeof(RaceLineArguments)==68 && offsetof(RaceLineArguments,result)==64)?1:-1];
typedef char RaceLineEndpointPairs[(offsetof(RaceLineArguments,y0)==8 && offsetof(RaceLineArguments,x1)==16 && offsetof(RaceLineArguments,y1)==24 && offsetof(RaceLineArguments,x2)==32 && offsetof(RaceLineArguments,y2)==40 && offsetof(RaceLineArguments,x3)==48 && offsetof(RaceLineArguments,y3)==56)?1:-1];
typedef char RaceLineFrame16[(sizeof(RaceLineFrame)==16 && offsetof(RaceLineFrame,first_slope)==8)?1:-1];
typedef char RaceLineScalarWidths[(sizeof(double)==8 && sizeof(long double)==8 && sizeof(int32_t)==4 && sizeof(void*)==4)?1:-1];
#endif
