#include "lisa3d.h"
#include <string.h>
#include <windows.h>
#include "../lisa_left_edges/expected_pixels.h"
#include "../lisa_gradient/expected_gradients.h"
#include "expected_direct.h"
static unsigned char framebuffer[64*64];
int main(void)
{
    LisaRasterCompositedCommand command;
    LisaRasterTexCoord uv[3];
    unsigned char *texture,*lookup;
    unsigned mode,trial,i,first,last,expected;
    uint32_t output[4];
    LisaRasterEdgeInput edge;
    LisaRasterLeftEdgeCursor cursor;
    LisaRasterPacketCursor packet_cursor;
    uint32_t direct_output[128],actual_state[24];
    const uint32_t *edge_values;
    unsigned direct_case;
    const volatile unsigned char *initial=(const volatile unsigned char *)&g_lisaRasterEdgeState;
    for(i=0;i<96;++i)if(initial[i])return 162;
    if(sizeof(LisaRasterPacketCursor)!=24 || offsetof(LisaRasterPacketCursor,remaining)!=20)return 170;
    if(Lisa_InitRasterizerBridge(64,64,8)!=1)return 159;
    texture=VirtualAlloc(0,65536,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
    lookup=VirtualAlloc(0,65536,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
    if(!texture||!lookup)return 160;
    memset(texture,42,65536);memset(lookup,42,65536);
    command.triangle.uv=uv;command.triangle.texture_page=texture;command.lookup_page=lookup;
    uv[0].u=uv[0].v=0;uv[1].u=16000;uv[1].v=2000;uv[2].u=3000;uv[2].v=16000;
    for(mode=0;mode<3;++mode)for(trial=0;trial<sizeof(triangle_coordinates)/sizeof(triangle_coordinates[0]);++trial) {
        g_lisaRasterCommandFrame=framebuffer;
        g_lisaRasterClipLeftBound=0;g_lisaRasterClipTopRow=0;g_lisaRasterClipBottomRow=64;
        g_lisaRasterClipLeftFixed=0;g_lisaRasterClipTopBound=0;
        g_lisaRasterClipRightBound=64*256;g_lisaRasterClipBottomBound=64*256;
        for(i=0;i<3;++i) {
            command.triangle.vertices[i].x8_8=triangle_coordinates[trial][i*2];
            command.triangle.vertices[i].y8_8=triangle_coordinates[trial][i*2+1];
        }
        memset(framebuffer,9,sizeof(framebuffer));
        if(mode==0) {command.triangle.opcode=18;Lisa_DrawRasterCompositedTriangle(&command);}
        else if(mode==1) {command.triangle.opcode=22;Lisa_DrawRasterWrappedUvTriangle(&command.triangle);}
        else {command.triangle.opcode=17;Lisa_DrawRasterTexturedTriangle(&command.triangle);}
        for(i=0;i<sizeof(framebuffer);++i) {
            first=triangle_pixels[mode][trial][i/64][0];last=triangle_pixels[mode][trial][i/64][1];
            expected=i%64>=first&&i%64<last?42:9;
            if(framebuffer[i]!=expected)return 161;
        }
        for(i=0;i<8;++i) {
            if(g_lisaRasterEdgeState.u_corrections[i]!=gradient_expected[mode][trial][i])return 171;
            if(g_lisaRasterEdgeState.v_corrections[i]!=gradient_expected[mode][trial][i+8])return 171;
        }
        if(g_lisaRasterGradientState.u_gradient!=gradient_expected[mode][trial][16] ||
           g_lisaRasterGradientState.v_gradient!=gradient_expected[mode][trial][17] ||
           g_lisaRasterGradientState.horizontal_denominator!=gradient_expected[mode][trial][18] ||
           g_lisaOpaqueColumnStep!=gradient_expected[mode][trial][19] ||
           g_lisaOpaqueFractionStep!=gradient_expected[mode][trial][20])return 172;
    }
    memset(&edge,0,sizeof(edge));
    edge.x0=512;edge.y0=257;edge.x1=4096;edge.y1=511;
    for(i=0;i<4;++i)output[i]=0xafafafafu;
    g_lisaRasterEdgeState.start_x=0x11223344u;g_lisaRasterEdgeState.x_step=0x55667788u;
    Lisa_BuildRasterLeftEdges(&edge,output);
    if(output[0]!=1 || output[1]!=0 || output[2]!=0xafafafafu ||
       g_lisaRasterEdgeState.start_x!=0x11223344u || g_lisaRasterEdgeState.x_step!=0x55667788u)
        return 163;
    memset(&cursor,0,sizeof(cursor));
    for(i=0;i<4;++i)output[i]=0xafafafafu;
    cursor.output=output;cursor.x16_16=0x28000u;cursor.remaining=0x80000000u;
    g_lisaRasterEdgeState.x_step=0x18000u;
    Lisa_EmitRasterLeftEdge(&cursor);
    if(output[0]!=2 || output[1]!=0xafafafafu || cursor.output!=output+1 ||
       cursor.x16_16!=0x28000u || cursor.x_integer!=4 || cursor.x_fraction!=0 ||
       cursor.integer_step!=1 || cursor.fraction_step!=0x80000000u || cursor.remaining!=0x7fffffffu)
        return 164;
    memset((void *)&g_lisaRasterEdgeState,0,sizeof(g_lisaRasterEdgeState));
    edge.x0=512;edge.y0=255;edge.x1=4096;edge.y1=65535;
    edge.u0=123;edge.v0=456;edge.u1=789;edge.v1=1023;
    Lisa_InitRasterEdgeSteps(&edge);
    if(g_lisaRasterEdgeState.u_step!=0x0000029cu)return 166;
    if(g_lisaRasterEdgeState.v_step!=0x00000239u)return 166;
    if(g_lisaRasterEdgeState.x_step!=0x00000e0eu)return 166;
    if(g_lisaRasterEdgeState.start_u!=0x00007b02u)return 166;
    if(g_lisaRasterEdgeState.start_v!=0x0001c802u)return 166;
    if(g_lisaRasterEdgeState.start_x!=0x0002000eu)return 166;
    for(i=0;i<64;++i)if(initial[i])return 167;
    for(i=0;i<8;++i) {
        g_lisaRasterEdgeState.u_corrections[i]=0x10203040u+i*3u;
        g_lisaRasterEdgeState.v_corrections[i]=0x50607080u+i*5u;
    }
    memset(&packet_cursor,0,sizeof(packet_cursor));
    for(i=0;i<4;++i)output[i]=0xafafafafu;
    packet_cursor.output=output;packet_cursor.u=0x1234u;packet_cursor.v=0x5678u;
    packet_cursor.x16_16=0x28000u;packet_cursor.remaining=0x80000000u;
    g_lisaRasterEdgeState.u_step=0x100u;g_lisaRasterEdgeState.v_step=0x200u;
    g_lisaRasterEdgeState.x_step=0x18000u;
    Lisa_EmitRasterPackets(&packet_cursor);
    if(output[0]!=0x5060c70cu)return 168;
    if(output[1]!=0x10204280u)return 168;
    if(output[2]!=0x00000002u)return 168;
    if(output[3]!=0xafafafafu || packet_cursor.output!=output+3)return 168;
    if(packet_cursor.u!=0x00001334u)return 168;
    if(packet_cursor.v!=0x00005878u)return 168;
    if(packet_cursor.x16_16!=0x00040000u)return 168;
    if(packet_cursor.correction_byte_offset!=0x00000000u)return 168;
    if(packet_cursor.remaining!=0x7fffffffu)return 168;
    edge.x0=512;edge.y0=257;edge.x1=4096;edge.y1=511;
    for(i=0;i<4;++i)output[i]=0xafafafafu;
    Lisa_BuildRasterPackets(&edge,output);
    if(output[0]!=0xafafafafu || output[1] || output[2]!=0xafafafafu)return 169;
    for(direct_case=0;direct_case<3;++direct_case) {
        memset((void *)&g_lisaRasterTriangle,0,sizeof(g_lisaRasterTriangle));
        memset((void *)&g_lisaRasterGradientState,0,sizeof(g_lisaRasterGradientState));
        memset((void *)&g_lisaRasterEdgeState,0,sizeof(g_lisaRasterEdgeState));
        memset((void *)&g_lisaRasterClipContinuation,0,sizeof(g_lisaRasterClipContinuation));
        g_lisaRasterClipContinuationRows=0;
        g_lisaOpaqueColumnStep=0;g_lisaOpaqueFractionStep=0;
        g_lisaRasterGradientState.u_gradient=direct_gradients[direct_case][0];
        g_lisaRasterGradientState.v_gradient=direct_gradients[direct_case][1];
        g_lisaRasterClipTopBound=0;g_lisaRasterClipRightBound=16384;g_lisaRasterClipBottomBound=16384;
        edge_values=direct_values[direct_case];
        memcpy(&edge,edge_values,sizeof(edge));
        for(i=0;i<128;++i)direct_output[i]=0xa5a5a5a5u;
        Lisa_BuildClippedRasterPackets(&edge,direct_output);
        if(memcmp(&edge,direct_edge[direct_case],sizeof(edge)) ||
           memcmp(direct_output,direct_output_expected[direct_case],sizeof(direct_output)))return 173;
        memcpy(actual_state,(const void *)&g_lisaRasterEdgeState,sizeof(actual_state));
        actual_state[21]-=(uint32_t)(uintptr_t)direct_output;
        if(memcmp(actual_state,direct_state[direct_case],sizeof(actual_state)) ||
           memcmp((const void *)&g_lisaRasterClipContinuation,direct_continuation[direct_case],20) ||
           g_lisaRasterClipContinuationRows!=direct_continuation[direct_case][5])return 174;
    }
    return 0;
}
