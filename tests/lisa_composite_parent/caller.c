#include "lisa3d.h"
#include "menu.h"
#include <string.h>
#include <windows.h>
#include "../lisa_left_edges/expected_pixels.h"
#include "../lisa_gradient/expected_gradients.h"
static unsigned char framebuffer[64*64];
int main(void)
{
    LisaRasterCompositedCommand command;
    LisaRasterTexCoord uv[3];
    MenuRasterContext context;
    const void *list[3];
    unsigned char *texture,*lookup;
    unsigned trial,repeat,i,first,last,expected;
    const volatile unsigned char *initial=(const volatile unsigned char *)&g_lisaRasterEdgeState;
    for(i=0;i<96;++i)if(initial[i])return 202;
    if(Lisa_InitRasterizerBridge(64,64,8)!=1)return 203;
    texture=VirtualAlloc(0,65536,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
    lookup=VirtualAlloc(0,65536,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
    if(!texture||!lookup)return 204;
    memset(texture,42,65536);memset(lookup,42,65536);
    memset(&context,0,sizeof(context));
    context.command_list=(int32_t)(uintptr_t)list;
    context.framebuffer=framebuffer;context.lookup=lookup;
    context.right=context.bottom=63;
    command.triangle.opcode=18;command.triangle.uv=uv;
    command.triangle.texture_page=texture;command.lookup_page=lookup;
    uv[0].u=uv[0].v=0;uv[1].u=16000;uv[1].v=2000;uv[2].u=3000;uv[2].v=16000;
    for(trial=0;trial<sizeof(triangle_coordinates)/sizeof(triangle_coordinates[0]);++trial) {
        for(i=0;i<3;++i) {
            command.triangle.vertices[i].x8_8=triangle_coordinates[trial][i*2];
            command.triangle.vertices[i].y8_8=triangle_coordinates[trial][i*2+1];
        }
        for(repeat=0;repeat<2;++repeat) {
            list[0]=&command;list[1]=repeat?&command:0;list[2]=0;
            memset(framebuffer,9,sizeof(framebuffer));
            if(Menu_ExecuteRasterCommands(&context)!=0)return 205;
            for(i=0;i<sizeof(framebuffer);++i) {
                first=triangle_pixels[0][trial][i/64][0];last=triangle_pixels[0][trial][i/64][1];
                expected=i%64>=first&&i%64<last?42:9;
                if(framebuffer[i]!=expected)return 201;
            }
            for(i=0;i<8;++i) {
                if(g_lisaRasterEdgeState.u_corrections[i]!=gradient_expected[0][trial][i] ||
                   g_lisaRasterEdgeState.v_corrections[i]!=gradient_expected[0][trial][i+8])return 206;
            }
            if(g_lisaRasterGradientState.u_gradient!=gradient_expected[0][trial][16] ||
               g_lisaRasterGradientState.v_gradient!=gradient_expected[0][trial][17] ||
               g_lisaRasterGradientState.horizontal_denominator!=gradient_expected[0][trial][18] ||
               g_lisaOpaqueColumnStep!=gradient_expected[0][trial][19] ||
               g_lisaOpaqueFractionStep!=gradient_expected[0][trial][20])return 207;
        }
    }
    if(!VirtualFree(texture,0,MEM_RELEASE) || !VirtualFree(lookup,0,MEM_RELEASE))return 208;
    return 0;
}
