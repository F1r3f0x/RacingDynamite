/* Writable state between the lookup and flat raster line tables. */
#include "lisa3d.h"
#include <stddef.h>

typedef char RendererState_g_lisaWidthStepsC[(sizeof(g_lisaWidthStepsC)==8) ? 1 : -1];
typedef char RendererState_g_lisaLookupLineSteps[(sizeof(g_lisaLookupLineSteps)==12) ? 1 : -1];
typedef char RendererState_g_lisaFlatTriangleWork[(sizeof(g_lisaFlatTriangleWork)==88) ? 1 : -1];
typedef char RendererState_g_lisaReciprocalTableAddressA[(sizeof(g_lisaReciprocalTableAddressA)==4) ? 1 : -1];
typedef char RendererState_g_lisaFlatLineClipWork[(sizeof(g_lisaFlatLineClipWork)==20) ? 1 : -1];
typedef char RendererState_g_lisaFlatLineColor[(sizeof(g_lisaFlatLineColor)==1) ? 1 : -1];

#pragma pack(push, 2)
typedef struct LisaLineState {
    LisaRasterizerWidthSteps width_steps;
    LisaRasterAttributeLineSteps lookup_steps;
    LisaRasterFlatTriangleWork triangle;
    uint32_t reciprocal_table;
    LisaRasterFlatLineClipWork clip;
    uint8_t color;
    uint8_t alignment;
} LisaLineState;
#pragma pack(pop)
typedef char LisaLineStateLayout[(sizeof(LisaLineState) == 134 &&
    offsetof(LisaLineState, width_steps) == 0 &&
    offsetof(LisaLineState, lookup_steps) == 8 &&
    offsetof(LisaLineState, triangle) == 20 &&
    offsetof(LisaLineState, reciprocal_table) == 108 &&
    offsetof(LisaLineState, clip) == 112 &&
    offsetof(LisaLineState, color) == 132 &&
    offsetof(LisaLineState, alignment) == 133) ? 1 : -1];

#pragma data_seg(".ignrend")
LisaLineState Ignition_LisaLineState = {0};
#pragma data_seg()
