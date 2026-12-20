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
    GfxTriangleEdgePacket edge = {512,100,1000,2000,128,256,100000,200000};
    g_triangleViewportState.clip_top_fixed = 0;
    g_triangleViewportState.clip_bottom_fixed = 16384;
    g_triangleViewportState.clip_right_fixed = 16384;
    g_triangleEdgeSplit.active = 0x55;
    Gfx_ClipAndSplitTriangleEdge(&edge);
    if (g_triangleEdgeSplit.active != 0 || edge.x0 != 512 || edge.y0 != 100 ||
        edge.x1 != 1000 || edge.y1 != 2000 || edge.texture_u0 != 128u ||
        edge.texture_v0 != 256u || edge.texture_u1 != 100000u || edge.texture_v1 != 200000u)
        ExitProcess(137);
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
