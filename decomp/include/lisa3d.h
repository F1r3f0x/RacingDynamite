#ifndef LISA3D_H
#define LISA3D_H

#include <stddef.h>
#include <stdint.h>
#include "raster_context.h"

/* Independently recovered Windows byte layout; unknown option meanings are opaque. */
#pragma pack(push, 4)
typedef union LisaCameraAngle {
    double value;
    uint32_t words[2];
} LisaCameraAngle;

typedef struct LisaCamera {
    double position[3];
    LisaCameraAngle rotation[3];
    double zoom;
    int32_t render_pass_options[9];
    int32_t transformed_vertex_count;
    int32_t visible_object_count;
    int32_t unclassified_64;
    int32_t depth_command_count;
    int32_t secondary_command_count;
    int32_t target_position[3];
    int32_t target_roll;
    int32_t projection_scale_x;
    int32_t projection_scale_y;
    int32_t depth_bias;
    int32_t unclassified_settings[4];
    int32_t screen_center_x;
    int32_t screen_center_y;
    int32_t projection_mode;
} LisaCamera;

typedef char LisaCameraSize[(sizeof(LisaCamera) == 168) ? 1 : -1];
typedef char LisaCameraBatchOption58[(offsetof(LisaCamera, render_pass_options) + 8*sizeof(int32_t) == 0x58) ? 1 : -1];
typedef char LisaCameraDepthBias88[(offsetof(LisaCamera, depth_bias) == 0x88) ? 1 : -1];
typedef char LisaCameraDepthCount68[(offsetof(LisaCamera, depth_command_count) == 0x68) ? 1 : -1];
typedef char LisaCameraSecondaryCount6C[(offsetof(LisaCamera, secondary_command_count) == 0x6c) ? 1 : -1];
typedef char LisaCameraVertexCountOffset[(offsetof(LisaCamera, transformed_vertex_count) == 0x5c) ? 1 : -1];
typedef char LisaCameraVisibleCountOffset[(offsetof(LisaCamera, visible_object_count) == 0x60) ? 1 : -1];
typedef char LisaCameraTargetOffset[(offsetof(LisaCamera, target_position) == 0x70) ? 1 : -1];
typedef char LisaCameraProjectionOffset[(offsetof(LisaCamera, projection_scale_x) == 0x80) ? 1 : -1];
typedef char LisaCameraCenterOffset[(offsetof(LisaCamera, screen_center_x) == 0x9c) ? 1 : -1];

int32_t Lisa_UpdateCameraOrientation(void);

typedef struct LisaRasterClearCommand {
    uint32_t opcode;
    uint32_t color_index_word;
    uint32_t shading_word;
} LisaRasterClearCommand;

typedef struct LisaRasterCommandRect {
    int32_t left;
    int32_t top;
    int32_t right;
    int32_t bottom;
} LisaRasterCommandRect;

typedef struct LisaRasterClearWork {
    uint32_t block_columns;
    uint32_t tail_pixels;
    uint32_t rows;
    uint32_t row_skip;
} LisaRasterClearWork;

typedef struct LisaRasterClearCursor {
    const LisaRasterClearCommand *command;
    uint8_t *output;
    uint32_t color_word;
    uint32_t block_remaining;
    const uint8_t *shade;
    const LisaRasterClearCommand * const *next_command;
} LisaRasterClearCursor;

typedef struct LisaRasterVertex8 {
    uint32_t x8_8;
    uint32_t y8_8;
} LisaRasterVertex8;

typedef struct LisaRasterTexCoord {
    uint32_t u;
    uint32_t v;
} LisaRasterTexCoord;

typedef struct LisaRasterTexturedCommand {
    uint32_t opcode;
    LisaRasterVertex8 vertices[3];
    const LisaRasterTexCoord *uv;
    uint8_t *texture_page;
} LisaRasterTexturedCommand;

typedef struct LisaRasterCompositedCommand {
    LisaRasterTexturedCommand triangle;
    uint8_t *lookup_page;
} LisaRasterCompositedCommand;

void Lisa_DrawRasterTexturedTriangle(const LisaRasterTexturedCommand *command);
void Lisa_DrawRasterWrappedUvTriangle(const LisaRasterTexturedCommand *command);
void Lisa_DrawRasterCompositedTriangle(const LisaRasterCompositedCommand *command);

typedef struct LisaRasterQuadSource {
    uint32_t origin_x;
    uint32_t origin_y;
    uint32_t u_left;
    uint32_t v_top;
    uint32_t u_right;
    uint32_t v_bottom;
    uint8_t *texture_page;
    uint8_t *lookup_page;
} LisaRasterQuadSource;

typedef struct LisaRasterQuadMatrix {
    uint32_t u_axis_x16_16;
    uint32_t u_axis_y16_16;
    uint32_t v_axis_x16_16;
    uint32_t v_axis_y16_16;
} LisaRasterQuadMatrix;

typedef struct LisaRasterQuadCommand {
    uint32_t opcode;
    const LisaRasterQuadSource *source;
    const LisaRasterQuadMatrix *matrix;
    uint32_t translate_x8_8;
    uint32_t translate_y8_8;
} LisaRasterQuadCommand;

typedef struct LisaRasterQuadWork {
    LisaRasterVertex8 vertices[4];
    uint32_t v_top;
    uint32_t v_bottom;
    uint32_t u_left;
    uint32_t u_right;
    uint8_t *lookup_page;
    uint8_t *texture_page;
} LisaRasterQuadWork;

typedef struct LisaRasterQuadTemporary {
    LisaRasterCompositedCommand command;
    LisaRasterTexCoord uv[3];
} LisaRasterQuadTemporary;

extern volatile LisaRasterQuadWork g_lisaRasterQuadWork;
extern volatile LisaRasterQuadTemporary g_lisaRasterQuadTemporary;
/* Private subroutine: ESI supplies the packet; EDI preserves the list cursor. */
void Lisa_DrawRasterTransformedQuad(const LisaRasterQuadCommand *command);

typedef struct LisaRasterPointClip {
    int32_t left8_8;
    int32_t top8_8;
    int32_t right8_8;
    int32_t bottom8_8;
} LisaRasterPointClip;

typedef struct LisaRasterPointCommand {
    uint32_t opcode;
    uint32_t x8_8;
    uint32_t y8_8;
    uint32_t opaque_word;
    uint32_t color_index_word;
    uint32_t shading_word;
} LisaRasterPointCommand;

typedef struct LisaRasterLookupPointCommand {
    uint32_t opcode;
    uint32_t x8_8;
    uint32_t y8_8;
    uint32_t color_index_word;
    uint32_t lookup_word;
} LisaRasterLookupPointCommand;

typedef struct LisaRasterLineEndpoint {
    uint32_t x8_8;
    uint32_t y8_8;
    uint32_t opaque_word;
} LisaRasterLineEndpoint;

typedef struct LisaRasterFlatLineCommand {
    uint32_t opcode;
    LisaRasterLineEndpoint endpoints[2];
    uint32_t color_index_word;
    uint32_t shading_word;
} LisaRasterFlatLineCommand;

typedef struct LisaRasterFlatLineClipWork {
    uint32_t first_x;
    uint32_t first_y;
    uint32_t last_x;
    uint32_t last_y;
    uint32_t ratio31;
} LisaRasterFlatLineClipWork;

typedef struct LisaRasterFlatLineSteps {
    uint16_t fraction;
    uint16_t minor_remaining;
    uint16_t major_per_minor;
} LisaRasterFlatLineSteps;

extern volatile LisaRasterFlatLineClipWork g_lisaFlatLineClipWork;
extern volatile LisaRasterFlatLineSteps g_lisaFlatLineSteps;
extern volatile uint8_t g_lisaFlatLineColor;
extern unsigned long g_lisaLookupLineTables[];
extern unsigned long g_lisaShadedLineTables[];
/* Threaded command ABI: ESI supplies the packet and EDI the command-list cursor. */
typedef void LisaFlatLineEntry(void);
extern LisaFlatLineEntry Lisa_DrawRasterFlatLine;

typedef struct LisaRasterShadedLineCommand {
    uint32_t opcode;
    LisaRasterLineEndpoint endpoints[2];
    uint32_t color_index_word;
    uint32_t shade_start;
    uint32_t shade_end;
} LisaRasterShadedLineCommand;

typedef struct LisaRasterLookupLineCommand {
    uint32_t opcode;
    LisaRasterLineEndpoint endpoints[2];
    uint8_t *lookup_base;
    uint32_t shade_start;
    uint32_t shade_end;
} LisaRasterLookupLineCommand;

typedef struct LisaRasterAttributeLineWork {
    uint32_t first_x;
    uint32_t first_y;
    uint32_t last_x;
    uint32_t last_y;
    uint32_t ratio31;
    uint8_t *lookup_base;
    uint32_t shade_delta;
} LisaRasterAttributeLineWork;

typedef struct LisaRasterAttributeLineSteps {
    uint16_t fraction;
    uint16_t minor_remaining;
    uint16_t major_per_minor;
    uint16_t shade_step;
    uint32_t current_shade;
} LisaRasterAttributeLineSteps;

extern volatile LisaRasterAttributeLineWork g_lisaShadedLineWork;
extern volatile LisaRasterAttributeLineSteps g_lisaShadedLineSteps;
extern volatile LisaRasterAttributeLineWork g_lisaLookupLineWork;
extern volatile LisaRasterAttributeLineSteps g_lisaLookupLineSteps;
typedef void LisaShadedLineEntry(void);
extern LisaShadedLineEntry Lisa_DrawRasterShadedLine;
typedef void LisaLookupLineEntry(void);
extern LisaLookupLineEntry Lisa_DrawRasterLookupLine;

#pragma pack(push, 1)
typedef union LisaRasterTriangleX {
    struct {
        uint16_t fraction;
        uint32_t integer_word;
    } parts;
    struct {
        uint32_t value16_16;
        uint16_t integer_extension;
    } fixed;
} LisaRasterTriangleX;
#pragma pack(pop)

typedef struct LisaRasterFlatTriangleCommand {
    uint32_t opcode;
    LisaRasterLineEndpoint vertices[3];
    uint32_t color_index_word;
    uint32_t shading_word;
} LisaRasterFlatTriangleCommand;

typedef struct LisaRasterTriangleIntegerVertex {
    uint32_t x;
    uint32_t y;
} LisaRasterTriangleIntegerVertex;

typedef struct LisaRasterFlatTriangleWork {
    LisaRasterTriangleIntegerVertex vertices[3];
    uint32_t middle_y;
    uint32_t lower_rows;
    uint32_t next_left_step;
    uint32_t next_right_step;
    LisaRasterTriangleX next_left;
    LisaRasterTriangleX next_right;
    uint32_t color_pattern;
    uint32_t top_y;
    uint32_t left_step;
    uint32_t right_step;
    uint32_t opaque_gap;
    uint32_t rows_remaining;
    LisaRasterTriangleX left;
    LisaRasterTriangleX right;
} LisaRasterFlatTriangleWork;

typedef struct LisaRasterShadedTriangleVertex {
    uint32_t x8_8;
    uint32_t y8_8;
    uint32_t opaque_word;
    uint32_t shade8_8;
} LisaRasterShadedTriangleVertex;

typedef struct LisaRasterShadedTriangleCommand {
    uint32_t opcode;
    LisaRasterShadedTriangleVertex vertices[3];
    uint32_t color_index_word;
} LisaRasterShadedTriangleCommand;

typedef struct LisaRasterShadedTriangleWorkVertex {
    uint32_t x;
    uint32_t y;
    uint32_t opaque_word;
    uint32_t shade8_8;
} LisaRasterShadedTriangleWorkVertex;

typedef struct LisaRasterShadedTriangleWorkPacket {
    uint32_t opcode;
    LisaRasterShadedTriangleWorkVertex vertices[3];
    uint32_t color_index_word;
} LisaRasterShadedTriangleWorkPacket;

typedef struct LisaRasterShadedTriangleWork {
    uint32_t middle_y;
    uint32_t lower_rows;
    uint32_t next_left_step;
    uint32_t next_right_step;
    LisaRasterTriangleX next_left;
    LisaRasterTriangleX next_right;
    uint32_t next_left_shade_step;
    uint32_t next_right_shade_step;
    uint32_t next_left_shade;
    uint32_t next_right_shade;
    uint32_t opaque_gap0;
    uint32_t packet_count;
    uint32_t frame_row_offset;
    uint32_t previous_frame_offset;
    uint32_t left_step;
    uint32_t right_step;
    uint32_t left_shade_step;
    uint32_t right_shade_step;
    uint32_t opaque_gap1;
    uint32_t rows_remaining;
    LisaRasterTriangleX left;
    LisaRasterTriangleX right;
    uint32_t left_shade;
    uint32_t right_shade;
    uint32_t top_y;
} LisaRasterShadedTriangleWork;

typedef struct LisaRasterShadedTriangleRow {
    uint32_t frame_delta;
    uint32_t width_difference;
    uint32_t right_shade;
    uint32_t shade_step;
} LisaRasterShadedTriangleRow;

extern volatile LisaRasterFlatTriangleWork g_lisaFlatTriangleWork;
extern volatile LisaRasterShadedTriangleWorkPacket g_lisaShadedTrianglePacket;
extern volatile LisaRasterShadedTriangleWork g_lisaShadedTriangleWork;
extern volatile LisaRasterShadedTriangleRow g_lisaShadedTriangleRows[600];
void Lisa_DrawRasterFlatTriangle(const LisaRasterFlatTriangleCommand *command);
void Lisa_DrawRasterShadedTriangle(const LisaRasterShadedTriangleCommand *command);
/* Private ESI packet input; clobbers EAX/ECX/EDX/EBX/ESI/EDI; ordinary RET.
 * Address declaration only; adapted C callers must use the inline register bridge. */
typedef void LisaShadedTriangleRowsEntry(void);
extern LisaShadedTriangleRowsEntry Lisa_DrawShadedTriangleRows;

typedef struct LisaRasterPerspectivePosition {
    uint32_t x8_8;
    uint32_t y8_8;
    uint32_t depth_word;
} LisaRasterPerspectivePosition;

typedef struct LisaRasterPerspectiveUv {
    uint32_t u_word;
    uint32_t v_word;
} LisaRasterPerspectiveUv;

typedef struct LisaRasterPerspectiveTriangleCommand {
    uint32_t opcode;
    uint32_t material_word;
    LisaRasterPerspectivePosition vertices[3];
    LisaRasterPerspectiveUv uv[3];
} LisaRasterPerspectiveTriangleCommand;

typedef struct LisaRasterPerspectiveCompositedTriangleCommand {
    LisaRasterPerspectiveTriangleCommand triangle;
    uint32_t lookup_word;
} LisaRasterPerspectiveCompositedTriangleCommand;

/* The authentic all-equal-Y branch reads this preceding caller word. */
typedef struct LisaRasterPerspectiveTrianglePrefix {
    uint32_t preceding_word;
    LisaRasterPerspectiveTriangleCommand command;
} LisaRasterPerspectiveTrianglePrefix;

typedef struct LisaRasterPerspectiveVertexWork {
    uint32_t x8_8;
    uint32_t y8_8;
    uint32_t depth_word;
    uint32_t u_word;
    uint32_t v_word;
} LisaRasterPerspectiveVertexWork;

typedef struct LisaRasterPerspectiveSortWork {
    LisaRasterPerspectiveVertexWork vertices[3];
    uint32_t integer_x[3];
    uint32_t integer_y[3];
} LisaRasterPerspectiveSortWork;

extern volatile LisaRasterPerspectiveSortWork g_lisaPerspectiveSortWork;
extern volatile LisaRasterPerspectiveVertexWork g_lisaPerspectiveCurrentVertex;
void Lisa_SortPerspectiveTriangle(const LisaRasterPerspectiveTriangleCommand *command);

typedef union LisaRasterFloatWord {
    float real;
    uint32_t bits;
} LisaRasterFloatWord;

typedef struct LisaRasterPerspectiveClipWork {
    uint32_t top_skip8_8;
    uint32_t bottom_skip8_8;
} LisaRasterPerspectiveClipWork;

typedef struct LisaRasterPerspectiveGradientWork {
    float long_x_slope;
    LisaRasterFloatWord upper_x_slope;
    float long_depth_length;
    float long_depth_delta;
    LisaRasterFloatWord upper_depth_length;
    LisaRasterFloatWord upper_depth_delta;
    uint32_t long_u_delta;
    uint32_t long_v_delta;
    uint32_t upper_u_delta;
    uint32_t upper_v_delta;
    uint32_t long_z_delta;
    uint32_t upper_z_delta;
    uint32_t upper_is_left;
} LisaRasterPerspectiveGradientWork;

typedef struct LisaRasterPerspectiveEdgeSetup {
    uint32_t lower_z_delta;
    uint32_t upper_delta_y8_8;
    uint32_t lower_delta_y8_8;
    uint32_t opaque_gap;
    uint32_t upper_rows;
    uint32_t lower_rows;
    uint32_t lower_u_delta;
    uint32_t lower_v_delta;
} LisaRasterPerspectiveEdgeSetup;

typedef struct LisaRasterPerspectiveLowerGradients {
    LisaRasterFloatWord x_slope;
    LisaRasterFloatWord length_scale;
    LisaRasterFloatWord depth_delta;
    LisaRasterFloatWord depth_length;
} LisaRasterPerspectiveLowerGradients;

extern volatile LisaRasterPerspectiveGradientWork g_lisaPerspectiveGradientWork;
extern volatile LisaRasterPerspectiveEdgeSetup g_lisaPerspectiveEdgeSetup;
extern volatile LisaRasterPerspectiveLowerGradients g_lisaPerspectiveLowerGradients;
extern volatile float g_lisaPerspectiveLongEdgeScale;
extern volatile LisaRasterFloatWord g_lisaPerspectiveUpperEdgeScale;
extern volatile LisaRasterPerspectiveClipWork g_lisaPerspectiveClipWork;
extern const volatile float g_lisaPerspectiveUnitScale;
void Lisa_InitPerspectiveGradients(void);

typedef union LisaRasterPerspectiveScratch {
    int32_t integer;
    uint32_t bits;
    float real;
} LisaRasterPerspectiveScratch;

typedef struct LisaRasterPerspectiveUvWork {
    uint32_t u;
    uint32_t v;
} LisaRasterPerspectiveUvWork;

typedef struct LisaRasterPerspectiveRowProgress {
    uint32_t tail_pixels;
    uint32_t u_delta;
    uint32_t v_delta;
    uint32_t last_y8_8;
    uint32_t long_y8_8;
    float long_fraction;
} LisaRasterPerspectiveRowProgress;

typedef struct LisaRasterPerspectiveShortEdge {
    uint32_t x8_8;
    uint32_t y8_8;
    uint32_t depth_word;
    uint32_t u_word;
    uint32_t v_word;
} LisaRasterPerspectiveShortEdge;

typedef struct LisaRasterPerspectiveTextureContext {
    uint8_t *page;
    uint8_t *lookup;
    uint32_t flags;
} LisaRasterPerspectiveTextureContext;

typedef struct LisaRasterPerspectiveRowWork {
    uint32_t other_u;
    uint32_t other_v;
    uint32_t packed_uv;
    uint8_t *frame_row;
    uint32_t opaque_gap_f4;
    uint8_t *texture_page;
    uint32_t right_x8_8;
    uint32_t opaque_gap_400;
    uint32_t pixels;
    uint32_t opaque_gap_408;
    uint32_t opaque_gap_40c;
    uint32_t right_fraction;
    uint32_t left_fraction;
    uint32_t left_depth;
    uint32_t right_depth;
    uint32_t opaque_gap_420;
    uint32_t opaque_gap_424;
    uint32_t left_x8_8;
    uint32_t opaque_gap_42c;
    uint32_t span8_8;
    float depth_span;
    float depth_scale;
    uint32_t depth_delta;
} LisaRasterPerspectiveRowWork;

extern volatile uint32_t g_lisaPerspectiveBlockRemainder;
extern volatile uint32_t g_lisaPerspectiveBlocks;
extern volatile uint32_t g_lisaPerspectiveNextPackedUv;
extern volatile LisaRasterPerspectiveUvWork g_lisaPerspectiveStartUv;
extern volatile LisaRasterPerspectiveUvWork g_lisaPerspectiveBaseUv;
extern const volatile int32_t g_lisaPerspectiveRoundingBias;
extern volatile LisaRasterPerspectiveRowProgress g_lisaPerspectiveRowProgress;
extern volatile uint32_t g_lisaPerspectiveShortY;
extern volatile float g_lisaPerspectiveShortFraction;
extern volatile LisaRasterPerspectiveShortEdge g_lisaPerspectiveShortEdge;
extern volatile LisaRasterPerspectiveTextureContext g_lisaPerspectiveTextureContext;
extern volatile LisaRasterPerspectiveRowWork g_lisaPerspectiveRowWork;
/* Private row address interface: no stack arguments, EBP only preserved,
 * EBX/ESI/EDI working clobbers, native x87 reset/control effects. C phase callers
 * use explicit register-save adapters; the sampling fragment is not a C API.
 */
void Lisa_DrawPerspectiveRows(void);
void Lisa_DrawPerspectiveTrianglePhases(void);
void Lisa_DrawRasterPerspectiveTriangle(const LisaRasterPerspectiveTriangleCommand *command);

typedef struct LisaRasterLookupTriangleCommand {
    uint32_t opcode;
    LisaRasterVertex8 vertices[3];
    uint32_t color_index_word;
    uint32_t lookup_word;
} LisaRasterLookupTriangleCommand;

typedef struct LisaRasterLookupTriangleWork {
    uint32_t row_start;
    uint32_t row_count;
    uint32_t left_x16_16;
    uint32_t right_x16_16;
    uint32_t left_step16_16;
    uint32_t right_step16_16;
    uint32_t lookup_word;
    uint32_t opaque_word;
    LisaRasterVertex8 vertices[3];
} LisaRasterLookupTriangleWork;

typedef struct LisaDepthCommand {
    void *packet;
    struct LisaDepthCommand *next;
} LisaDepthCommand;

typedef struct LisaMemoryTouchRegion {
    void *base;
    uint32_t sample_span;
} LisaMemoryTouchRegion;
#pragma pack(pop)

/* The spatial lifecycle establishes the stride, not the object's internal fields. */
/* Windows allocator strides42 bytes; the final DWORD is only WORD-aligned.
 * Packing1 expresses that byte contract, not a recovered compiler option. */
#pragma pack(push, 1)
typedef struct LisaObjectDescriptor LisaObjectDescriptor;
typedef struct LisaObjectMesh LisaObjectMesh;
typedef struct LisaSpatialObject {
    struct LisaSpatialObject *self;
    const LisaObjectMesh *mesh;
    void *auxiliary;
    int32_t position_x;
    int32_t position_y;
    int32_t position_z;
    uint16_t parameter_x;
    uint16_t parameter_y;
    uint16_t parameter_z;
    uint16_t option_a;
    uint16_t option_b;
    uint16_t radius;
    uint16_t option_c;
    uint32_t spatial_link;
} LisaSpatialObject;

struct LisaObjectDescriptor {
    LisaSpatialObject *object;
    int32_t position_x;
    int32_t position_y;
    int32_t position_z;
    int32_t parameter_x;
    int32_t parameter_y;
    int32_t parameter_z;
    uint32_t runtime_state;
};

typedef struct LisaObjectVertex {
    int32_t x;
    int32_t y;
    int32_t z;
} LisaObjectVertex;

struct LisaObjectMesh {
    int32_t vertex_count;
    int32_t polygon_count;
    LisaObjectVertex vertices[1];
};
#pragma pack(pop)

/* Camera projection cells shared by scene and per-object transforms. */
extern volatile int32_t g_lisaSceneTranslationMatrix[9]; /* VA004CDC60 */
extern volatile float g_lisaSceneCameraMatrix[9]; /* VA004CDCE8 */
extern volatile int32_t g_lisaSceneOriginX; /* VA0050DDC8 */
extern volatile int32_t g_lisaSceneOriginY; /* VA0050DDE0 */
extern volatile int32_t g_lisaSceneOriginZ; /* VA0050DE04 */
extern volatile int32_t g_lisaSceneProjectionDepth; /* VA0050DDFC */
extern volatile int32_t g_lisaSceneScreenX; /* VA004CDBBC */
extern volatile int32_t g_lisaSceneScreenY; /* VA004CDBE8 */
extern volatile int32_t g_lisaSceneOrientationMask; /* VA0049C9A8 */
int32_t Lisa_TransformObjectVertices(int32_t x, int32_t y, int32_t z,
    volatile LisaSpatialObject *object, const volatile LisaObjectMesh *mesh);
typedef struct LisaVisibleSubmesh {
    const LisaObjectMesh *mesh;
    LisaObjectVertex *vertices;
} LisaVisibleSubmesh;
typedef char LisaVisibleSubmeshSize[(sizeof(LisaVisibleSubmesh) == 8) ? 1 : -1];
void Lisa_TransformVertices(void);
int32_t Lisa_TransformVerticesPanorama(void);
int32_t Lisa_TransformObjectVerticesPanorama(int32_t x, int32_t y, int32_t z,
    volatile LisaSpatialObject *object, const volatile LisaObjectMesh *mesh);
void Lisa_BuildVisibilityMatrix(volatile int32_t *matrix);
extern volatile int32_t g_lisaVisibilityRegion;
extern volatile int32_t g_lisaVisibilityRowTemplate[46];
extern volatile int32_t g_lisaVisibilityOffsets[2592]; /* RVA4A3D0; pending reconstruction. */
void Lisa_EmitTexturedPolygonBatch(void);
void Lisa_SelectScenePolygonHandlers(void);
int32_t Lisa_RenderVisibleSubmeshes(void);
uint32_t *Lisa_RenderScene(void);
int32_t Lisa_CollectVisibleObjects(void); /* Pending visible-scene dependency. */

#define LISA_MEMORY_TOUCH_REGIONS 500
#define LISA_SINE_SAMPLE_COUNT 8100
#define LISA_RGB_PALETTE_LOOKUP_SIZE 262144

typedef struct LisaTexturePaletteColor {
    uint8_t channels[3];
    uint8_t opaque;
} LisaTexturePaletteColor;

extern uint8_t volatile g_lisaRgbPaletteLookup[LISA_RGB_PALETTE_LOOKUP_SIZE];
void Lisa_LoadOrCreateShadingTable(uint32_t unused,
    const volatile uint8_t *rgb_palette);
extern int32_t volatile g_lisaTextureExpansionMode; /* VA0049C9B4; initial13131313 */
typedef struct LisaTextureBinding {
    uint8_t *mip_levels[5];
    uint8_t *expanded_planes[16];
} LisaTextureBinding;
void Lisa_GenerateTextureSpanTable(const volatile uint8_t *source,
    const volatile LisaTexturePaletteColor *palette, uint32_t unused,
    int32_t height, uint8_t * volatile *expanded_planes);
int32_t Lisa_GenerateMipmaps(uint8_t * volatile *texture_handle,
    int32_t progress_weight, uint32_t unused, int32_t levels,
    int32_t tile_width, int32_t tile_height, int32_t sheet_height,
    uint32_t option, const volatile uint8_t *rgb_palette);
void Lisa_FilterTexture2x2(const volatile uint8_t * volatile source,
    volatile uint8_t * volatile destination, int32_t width, int32_t height, int32_t stride,
    const volatile LisaTexturePaletteColor *palette, uint32_t unused);
void Lisa_FilterTextureBlock(const volatile uint8_t *source,
    volatile uint8_t * volatile destination, int32_t width, int32_t height, int32_t stride,
    const volatile LisaTexturePaletteColor *palette, uint32_t unused,
    int32_t distance);

extern LisaMemoryTouchRegion volatile g_lisaMemoryTouchRegions[LISA_MEMORY_TOUCH_REGIONS];
extern int32_t volatile g_lisaMemoryTouchWordCount;
extern int32_t volatile g_lisaMemoryTouchIteration;
extern int32_t volatile g_lisaSceneResetState;
extern int32_t volatile g_lisaSceneDepthQuarter; /* VA0063B5E4 */
extern int32_t volatile g_lisaSceneDepthRemainder; /* VA0063C5F8 */
extern void ** volatile g_lisaOwnedAllocations;
extern int32_t volatile g_lisaOwnedAllocationCount;
extern void ** volatile g_lisaVisibleObjects;
extern void ** volatile g_lisaVisibleSubmeshes;
extern void *volatile g_lisaActiveShadeTable; /* VA0063B5F0; populated by track loading */
extern LisaDepthCommand ** volatile g_lisaDepthBuckets;
extern LisaCamera * volatile g_lisaCamera;
extern uint8_t * volatile g_lisaVertexStorage;
extern uint32_t * volatile g_lisaDrawCommands;
extern LisaDepthCommand * volatile g_lisaDepthCommands;
extern uint8_t ** volatile g_lisaTextureSheets;
extern uint8_t * volatile g_lisaRasterPacketStorage;
extern float * volatile g_lisaSineBacking;
extern float * volatile g_lisaCosineBacking;
extern int32_t volatile g_lisaWorldWidth;
extern int32_t volatile g_lisaWorldHeight;
extern int32_t volatile g_lisaGridColumns;
extern LisaSpatialObject ** volatile g_lisaGridCells;
extern LisaSpatialObject ** volatile g_lisaFreeObjectSlots;
extern LisaSpatialObject ** volatile g_lisaNextFreeObjectSlot;
extern LisaSpatialObject * volatile g_lisaSpatialObjects;

extern const volatile MenuRasterContext * volatile g_lisaRasterActiveContext;
extern const void * const * volatile g_lisaRasterInitialList;
extern const void * volatile g_lisaRasterActiveCommand;
extern volatile uint32_t g_lisaRasterCommandDispatch[23];
/* Private register entry. ESI supplies the context and EAX returns status. */
typedef int32_t LisaRasterDispatcherEntry(void);
#ifdef LISA_RASTER_DISPATCH_BYTE_VIEW
extern const unsigned char Lisa_ExecuteRasterCommands[];
#else
extern LisaRasterDispatcherEntry Lisa_ExecuteRasterCommands;
#endif

extern uint8_t * volatile g_lisaRasterCommandFrame;
extern const uint8_t * volatile g_lisaRasterCommandLookup;
extern LisaRasterCommandRect volatile g_lisaRasterCommandClip;
extern LisaRasterClearWork volatile g_lisaRasterClearWork;
/* The threaded clear reads its packet from ESI and resumes the packet list. */
void Lisa_ClearRasterCommand(const LisaRasterClearCommand *command);
extern volatile LisaRasterLookupTriangleWork g_lisaRasterLookupTriangleWork;
extern volatile int32_t g_lisaRasterClipRightEnd;
/* Private register entries. ESI points to the first vertex and EDI to the last. */
void Lisa_InitLookupTriangleLeftEdge(const volatile LisaRasterVertex8 *first,
    const volatile LisaRasterVertex8 *last);
void Lisa_InitLookupTriangleRightEdge(const volatile LisaRasterVertex8 *first,
    const volatile LisaRasterVertex8 *last);
/* Private row entry, clobbers all working registers including EBP. */
void Lisa_DrawLookupTriangleRows(void);
/* ESI packet, preserves the dispatcher cursor in EDI. */
void Lisa_DrawRasterLookupTriangle(const LisaRasterLookupTriangleCommand *command);
extern volatile LisaRasterPointClip g_lisaRasterPointClip;
/* Threaded entries. These packet types describe ESI; both jump back through
 * the live EDI list cursor. Dispatch through the command table. */
void Lisa_DrawRasterPoint(const LisaRasterPointCommand *command);
void Lisa_DrawRasterLookupPoint(const LisaRasterLookupPointCommand *command);

#pragma pack(push, 1)
typedef struct LisaRasterizerWidthSteps {
    int32_t step_forward;  /* width + 1 */
    int32_t step_backward; /* 1 - width */
} LisaRasterizerWidthSteps;
#pragma pack(pop)

typedef struct LisaRasterLeftEdgeCursor {
    uint32_t *output;
    uint32_t x16_16;
    uint32_t x_integer;
    uint32_t x_fraction;
    uint32_t integer_step;
    uint32_t fraction_step;
    uint32_t remaining;
} LisaRasterLeftEdgeCursor;

typedef struct LisaRasterEdgeState {
    uint32_t u_corrections[8];
    uint32_t v_corrections[8];
    uint32_t interpolated_v;
    uint32_t start_u;
    uint32_t start_v;
    uint32_t u_step;
    uint32_t v_step;
    uint32_t opaque_clipped_output_cursor;
    uint32_t start_x;
    uint32_t x_step;
} LisaRasterEdgeState;

typedef struct LisaRasterTriangle {
    uint32_t x0;
    uint32_t y0;
    uint32_t x1;
    uint32_t y1;
    uint32_t x2;
    uint32_t y2;
    uint32_t u0;
    uint32_t v0;
    uint32_t u1;
    uint32_t v1;
    uint32_t u2;
    uint32_t v2;
} LisaRasterTriangle;

typedef struct LisaRasterGradientState {
    uint32_t u_gradient;
    uint32_t v_gradient;
    uint8_t unknown_c8[8];
    uint32_t horizontal_denominator;
} LisaRasterGradientState;

typedef struct LisaRasterClipContinuation {
    uint32_t enabled;
    uint32_t x1;
    uint32_t y1;
    uint32_t u1;
    uint32_t v1;
} LisaRasterClipContinuation;

extern LisaRasterEdgeState volatile g_lisaRasterEdgeState;
extern LisaRasterTriangle volatile g_lisaRasterTriangle;
extern LisaRasterGradientState volatile g_lisaRasterGradientState;
extern LisaRasterClipContinuation volatile g_lisaRasterClipContinuation;
extern uint32_t volatile g_lisaRasterClipContinuationRows;
extern int32_t volatile g_lisaRasterClipLeftBound;
extern int32_t volatile g_lisaRasterClipTopRow;
extern int32_t volatile g_lisaRasterClipBottomRow;
extern int32_t volatile g_lisaRasterClipTopBound;
extern int32_t volatile g_lisaRasterClipRightBound;
extern int32_t volatile g_lisaRasterClipBottomBound;
#define g_lisaRasterLeftStep (g_lisaRasterEdgeState.x_step)
#define g_lisaRasterUCorrections (g_lisaRasterEdgeState.u_corrections)
#define g_lisaRasterVCorrections (g_lisaRasterEdgeState.v_corrections)
#define g_lisaRasterUStep (g_lisaRasterEdgeState.u_step)
#define g_lisaRasterVStep (g_lisaRasterEdgeState.v_step)

typedef struct LisaRasterEdgeInput {
    uint32_t x0;
    uint32_t y0;
    uint32_t x1;
    uint32_t y1;
    uint32_t u0;
    uint32_t v0;
    uint32_t u1;
    uint32_t v1;
} LisaRasterEdgeInput;

extern volatile uint32_t g_lisaRasterParentMinimumX;
extern volatile LisaRasterEdgeInput g_lisaRasterParentEdge;
extern uint8_t * volatile g_lisaRasterParentFrameRow;
extern volatile uint32_t g_lisaRasterParentLastIndex;
extern volatile uint32_t g_lisaRasterParentMiddleIndex;
extern volatile uint32_t g_lisaRasterParentMaximumX;
extern volatile int32_t g_lisaRasterClipLeftFixed;
#define g_lisaRasterParentFirstIndex (g_lisaRasterizerDispatch[4])

void Lisa_InitRasterEdgeSteps(const volatile LisaRasterEdgeInput *edge); /* Cdecl edge pointer. */
void Lisa_InitRasterLeftSteps(const volatile LisaRasterEdgeInput *edge); /* Cdecl edge pointer. */
/* Cdecl fixed shared-state initializer; the original entry also selected its own backing. */
void Lisa_InitRasterGradients(void);
/* Cdecl mutable textured edge, called by the complete C clipped-packet builder. */
void Lisa_ClipRasterEdgeAtRightBoundary(volatile LisaRasterEdgeInput *edge);
/* Cdecl mutable edge pointer, called by the complete C clipped-left builder. */
void Lisa_ClipRasterLeftEdgeAtRightBoundary(volatile LisaRasterEdgeInput *edge);
void Lisa_ClipRasterEdgeToViewport(volatile LisaRasterEdgeInput *edge); /* Cdecl mutable edge. */
void Lisa_ClipRasterLeftEdgeToViewport(volatile LisaRasterEdgeInput *edge); /* Cdecl mutable edge. */
/* Cdecl edge/workspace pair. */
void Lisa_BuildRasterPackets(const volatile LisaRasterEdgeInput *edge,
    uint32_t *workspace);
/* Cdecl mutable edge/workspace pair. */
void Lisa_BuildClippedRasterPackets(volatile LisaRasterEdgeInput *edge,
    uint32_t *workspace);
void Lisa_BuildRasterLeftEdges(const volatile LisaRasterEdgeInput *edge,
    uint32_t *workspace); /* Cdecl edge/workspace pair. */
void Lisa_BuildClippedRasterLeftEdges(volatile LisaRasterEdgeInput *edge,
    uint32_t *workspace); /* Cdecl edge/workspace pair. */
void Lisa_EmitRasterLeftEdge(LisaRasterLeftEdgeCursor *cursor); /* Cdecl private cursor, updated on return. */
void Lisa_EmitClippedRasterLeftEdge(LisaRasterLeftEdgeCursor *cursor); /* Cdecl private cursor. */

typedef struct LisaRasterPacketCursor {
    uint32_t *output;
    uint32_t u;
    uint32_t v;
    uint32_t x16_16;
    uint32_t correction_byte_offset;
    uint32_t remaining;
} LisaRasterPacketCursor;

/* Cdecl 24-byte private cursor, updated on return. The open clipped builder adapts its register calls. */
void Lisa_EmitRasterPackets(LisaRasterPacketCursor *cursor);

/* Both public initializers pass the original EAX width, EBX height
 * and ESI mode as explicit C arguments throughout the writable list. */
typedef void (*LisaRasterizerCallbackFn)(int32_t width, int32_t height, int32_t mode);

extern int32_t volatile g_lisaRasterizerWidth;
extern int32_t volatile g_lisaRasterizerHeight;
extern int32_t volatile g_lisaRowOffsets[600];
extern uint32_t volatile g_lisaReciprocalTable[15002];
extern LisaRasterizerCallbackFn g_lisaRasterizerCallbacks[10];

extern LisaRasterizerWidthSteps volatile g_lisaWidthStepsA;
extern LisaRasterizerWidthSteps volatile g_lisaWidthStepsB;
extern LisaRasterizerWidthSteps volatile g_lisaWidthStepsC;

extern uint32_t volatile g_lisaReciprocalTableAddressA;
extern uint32_t volatile g_lisaReciprocalTableAddressB;

extern int32_t volatile g_lisaRasterizerWorkspaceAllocated;
extern void * volatile g_lisaRasterizerWorkspaceA;
extern void * volatile g_lisaRasterizerWorkspaceB;
extern uint32_t volatile g_lisaRasterizerDispatch[12];

extern uint16_t volatile g_lisaSavedControlWord;
extern uint16_t volatile g_lisaPrecisionControlWord;
extern LisaRasterPerspectiveScratch volatile g_lisaPerspectiveScratch;
extern float volatile g_lisaPerspectiveScale;
extern float volatile g_lisaPerspectiveReciprocals[17];
extern int32_t volatile g_lisaPerspectiveSteps[17];

int Lisa_PrintVersion(void);
int Lisa_SetCameraViewport(int32_t width, int32_t height); /* VA0x004471E0; zero return */
LisaCamera *Lisa_InitEngineMemory(void);
void Lisa_FreeEngineMemory(void);
int32_t Lisa_InitSpatialGrid(int32_t width, int32_t height, volatile uint32_t object_count);
int32_t Lisa_CreateDynamicObject(volatile LisaObjectDescriptor *descriptor,
    const volatile LisaObjectMesh *mesh, void *auxiliary, uint32_t option_a,
    uint32_t option_b, uint32_t radius, uint32_t option_c);
int32_t Lisa_MoveDynamicObject(volatile LisaObjectDescriptor *descriptor);
int32_t Lisa_UpdateObjectSpatialGrid(const volatile LisaObjectDescriptor *descriptor);

int32_t Lisa_InitRasterizerTables(int32_t width, int32_t height, int32_t mode);
void Lisa_InitRasterizerWidthStepsA(int32_t width, int32_t height, int32_t mode);
void Lisa_InitRasterizerWidthStepsB(int32_t width, int32_t height, int32_t mode);
void Lisa_InitRasterizerReciprocalAddressA(int32_t width, int32_t height, int32_t mode);
void Lisa_InitRasterizerReciprocalAddressB(int32_t width, int32_t height, int32_t mode);
void Lisa_InitRasterizerWorkspaceA(int32_t width, int32_t height, int32_t mode);
void Lisa_InitRasterizerDispatch(int32_t width, int32_t height, int32_t mode);
void Lisa_InitRasterizerWorkspaceB(int32_t width, int32_t height, int32_t mode);
void Lisa_InitRasterizerWidthStepsC(int32_t width, int32_t height, int32_t mode);
void Lisa_InitRasterizerPerspectiveTables(int32_t width, int32_t height, int32_t mode);
int32_t Lisa_InitRasterizerBridge(int32_t width, int32_t height, int32_t mode);

/* Historical portable token names retained as compiler declaration context.
 * Production opaque dispatch now uses the native linked interior addresses. */
enum LisaOpaqueContinuation {
    LISA_OPAQUE_ROW_DONE = 1,
    LISA_OPAQUE_TAIL_ONE,
    LISA_OPAQUE_TAIL_TWO,
    LISA_OPAQUE_TAIL_THREE,
    LISA_OPAQUE_GROUP_FOUR,
    LISA_OPAQUE_PREFIX_ONE,
    LISA_OPAQUE_PREFIX_TWO,
    LISA_OPAQUE_PREFIX_THREE
};
#pragma pack(push, 1)
typedef union LisaOpaqueSamplingWord {
    uint32_t packed;
    struct {
        uint16_t fraction_upper;
        uint8_t texture_column;
        uint8_t opaque;
    } fields;
} LisaOpaqueSamplingWord;
typedef struct LisaOpaqueSpanPacket {
    uint8_t opaque_prefix;
    uint8_t fraction_low;
    uint8_t fraction_high;
    uint8_t opaque3;
    LisaOpaqueSamplingWord sampling;
    int32_t right_x;
} LisaOpaqueSpanPacket;
typedef struct LisaOpaqueStoreWord { uint16_t value; } LisaOpaqueStoreWord;
typedef struct LisaOpaqueStoreDword { uint32_t value; } LisaOpaqueStoreDword;
#pragma pack(pop)
typedef struct LisaOpaqueSpanCursor {
    const int32_t *left_edges;
    const LisaOpaqueSpanPacket *packets;
    uint8_t *frame_row;
    uint32_t row_counter;
    uint8_t *texture_cursor;
    uint32_t fraction;
} LisaOpaqueSpanCursor;
extern uint8_t volatile g_lisaOpaqueColumnStep;
extern uint32_t volatile g_lisaOpaqueFractionStep;
extern uint8_t * volatile g_lisaOpaqueTexturePage;
/* Address-only private entry; cursor is a source view, not a C stack ABI. */
void Lisa_DrawOpaqueSpanRows(LisaOpaqueSpanCursor *cursor);

/* Same verified packet/private cursor; lookup data is caller-supplied. */
extern uint8_t * volatile g_lisaCompositingPage;
/* Cdecl adaptation of the original six-register cursor; all fields are outputs. */
void Lisa_DrawCompositedSpanRows(LisaOpaqueSpanCursor *cursor);

#endif
