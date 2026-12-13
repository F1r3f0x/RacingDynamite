#ifndef IGNITION_RENDERER_INTEGER_EDGES_H
#define IGNITION_RENDERER_INTEGER_EDGES_H

/* Two operand-backed views within the original initialized renderer state. */
typedef struct GfxIntegerEdgeState {
    int initial_u, initial_v;
    int step_u, step_v;
    unsigned int intervening_word;
    int initial_x, step_x;
} GfxIntegerEdgeState;

extern volatile GfxIntegerEdgeState g_triangleIntegerEdge;
extern volatile GfxIntegerEdgeState g_triangleClippedIntegerEdge;

#endif
