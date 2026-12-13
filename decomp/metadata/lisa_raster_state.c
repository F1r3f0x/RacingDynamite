/* File-backed numeric storage for the private LISA raster records. */
#include "lisa3d.h"
typedef char RendererState_g_lisaCompositingPage[(sizeof(g_lisaCompositingPage)==4) ? 1 : -1];
typedef char RendererState_g_lisaRasterTriangle[(sizeof(g_lisaRasterTriangle)==48) ? 1 : -1];
typedef char RendererState_g_lisaOpaqueColumnStep[(sizeof(g_lisaOpaqueColumnStep)==1) ? 1 : -1];
typedef char RendererState_g_lisaOpaqueFractionStep[(sizeof(g_lisaOpaqueFractionStep)==4) ? 1 : -1];
typedef char RendererState_g_lisaOpaqueTexturePage[(sizeof(g_lisaOpaqueTexturePage)==4) ? 1 : -1];
typedef char RendererState_g_lisaRasterGradientState[(sizeof(g_lisaRasterGradientState)==20) ? 1 : -1];
typedef char RendererState_g_lisaRasterEdgeState[(sizeof(g_lisaRasterEdgeState)==96) ? 1 : -1];
typedef char RendererState_g_lisaRasterClipContinuation[(sizeof(g_lisaRasterClipContinuation)==20) ? 1 : -1];
typedef char RendererState_g_lisaRasterClipContinuationRows[(sizeof(g_lisaRasterClipContinuationRows)==4) ? 1 : -1];
#pragma data_seg(".ignrend")
unsigned int Ignition_LisaRasterState[51] = {0};
#pragma data_seg()
