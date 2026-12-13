/* The native halfword steps and following allocation flag; observed byte view. */
#include "lisa3d.h"
#include <stddef.h>
typedef char RendererState_g_lisaFlatLineSteps[(sizeof(g_lisaFlatLineSteps)==6) ? 1 : -1];
typedef char RendererState_g_lisaRasterizerWorkspaceAllocated[(sizeof(g_lisaRasterizerWorkspaceAllocated)==4) ? 1 : -1];
#pragma pack(push,2)
typedef struct LisaFlatTailState {
    LisaRasterFlatLineSteps steps;
    int32_t workspace_allocated;
} LisaFlatTailState;
#pragma pack(pop)
typedef char LisaFlatTailLayout[(sizeof(LisaFlatTailState)==10 && offsetof(LisaFlatTailState,workspace_allocated)==6)?1:-1];
#pragma data_seg(".ignrend")
LisaFlatTailState Ignition_LisaFlatTailState = {0};
#pragma data_seg()
