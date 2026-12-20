#ifndef IGNITION_TRACK_SPLINE_LOAD_H
#define IGNITION_TRACK_SPLINE_LOAD_H
#include <stdint.h>
#include <stddef.h>
#pragma pack(push, 1)
/* Dynamic record size is the original calloc operand, not a static capacity. */
typedef struct TrackSplineNode {
    uint8_t kind, tag;
    int32_t x, y, z, end_x, end_y, end_z;
    int32_t inset_x, inset_z, end_inset_x, end_inset_z;
    float heading[8];
    uint8_t split;
} TrackSplineNode;
#pragma pack(pop)
#pragma pack(push, 4)
typedef union TrackSplineTuningValue {
    double value;
    struct { uint32_t low, high; } words;
} TrackSplineTuningValue;
typedef struct TrackSplineModelTuning { TrackSplineTuningValue values[9]; } TrackSplineModelTuning;
#pragma pack(pop)
typedef char TrackSplineNode75[(sizeof(TrackSplineNode)==75 && offsetof(TrackSplineNode,x)==2 && offsetof(TrackSplineNode,end_z)==22 && offsetof(TrackSplineNode,heading)==42 && offsetof(TrackSplineNode,split)==74)?1:-1];
typedef char TrackSplineTuning72[(sizeof(TrackSplineModelTuning)==72 && sizeof(TrackSplineTuningValue)==8)?1:-1];
/* Known eleven-row numeric view; native indexing remains unchecked. */
extern TrackSplineModelTuning g_trackSplineModelTuning[11];
extern const double g_trackSplineDifficultyScaleA;
extern const double g_trackSplineDifficultyScaleB;
extern const double g_trackSplineInsetRadius;
extern char g_trackSplineTriPathFormat[16];
/* Physical backing belongs to windows_zero_fill. No filename bound is inferred. */
extern volatile int16_t g_trackSplineOrder[7];
extern char g_trackSplineFileName[];
extern uint8_t *g_trackSplineMarkerCursor;
extern uint8_t *g_trackSplineNodeCursor;
extern uint32_t g_trackSplineTriByteSize;
extern uint8_t **g_trackSplineTriLookup;
extern uint8_t *g_trackSplineTriData;
extern int32_t g_trackSplinePreviousX;
extern int32_t g_trackSplinePreviousZ;
int32_t Race_LoadTrackSplines(void);
#endif
