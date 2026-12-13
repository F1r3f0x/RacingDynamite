/* Authenticated original initialized state; observed span, not an allocation bound. */
#include "lisa3d.h"
#include <stddef.h>
typedef char RendererState_g_lisaReciprocalTableAddressB[(sizeof(g_lisaReciprocalTableAddressB)==4) ? 1 : -1];
typedef char RendererState_g_lisaSavedControlWord[(sizeof(g_lisaSavedControlWord)==2) ? 1 : -1];
typedef char RendererState_g_lisaPrecisionControlWord[(sizeof(g_lisaPrecisionControlWord)==2) ? 1 : -1];
typedef char RendererState_g_lisaPerspectiveLongEdgeScale[(sizeof(g_lisaPerspectiveLongEdgeScale)==4) ? 1 : -1];
typedef char RendererState_g_lisaPerspectiveShortY[(sizeof(g_lisaPerspectiveShortY)==4) ? 1 : -1];
typedef char RendererState_g_lisaPerspectiveShortFraction[(sizeof(g_lisaPerspectiveShortFraction)==4) ? 1 : -1];
typedef char RendererState_g_lisaPerspectiveUpperEdgeScale[(sizeof(g_lisaPerspectiveUpperEdgeScale)==4) ? 1 : -1];
typedef char RendererState_g_lisaPerspectiveScratch[(sizeof(g_lisaPerspectiveScratch)==4) ? 1 : -1];
typedef char RendererState_g_lisaPerspectiveRoundingBias[(sizeof(g_lisaPerspectiveRoundingBias)==4) ? 1 : -1];
typedef char RendererState_g_lisaPerspectiveScale[(sizeof(g_lisaPerspectiveScale)==4) ? 1 : -1];
typedef char RendererState_g_lisaPerspectiveBlockRemainder[(sizeof(g_lisaPerspectiveBlockRemainder)==4) ? 1 : -1];
typedef char RendererState_g_lisaPerspectiveBlocks[(sizeof(g_lisaPerspectiveBlocks)==4) ? 1 : -1];
typedef char RendererState_g_lisaPerspectiveNextPackedUv[(sizeof(g_lisaPerspectiveNextPackedUv)==4) ? 1 : -1];
typedef char RendererState_g_lisaPerspectiveRowWork[(sizeof(g_lisaPerspectiveRowWork)==92) ? 1 : -1];
typedef char RendererState_g_lisaPerspectiveRowProgress[(sizeof(g_lisaPerspectiveRowProgress)==24) ? 1 : -1];
typedef char RendererState_g_lisaPerspectiveGradientWork[(sizeof(g_lisaPerspectiveGradientWork)==52) ? 1 : -1];
typedef char RendererState_g_lisaPerspectiveCurrentVertex[(sizeof(g_lisaPerspectiveCurrentVertex)==20) ? 1 : -1];
typedef char RendererState_g_lisaPerspectiveShortEdge[(sizeof(g_lisaPerspectiveShortEdge)==20) ? 1 : -1];
typedef char RendererState_g_lisaPerspectiveStartUv[(sizeof(g_lisaPerspectiveStartUv)==8) ? 1 : -1];
typedef char RendererState_g_lisaPerspectiveBaseUv[(sizeof(g_lisaPerspectiveBaseUv)==8) ? 1 : -1];
typedef char RendererState_g_lisaPerspectiveTextureContext[(sizeof(g_lisaPerspectiveTextureContext)==12) ? 1 : -1];
#pragma pack(push,4)
typedef struct LisaPerspectiveState {
    uint32_t reciprocal_table_address;
    uint32_t block_remainder;
    uint32_t blocks;
    float scale;
    uint32_t next_uv;
    LisaRasterPerspectiveUvWork start_uv;
    LisaRasterPerspectiveScratch scratch;
    uint32_t retained_1c;
    int32_t rounding_bias;
    uint16_t saved_control;
    uint16_t precision_control;
    uint32_t retained_28[5];
    LisaRasterPerspectiveRowProgress row_progress;
    float long_edge_scale;
    uint32_t short_y;
    float short_fraction;
    LisaRasterFloatWord upper_edge_scale;
    LisaRasterPerspectiveShortEdge short_edge;
    LisaRasterPerspectiveUvWork base_uv;
    LisaRasterPerspectiveGradientWork gradients;
    LisaRasterPerspectiveTextureContext texture_context;
    LisaRasterPerspectiveVertexWork current_vertex;
    LisaRasterPerspectiveRowWork row_work;
} LisaPerspectiveState;
#pragma pack(pop)
typedef char LisaPerspectiveLayout[(sizeof(LisaPerspectiveState)==308 &&
    offsetof(LisaPerspectiveState,reciprocal_table_address)==0 &&
    offsetof(LisaPerspectiveState,block_remainder)==4 &&
    offsetof(LisaPerspectiveState,blocks)==8 &&
    offsetof(LisaPerspectiveState,scale)==12 &&
    offsetof(LisaPerspectiveState,next_uv)==16 &&
    offsetof(LisaPerspectiveState,start_uv)==20 &&
    offsetof(LisaPerspectiveState,scratch)==28 &&
    offsetof(LisaPerspectiveState,retained_1c)==32 &&
    offsetof(LisaPerspectiveState,rounding_bias)==36 &&
    offsetof(LisaPerspectiveState,saved_control)==40 &&
    offsetof(LisaPerspectiveState,precision_control)==42 &&
    offsetof(LisaPerspectiveState,retained_28)==44 &&
    offsetof(LisaPerspectiveState,row_progress)==64 &&
    offsetof(LisaPerspectiveState,long_edge_scale)==88 &&
    offsetof(LisaPerspectiveState,short_y)==92 &&
    offsetof(LisaPerspectiveState,short_fraction)==96 &&
    offsetof(LisaPerspectiveState,upper_edge_scale)==100 &&
    offsetof(LisaPerspectiveState,short_edge)==104 &&
    offsetof(LisaPerspectiveState,base_uv)==124 &&
    offsetof(LisaPerspectiveState,gradients)==132 &&
    offsetof(LisaPerspectiveState,texture_context)==184 &&
    offsetof(LisaPerspectiveState,current_vertex)==196 &&
    offsetof(LisaPerspectiveState,row_work)==216)?1:-1];
#pragma data_seg(".ignrend")
LisaPerspectiveState Ignition_LisaPerspectiveState = {
    0, 0, 0, 0.0f, 0, {0}, {0}, 0, 12582912, 0, 0,
    {0, 0, 0, 15, 16}, {0}, 0.0f, 0, 0.0f, {0}, {0}, {0},
    {0}, {0}, {0}, {0}
};
#pragma data_seg()
