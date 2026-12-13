/* Writable state following the shaded raster line dispatch bank. */
#include "lisa3d.h"
#include <stddef.h>

typedef char RendererState_g_lisaWidthStepsB[(sizeof(g_lisaWidthStepsB)==8) ? 1 : -1];
typedef char RendererState_g_lisaShadedLineSteps[(sizeof(g_lisaShadedLineSteps)==12) ? 1 : -1];
typedef char RendererState_g_lisaRasterQuadWork[(sizeof(g_lisaRasterQuadWork)==56) ? 1 : -1];
typedef char RendererState_g_lisaRasterQuadTemporary[(sizeof(g_lisaRasterQuadTemporary)==64) ? 1 : -1];

#pragma pack(push, 4)
typedef struct LisaQuadState {
    LisaRasterizerWidthSteps width_steps;
    LisaRasterAttributeLineSteps line_steps;
    LisaRasterQuadWork work;
    LisaRasterQuadTemporary temporary;
} LisaQuadState;
#pragma pack(pop)
typedef char LisaQuadStateLayout[(sizeof(LisaQuadState) == 140 &&
    offsetof(LisaQuadState, width_steps) == 0 &&
    offsetof(LisaQuadState, line_steps) == 8 &&
    offsetof(LisaQuadState, work) == 20 &&
    offsetof(LisaQuadState, temporary) == 76) ? 1 : -1];

#pragma data_seg(".ignrend")
LisaQuadState Ignition_LisaQuadState = {0};
#pragma data_seg()
