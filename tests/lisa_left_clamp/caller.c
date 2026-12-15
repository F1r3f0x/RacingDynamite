#include "lisa3d.h"
#include <string.h>
#include <windows.h>
#include "expected_pixels.h"
static unsigned char framebuffer[64*64];
int main(void)
{
    LisaRasterEdgeInput edge;
    LisaRasterTexturedCommand command;
    LisaRasterTexCoord uv[3];
    unsigned char *texture;
    unsigned trial,i,first,last,expected;
    if(g_lisaRasterClipRightBound) return 155;
    memset(&edge,0,sizeof(edge));
    edge.x1=1000;g_lisaRasterClipRightBound=640;
    Lisa_ClipRasterLeftEdgeAtRightBoundary(&edge);
    if(edge.x1!=640) return 156;
    edge.x1=640;
    Lisa_ClipRasterLeftEdgeAtRightBoundary(&edge);
    if(edge.x1!=640) return 157;
    edge.x1=(uint32_t)-2147483647-1u;
    Lisa_ClipRasterLeftEdgeAtRightBoundary(&edge);
    if(edge.x1!=0x80000000u) return 158;
    if(Lisa_InitRasterizerBridge(64,64,8)!=1) return 159;
    texture=VirtualAlloc(0,65536,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
    if(!texture) return 160;
    memset(texture,42,65536);
    command.opcode=17;command.uv=uv;command.texture_page=texture;
    uv[0].u=uv[0].v=0;uv[1].u=16000;uv[1].v=2000;
    uv[2].u=3000;uv[2].v=16000;
    for(trial=0;trial<sizeof(triangle_coordinates)/sizeof(triangle_coordinates[0]);++trial) {
        g_lisaRasterCommandFrame=framebuffer;
        g_lisaRasterClipLeftBound=0;g_lisaRasterClipTopRow=0;g_lisaRasterClipBottomRow=64;
        g_lisaRasterClipLeftFixed=0;g_lisaRasterClipTopBound=0;
        g_lisaRasterClipRightBound=64*256;g_lisaRasterClipBottomBound=64*256;
        for(i=0;i<3;++i) {
            command.vertices[i].x8_8=triangle_coordinates[trial][i*2];
            command.vertices[i].y8_8=triangle_coordinates[trial][i*2+1];
        }
        memset(framebuffer,9,sizeof(framebuffer));
        Lisa_DrawRasterTexturedTriangle(&command);
        for(i=0;i<sizeof(framebuffer);++i) {
            first=triangle_pixels[trial][i/64][0];last=triangle_pixels[trial][i/64][1];
            expected=i%64>=first && i%64<last ? 42 : 9;
            if(framebuffer[i]!=expected) return 161;
        }
    }
    return 0;
}
