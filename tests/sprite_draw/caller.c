#include "geputget.h"
#include <stdint.h>
#include <windows.h>
extern volatile GfxSpriteRequest g_nativeSpriteRequest;
extern volatile GfxSpriteCoefficients g_nativeSpriteCoefficients;
extern volatile GfxSpriteRequest *volatile g_activeSpriteRequest;
extern const float g_nativeSpriteFixedScale;

int SpriteDrawDirectProbe(GfxSpriteHandle *handle, Point2D *position,
                         const GfxSpriteTransform *transform)
{
    int value=Gfx_DrawSpriteNative(handle,position,transform);
    volatile int completed=value;
    return completed;
}

#define Gfx_DrawSpriteNative Gfx_DrawDispatch
#define main sprite_protocol_cases
#include "../sprite_preparation/caller.c"
#undef main
#undef Gfx_DrawSpriteNative
int main(void)
{
    GfxSpriteHandle handle={0,0,0};
    Point2D position={2048,2048};
    if (g_nativeSpriteRequest.position || g_nativeSpriteRequest.handle ||
        g_nativeSpriteRequest.coefficients || g_activeSpriteRequest ||
        g_nativeSpriteCoefficients.cosine_0 || g_nativeSpriteCoefficients.sine_1 ||
        g_nativeSpriteCoefficients.sine_2 || g_nativeSpriteCoefficients.cosine_3 ||
        *(const volatile uint32_t *)&g_nativeSpriteFixedScale!=0x47800000u)
        return 151;
    if (Gfx_InstallSpriteDispatch()!=1 || g_spriteDraw!=Gfx_DrawSpriteNative)
        return 152;
    if (sprite_protocol_cases()!=0)
        return 153;
    return SpriteDrawDirectProbe(&handle,&position,0)==1 ? 0 : 154;
}
