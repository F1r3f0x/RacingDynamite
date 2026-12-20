#include "renderer.h"
#include "geputget.h"
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <windows.h>
#include "../raster_gradients/expected_pixels.h"

static uint8_t framebuffer[64*64];
static int changed;

static void draw_triangle(int workspace, int shift, const uint8_t *texture, const uint8_t *lookup)
{
    GfxTexturedTrianglePacket triangle;
    unsigned i;

    memset(&triangle,0,sizeof(triangle));
    memset(framebuffer,9,sizeof(framebuffer));
    triangle.x0=(8+shift)*256;
    triangle.y0=8*256;
    triangle.x1=(40+shift)*256;
    triangle.y1=20*256;
    triangle.x2=(16+shift)*256;
    triangle.y2=48*256;
    triangle.texture_u1=0x10000;
    triangle.texture_v2=0x10000;
    triangle.texture=(uint8_t *)texture;
    triangle.lookup=(uint8_t *)lookup;
    /* Enter the public adapter so it prepares the clipped child's shared state. */
    if (workspace)
        Gfx_RasterizeWorkspaceATriangle(&triangle);
    else
        Gfx_RasterizeTexturedTriangle(&triangle);
    if (g_triangleTextureGradients.texture_u != 566767u ||
        g_triangleTextureGradients.texture_v != 4294797273u)
        ExitProcess(133);
    changed=0;
    for (i=0;i<sizeof(framebuffer);++i) {
        if (framebuffer[i]!=9)
            ++changed;
    }
    if (!changed)
        ExitProcess(132);
    for (i=0;i<sizeof(framebuffer);++i) {
        unsigned trial=shift==0 ? 0 : (shift<0 ? 1 : 2);
        unsigned first=original_triangle_rows[trial][i/64][0];
        unsigned last=original_triangle_rows[trial][i/64][1];
        unsigned expected=i%64>=first && i%64<last ? 42 : 9;
        if (framebuffer[i]!=expected)
            ExitProcess(135);
    }
}

static int caught(EXCEPTION_POINTERS *details)
{
    fprintf(stderr,"Triangle exception %08lx at %p\n",
            details->ExceptionRecord->ExceptionCode,details->ExceptionRecord->ExceptionAddress);
    fflush(stderr);
    return EXCEPTION_EXECUTE_HANDLER;
}

int main(void)
{
    uint8_t *texture=VirtualAlloc(NULL,65536,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);
    uint8_t *lookup=VirtualAlloc(NULL,65536,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);
    unsigned i;
    struct { GfxTriangleEdgeBufferHeader header; GfxTriangleSpanEdgeRecord records[32]; } output;
    GfxTriangleEdgePacket edge = {512,256,1024,768,0,0,0,0};
    GfxTriangleEdgeEmission emission;
    memset(&output,0,sizeof(output));
    g_triangleEdgeSteps.texture_u_step=65536;
    g_triangleEdgeSteps.texture_v_step=131072;
    g_triangleEdgeSteps.x_step=32768;
    for(i=0;i<8;++i) {
        g_triangleEdgeUCorrections[i]=0;
        g_triangleEdgeVCorrections[i]=0;
    }
    emission.texture_v=0x20000;
    emission.texture_u=0x30000;
    emission.x=0x40000;
    emission.output=output.records;
    emission.count=2;
    Gfx_EmitRawTriangleEdgeRecords(&emission);
    if (output.records[0].texture_u!=3 || output.records[0].texture_v!=2 || output.records[0].x!=4 ||
        output.records[1].texture_u!=4 || output.records[1].texture_v!=4 || output.records[1].x!=4 ||
        emission.output!=output.records+2 || emission.count!=0 || emission.texture_u!=0x50000 ||
        emission.texture_v!=0x60000 || emission.x!=0x50000)
        ExitProcess(138);
    emission.texture_v=0x20000;
    emission.texture_u=0x30000;
    emission.x=0x40000;
    emission.output=output.records;
    emission.count=2;
    Gfx_EmitCorrectedTriangleEdgeRecords(&emission);
    if (output.records[0].texture_u!=768 || output.records[0].texture_v!=512 || output.records[0].x!=4 ||
        output.records[1].texture_u!=1024 || output.records[1].texture_v!=1024 || output.records[1].x!=4 ||
        emission.output!=output.records+2 || emission.count!=0 || emission.texture_u!=0x50000 ||
        emission.texture_v!=0x60000 || emission.x!=0x50000)
        ExitProcess(139);
    g_triangleViewportState.clip_top_fixed=0;
    g_triangleViewportState.clip_bottom_fixed=16384;
    g_triangleViewportState.clip_right_fixed=16384;
    Gfx_BuildRawTriangleEdge(&edge,&output.header);
    if (output.header.start_y!=1 || output.header.count!=2)
        ExitProcess(140);
    Gfx_BuildCorrectedTriangleEdge(&edge,&output.header);
    if (output.header.start_y!=1 || output.header.count!=2)
        ExitProcess(141);
    Gfx_BuildClippedRawTriangleEdge(&edge,&output.header);
    if (output.header.start_y!=1 || output.header.count!=2)
        ExitProcess(142);
    Gfx_BuildClippedCorrectedTriangleEdge(&edge,&output.header);
    if (output.header.start_y!=1 || output.header.count!=2)
        ExitProcess(143);
    if (!texture||!lookup)
        return 130;
    memset(texture,42,65536);
    for(i=0;i<65536;++i)
        lookup[i]=(uint8_t)(i>>8);
    Gfx_InitSpriteWorkspacePrimary();
    Gfx_InitSpriteWorkspaceSecondary();
    Gfx_SpriteConfigureNative(framebuffer,64,64,64,8);
    memset(framebuffer,9,sizeof(framebuffer));
    __try {
        draw_triangle(0,0,texture,lookup);
        draw_triangle(0,-24,texture,lookup);
        draw_triangle(0,40,texture,lookup);
        draw_triangle(1,0,texture,lookup);
        draw_triangle(1,-24,texture,lookup);
        draw_triangle(1,40,texture,lookup);
    } __except(caught(GetExceptionInformation())) {
        return 131;
    }
    if (!changed)
        return 132;
    return 0;
}
