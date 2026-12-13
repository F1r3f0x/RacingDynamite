/* Numeric producer for the authenticated initialized renderer span. */
#include "renderer.h"
#include "renderer_integer_edges.h"
typedef char RendererStateWord4[(sizeof(unsigned int)==4 && sizeof(void *)==4) ? 1 : -1];
typedef char RendererState_g_triangleSpanByteStepStorage[(sizeof(g_triangleSpanByteStepStorage)==4) ? 1 : -1];
typedef char RendererState_g_triangleSpanPackedStep[(sizeof(g_triangleSpanPackedStep)==4) ? 1 : -1];
typedef char RendererState_g_triangleSpanTextureWord[(sizeof(g_triangleSpanTextureWord)==4) ? 1 : -1];
typedef char RendererState_g_triangleSpanLookupWord[(sizeof(g_triangleSpanLookupWord)==4) ? 1 : -1];
typedef char RendererState_g_triangleSpanLeftSampleStorage[(sizeof(g_triangleSpanLeftSampleStorage)==4) ? 1 : -1];
typedef char RendererState_g_triangleVertices[(sizeof(g_triangleVertices)==48) ? 1 : -1];
typedef char RendererState_g_triangleTextureGradients[(sizeof(g_triangleTextureGradients)==8) ? 1 : -1];
typedef char RendererState_g_triangleEdgeUCorrections[(sizeof(g_triangleEdgeUCorrections)==32) ? 1 : -1];
typedef char RendererState_g_triangleEdgeVCorrections[(sizeof(g_triangleEdgeVCorrections)==32) ? 1 : -1];
typedef char RendererState_g_triangleGradientScratch[(sizeof(g_triangleGradientScratch)==32) ? 1 : -1];
typedef char RendererState_g_triangleEdgeSteps[(sizeof(g_triangleEdgeSteps)==32) ? 1 : -1];
typedef char RendererState_g_triangleEdgeSplit[(sizeof(g_triangleEdgeSplit)==20) ? 1 : -1];
typedef char RendererState_g_triangleEdgeContinuation[(sizeof(g_triangleEdgeContinuation)==16) ? 1 : -1];
typedef char RendererState_g_triangleSpanWorkspaceAByteStep[(sizeof(g_triangleSpanWorkspaceAByteStep)==4) ? 1 : -1];
typedef char RendererState_g_triangleSpanWorkspaceAPackedStep[(sizeof(g_triangleSpanWorkspaceAPackedStep)==4) ? 1 : -1];
typedef char RendererState_g_triangleSpanWorkspaceATextureWord[(sizeof(g_triangleSpanWorkspaceATextureWord)==4) ? 1 : -1];
typedef char RendererState_g_triangleSpanWorkspaceALeftSample[(sizeof(g_triangleSpanWorkspaceALeftSample)==4) ? 1 : -1];
typedef char RendererState_g_triangleIntegerEdge[(sizeof(g_triangleIntegerEdge)==28) ? 1 : -1];
typedef char RendererState_g_triangleClippedIntegerEdge[(sizeof(g_triangleClippedIntegerEdge)==28) ? 1 : -1];
#pragma data_seg(".ignrend")
unsigned int Ignition_RendererInitializedState[108] = {0};
#pragma data_seg()
