#include "renderer.h"
#include <stdint.h>
#define main sprite_protocol_cases
#include "../sprite_preparation/caller.c"
#undef main
int main(void)
{
    uintptr_t state=(uintptr_t)&g_spriteBlitSource;
    if ((uintptr_t)&g_spriteBlitWidth!=state+4 ||
        (uintptr_t)&g_spriteBlitHeight!=state+8 ||
        (uintptr_t)&g_transformedSpriteInput!=state+12 ||
        (uintptr_t)&g_triangleViewportFramebuffer!=(uintptr_t)&g_triangleViewportState+36)
        return 148;
    if (g_spriteBlitSource || g_spriteBlitWidth || g_spriteBlitHeight ||
        g_transformedSpriteInput.unused_0 || g_transformedSpriteInput.prepared ||
        g_transformedSpriteInput.coefficients || g_transformedSpriteInput.position_x ||
        g_transformedSpriteInput.position_y)
        return 149;
    return sprite_protocol_cases();
}
