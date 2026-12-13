/* Windows sprite request publisher; original translation unit unknown. */
#include "geputget.h"
#include "crt_float_to_integer.h"

/* The request is initialized file-backed zero data. Coefficients and the active
 * pointer are loader-zeroed storage in IGN_WIN.EXE. These globals persist;
 * position and handle pointers are borrowed for synchronous submission. */
volatile GfxSpriteRequest g_nativeSpriteRequest = {0, 0, 0};
extern volatile GfxSpriteCoefficients g_nativeSpriteCoefficients;
extern volatile GfxSpriteRequest *volatile g_activeSpriteRequest;

/* Borrowed frame after SUB ESP,4 / PUSH ESI; caller arguments are not owned. */
typedef struct GfxSpriteDrawArguments {
    void *return_address;
    GfxSpriteHandle *handle;
    Point2D *position;
    const GfxSpriteTransform *transform;
} GfxSpriteDrawArguments;
typedef struct GfxSpriteDrawFrame {
    uint32_t saved_esi;
    int32_t scale;
    GfxSpriteDrawArguments arguments;
} GfxSpriteDrawFrame;
typedef char SpriteDrawArguments16[(sizeof(GfxSpriteDrawArguments) == 16 &&
    offsetof(GfxSpriteDrawArguments, handle) == 4 &&
    offsetof(GfxSpriteDrawArguments, position) == 8 &&
    offsetof(GfxSpriteDrawArguments, transform) == 12) ? 1 : -1];
typedef char SpriteDrawFrame24[(sizeof(GfxSpriteDrawFrame) == 24 &&
    offsetof(GfxSpriteDrawFrame, scale) == 4 &&
    offsetof(GfxSpriteDrawFrame, arguments) == 8) ? 1 : -1];
typedef char SpriteDrawRequest12[(sizeof(GfxSpriteRequest) == 12 &&
    offsetof(GfxSpriteRequest, position) == 0 &&
    offsetof(GfxSpriteRequest, handle) == 4 &&
    offsetof(GfxSpriteRequest, coefficients) == 8) ? 1 : -1];
typedef char SpriteDrawCoefficients16[(sizeof(GfxSpriteCoefficients) == 16 &&
    offsetof(GfxSpriteCoefficients, cosine_0) == 0 &&
    offsetof(GfxSpriteCoefficients, sine_1) == 4 &&
    offsetof(GfxSpriteCoefficients, sine_2) == 8 &&
    offsetof(GfxSpriteCoefficients, cosine_3) == 12) ? 1 : -1];
typedef char SpriteDrawTransform8[(sizeof(GfxSpriteTransform) == 8 &&
    offsetof(GfxSpriteTransform, scale) == 0 &&
    offsetof(GfxSpriteTransform, angle_radians) == 4) ? 1 : -1];
enum {
    SPRITE_DRAW_POSITION = offsetof(GfxSpriteDrawArguments, position),
    SPRITE_DRAW_HANDLE = offsetof(GfxSpriteDrawArguments, handle),
    SPRITE_DRAW_LOCAL_BYTES = sizeof(int32_t),
    SPRITE_TRANSFORM_SCALE = offsetof(GfxSpriteTransform, scale),
    SPRITE_TRANSFORM_ANGLE = offsetof(GfxSpriteTransform, angle_radians),
    SPRITE_DRAW_SCALE = offsetof(GfxSpriteDrawFrame, scale),
    SPRITE_DRAW_TRANSFORM = offsetof(GfxSpriteDrawFrame, arguments) +
        offsetof(GfxSpriteDrawArguments, transform)
};
#pragma data_seg(".rdata$L1")
const float g_nativeSpriteFixedScale = 65536.0f; /* VA0047AED8 */
#pragma data_seg()

/**
 * @original Gfx_DrawSpriteNative (IGN_WIN.EXE @ 0x004571B0, geputget.c)
 * @fidelity EXACT
 * @notes Native request/coefficient publication; submission is a separate routine.
 */
__declspec(naked)
int Gfx_DrawSpriteNative(GfxSpriteHandle *handle, Point2D *position,
    const GfxSpriteTransform *transform) {
    /* Full frame/register/private-x87 exception; see windows_sprite_x87_matching.md.
     * Preserve argument, publication and fault order around all three real _ftol calls. */
    __asm {
        mov eax, dword ptr [esp + SPRITE_DRAW_POSITION]
        mov ecx, dword ptr [esp + SPRITE_DRAW_HANDLE]
        sub esp, SPRITE_DRAW_LOCAL_BYTES
        mov g_nativeSpriteRequest.position, eax
        mov dword ptr g_nativeSpriteRequest.coefficients, 0
        push esi
        mov g_nativeSpriteRequest.handle, ecx
        mov esi, dword ptr [esp + SPRITE_DRAW_TRANSFORM]
        test esi, esi
        je publish_request
        fld dword ptr [esi + SPRITE_TRANSFORM_SCALE]
        fmul dword ptr [g_nativeSpriteFixedScale]
        call _ftol
        fld dword ptr [esi + SPRITE_TRANSFORM_ANGLE]
        mov dword ptr [esp + SPRITE_DRAW_SCALE], eax
        fild dword ptr [esp + SPRITE_DRAW_SCALE]
        fld st(1)
        fcos
        fmul st, st(1)
        call _ftol
        mov g_nativeSpriteCoefficients.cosine_0, eax
        mov esi, eax
        fxch st(1)
        fsin
        fmulp st(1), st
        call _ftol
        mov g_nativeSpriteCoefficients.sine_1, eax
        mov g_nativeSpriteCoefficients.sine_2, eax
        mov dword ptr g_nativeSpriteRequest.coefficients, offset g_nativeSpriteCoefficients
        mov g_nativeSpriteCoefficients.cosine_3, esi
publish_request:
        mov g_activeSpriteRequest, offset g_nativeSpriteRequest
        call Gfx_SubmitSpriteRequest
        mov eax, 1
        pop esi
        add esp, SPRITE_DRAW_LOCAL_BYTES
        ret
    }
}
