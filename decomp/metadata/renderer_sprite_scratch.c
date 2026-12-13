/* Authenticated original initialized state; observed span, not an allocation bound. */
#include "renderer.h"
#include <stddef.h>
typedef char RendererState_g_transformedSpriteScratch[(sizeof(g_transformedSpriteScratch)==116) ? 1 : -1];
#pragma data_seg(".ignrend")
GfxTransformedSpriteScratch Ignition_TransformedSpriteScratch = {0};
#pragma data_seg()
