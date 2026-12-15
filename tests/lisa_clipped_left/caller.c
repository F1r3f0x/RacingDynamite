#include "lisa3d.h"
#include <string.h>
#include <windows.h>
#include "../lisa_left_edges/expected_pixels.h"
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
    const volatile unsigned char *initial=(const volatile unsigned char *)&g_lisaRasterEdgeState;
    for(i=0;i<96;++i)if(initial[i])return 162;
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
    memset(&cursor,0,sizeof(cursor));
    for(i=0;i<4;++i)output[i]=0xafafafafu;
    cursor.output=output;cursor.x16_16=0x28000u;cursor.remaining=0x80000000u;
    g_lisaRasterEdgeState.x_step=0x18000u;g_lisaRasterClipLeftBound=(int32_t)0x80000000u;
    Lisa_EmitClippedRasterLeftEdge(&cursor);
    if(output[0]!=0x80000000u || output[1]!=0xafafafafu || cursor.output!=output+1 ||
       cursor.x16_16!=0x28000u || cursor.x_integer!=4 || cursor.x_fraction!=0 ||
       cursor.integer_step!=1 || cursor.fraction_step!=0x80000000u || cursor.remaining!=0x7fffffffu)
        return 165;
    return 0;
}
