/* File-backed shaded command, state and 600 scanline records. */
#include "lisa3d.h"
typedef char RendererState_g_lisaShadedTrianglePacket[(sizeof(g_lisaShadedTrianglePacket)==56) ? 1 : -1];
typedef char RendererState_g_lisaShadedTriangleWork[(sizeof(g_lisaShadedTriangleWork)==108) ? 1 : -1];
typedef char RendererState_g_lisaShadedTriangleRows[(sizeof(g_lisaShadedTriangleRows)==9600) ? 1 : -1];
#pragma data_seg(".ignrend")
unsigned int Ignition_LisaShadedState[2441] = {0};
#pragma data_seg()
