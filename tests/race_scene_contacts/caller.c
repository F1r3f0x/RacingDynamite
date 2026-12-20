#include <stdint.h>
#include "race_collision_math.h"

static RaceCollisionMathState s_state;

int main(void)
{
    RaceCollisionMathSegment segs[1];
    int i;
    for (i = 0; i < (int)sizeof(s_state); ++i) ((unsigned char *)&s_state)[i] = 0;
    s_state.mass = 100.0;
    s_state.inertia = 50.0;
    s_state.restitution = 0.5;
    s_state.scaled[0].x = 0.0; s_state.scaled[0].z = 0.0;
    s_state.scaled[1].x = 4.0; s_state.scaled[1].z = 0.0;
    s_state.scaled[2].x = 4.0; s_state.scaled[2].z = 4.0;
    s_state.scaled[3].x = 0.0; s_state.scaled[3].z = 4.0;
    /* Scaled by 0.04596: segment crosses from (-100,2) to (+200,2) */
    segs[0].x1 = -100.0; segs[0].z1 = 2.0 / 0.04596;
    segs[0].x2 =  200.0; segs[0].z2 = 2.0 / 0.04596;
    if (Race_FindSegmentQuadContacts(&s_state, segs, 1) != 1) {
        return 86;
    }
    return 0;
}
