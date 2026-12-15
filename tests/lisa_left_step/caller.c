#include "lisa3d.h"
#define main left_clamp_protocol_cases
#include "../lisa_left_clamp/caller.c"
#undef main
int main(void)
{
    const volatile unsigned char *initial=(const volatile unsigned char *)&g_lisaRasterEdgeState;
    unsigned i;
    for(i=0;i<96;++i)if(initial[i])return 162;
    return left_clamp_protocol_cases();
}
