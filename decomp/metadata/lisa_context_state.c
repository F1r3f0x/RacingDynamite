/* Dispatcher state and the adjacent rasterizer lookup tables. */
#include "lisa3d.h"
#include <stddef.h>

typedef char RendererState_g_lisaRasterActiveContext[(sizeof(g_lisaRasterActiveContext)==4) ? 1 : -1];
typedef char RendererState_g_lisaRasterInitialList[(sizeof(g_lisaRasterInitialList)==4) ? 1 : -1];
typedef char RendererState_g_lisaRasterActiveCommand[(sizeof(g_lisaRasterActiveCommand)==4) ? 1 : -1];
typedef char RendererState_g_lisaRasterCommandFrame[(sizeof(g_lisaRasterCommandFrame)==4) ? 1 : -1];
typedef char RendererState_g_lisaRasterCommandLookup[(sizeof(g_lisaRasterCommandLookup)==4) ? 1 : -1];
typedef char RendererState_g_lisaRasterCommandClip[(sizeof(g_lisaRasterCommandClip)==16) ? 1 : -1];
typedef char RendererState_g_lisaRasterClipLeftBound[(sizeof(g_lisaRasterClipLeftBound)==4) ? 1 : -1];
typedef char RendererState_g_lisaRasterClipTopRow[(sizeof(g_lisaRasterClipTopRow)==4) ? 1 : -1];
typedef char RendererState_g_lisaRasterClipRightEnd[(sizeof(g_lisaRasterClipRightEnd)==4) ? 1 : -1];
typedef char RendererState_g_lisaRasterClipBottomRow[(sizeof(g_lisaRasterClipBottomRow)==4) ? 1 : -1];
typedef char RendererState_g_lisaRasterPointClip[(sizeof(g_lisaRasterPointClip)==16) ? 1 : -1];
typedef char RendererState_g_lisaRasterClipLeftFixed[(sizeof(g_lisaRasterClipLeftFixed)==4) ? 1 : -1];
typedef char RendererState_g_lisaRasterClipTopBound[(sizeof(g_lisaRasterClipTopBound)==4) ? 1 : -1];
typedef char RendererState_g_lisaRasterClipRightBound[(sizeof(g_lisaRasterClipRightBound)==4) ? 1 : -1];
typedef char RendererState_g_lisaRasterClipBottomBound[(sizeof(g_lisaRasterClipBottomBound)==4) ? 1 : -1];
typedef char RendererState_g_lisaRasterizerWidth[(sizeof(g_lisaRasterizerWidth)==4) ? 1 : -1];
typedef char RendererState_g_lisaRasterizerHeight[(sizeof(g_lisaRasterizerHeight)==4) ? 1 : -1];
typedef char RendererState_g_lisaRowOffsets[(sizeof(g_lisaRowOffsets)==2400) ? 1 : -1];
typedef char RendererState_g_lisaReciprocalTable[(sizeof(g_lisaReciprocalTable)==60008) ? 1 : -1];

#pragma pack(push, 4)
typedef struct LisaRasterContextState {
    const volatile MenuRasterContext *active_context;
    const void * const *initial_list;
    const void *active_command;
    uint8_t *frame;
    uint8_t bytes_49c9f4[4];
    const uint8_t *lookup;
    LisaRasterCommandRect viewport;
    int32_t left;
    int32_t top;
    int32_t right_end;
    int32_t bottom_end;
    LisaRasterPointClip point_clip;
    int32_t left_fixed;
    int32_t top_fixed;
    int32_t right_fixed;
    int32_t bottom_fixed;
    int32_t width;
    int32_t height;
    int32_t row_offsets[600];
    uint8_t bytes_49d3a4[4];
    uint32_t reciprocals[15002];
} LisaRasterContextState;
#pragma pack(pop)
typedef char LisaRasterContextLayout[(sizeof(LisaRasterContextState) == 62508 &&
    offsetof(LisaRasterContextState, active_context) == 0 &&
    offsetof(LisaRasterContextState, initial_list) == 4 &&
    offsetof(LisaRasterContextState, active_command) == 8 &&
    offsetof(LisaRasterContextState, frame) == 12 &&
    offsetof(LisaRasterContextState, lookup) == 20 &&
    offsetof(LisaRasterContextState, viewport) == 24 &&
    offsetof(LisaRasterContextState, left) == 40 &&
    offsetof(LisaRasterContextState, top) == 44 &&
    offsetof(LisaRasterContextState, right_end) == 48 &&
    offsetof(LisaRasterContextState, bottom_end) == 52 &&
    offsetof(LisaRasterContextState, point_clip) == 56 &&
    offsetof(LisaRasterContextState, left_fixed) == 72 &&
    offsetof(LisaRasterContextState, top_fixed) == 76 &&
    offsetof(LisaRasterContextState, right_fixed) == 80 &&
    offsetof(LisaRasterContextState, bottom_fixed) == 84 &&
    offsetof(LisaRasterContextState, width) == 88 &&
    offsetof(LisaRasterContextState, height) == 92 &&
    offsetof(LisaRasterContextState, row_offsets) == 96 &&
    offsetof(LisaRasterContextState, reciprocals) == 2500) ? 1 : -1];

#pragma data_seg(".ignrend")
LisaRasterContextState Ignition_LisaRasterContextState = {0};
#pragma data_seg()
