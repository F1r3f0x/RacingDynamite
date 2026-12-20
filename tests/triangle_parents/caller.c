#include "renderer.h"
#include "geputget.h"
#include <stdint.h>
#include <string.h>
#include <windows.h>
#define main triangle_protocol_cases
#include "../raster_gradients/caller.c"
#undef main
#define main sprite_protocol_cases
#include "../sprite_preparation/caller.c"
#undef main

static int draw_list_cases(void)
{
    int points[3][2];
    unsigned int attrs[8], batch[5], list[4];
    unsigned char *texture;
    unsigned i, trial, first, last, expected;
    int shift;
    texture=VirtualAlloc(0,65536,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
    if (!texture) return 150;
    memset(texture,42,65536);
    Gfx_InitSpriteWorkspacePrimary();
    Gfx_SpriteConfigureNative(framebuffer,64,64,64,8);
    if (Gfx_InstallSpriteDispatch()!=1) return 151;
    attrs[0]=(unsigned int)(uintptr_t)texture;attrs[1]=0;
    attrs[2]=attrs[3]=attrs[5]=attrs[6]=0;
    attrs[4]=attrs[7]=65536;
    for(i=0;i<3;++i)batch[i]=(unsigned int)(uintptr_t)points[i];
    batch[3]=(unsigned int)(uintptr_t)attrs;batch[4]=0;
    list[0]=7;list[1]=(unsigned int)(uintptr_t)batch;list[2]=list[3]=0;
    for(trial=0;trial<3;++trial) {
        shift=trial==0 ? 0 : (trial==1 ? -24 : 40);
        points[0][0]=(8+shift)*256;points[0][1]=8*256;
        points[1][0]=(40+shift)*256;points[1][1]=20*256;
        points[2][0]=(16+shift)*256;points[2][1]=48*256;
        memset(framebuffer,9,sizeof(framebuffer));
        if (Gfx_DrawListDispatch(list)!=1) return 152;
        if (g_triangleTextureGradients.texture_u!=566767u ||
            g_triangleTextureGradients.texture_v!=4294797273u) return 133;
        for(i=0;i<sizeof(framebuffer);++i) {
            first=original_triangle_rows[trial][i/64][0];
            last=original_triangle_rows[trial][i/64][1];
            expected=i%64>=first && i%64<last ? 42 : 9;
            if(framebuffer[i]!=expected) return 135;
        }
    }
    return 0;
}
static int initial_packets_zero(void)
{
    const volatile unsigned char *packets[4];
    unsigned i,j;
    packets[0]=(const volatile unsigned char *)&g_triangleOrdinaryPacket;
    packets[1]=(const volatile unsigned char *)&g_triangleClippedPacket;
    packets[2]=(const volatile unsigned char *)&g_triangleWorkspaceAOrdinaryPacket;
    packets[3]=(const volatile unsigned char *)&g_triangleWorkspaceAClippedPacket;
    for(i=0;i<4;++i)for(j=0;j<32;++j)if(packets[i][j])return 0;
    return !g_triangleRasterTexture && !g_triangleRasterCursor &&
        !g_triangleRasterMinimumX && !g_triangleRasterMaximumX &&
        !g_triangleWorkspaceARasterTexture && !g_triangleWorkspaceARasterCursor &&
        !g_triangleWorkspaceARasterMinimumX && !g_triangleWorkspaceARasterMaximumX;
}
int main(void)
{
    int result;
    if(!initial_packets_zero()) return 155;
    result=triangle_protocol_cases();
    if(result) return result;
    result=sprite_protocol_cases();
    if(result) return result;
    return draw_list_cases();
}
