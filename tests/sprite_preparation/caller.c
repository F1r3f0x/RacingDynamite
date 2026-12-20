#include "renderer.h"
#include "geputget.h"
#include <stdint.h>
#include <string.h>
#include <windows.h>
extern const unsigned char *volatile g_spriteRenderLookup;
static unsigned char pixels[64*64];
int main(void)
{
    unsigned char *texture=VirtualAlloc(0,65536,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
    unsigned char *lookup=VirtualAlloc(0,65536,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
    GfxSpriteHandle handle={0,0,0};
    Point2D position={2048,2048};
    GfxSpriteTransform transform={1.0f,0.0f};
    unsigned i,changed;
    if (!texture || !lookup) return 130;
    memset(texture,42,65536);
    for(i=0;i<65536;++i)lookup[i]=(unsigned char)((i>>8)+(i&255));
    for(i=0;i<16;++i)g_nativeSpriteDefault.words[i]=0;
    g_nativeSpriteDefault.words[1]=4;
    g_nativeSpriteDefault.words[2]=3;
    g_nativeSpriteDefault.words[4]=(uint32_t)(uintptr_t)texture;
    g_spriteRenderLookup=lookup;
    Gfx_InitSpriteWorkspacePrimary();
    Gfx_InitSpriteWorkspaceSecondary();
    Gfx_SpriteConfigureNative(pixels,64,64,64,8);
    memset(pixels,9,sizeof(pixels));
    if (Gfx_DrawSpriteNative(&handle,&position,0)!=1 ||
        g_spritePreparedStorage[0]!=0 || g_spritePreparedStorage[1]!=0 ||
        g_spritePreparedStorage[2]!=0 || g_spritePreparedStorage[3]!=0 ||
        g_spritePreparedStorage[4]!=1024 || g_spritePreparedStorage[5]!=768 ||
        g_spritePreparedStorage[6]!=(uint32_t)(uintptr_t)texture ||
        g_spritePreparedStorage[7]!=(uint32_t)(uintptr_t)lookup)
        ExitProcess(144);
    for(i=0;i<sizeof(pixels);++i) {
        unsigned inside=i/64>=8 && i/64<11 && i%64>=8 && i%64<12;
        if (pixels[i]!=(inside?51:9)) ExitProcess(146);
    }
    memset(pixels,9,sizeof(pixels));
    if (Gfx_DrawSpriteNative(&handle,&position,&transform)!=1 ||
        g_transformedSpriteScratch.param_u0!=0 ||
        g_transformedSpriteScratch.param_v0!=752 ||
        g_transformedSpriteScratch.param_u1!=0 ||
        g_transformedSpriteScratch.param_v1!=1008 ||
        g_transformedSpriteScratch.corner0_x!=2048 || g_transformedSpriteScratch.corner0_y!=2048 ||
        g_transformedSpriteScratch.corner1_x!=3056 || g_transformedSpriteScratch.corner1_y!=2048 ||
        g_transformedSpriteScratch.corner2_x!=2048 || g_transformedSpriteScratch.corner2_y!=2800 ||
        g_transformedSpriteScratch.corner3_x!=3056 || g_transformedSpriteScratch.corner3_y!=2800)
        ExitProcess(145);
    changed=0;
    for(i=0;i<sizeof(pixels);++i)if(pixels[i]!=9)++changed;
    if(!changed) return 147;
    return 0;
}
