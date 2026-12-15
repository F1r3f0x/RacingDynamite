#include "lisa3d.h"
#include "expected.h"
#define main batch_protocol_case
#include "../lisa_batch/caller.c"
#undef main
extern void Lisa_EmitPolygon4C2E0(void);
extern void Lisa_EmitPolygon4DC60(void);
extern void Lisa_EmitPolygon4E1B0(void);
extern void Lisa_EmitPolygon4D550(void);
extern void Lisa_EmitPolygon4E900(void);
extern void Lisa_EmitPolygon4C610(void);
typedef void (*Handler)(void);
static Handler roles[7]={Lisa_EmitPolygon4C2E0,Lisa_EmitPolygon4DC60,
    Lisa_EmitTexturedPolygonBatch,Lisa_EmitPolygon4E1B0,Lisa_EmitPolygon4D550,
    Lisa_EmitPolygon4E900,Lisa_EmitPolygon4C610};
static LisaCamera selection_camera;
static LisaDepthCommand empty_command[1];
static uint32_t empty_packets[2];
static int selection_cases(void)
{
    Handler saved[24];
    const SelectorCase *test;
    unsigned trial,i;
    for(i=0;i<24;++i)saved[i]=g_lisaScenePolygonDispatch[i];
    for(trial=0;trial<sizeof(selector_cases)/sizeof(selector_cases[0]);++trial) {
        test=selector_cases+trial;
        for(i=0;i<24;++i)g_lisaScenePolygonDispatch[i]=(Handler)(uintptr_t)(0xabad0000u+i);
        selection_camera.depth_bias=(int32_t)test->depth;
        selection_camera.render_pass_options[8]=(int32_t)test->batch;
        selection_camera.visible_object_count=0;
        selection_camera.depth_command_count=0x11112222;
        selection_camera.secondary_command_count=0x33334444;
        g_lisaCamera=&selection_camera;
        g_lisaDepthCommands=empty_command;
        g_lisaRasterPacketStorage=(uint8_t *)empty_packets;
        g_lisaTextureExpansionMode=(int32_t)test->expanded;
        g_lisaSceneResetState=(int32_t)test->reset;
        g_lisaSceneDepthQuarter=0x12345678;
        g_lisaSceneDepthRemainder=(int32_t)0x9abcdef0u;
        if(Lisa_RenderVisibleSubmeshes()!=0)return 180;
        if((uint32_t)g_lisaSceneDepthQuarter!=test->quarter ||
           (uint32_t)g_lisaSceneDepthRemainder!=test->remainder)return 181;
        if(g_lisaScenePolygonDispatch[17]!=roles[test->role17] ||
           g_lisaScenePolygonDispatch[21]!=roles[test->role21])return 182;
        if(selection_camera.depth_command_count || selection_camera.secondary_command_count)return 183;
        for(i=0;i<24;++i)if(i!=17&&i!=21&&
            g_lisaScenePolygonDispatch[i]!=(Handler)(uintptr_t)(0xabad0000u+i))return 184;
        if(empty_command[0].packet)return 185;
    }
    for(i=0;i<24;++i)g_lisaScenePolygonDispatch[i]=saved[i];
    return 0;
}
int main(void)
{
    int result=selection_cases();
    if(result)return result;
    return batch_protocol_case();
}
