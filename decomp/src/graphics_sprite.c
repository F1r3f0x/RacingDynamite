/* Windows sprite request publisher; original translation unit unknown. */
#include "geputget.h"
#include "crt_float_to_integer.h"
#include <math.h>
#pragma intrinsic(cos, sin)

volatile GfxSpriteRequest g_nativeSpriteRequest = {0, 0, 0};
extern volatile GfxSpriteCoefficients g_nativeSpriteCoefficients;
extern volatile GfxSpriteRequest *volatile g_activeSpriteRequest;
#pragma data_seg(".rdata$L1")
const float g_nativeSpriteFixedScale = 65536.0f; /* VA0047AED8 */
#pragma data_seg()

typedef char SpriteDrawRequest12[(sizeof(GfxSpriteRequest) == 12 &&
    offsetof(GfxSpriteRequest, position) == 0 && offsetof(GfxSpriteRequest, handle) == 4 &&
    offsetof(GfxSpriteRequest, coefficients) == 8) ? 1 : -1];
typedef char SpriteDrawCoefficients16[(sizeof(GfxSpriteCoefficients) == 16 &&
    offsetof(GfxSpriteCoefficients, cosine_0) == 0 && offsetof(GfxSpriteCoefficients, sine_1) == 4 &&
    offsetof(GfxSpriteCoefficients, sine_2) == 8 && offsetof(GfxSpriteCoefficients, cosine_3) == 12) ? 1 : -1];
typedef char SpriteDrawTransform8[(sizeof(GfxSpriteTransform) == 8 &&
    offsetof(GfxSpriteTransform, scale) == 0 && offsetof(GfxSpriteTransform, angle_radians) == 4) ? 1 : -1];

/* @original Gfx_DrawSpriteNative (IGN_WIN.EXE @ 0x004571B0, geputget.c) */
int Gfx_DrawSpriteNative(GfxSpriteHandle *handle, Point2D *position,
    const GfxSpriteTransform *transform)
{
    const volatile GfxSpriteTransform *live = transform;
    volatile int32_t scale;
    volatile double angle;
    int32_t cosine, sine;

    g_nativeSpriteRequest.position = position;
    g_nativeSpriteRequest.coefficients = 0;
    g_nativeSpriteRequest.handle = handle;
    if (live) {
        scale = (int32_t)(__int64)((double)live->scale *
            (double)*(const volatile float *)&g_nativeSpriteFixedScale);
        angle = (double)live->angle_radians;
        cosine = (int32_t)(__int64)(cos(angle) * (double)scale);
        g_nativeSpriteCoefficients.cosine_0 = cosine;
        sine = (int32_t)(__int64)(sin(angle) * (double)scale);
        g_nativeSpriteCoefficients.sine_1 = sine;
        g_nativeSpriteCoefficients.sine_2 = sine;
        g_nativeSpriteRequest.coefficients = (const GfxSpriteCoefficients *)&g_nativeSpriteCoefficients;
        g_nativeSpriteCoefficients.cosine_3 = cosine;
    }
    g_activeSpriteRequest = &g_nativeSpriteRequest;
    Gfx_SubmitSpriteRequest();
    return 1;
}
