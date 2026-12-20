/* Original paired racer-state averages; original source filename unknown. */
#include "race_midpoint.h"

extern uint8_t * volatile g_pGameRacerStates; /* VA 0x005DAFFC */
typedef char Race_MidpointPointerSize[(sizeof(void *) == 4) ? 1 : -1];
typedef char Race_MidpointWordSize[(sizeof(uint32_t) == 4) ? 1 : -1];
typedef char Race_MidpointDoubleSize[(sizeof(double) == 8) ? 1 : -1];

/* @original Race_UpdateRacerMidpoint (IGN_WIN.EXE @ 0x00427D70, original source unknown) */
void Race_UpdateRacerMidpoint(int32_t racer_index)
{
    uint32_t offset = (uint32_t)racer_index * 0x484cu;
    uint8_t *racer = g_pGameRacerStates + offset;
    double value;

    value = *(const volatile double *)(racer + 0x58);
    value += *(const volatile double *)(racer + 0x78);
    *(volatile double *)(racer + 0x640) = value * 0.5;
    racer = g_pGameRacerStates + offset;
    value = *(const volatile double *)(racer + 0x80);
    value += *(const volatile double *)(racer + 0x60);
    *(volatile double *)(racer + 0x648) = value * 0.5;
}
