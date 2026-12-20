/* Native caller for Race_TestSegmentIntersection (line segment intersection accumulator). */
#include <stdint.h>
#include "race_line_math.h"

int main(void)
{
    RaceLineAccumulator acc;

    /* Crossing diagonals: (0,0)-(10,10) and (0,10)-(10,0) -> (5, 5) */
    acc.count = 0;
    acc.sum_x = 0;
    acc.sum_y = 0;
    Race_TestSegmentIntersection(0.0, 0.0, 10.0, 10.0, 0.0, 10.0, 10.0, 0.0, &acc);
    if (acc.count != 1 || acc.sum_x != 5 || acc.sum_y != 5)
        return 86;

    /* Disjoint vertical ranges -> no increment */
    Race_TestSegmentIntersection(0.0, 0.0, 10.0, 2.0, 0.0, 5.0, 10.0, 8.0, &acc);
    if (acc.count != 1)
        return 87;

    /* Parallel lines -> no increment */
    Race_TestSegmentIntersection(0.0, 0.0, 10.0, 10.0, 0.0, 1.0, 10.0, 11.0, &acc);
    if (acc.count != 1)
        return 87;

    /* Negative crossing -> (-3, 4) */
    acc.count = 0;
    acc.sum_x = 0;
    acc.sum_y = 0;
    Race_TestSegmentIntersection(-10.0, -3.0, 4.0, 11.0, -10.0, 11.0, 4.0, -3.0, &acc);
    if (acc.count != 1 || acc.sum_x != -3 || acc.sum_y != 4)
        return 86;

    return 0;
}
