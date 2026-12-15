/* Authentic Windows Lisa scene storage; original translation-unit name unknown. */
#include "lisa3d.h"
#include "race.h"
#include "crt_random.h"
#include "crt_float_env.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>

#ifndef _INT64_T_DEFINED
#define _INT64_T_DEFINED
#ifdef _MSC_VER
typedef __int64 int64_t;
typedef unsigned __int64 uint64_t;
#else
__extension__ typedef signed long long int64_t;
__extension__ typedef unsigned long long uint64_t;
#endif
#endif

/* Original conversion ABI: ST(0) input, EDX:EAX signed-64 result.
 * The low word is consumed without a preceding C floating-point spill. */
extern int64_t __cdecl _ftol(void);

#define LISA_RAISE_INTEGER_DIVIDE_FAULT() \
    do { \
        volatile int32_t fault_numerator = 1; \
        volatile int32_t fault_denominator = 0; \
        volatile int32_t fault_quotient = fault_numerator / fault_denominator; \
        (void)fault_quotient; \
    } while (0)

#define LISA_SIGNED_WORD_GREATER(a, b) \
    ((((a) ^ (b)) & 0x80000000u) \
        ? (((a) & 0x80000000u) == 0u) : ((a) > (b)))
#define LISA_SIGNED_WORD_GREATER_EQUAL(a, b) \
    ((((a) ^ (b)) & 0x80000000u) \
        ? (((a) & 0x80000000u) == 0u) : ((a) >= (b)))
#define LISA_SIGNED_WORD_LESS(a, b) \
    ((((a) ^ (b)) & 0x80000000u) \
        ? (((a) & 0x80000000u) != 0u) : ((a) < (b)))
/* Original signed IMUL high DWORD; the pinned C lowering adds CRT helpers.
 * Arithmetic exception: see windows_lisa_high_word_matching.md. */
#define LISA_CLIP_PRODUCT_HIGH(value_word, ratio_word, result_word) \
    do { \
        uint32_t lisa_clip_value_word = (value_word); \
        uint32_t lisa_clip_ratio_word = (ratio_word); \
        __asm { mov eax, lisa_clip_value_word } \
        __asm { imul lisa_clip_ratio_word } \
        __asm { mov lisa_clip_value_word, edx } \
        (result_word) = lisa_clip_value_word; \
    } while (0)
#define LISA_DIVIDE_EDGE_STEP(difference_word, denominator_word, result_word) \
    do { \
        uint32_t lisa_div_magnitude = ((difference_word) & 0x80000000u) \
            ? 0u - (difference_word) : (difference_word); \
        uint32_t lisa_div_denominator = ((denominator_word) & 0x80000000u) \
            ? 0u - (denominator_word) : (denominator_word); \
        uint32_t lisa_div_remainder = 0; \
        uint32_t lisa_div_quotient = 0; \
        uint32_t lisa_div_bit_value; \
        int lisa_div_bit; \
        int lisa_div_overflow = 0; \
        int lisa_div_negative = (((difference_word) ^ (denominator_word)) & 0x80000000u) != 0; \
        for (lisa_div_bit = 47; lisa_div_bit >= 0; --lisa_div_bit) { \
            lisa_div_bit_value = lisa_div_bit >= 16 \
                ? ((lisa_div_magnitude >> (lisa_div_bit - 16)) & 1u) : 0u; \
            lisa_div_remainder = (lisa_div_remainder << 1) | lisa_div_bit_value; \
            if (lisa_div_remainder >= lisa_div_denominator) { \
                lisa_div_remainder -= lisa_div_denominator; \
                if (lisa_div_bit >= 32) lisa_div_overflow = 1; \
                else lisa_div_quotient |= 1u << lisa_div_bit; \
            } \
        } \
        if (lisa_div_overflow || lisa_div_quotient > \
            (lisa_div_negative ? 0x80000000u : 0x7fffffffu)) { \
            LISA_RAISE_INTEGER_DIVIDE_FAULT(); \
        } \
        (result_word) = lisa_div_negative ? 0u - lisa_div_quotient : lisa_div_quotient; \
    } while (0)

extern LisaMemoryTouchRegion volatile g_lisaMemoryTouchRegions[LISA_MEMORY_TOUCH_REGIONS];
extern int32_t volatile g_lisaMemoryTouchWordCount; /* VA0063C5B0, DWORD units */
int32_t volatile g_lisaMemoryTouchIteration = 1; /* VA0049C9BC */
int32_t volatile g_lisaSceneResetState = 0; /* VA0049C9AC; further role unclassified */
extern void ** volatile g_lisaOwnedAllocations; /* VA0063C5D0 */
extern int32_t volatile g_lisaOwnedAllocationCount; /* VA0063C5D4 */
extern void ** volatile g_lisaVisibleObjects; /* VA0063C5CC */
extern void ** volatile g_lisaVisibleSubmeshes; /* VA0063C5FC */
extern LisaDepthCommand ** volatile g_lisaDepthBuckets; /* VA0063B5E8 */
extern LisaCamera * volatile g_lisaCamera; /* VA0063C5F0 */
extern uint8_t * volatile g_lisaVertexStorage; /* VA0063C5EC */
extern uint32_t * volatile g_lisaDrawCommands; /* VA0063C5BC; aliases vertex storage */
extern LisaDepthCommand * volatile g_lisaDepthCommands; /* VA0063B600 */
extern uint8_t ** volatile g_lisaTextureSheets; /* VA0063C5C8; shared PE zero region */
extern uint8_t * volatile g_lisaRasterPacketStorage; /* VA0063C600 */
extern float * volatile g_lisaSineBacking; /* VA0063B5F4 */
extern float * volatile g_lisaCosineBacking; /* VA0063B5F8; backing plus900 floats */
extern int32_t volatile g_lisaWorldWidth; /* VA0063C608 */
extern int32_t volatile g_lisaWorldHeight; /* VA0063C60C */
extern int32_t volatile g_lisaGridColumns; /* VA0063C5B8 */
extern LisaSpatialObject ** volatile g_lisaGridCells; /* VA0063B5EC */
extern LisaSpatialObject ** volatile g_lisaFreeObjectSlots; /* VA0063C5C0 */
extern LisaSpatialObject ** volatile g_lisaNextFreeObjectSlot; /* VA0063C5E8 */
extern LisaSpatialObject * volatile g_lisaSpatialObjects; /* VA0063C5DC */
extern uint8_t volatile g_lisaRgbPaletteLookup[LISA_RGB_PALETTE_LOOKUP_SIZE]; /* VA004CDD18 */
int32_t volatile g_lisaTextureExpansionMode = 0x13131313; /* VA0049C9B4 */

/* Original writable path span VA49C9C4..49C9E4. Each gap is original
 * alignment, not an invented string capacity. No pointer initializer. */
#include "lisa_lookup_paths.h"
LisaLookupPathStrings g_lisaLookupPaths = {
    "wb",0,".tab",{0,0,0},"conv",{0,0,0},".\\levels\\",{0,0}
};
enum {
    LP_WRITE=offsetof(LisaLookupPathStrings,write_mode),LP_EXTENSION=offsetof(LisaLookupPathStrings,extension),
    LP_SUFFIX=offsetof(LisaLookupPathStrings,suffix),LP_DIRECTORY=offsetof(LisaLookupPathStrings,directory)
};
typedef char LisaLookupPathLayout[(sizeof(LisaLookupPathStrings)==32 &&
    offsetof(LisaLookupPathStrings,write_mode)==0 && offsetof(LisaLookupPathStrings,write_alignment)==3 &&
    offsetof(LisaLookupPathStrings,extension)==4 && offsetof(LisaLookupPathStrings,extension_alignment)==9 &&
    offsetof(LisaLookupPathStrings,suffix)==12 && offsetof(LisaLookupPathStrings,suffix_alignment)==17 &&
    offsetof(LisaLookupPathStrings,directory)==20 && offsetof(LisaLookupPathStrings,directory_alignment)==30) ? 1 : -1];

/* Original saves, RGB search words, reused concat/checksum text slot and
 * filename. This checked view adds no runtime frame or image storage. */
#pragma pack(push,4)
typedef struct LisaLookupFrame {
    uint32_t saved_ebp,saved_edi,saved_esi,saved_ebx;
    int32_t index,red,green,blue,selected;
    union {uint32_t concat_count;char checksum_text[20];} text;
    char filename[32];
    void *return_address;
    uint32_t unused;
    const volatile uint8_t *palette;
} LisaLookupFrame;
#pragma pack(pop)
enum {
    LK_ARGS1=sizeof(uint32_t),LK_ARGS2=2*sizeof(uint32_t),LK_ARGS3=3*sizeof(uint32_t),LK_ARGS4=4*sizeof(uint32_t),
    LK_SAVES=4*sizeof(uint32_t),LK_FRAME=offsetof(LisaLookupFrame,return_address),LK_LOCAL=LK_FRAME-LK_SAVES,
    LK_INDEX=offsetof(LisaLookupFrame,index),LK_RED=offsetof(LisaLookupFrame,red),LK_GREEN=offsetof(LisaLookupFrame,green),
    LK_BLUE=offsetof(LisaLookupFrame,blue),LK_SELECTED=offsetof(LisaLookupFrame,selected),LK_TEXT=offsetof(LisaLookupFrame,text),
    LK_FILENAME=offsetof(LisaLookupFrame,filename),LK_PALETTE=offsetof(LisaLookupFrame,palette),
    LK_CUBE=sizeof(g_lisaRgbPaletteLookup)
};
typedef char LisaLookupNativeLayout[(sizeof(LisaLookupFrame)==100 && sizeof(void *)==4 &&
    LK_ARGS1==4 && LK_ARGS2==8 && LK_ARGS3==12 && LK_ARGS4==16 && LK_SAVES==16 && LK_FRAME==88 && LK_LOCAL==72 &&
    LK_INDEX==16 && LK_RED==20 && LK_GREEN==24 && LK_BLUE==28 && LK_SELECTED==32 && LK_TEXT==36 &&
    LK_FILENAME==56 && LK_PALETTE==96 && LK_CUBE==262144 && offsetof(LisaLookupFrame,unused)==92 &&
    offsetof(LisaLookupFrame,saved_ebp)==0 && offsetof(LisaLookupFrame,saved_edi)==4 &&
    offsetof(LisaLookupFrame,saved_esi)==8 && offsetof(LisaLookupFrame,saved_ebx)==12) ? 1 : -1];

/* @original Lisa_LoadOrCreateShadingTable (IGN_WIN.EXE @ 0x00448620, original source unknown)
 * @fidelity EXACT
 * Native rotate, reused local lifetimes, REP concatenation and conditional
 * palette search exception after complete-owner C trials. The original NOP
 * at+007 is retained; local size optimization selects implicit-one ROL.
 * See windows_lisa_lookup_schedule.md. No padding or instruction arrays.
 */
#pragma optimize("s",on)
__declspec(naked)
void Lisa_LoadOrCreateShadingTable(uint32_t unused,
    const volatile uint8_t *rgb_palette)
{
    extern char g_fileReadMode[3];
    __asm {
        sub esp, LK_LOCAL
        xor edx, edx
        xor eax, eax
        nop
        push ebx
        push esi
        push edi
        push ebp
        mov ebp, dword ptr [esp+LK_PALETTE]
lookup_at_010:
        xor ecx, ecx
        mov cl, byte ptr [ebp + eax]
        inc eax
        add edx, ecx
        rol edx, 1
        cmp eax, 0x300
        jl lookup_at_010
        and edx, 0xffff
        xor ebx, ebx
        mov edi, offset g_lisaLookupPaths+LP_DIRECTORY
        mov ecx, 0xffffffff
        sub eax, eax
        mov byte ptr [esp+LK_FILENAME], bl
        repne scasb
        not ecx
        sub edi, ecx
        mov dword ptr [esp+LK_TEXT], ecx
        mov esi, edi
        mov ecx, 0xffffffff
        lea edi, [esp+LK_FILENAME]
        sub eax, eax
        repne scasb
        dec edi
        mov ecx, dword ptr [esp+LK_TEXT]
        shr ecx, 2
        rep movsd
        mov ecx, dword ptr [esp+LK_TEXT]
        push 0x10
        and ecx, 3
        rep movsb
        lea eax, [esp+LK_TEXT+LK_ARGS1]
        push eax
        push edx
        call _ultoa
        lea edi, [esp+LK_TEXT+LK_ARGS3]
        add esp, LK_ARGS3
        mov ecx, 0xffffffff
        sub eax, eax
        repne scasb
        not ecx
        sub edi, ecx
        mov edx, ecx
        mov esi, edi
        mov ecx, 0xffffffff
        lea edi, [esp+LK_FILENAME]
        sub eax, eax
        repne scasb
        dec edi
        mov ecx, edx
        shr ecx, 2
        rep movsd
        mov ecx, edx
        and ecx, 3
        rep movsb
        mov edi, offset g_lisaLookupPaths+LP_SUFFIX
        mov ecx, 0xffffffff
        sub eax, eax
        repne scasb
        not ecx
        sub edi, ecx
        mov edx, ecx
        mov esi, edi
        mov ecx, 0xffffffff
        lea edi, [esp+LK_FILENAME]
        sub eax, eax
        repne scasb
        dec edi
        mov ecx, edx
        shr ecx, 2
        rep movsd
        mov ecx, edx
        and ecx, 3
        rep movsb
        mov edi, offset g_lisaLookupPaths+LP_EXTENSION
        mov ecx, 0xffffffff
        sub eax, eax
        repne scasb
        not ecx
        sub edi, ecx
        mov edx, ecx
        mov esi, edi
        mov ecx, 0xffffffff
        lea edi, [esp+LK_FILENAME]
        sub eax, eax
        repne scasb
        dec edi
        mov ecx, edx
        shr ecx, 2
        rep movsd
        mov ecx, edx
        push offset g_fileReadMode
        and ecx, 3
        rep movsb
        lea eax, [esp+LK_FILENAME+LK_ARGS1]
        push eax
        call fopen
        add esp, LK_ARGS2
        mov esi, eax
        test esi, esi
        je lookup_at_143
        push esi
        push 0x40000
        push 1
        push offset g_lisaRgbPaletteLookup
        call fread
        add esp, LK_ARGS4
        mov ebx, eax
        push esi
        call fclose
        add esp, LK_ARGS1
lookup_at_143:
        cmp ebx, 0x40000
        je lookup_at_22f
        mov dword ptr [esp+LK_INDEX], 0
lookup_at_157:
        mov eax, dword ptr [esp+LK_INDEX]
        and eax, 0x3f000
        shr eax, 0xa
        mov dword ptr [esp+LK_RED], eax
        mov eax, dword ptr [esp+LK_INDEX]
        and eax, 0xfc0
        xor ecx, ecx
        shr eax, 4
        mov edx, 0x7f000000
        mov dword ptr [esp+LK_GREEN], eax
        mov eax, dword ptr [esp+LK_INDEX]
        and eax, 0x3f
        shl eax, 2
        mov dword ptr [esp+LK_BLUE], eax
        xor eax, eax
lookup_at_18e:
        mov esi, dword ptr [esp+LK_RED]
        xor ebx, ebx
        mov bl, byte ptr [ecx + ebp]
        sub esi, ebx
        imul esi, esi
        cmp esi, edx
        jge lookup_at_1d0
        mov edi, dword ptr [esp+LK_GREEN]
        xor ebx, ebx
        mov bl, byte ptr [ecx + ebp + 1]
        sub edi, ebx
        imul edi, edi
        add esi, edi
        cmp esi, edx
        jge lookup_at_1d0
        mov edi, dword ptr [esp+LK_BLUE]
        xor ebx, ebx
        mov bl, byte ptr [ecx + ebp + 2]
        sub edi, ebx
        imul edi, edi
        add esi, edi
        cmp esi, edx
        jge lookup_at_1d0
        mov edx, esi
        mov dword ptr [esp+LK_SELECTED], eax
lookup_at_1d0:
        add ecx, 3
        inc eax
        cmp eax, 0x100
        jl lookup_at_18e
        mov cl, byte ptr [esp+LK_SELECTED]
        mov eax, dword ptr [esp+LK_INDEX]
        inc eax
        mov dword ptr [esp+LK_INDEX], eax
        cmp eax, 0x40000
        mov byte ptr g_lisaRgbPaletteLookup[eax-1], cl
        jl lookup_at_157
        lea eax, [esp+LK_FILENAME]
        push offset g_lisaLookupPaths+LP_WRITE
        push eax
        call fopen
        add esp, LK_ARGS2
        mov esi, eax
        test esi, esi
        je lookup_at_22f
        push esi
        push 0x40000
        push 1
        push offset g_lisaRgbPaletteLookup
        call fwrite
        add esp, LK_ARGS4
        push esi
        call fclose
        add esp, LK_ARGS1
lookup_at_22f:
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, LK_LOCAL
        ret
    }
}
#pragma optimize("",on)


typedef struct LisaTexturePatternCacheEntry {
    uint32_t key;
    union {
        uint8_t pixels[4][4];
        uint32_t rows[4];
    } pattern;
} LisaTexturePatternCacheEntry;
typedef char Lisa_TextureCacheStride20[(sizeof(LisaTexturePatternCacheEntry) == 20) ? 1 : -1];
typedef char Lisa_TextureBinding84[(sizeof(LisaTextureBinding) == 84) ? 1 : -1];
typedef char Lisa_TextureExpandedOffset20[(offsetof(LisaTextureBinding, expanded_planes) == 20) ? 1 : -1];

typedef char Lisa_Pointer32[(sizeof(void *) == 4) ? 1 : -1];
typedef char Lisa_ClearCommand12[(sizeof(LisaRasterClearCommand) == 12) ? 1 : -1];
typedef char Lisa_ClearCommandColor4[(offsetof(LisaRasterClearCommand, color_index_word) == 4) ? 1 : -1];
typedef char Lisa_ClearCommandShade8[(offsetof(LisaRasterClearCommand, shading_word) == 8) ? 1 : -1];
typedef char Lisa_CommandRect16[(sizeof(LisaRasterCommandRect) == 16) ? 1 : -1];
typedef char Lisa_ClearWork16[(sizeof(LisaRasterClearWork) == 16) ? 1 : -1];
typedef char Lisa_ClearCursor24[(sizeof(LisaRasterClearCursor) == 24) ? 1 : -1];
typedef char Lisa_ClearCursorOutput4[(offsetof(LisaRasterClearCursor, output) == 4) ? 1 : -1];
typedef char Lisa_ClearCursorNext20[(offsetof(LisaRasterClearCursor, next_command) == 20) ? 1 : -1];
typedef char Lisa_LookupTrianglePacket36[(sizeof(LisaRasterLookupTriangleCommand) == 36) ? 1 : -1];
typedef char Lisa_LookupTriangleColor28[(offsetof(LisaRasterLookupTriangleCommand, color_index_word) == 28) ? 1 : -1];
typedef char Lisa_LookupTriangleLookup32[(offsetof(LisaRasterLookupTriangleCommand, lookup_word) == 32) ? 1 : -1];
typedef char Lisa_LookupTriangleWork56[(sizeof(LisaRasterLookupTriangleWork) == 56) ? 1 : -1];
typedef char Lisa_LookupTriangleVertices32[(offsetof(LisaRasterLookupTriangleWork, vertices) == 32) ? 1 : -1];
typedef char Lisa_PointClip16[(sizeof(LisaRasterPointClip) == 16) ? 1 : -1];
typedef char Lisa_PointCommand24[(sizeof(LisaRasterPointCommand) == 24) ? 1 : -1];
typedef char Lisa_PointColor16[(offsetof(LisaRasterPointCommand, color_index_word) == 16) ? 1 : -1];
typedef char Lisa_PointShade20[(offsetof(LisaRasterPointCommand, shading_word) == 20) ? 1 : -1];
typedef char Lisa_LookupPoint20[(sizeof(LisaRasterLookupPointCommand) == 20) ? 1 : -1];
typedef char Lisa_LookupPointColor12[(offsetof(LisaRasterLookupPointCommand, color_index_word) == 12) ? 1 : -1];
typedef char Lisa_LookupPointLookup16[(offsetof(LisaRasterLookupPointCommand, lookup_word) == 16) ? 1 : -1];
typedef char Lisa_Double64[(sizeof(double) == 8) ? 1 : -1];
typedef char Lisa_Float32[(sizeof(float) == 4) ? 1 : -1];
typedef char Lisa_Camera168[(sizeof(LisaCamera) == 168) ? 1 : -1];
typedef char Lisa_CameraZoom48[(offsetof(LisaCamera, zoom) == 48) ? 1 : -1];
typedef char Lisa_CameraOptions56[(offsetof(LisaCamera, render_pass_options) == 56) ? 1 : -1];
typedef char Lisa_CameraProjection128[(offsetof(LisaCamera, projection_scale_x) == 128) ? 1 : -1];
typedef char Lisa_CameraProjectionY132[(offsetof(LisaCamera, projection_scale_y) == 132) ? 1 : -1];
typedef char Lisa_CameraDepth136[(offsetof(LisaCamera, depth_bias) == 136) ? 1 : -1];
typedef char Lisa_CameraCenter156[(offsetof(LisaCamera, screen_center_x) == 156) ? 1 : -1];
typedef char Lisa_CameraCenterY160[(offsetof(LisaCamera, screen_center_y) == 160) ? 1 : -1];
typedef char Lisa_DepthCommand8[(sizeof(LisaDepthCommand) == 8) ? 1 : -1];
typedef char Lisa_TouchRegion8[(sizeof(LisaMemoryTouchRegion) == 8) ? 1 : -1];
typedef char Lisa_SpatialStride42[(sizeof(LisaSpatialObject) == 42) ? 1 : -1];
typedef char Lisa_SpatialRadius34[(offsetof(LisaSpatialObject, radius) == 34) ? 1 : -1];
typedef char Lisa_SpatialLink38[(offsetof(LisaSpatialObject, spatial_link) == 38) ? 1 : -1];
typedef char Lisa_ObjectDescriptor32[(sizeof(LisaObjectDescriptor) == 32) ? 1 : -1];
typedef char Lisa_ObjectVertex12[(sizeof(LisaObjectVertex) == 12) ? 1 : -1];
typedef char Lisa_ObjectVertexY4[(offsetof(LisaObjectVertex, y) == 4) ? 1 : -1];
typedef char Lisa_ObjectVertexZ8[(offsetof(LisaObjectVertex, z) == 8) ? 1 : -1];
typedef char Lisa_PerspectiveScratch4[(sizeof(LisaRasterPerspectiveScratch) == 4) ? 1 : -1];
typedef char Lisa_PerspectiveLongY16[(offsetof(LisaRasterPerspectiveRowProgress, long_y8_8) == 16) ? 1 : -1];
typedef char Lisa_PerspectiveFraction20[(offsetof(LisaRasterPerspectiveRowProgress, long_fraction) == 20) ? 1 : -1];
typedef char Lisa_PerspectiveGradient_long_x_slope[(offsetof(LisaRasterPerspectiveGradientWork, long_x_slope) == 0) ? 1 : -1];
typedef char Lisa_PerspectiveGradient_upper_x_slope[(offsetof(LisaRasterPerspectiveGradientWork, upper_x_slope) == 4) ? 1 : -1];
typedef char Lisa_PerspectiveGradient_long_depth_length[(offsetof(LisaRasterPerspectiveGradientWork, long_depth_length) == 8) ? 1 : -1];
typedef char Lisa_PerspectiveGradient_long_depth_delta[(offsetof(LisaRasterPerspectiveGradientWork, long_depth_delta) == 12) ? 1 : -1];
typedef char Lisa_PerspectiveGradient_upper_depth_length[(offsetof(LisaRasterPerspectiveGradientWork, upper_depth_length) == 16) ? 1 : -1];
typedef char Lisa_PerspectiveGradient_upper_depth_delta[(offsetof(LisaRasterPerspectiveGradientWork, upper_depth_delta) == 20) ? 1 : -1];
typedef char Lisa_PerspectiveLower_x_slope[(offsetof(LisaRasterPerspectiveLowerGradients, x_slope) == 0) ? 1 : -1];
typedef char Lisa_PerspectiveLower_depth_delta[(offsetof(LisaRasterPerspectiveLowerGradients, depth_delta) == 8) ? 1 : -1];
typedef char Lisa_PerspectiveLower_depth_length[(offsetof(LisaRasterPerspectiveLowerGradients, depth_length) == 12) ? 1 : -1];
typedef char Lisa_PerspectiveVertex20[(sizeof(LisaRasterPerspectiveVertexWork) == 20) ? 1 : -1];
typedef char Lisa_PerspectiveVertexDepth8[(offsetof(LisaRasterPerspectiveVertexWork, depth_word) == 8) ? 1 : -1];
typedef char Lisa_PerspectiveSortVertices0[(offsetof(LisaRasterPerspectiveSortWork, vertices) == 0) ? 1 : -1];
typedef char Lisa_PerspectiveLowerScale4[(offsetof(LisaRasterPerspectiveLowerGradients, length_scale) == 4) ? 1 : -1];
typedef char Lisa_ObjectVertices8[(offsetof(LisaObjectMesh, vertices) == 8) ? 1 : -1];
typedef char Lisa_RasterEdgeState96[(sizeof(LisaRasterEdgeState) == 96) ? 1 : -1];
typedef char Lisa_RasterTriangle48[(sizeof(LisaRasterTriangle) == 48) ? 1 : -1];
typedef char Lisa_RasterGradientState20[(sizeof(LisaRasterGradientState) == 20) ? 1 : -1];
typedef char Lisa_RasterEdgeStartUOffset[(offsetof(LisaRasterEdgeState, start_u) == 0x44) ? 1 : -1];
typedef char Lisa_RasterEdgeStartVOffset[(offsetof(LisaRasterEdgeState, start_v) == 0x48) ? 1 : -1];
typedef char Lisa_RasterEdgeUStepOffset[(offsetof(LisaRasterEdgeState, u_step) == 0x4c) ? 1 : -1];
typedef char Lisa_RasterEdgeVStepOffset[(offsetof(LisaRasterEdgeState, v_step) == 0x50) ? 1 : -1];
typedef char Lisa_RasterEdgeClipCursorOffset[(offsetof(LisaRasterEdgeState, opaque_clipped_output_cursor) == 0x54) ? 1 : -1];
typedef char Lisa_RasterEdgeStartXOffset[(offsetof(LisaRasterEdgeState, start_x) == 0x58) ? 1 : -1];
typedef char Lisa_RasterEdgeXStepOffset[(offsetof(LisaRasterEdgeState, x_step) == 0x5c) ? 1 : -1];

/* @original Lisa_PrintVersion (IGN_WIN.EXE @ 0x0045B4F0, original source unknown)
 * @fidelity EXACT
 */
int Lisa_PrintVersion(void)
{
    printf("\nLisa 2 Development System, %s\n", "Compilation 0.91.0");
    printf("Copyright (c) UDS, 1995-1996\n\n");
    return 0;
}

/* Original 2x2 leaf frame and mutable borrowed pointer slots. This layout
 * view allocates no object and leaves every existing public type intact. */
#pragma pack(push,4)
typedef struct LisaFilter2x2Frame {
    uint32_t saved_ebp,saved_edi,saved_esi,saved_ebx;
    int32_t x;
    union {uint32_t first_color_offset,chosen_index;} color;
    int32_t y,last_column,sum[3],last_row,error[3];
    void *return_address;
    const volatile uint8_t *source;
    volatile uint8_t *destination;
    int32_t width,height,stride;
    const volatile LisaTexturePaletteColor *palette;
    uint32_t unused;
} LisaFilter2x2Frame;
#pragma pack(pop)
enum {
    F2_WORD=sizeof(uint32_t),F2_SAVES=4*sizeof(uint32_t),F2_FRAME=offsetof(LisaFilter2x2Frame,return_address),
    F2_LOCAL=F2_FRAME-F2_SAVES,F2_X=offsetof(LisaFilter2x2Frame,x),F2_COLOR=offsetof(LisaFilter2x2Frame,color),
    F2_Y=offsetof(LisaFilter2x2Frame,y),F2_LAST_COLUMN=offsetof(LisaFilter2x2Frame,last_column),
    F2_SUM=offsetof(LisaFilter2x2Frame,sum),F2_LAST_ROW=offsetof(LisaFilter2x2Frame,last_row),
    F2_ERROR=offsetof(LisaFilter2x2Frame,error),F2_SOURCE=offsetof(LisaFilter2x2Frame,source),
    F2_DEST=offsetof(LisaFilter2x2Frame,destination),F2_WIDTH=offsetof(LisaFilter2x2Frame,width),
    F2_HEIGHT=offsetof(LisaFilter2x2Frame,height),F2_STRIDE=offsetof(LisaFilter2x2Frame,stride),
    F2_PALETTE=offsetof(LisaFilter2x2Frame,palette),F2_UNUSED=offsetof(LisaFilter2x2Frame,unused)
};
typedef char LisaFilter2x2NativeLayout[(sizeof(LisaFilter2x2Frame)==92 && sizeof(void *)==4 &&
    F2_WORD==4 && F2_SAVES==16 && F2_FRAME==60 && F2_LOCAL==44 && F2_X==16 && F2_COLOR==20 &&
    F2_Y==24 && F2_LAST_COLUMN==28 && F2_SUM==32 && F2_LAST_ROW==44 && F2_ERROR==48 &&
    F2_SOURCE==64 && F2_DEST==68 && F2_WIDTH==72 && F2_HEIGHT==76 && F2_STRIDE==80 &&
    F2_PALETTE==84 && F2_UNUSED==88 && offsetof(LisaFilter2x2Frame,saved_ebp)==0 &&
    offsetof(LisaFilter2x2Frame,saved_edi)==4 && offsetof(LisaFilter2x2Frame,saved_esi)==8 &&
    offsetof(LisaFilter2x2Frame,saved_ebx)==12 && sizeof(LisaTexturePaletteColor)==4 &&
    offsetof(LisaTexturePaletteColor,opaque)==3 && sizeof(g_lisaRgbPaletteLookup)==262144) ? 1 : -1];

/* @original Lisa_FilterTexture2x2 (IGN_WIN.EXE @ 0x00447FB0, original source unknown)
 * @fidelity EXACT
 * Native pre-frame height load, borrowed argument writes and live feedback
 * exception after complete-owner C trials. See windows_lisa_texture_2x2_schedule.md.
 * Preserve the three original NOPs at+198/+1A8/+1B6; no added padding or blobs.
 */
#pragma optimize("s",on)
__declspec(naked)
void Lisa_FilterTexture2x2(const volatile uint8_t * volatile source,
    volatile uint8_t * volatile destination, int32_t width, int32_t height, int32_t stride,
    const volatile LisaTexturePaletteColor *palette, uint32_t unused)
{
    __asm {
        mov eax, dword ptr [esp+F2_HEIGHT-F2_FRAME]
        sub esp, F2_LOCAL
        test eax, eax
        mov dword ptr [esp+F2_Y-F2_SAVES], 0
        push ebx
        push esi
        push edi
        push ebp
        jle filter2_at_237
        mov ebp, dword ptr [esp+F2_PALETTE]
filter2_at_01f:
        lea eax, [esp+F2_ERROR]
        mov dword ptr [esp+F2_X], 0
        mov dword ptr [eax], 0
        mov dword ptr [eax + 4], 0
        mov dword ptr [eax + 8], 0
        mov eax, dword ptr [esp+F2_WIDTH]
        test eax, eax
        jle filter2_at_1fa
        dec eax
        mov dword ptr [esp+F2_LAST_COLUMN], eax
        mov eax, dword ptr [esp+F2_HEIGHT]
        dec eax
        mov dword ptr [esp+F2_LAST_ROW], eax
filter2_at_059:
        xor edx, edx
        mov ecx, dword ptr [esp+F2_SOURCE]
        xor esi, esi
        lea eax, [esp+F2_SUM]
        mov dl, byte ptr [ecx]
        shl edx, 2
        mov dword ptr [esp+F2_COLOR], edx
filter2_at_06e:
        mov ecx, dword ptr [esp+F2_COLOR]
        xor edx, edx
        add ecx, esi
        mov ebx, dword ptr [esp+F2_X]
        mov dl, byte ptr [ecx + ebp]
        mov ecx, dword ptr [esp+F2_LAST_COLUMN]
        mov dword ptr [eax], edx
        cmp ebx, ecx
        jge filter2_at_09c
        xor ebx, ebx
        mov ecx, dword ptr [esp+F2_SOURCE]
        mov bl, byte ptr [ecx + 1]
        xor ecx, ecx
        lea edi, [esi + ebx*4]
        mov cl, byte ptr [edi + ebp]
        add ecx, edx
        jmp filter2_at_0a3
filter2_at_09c:
        lea ecx, [edx*2]
filter2_at_0a3:
        mov ebx, dword ptr [esp+F2_LAST_ROW]
        mov dword ptr [eax], ecx
        cmp dword ptr [esp+F2_Y], ebx
        jge filter2_at_0f8
        mov ecx, dword ptr [esp+F2_SOURCE]
        mov edi, dword ptr [eax]
        xor edx, edx
        mov ebx, dword ptr [esp+F2_STRIDE]
        mov dl, byte ptr [ebx + ecx]
        xor ecx, ecx
        lea ebx, [esi + edx*4]
        mov edx, dword ptr [esp+F2_LAST_COLUMN]
        mov cl, byte ptr [ebx + ebp]
        mov ebx, dword ptr [esp+F2_X]
        add edi, ecx
        cmp ebx, edx
        mov dword ptr [eax], edi
        jge filter2_at_0f2
        mov ecx, dword ptr [esp+F2_SOURCE]
        xor edx, edx
        mov ebx, dword ptr [esp+F2_STRIDE]
        mov dl, byte ptr [ebx + ecx + 1]
        xor ecx, ecx
        lea ebx, [esi + edx*4]
        mov cl, byte ptr [ebx + ebp]
        add ecx, edi
        mov dword ptr [eax], ecx
        jmp filter2_at_125
filter2_at_0f2:
        add ecx, edi
        mov dword ptr [eax], ecx
        jmp filter2_at_125
filter2_at_0f8:
        mov edi, dword ptr [eax]
        mov ebx, dword ptr [esp+F2_X]
        add edi, edx
        mov ecx, dword ptr [esp+F2_LAST_COLUMN]
        mov dword ptr [eax], edi
        cmp ebx, ecx
        jge filter2_at_121
        xor edx, edx
        mov ecx, dword ptr [esp+F2_SOURCE]
        mov dl, byte ptr [ecx + 1]
        xor ecx, ecx
        lea ebx, [esi + edx*4]
        mov cl, byte ptr [ebx + ebp]
        add ecx, edi
        mov dword ptr [eax], ecx
        jmp filter2_at_125
filter2_at_121:
        add edi, edx
        mov dword ptr [eax], edi
filter2_at_125:
        add eax, 4
        inc esi
        lea ecx, [esp+F2_LAST_ROW]
        cmp eax, ecx
        jb filter2_at_06e
        xor edx, edx
filter2_at_137:
        mov eax, dword ptr [esp+edx+F2_ERROR]
        mov ecx, dword ptr [esp+edx+F2_SUM]
        lea eax, [eax + ecx + 8]
        mov dword ptr [esp+edx+F2_SUM], eax
        cmp eax, 0x3ff
        jle filter2_at_156
        mov dword ptr [esp+edx+F2_SUM], 0x3ff
filter2_at_156:
        mov eax, dword ptr [esp+edx+F2_SUM]
        test eax, eax
        jge filter2_at_166
        mov dword ptr [esp+edx+F2_SUM], 0
filter2_at_166:
        add edx, 4
        cmp edx, 0xc
        jl filter2_at_137
        mov ecx, dword ptr [esp+F2_SUM+2*F2_WORD]
        mov eax, dword ptr [esp+F2_SUM]
        and ecx, 0x3f0
        and eax, 0x3f0
        shr ecx, 4
        xor edx, edx
        shl eax, 8
        add ecx, eax
        mov eax, dword ptr [esp+F2_SUM+F2_WORD]
        and eax, 0x3f0
        xor edi, edi
        xor esi, esi
        nop
        mov dl, byte ptr g_lisaRgbPaletteLookup[ecx+eax*4]
        mov eax, dword ptr [esp+F2_DEST]
        mov dword ptr [esp+F2_COLOR], edx
        nop
        mov byte ptr [eax], dl
filter2_at_1ab:
        mov eax, dword ptr [esp+esi+F2_SUM]
        mov ecx, dword ptr [esp+F2_COLOR]
        add esi, 4
        nop
        lea edx, [edi + ecx*4]
        inc edi
        xor ecx, ecx
        mov cl, byte ptr [edx + ebp]
        shl ecx, 2
        sub eax, ecx
        cdq
        sub eax, edx
        sar eax, 1
        cmp esi, 0xc
        mov dword ptr [esp+esi+F2_ERROR-F2_WORD], eax
        jl filter2_at_1ab
        mov eax, dword ptr [esp+F2_DEST]
        mov ecx, dword ptr [esp+F2_SOURCE]
        inc eax
        inc ecx
        mov edx, dword ptr [esp+F2_X]
        mov ebx, dword ptr [esp+F2_WIDTH]
        inc edx
        mov dword ptr [esp+F2_DEST], eax
        mov dword ptr [esp+F2_SOURCE], ecx
        mov dword ptr [esp+F2_X], edx
        cmp edx, ebx
        jl filter2_at_059
filter2_at_1fa:
        mov ecx, dword ptr [esp+F2_WIDTH]
        mov eax, dword ptr [esp+F2_SOURCE]
        sub eax, ecx
        mov edx, dword ptr [esp+F2_STRIDE]
        mov ebx, dword ptr [esp+F2_DEST]
        mov dword ptr [esp+F2_SOURCE], eax
        add eax, edx
        sub ebx, ecx
        mov esi, dword ptr [esp+F2_Y]
        mov dword ptr [esp+F2_SOURCE], eax
        inc esi
        mov edi, dword ptr [esp+F2_HEIGHT]
        mov dword ptr [esp+F2_DEST], ebx
        mov dword ptr [esp+F2_Y], esi
        add ebx, edx
        cmp esi, edi
        mov dword ptr [esp+F2_DEST], ebx
        jl filter2_at_01f
filter2_at_237:
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, F2_LOCAL
        ret
    }
}
#pragma optimize("",on)

/* Original block-filter saves, cached offset/pointer words and borrowed
 * cdecl slots. This view allocates no object or additional image storage. */
#pragma pack(push,4)
typedef struct LisaFilterBlockFrame {
    uint32_t saved_ebp,saved_edi,saved_esi,saved_ebx;
    int32_t x;
    union {uint32_t value;uint8_t byte;} palette_word;
    int32_t y,feedback_channel;
    const volatile uint8_t *lower_right_edge;
    uint32_t lower_row_offset;
    const volatile uint8_t *lower_left_edge;
    uint32_t lower_left_offset;
    const volatile uint8_t *upper_right_edge;
    uint32_t upper_row_offset;
    const volatile uint8_t *upper_left_edge;
    uint32_t upper_left_offset;
    int32_t sum[3];
    uint32_t chosen_index;
    int32_t upper_y,lower_y,error[3];
    void *return_address;
    const volatile uint8_t *source;
    volatile uint8_t *destination;
    int32_t width,height,stride;
    const volatile LisaTexturePaletteColor *palette;
    uint32_t unused;
    int32_t distance;
} LisaFilterBlockFrame;
#pragma pack(pop)
enum {
    FB_WORD=sizeof(uint32_t),FB_SAVES=4*sizeof(uint32_t),FB_FRAME=offsetof(LisaFilterBlockFrame,return_address),
    FB_LOCAL=FB_FRAME-FB_SAVES,FB_X=offsetof(LisaFilterBlockFrame,x),FB_PALETTE_WORD=offsetof(LisaFilterBlockFrame,palette_word),
    FB_Y=offsetof(LisaFilterBlockFrame,y),FB_CHANNEL=offsetof(LisaFilterBlockFrame,feedback_channel),
    FB_LOWER_RIGHT=offsetof(LisaFilterBlockFrame,lower_right_edge),FB_LOWER_ROW=offsetof(LisaFilterBlockFrame,lower_row_offset),
    FB_LOWER_LEFT=offsetof(LisaFilterBlockFrame,lower_left_edge),FB_LOWER_OFFSET=offsetof(LisaFilterBlockFrame,lower_left_offset),
    FB_UPPER_RIGHT=offsetof(LisaFilterBlockFrame,upper_right_edge),FB_UPPER_ROW=offsetof(LisaFilterBlockFrame,upper_row_offset),
    FB_UPPER_LEFT=offsetof(LisaFilterBlockFrame,upper_left_edge),FB_UPPER_OFFSET=offsetof(LisaFilterBlockFrame,upper_left_offset),
    FB_SUM=offsetof(LisaFilterBlockFrame,sum),FB_CHOSEN=offsetof(LisaFilterBlockFrame,chosen_index),
    FB_UPPER_Y=offsetof(LisaFilterBlockFrame,upper_y),FB_LOWER_Y=offsetof(LisaFilterBlockFrame,lower_y),
    FB_ERROR=offsetof(LisaFilterBlockFrame,error),FB_SOURCE=offsetof(LisaFilterBlockFrame,source),
    FB_DEST=offsetof(LisaFilterBlockFrame,destination),FB_WIDTH=offsetof(LisaFilterBlockFrame,width),
    FB_HEIGHT=offsetof(LisaFilterBlockFrame,height),FB_STRIDE=offsetof(LisaFilterBlockFrame,stride),
    FB_PALETTE=offsetof(LisaFilterBlockFrame,palette),FB_UNUSED=offsetof(LisaFilterBlockFrame,unused),
    FB_DISTANCE=offsetof(LisaFilterBlockFrame,distance)
};
typedef char LisaFilterBlockNativeLayout[(sizeof(LisaFilterBlockFrame)==136 && sizeof(void *)==4 &&
    FB_WORD==4 && FB_SAVES==16 && FB_FRAME==100 && FB_LOCAL==84 && FB_X==16 && FB_PALETTE_WORD==20 &&
    FB_Y==24 && FB_CHANNEL==28 && FB_LOWER_RIGHT==32 && FB_LOWER_ROW==36 && FB_LOWER_LEFT==40 &&
    FB_LOWER_OFFSET==44 && FB_UPPER_RIGHT==48 && FB_UPPER_ROW==52 && FB_UPPER_LEFT==56 &&
    FB_UPPER_OFFSET==60 && FB_SUM==64 && FB_CHOSEN==76 && FB_UPPER_Y==80 && FB_LOWER_Y==84 &&
    FB_ERROR==88 && FB_SOURCE==104 && FB_DEST==108 && FB_WIDTH==112 && FB_HEIGHT==116 &&
    FB_STRIDE==120 && FB_PALETTE==124 && FB_UNUSED==128 && FB_DISTANCE==132 &&
    offsetof(LisaFilterBlockFrame,saved_ebp)==0 && offsetof(LisaFilterBlockFrame,saved_edi)==4 &&
    offsetof(LisaFilterBlockFrame,saved_esi)==8 && offsetof(LisaFilterBlockFrame,saved_ebx)==12 &&
    sizeof(LisaTexturePaletteColor)==4 && offsetof(LisaTexturePaletteColor,opaque)==3 &&
    sizeof(g_lisaRgbPaletteLookup)==262144) ? 1 : -1];

/* @original Lisa_FilterTextureBlock (IGN_WIN.EXE @ 0x004481F0, original source unknown)
 * @fidelity EXACT
 * Native cached sampling, wrapped coordinates, lower-edge row-zero bug and
 * live feedback/borrowed destination exception after complete-owner C trials.
 * See windows_lisa_texture_block_schedule.md. Four original NOPs remain at
 * +03C/+180/+1F6/+36A; no added padding or copied instruction arrays.
 */
#pragma optimize("s",on)
__declspec(naked)
void Lisa_FilterTextureBlock(const volatile uint8_t *source,
    volatile uint8_t * volatile destination, int32_t width, int32_t height, int32_t stride,
    const volatile LisaTexturePaletteColor *palette, uint32_t unused,
    int32_t distance)
{
    __asm {
        mov eax, dword ptr [esp+FB_HEIGHT-FB_FRAME]
        sub esp, FB_LOCAL
        test eax, eax
        mov dword ptr [esp+FB_Y-FB_SAVES], 0
        push ebx
        push esi
        push edi
        push ebp
        jle filterb_at_425
        mov ecx, dword ptr [esp+FB_DISTANCE]
        mov edi, dword ptr [esp+FB_SOURCE]
        imul ecx, dword ptr [esp+FB_STRIDE]
        mov eax, dword ptr [esp+FB_WIDTH]
        mov dword ptr [esp+FB_LOWER_ROW], ecx
        add eax, edi
        lea edx, [ecx + edi]
        mov dword ptr [esp+FB_LOWER_LEFT], edx
        nop
        lea ebx, [eax + ecx - 1]
        mov eax, dword ptr [esp+FB_STRIDE]
        dec eax
        mov dword ptr [esp+FB_LOWER_RIGHT], ebx
        imul eax, dword ptr [esp+FB_DISTANCE]
        mov dword ptr [esp+FB_LOWER_OFFSET], eax
        mov eax, dword ptr [esp+FB_WIDTH]
        sub eax, ecx
        lea ebx, [eax + edi - 1]
        mov eax, ecx
        neg eax
        mov ebp, dword ptr [esp+FB_STRIDE]
        mov dword ptr [esp+FB_UPPER_RIGHT], ebx
        mov dword ptr [esp+FB_UPPER_ROW], eax
        mov eax, edi
        sub eax, ecx
        mov esi, dword ptr [esp+FB_PALETTE]
        mov dword ptr [esp+FB_UPPER_LEFT], eax
        mov eax, 0xffffffff
        sub eax, ebp
        imul eax, dword ptr [esp+FB_DISTANCE]
        mov dword ptr [esp+FB_UPPER_OFFSET], eax
filterb_at_08f:
        lea eax, [esp+FB_ERROR]
        mov dword ptr [esp+FB_X], 0
        mov dword ptr [eax], 0
        mov dword ptr [eax + 4], 0
        mov dword ptr [eax + 8], 0
        mov eax, dword ptr [esp+FB_WIDTH]
        test eax, eax
        jle filterb_at_3b8
        mov eax, dword ptr [esp+FB_Y]
        mov ecx, dword ptr [esp+FB_DISTANCE]
        sub eax, ecx
        mov dword ptr [esp+FB_UPPER_Y], eax
        mov eax, dword ptr [esp+FB_Y]
        add eax, ecx
        mov dword ptr [esp+FB_LOWER_Y], eax
filterb_at_0d6:
        xor ecx, ecx
        lea edx, [esp+FB_SUM]
filterb_at_0dc:
        mov eax, dword ptr [esp+FB_UPPER_Y]
        test eax, eax
        jle filterb_at_15b
        mov eax, dword ptr [esp+FB_X]
        mov ebx, dword ptr [esp+FB_DISTANCE]
        sub eax, ebx
        test eax, eax
        jle filterb_at_112
        mov ebp, dword ptr [esp+FB_X]
        xor eax, eax
        add ebp, edi
        mov ebx, dword ptr [esp+FB_UPPER_OFFSET]
        mov al, byte ptr [ebp + ebx]
        xor ebx, ebx
        lea ebp, [ecx + eax*4]
        mov bl, byte ptr [ebp + esi]
        mov dword ptr [edx], ebx
        jmp filterb_at_125
filterb_at_112:
        xor ebx, ebx
        mov eax, dword ptr [esp+FB_UPPER_LEFT]
        mov bl, byte ptr [eax]
        xor eax, eax
        lea ebp, [ecx + ebx*4]
        mov al, byte ptr [ebp + esi]
        mov dword ptr [edx], eax
filterb_at_125:
        mov eax, dword ptr [esp+FB_DISTANCE]
        mov ebx, dword ptr [esp+FB_X]
        add eax, ebx
        mov ebp, dword ptr [esp+FB_WIDTH]
        cmp eax, ebp
        jge filterb_at_151
        mov ebp, dword ptr [esp+FB_DISTANCE]
        xor eax, eax
        add ebp, ebx
        mov ebx, dword ptr [esp+FB_UPPER_ROW]
        add ebp, edi
        mov al, byte ptr [ebp + ebx]
        jmp filterb_at_1a9
filterb_at_151:
        xor eax, eax
        mov ebx, dword ptr [esp+FB_UPPER_RIGHT]
        mov al, byte ptr [ebx]
        jmp filterb_at_1a9
filterb_at_15b:
        mov ebx, dword ptr [esp+FB_X]
        mov eax, dword ptr [esp+FB_DISTANCE]
        sub ebx, eax
        test ebx, ebx
        jle filterb_at_173
        xor eax, eax
        mov al, byte ptr [ebx + edi]
        jmp filterb_at_177
filterb_at_173:
        xor eax, eax
        mov al, byte ptr [edi]
filterb_at_177:
        lea ebp, [ecx + eax*4]
        xor ebx, ebx
        mov eax, dword ptr [esp+FB_WIDTH]
        nop
        mov bl, byte ptr [ebp + esi]
        mov ebp, dword ptr [esp+FB_DISTANCE]
        mov dword ptr [edx], ebx
        mov ebx, dword ptr [esp+FB_X]
        add ebx, ebp
        cmp eax, ebx
        jle filterb_at_19f
        xor eax, eax
        mov al, byte ptr [ebx + edi]
        jmp filterb_at_1a9
filterb_at_19f:
        xor eax, eax
        mov ebx, dword ptr [esp+FB_WIDTH]
        mov al, byte ptr [edi + ebx - 1]
filterb_at_1a9:
        lea ebp, [ecx + eax*4]
        xor ebx, ebx
        mov eax, dword ptr [edx]
        mov bl, byte ptr [ebp + esi]
        add eax, ebx
        mov ebx, dword ptr [esp+FB_LOWER_Y]
        mov dword ptr [edx], eax
        mov eax, dword ptr [esp+FB_HEIGHT]
        cmp eax, ebx
        mov eax, dword ptr [esp+FB_X]
        mov ebx, dword ptr [esp+FB_DISTANCE]
        jle filterb_at_24a
        sub eax, ebx
        test eax, eax
        jle filterb_at_1e7
        mov ebp, dword ptr [esp+FB_X]
        xor eax, eax
        add ebp, edi
        mov ebx, dword ptr [esp+FB_LOWER_OFFSET]
        mov al, byte ptr [ebp + ebx]
        jmp filterb_at_1ef
filterb_at_1e7:
        xor eax, eax
        mov ebx, dword ptr [esp+FB_LOWER_LEFT]
        mov al, byte ptr [ebx]
filterb_at_1ef:
        lea ebp, [ecx + eax*4]
        xor ebx, ebx
        mov eax, dword ptr [edx]
        nop
        mov bl, byte ptr [ebp + esi]
        mov ebp, dword ptr [esp+FB_WIDTH]
        add eax, ebx
        mov ebx, dword ptr [esp+FB_X]
        mov dword ptr [edx], eax
        mov eax, dword ptr [esp+FB_DISTANCE]
        add eax, ebx
        cmp eax, ebp
        jge filterb_at_22e
        mov ebp, dword ptr [esp+FB_DISTANCE]
        mov eax, dword ptr [esp+FB_LOWER_ROW]
        add ebp, ebx
        xor ebx, ebx
        add ebp, edi
        mov bl, byte ptr [ebp + eax]
        jmp filterb_at_2d0
filterb_at_22e:
        xor eax, eax
        mov ebx, dword ptr [esp+FB_LOWER_RIGHT]
        mov al, byte ptr [ebx]
        xor ebx, ebx
        lea ebp, [ecx + eax*4]
        mov eax, dword ptr [edx]
        mov bl, byte ptr [ebp + esi]
        add eax, ebx
        mov dword ptr [edx], eax
        jmp filterb_at_2df
filterb_at_24a:
        sub eax, ebx
        test eax, eax
        mov eax, dword ptr [esp+FB_HEIGHT]
        jle filterb_at_281
        dec eax
        mov ebp, dword ptr [esp+FB_X]
        sub ebp, ebx
        xor ebx, ebx
        add ebp, edi
        imul eax, dword ptr [esp+FB_STRIDE]
        mov bl, byte ptr [ebp + eax]
        mov dword ptr [esp+FB_PALETTE_WORD], 0
        lea ebp, [ecx + ebx*4]
        mov bl, byte ptr [ebp + esi]
        mov byte ptr [esp+FB_PALETTE_WORD], bl
        mov ebx, dword ptr [esp+FB_PALETTE_WORD]
        jmp filterb_at_2a3
filterb_at_281:
        dec eax
        xor ebx, ebx
        imul eax, dword ptr [esp+FB_STRIDE]
        mov dword ptr [esp+FB_PALETTE_WORD], 0
        mov bl, byte ptr [eax + edi]
        lea ebp, [ecx + ebx*4]
        mov bl, byte ptr [ebp + esi]
        mov byte ptr [esp+FB_PALETTE_WORD], bl
        mov ebx, dword ptr [esp+FB_PALETTE_WORD]
filterb_at_2a3:
        mov ebp, dword ptr [edx]
        add ebp, ebx
        mov ebx, dword ptr [esp+FB_WIDTH]
        mov dword ptr [edx], ebp
        mov ebp, dword ptr [esp+FB_DISTANCE]
        add ebp, dword ptr [esp+FB_X]
        cmp ebx, ebp
        jle filterb_at_2c4
        xor ebx, ebx
        mov bl, byte ptr [ebp + edi]
        jmp filterb_at_2d0
filterb_at_2c4:
        mov ebp, dword ptr [esp+FB_WIDTH]
        xor ebx, ebx
        add ebp, edi
        mov bl, byte ptr [ebp + eax - 1]
filterb_at_2d0:
        lea ebp, [ecx + ebx*4]
        xor eax, eax
        mov ebx, dword ptr [edx]
        mov al, byte ptr [ebp + esi]
        add ebx, eax
        mov dword ptr [edx], ebx
filterb_at_2df:
        add edx, 4
        inc ecx
        lea eax, [esp+FB_CHOSEN]
        cmp edx, eax
        jb filterb_at_0dc
        xor edx, edx
filterb_at_2f1:
        mov ecx, dword ptr [esp+edx+FB_ERROR]
        mov eax, dword ptr [esp+edx+FB_SUM]
        lea eax, [ecx + eax + 8]
        mov dword ptr [esp+edx+FB_SUM], eax
        cmp eax, 0x3ff
        jle filterb_at_310
        mov dword ptr [esp+edx+FB_SUM], 0x3ff
filterb_at_310:
        mov eax, dword ptr [esp+edx+FB_SUM]
        test eax, eax
        jge filterb_at_320
        mov dword ptr [esp+edx+FB_SUM], 0
filterb_at_320:
        add edx, 4
        cmp edx, 0xc
        jl filterb_at_2f1
        mov edx, dword ptr [esp+FB_SUM+FB_WORD]
        mov eax, dword ptr [esp+FB_SUM+2*FB_WORD]
        and edx, 0x3f0
        and eax, 0x3f0
        shr eax, 4
        xor ecx, ecx
        lea edx, [eax + edx*4]
        mov eax, dword ptr [esp+FB_SUM]
        and eax, 0x3f0
        mov ebx, dword ptr [esp+FB_X]
        shl eax, 8
        mov dword ptr [esp+FB_CHANNEL], 0
        mov cl, byte ptr g_lisaRgbPaletteLookup[edx+eax]
        mov eax, dword ptr [esp+FB_DEST]
        mov dword ptr [esp+FB_CHOSEN], ecx
        nop
        mov byte ptr [eax + ebx], cl
        xor ebx, ebx
filterb_at_370:
        mov eax, dword ptr [esp+ebx+FB_SUM]
        mov ebp, dword ptr [esp+FB_CHANNEL]
        mov ecx, dword ptr [esp+FB_CHOSEN]
        add ebx, 4
        add ebp, esi
        xor edx, edx
        mov dl, byte ptr [ebp + ecx*4]
        shl edx, 2
        sub eax, edx
        cdq
        sub eax, edx
        sar eax, 1
        mov dword ptr [esp+ebx+FB_ERROR-FB_WORD], eax
        mov eax, dword ptr [esp+FB_CHANNEL]
        inc eax
        cmp ebx, 0xc
        mov dword ptr [esp+FB_CHANNEL], eax
        jl filterb_at_370
        mov eax, dword ptr [esp+FB_X]
        mov ecx, dword ptr [esp+FB_WIDTH]
        inc eax
        mov dword ptr [esp+FB_X], eax
        cmp eax, ecx
        jl filterb_at_0d6
filterb_at_3b8:
        mov eax, dword ptr [esp+FB_STRIDE]
        mov ecx, dword ptr [esp+FB_DEST]
        add ecx, eax
        mov edx, dword ptr [esp+FB_LOWER_RIGHT]
        add edx, eax
        mov ebx, dword ptr [esp+FB_LOWER_ROW]
        add ebx, eax
        mov ebp, dword ptr [esp+FB_LOWER_LEFT]
        add ebp, eax
        mov dword ptr [esp+FB_DEST], ecx
        mov ecx, dword ptr [esp+FB_LOWER_OFFSET]
        mov dword ptr [esp+FB_LOWER_RIGHT], edx
        add ecx, eax
        mov dword ptr [esp+FB_LOWER_ROW], ebx
        mov dword ptr [esp+FB_LOWER_LEFT], ebp
        mov dword ptr [esp+FB_LOWER_OFFSET], ecx
        add dword ptr [esp+FB_UPPER_RIGHT], eax
        mov ecx, dword ptr [esp+FB_UPPER_ROW]
        add ecx, eax
        mov dword ptr [esp+FB_UPPER_ROW], ecx
        mov ecx, dword ptr [esp+FB_UPPER_LEFT]
        add ecx, eax
        mov dword ptr [esp+FB_UPPER_LEFT], ecx
        mov ecx, dword ptr [esp+FB_UPPER_OFFSET]
        add ecx, eax
        mov edx, dword ptr [esp+FB_HEIGHT]
        mov eax, dword ptr [esp+FB_Y]
        mov dword ptr [esp+FB_UPPER_OFFSET], ecx
        inc eax
        mov dword ptr [esp+FB_Y], eax
        cmp edx, eax
        jg filterb_at_08f
filterb_at_425:
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, FB_LOCAL
        ret
    }
}
#pragma optimize("",on)

enum {
    SPAN_LOCAL = 0xc4,
    SPAN_SAVED = 4 * sizeof(uint32_t),
    SPAN_SOURCE = SPAN_LOCAL + SPAN_SAVED + sizeof(void *),
    SPAN_PALETTE = SPAN_SOURCE + sizeof(void *),
    SPAN_HEIGHT = SPAN_PALETTE + sizeof(void *) + sizeof(uint32_t),
    SPAN_PLANES = SPAN_HEIGHT + sizeof(int32_t),
    SPAN_CACHE_STRIDE = sizeof(LisaTexturePatternCacheEntry)
};

/* @original Lisa_GenerateTextureSpanTable (IGN_WIN.EXE @ 0x004475C0, original source unknown)
 * @fidelity EXACT
 */
#pragma optimize("", on)
#pragma optimize("s", on)
__declspec(naked)
void Lisa_GenerateTextureSpanTable(const volatile uint8_t *source,
    const volatile LisaTexturePaletteColor *palette, uint32_t unused,
    int32_t height, uint8_t * volatile *expanded_planes)
{
    __asm {
        sub esp, SPAN_LOCAL
        push ebx
        push esi
        push edi
        push ebp
        push SPAN_CACHE_STRIDE
        push 0x10000
        call calloc
        mov dword ptr [esp + 0x54], eax
        add esp, 8
        mov ecx, eax
        mov dword ptr [eax], 1
        mov eax, 0x10000
    clear_pattern_cache:
        mov dword ptr [ecx], 0
        add ecx, SPAN_CACHE_STRIDE
        dec eax
        jne short clear_pattern_cache
        mov ecx, dword ptr [esp + SPAN_PLANES]
        mov eax, dword ptr [esp + SPAN_HEIGHT]
        shl eax, 0xa
        mov dword ptr [esp + 0x3c], ecx
        add eax, 0xffff
        mov esi, dword ptr [esp + SPAN_PALETTE]
        mov dword ptr [esp + 0x40], 0
        mov dword ptr [esp + 0xc8], eax
        mov eax, dword ptr [esp + SPAN_HEIGHT]
        shl eax, 0xa
        mov dword ptr [esp + 0xcc], eax
    allocate_next_strip:
        mov eax, dword ptr [esp + 0xc8]
        push 1
        push eax
        call calloc
        add esp, 8
        mov edx, dword ptr [g_lisaOwnedAllocationCount]
        mov ecx, dword ptr [g_lisaOwnedAllocations]
        inc edx
        mov dword ptr [g_lisaOwnedAllocationCount], edx
        nop
        mov dword ptr [ecx + edx*4 - 4], eax
        add eax, 0xffff
        and eax, 0xffff0000
        mov ecx, dword ptr [g_lisaMemoryTouchWordCount]
        inc ecx
        mov edx, dword ptr [esp + 0xcc]
        inc ecx
        mov ebx, dword ptr [esp + 0x3c]
        mov dword ptr [g_lisaMemoryTouchWordCount], ecx
        add ebx, 0x10
        /* The count is in DWORDs and already includes this region. */
        mov dword ptr g_lisaMemoryTouchRegions[ecx*4-8], eax
        mov dword ptr [esp + 0x3c], ebx
        mov ebp, dword ptr [esp + SPAN_HEIGHT]
        mov dword ptr g_lisaMemoryTouchRegions[ecx*4-4], edx
        mov dword ptr [ebx - 0x10], eax
        test ebp, ebp
        mov dword ptr [esp + 0x48], 0
        mov dword ptr [ebx - 0xc], eax
        mov dword ptr [ebx - 8], eax
        mov dword ptr [ebx - 4], eax
        jle advance_strip
        lea ecx, [ebp - 1]
        mov dword ptr [esp + 0x88], eax
        mov dword ptr [esp + 0x44], 0
        mov dword ptr [esp + 0xd0], ecx
    start_strip_row:
        mov dword ptr [esp + 0x2c], 0
        mov dword ptr [esp + 0x30], 0
        mov dword ptr [esp + 0x34], 0
        mov dword ptr [esp + 0x20], 0
        mov ecx, dword ptr [esp + 0x88]
        mov dword ptr [esp + 0x28], ecx
    read_next_sample:
        mov eax, dword ptr [esp + 0x40]
        mov ecx, dword ptr [esp + 0x20]
        add eax, ecx
        mov edx, dword ptr [esp + SPAN_SOURCE]
        add eax, edx
        mov ecx, dword ptr [esp + 0x44]
        mov ebx, dword ptr [esp + 0x20]
        cmp ebx, 0x3f
        mov al, byte ptr [eax + ecx]
        mov byte ptr [esp + 0x1c], al
        mov eax, dword ptr [esp + 0x40]
        jge short loc_178
        add eax, ebx
        add eax, edx
        add eax, dword ptr [esp + 0x44]
        mov dl, byte ptr [eax + 1]
        jmp short loc_18d
    loc_178:
        mov ecx, dword ptr [esp + 0x20]
        mov edx, dword ptr [esp + SPAN_SOURCE]
        add eax, ecx
        add eax, edx
        add eax, dword ptr [esp + 0x44]
        mov dl, byte ptr [eax]
    loc_18d:
        mov ecx, dword ptr [esp + 0x48]
        mov byte ptr [esp + 0x38], dl
        cmp ecx, dword ptr [esp + 0xd0]
        jge short loc_1b5
        mov cl, byte ptr [eax + 0x100]
        mov edx, dword ptr [esp + 0x20]
        cmp edx, 0x3f
        jge short loc_1c5
        mov al, byte ptr [eax + 0x101]
        jmp short loc_1c7
    loc_1b5:
        mov cl, byte ptr [eax]
        mov edx, dword ptr [esp + 0x20]
        cmp edx, 0x3f
        jge short loc_1c5
        mov al, byte ptr [eax + 1]
        jmp short loc_1c7
    loc_1c5:
        mov al, cl
    loc_1c7:
        xor edx, edx
        mov dl, al
        xor eax, eax
        mov al, cl
        mov dword ptr [esp + 0x24], edx
        xor edx, edx
        xor ecx, ecx
        mov dl, byte ptr [esp + 0x38]
        mov cl, byte ptr [esp + 0x1c]
        mov edi, dword ptr [esp + 0x24]
        shl edi, 8
        add edi, eax
        shl edi, 8
        add edi, edx
        shl edi, 8
        lea ebx, [edi + ecx]
        mov edi, ebx
        shr edi, 0x11
        add edi, eax
        add edi, edx
        add edi, ebx
        and edi, 0xffff
        shl edi, 2
        lea ebp, [edi + edi*4]
        add ebp, dword ptr [esp + 0x4c]
        cmp dword ptr [ebp], ebx
        je copy_cached_pattern
        lea edi, [ebp + 4]
        mov dword ptr [ebp], ebx
        mov dword ptr [esp + 0x1c], 0
        mov bl, byte ptr [esi + ecx*4]
        mov byte ptr [esp + 0x1c], bl
        mov ebx, dword ptr [esp + 0x1c]
        mov dword ptr [esp + 0x1c], 0
        mov dword ptr [esp + 0xa4], ebx
        mov bl, byte ptr [esi + ecx*4 + 1]
        mov cl, byte ptr [esi + ecx*4 + 2]
        mov byte ptr [esp + 0x1c], bl
        mov ebx, dword ptr [esp + 0x1c]
        mov dword ptr [esp + 0x1c], 0
        mov dword ptr [esp + 0xa8], ebx
        mov byte ptr [esp + 0x1c], cl
        mov ecx, dword ptr [esp + 0x1c]
        mov dword ptr [esp + 0xac], ecx
        xor ecx, ecx
        mov cl, byte ptr [esi + edx*4]
        mov dword ptr [esp + 0x98], ecx
        xor ecx, ecx
        mov cl, byte ptr [esi + edx*4 + 1]
        mov dword ptr [esp + 0x9c], ecx
        xor ecx, ecx
        mov cl, byte ptr [esi + edx*4 + 2]
        mov dword ptr [esp + 0xa0], ecx
        xor ecx, ecx
        mov cl, byte ptr [esi + eax*4]
        mov dword ptr [esp + 0xbc], ecx
        xor ecx, ecx
        mov cl, byte ptr [esi + eax*4 + 1]
        mov edx, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0xc0], ecx
        xor ecx, ecx
        mov cl, byte ptr [esi + eax*4 + 2]
        xor eax, eax
        mov al, byte ptr [esi + edx*4]
        mov dword ptr [esp + 0xc4], ecx
        mov dword ptr [esp + 0xb0], eax
        xor eax, eax
        mov al, byte ptr [esi + edx*4 + 1]
        mov ecx, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0xb4], eax
        mov dword ptr [esp + 0x24], ecx
        mov dword ptr [esp + 0x38], 0
        mov dword ptr [esp + 0x60], 0
        xor eax, eax
        mov al, byte ptr [esi + edx*4 + 2]
        mov dword ptr [esp + 0xb8], eax
        mov eax, dword ptr [esp + 0xa0]
        mov dword ptr [esp + 0x68], 0
        shl eax, 2
        mov dword ptr [esp + 0x5c], eax
        mov eax, dword ptr [esp + 0x9c]
        mov dword ptr [esp + 0x70], 0
        shl eax, 2
        mov dword ptr [esp + 0x64], eax
        mov eax, dword ptr [esp + 0x98]
        shl eax, 2
        mov dword ptr [esp + 0x6c], eax
        mov eax, dword ptr [esp + 0xac]
        mov dword ptr [esp + 0x78], 0
        mov dword ptr [esp + 0x80], 0
        shl eax, 2
        mov dword ptr [esp + 0x1c], 4
        mov dword ptr [esp + 0x74], eax
        lea eax, [ebx*4]
        mov dword ptr [esp + 0x7c], eax
        mov eax, dword ptr [esp + 0xa4]
        shl eax, 2
        mov dword ptr [esp + 0x84], eax
    render_pattern_row:
        mov eax, dword ptr [esp + 0x80]
        mov ecx, dword ptr [esp + 0x84]
        add eax, ecx
        cdq
        and edx, 3
        add eax, edx
        mov edx, dword ptr [esp + 0x7c]
        sar eax, 2
        mov ebx, eax
        mov eax, dword ptr [esp + 0x78]
        add eax, edx
        mov ecx, dword ptr [esp + 0x74]
        cdq
        and edx, 3
        add eax, edx
        sar eax, 2
        mov dword ptr [esp + 0x90], eax
        mov eax, dword ptr [esp + 0x70]
        add eax, ecx
        cdq
        and edx, 3
        add eax, edx
        mov edx, dword ptr [esp + 0x6c]
        sar eax, 2
        mov dword ptr [esp + 0x94], eax
        mov eax, dword ptr [esp + 0x68]
        add eax, edx
        mov ecx, dword ptr [esp + 0x64]
        cdq
        and edx, 3
        add eax, edx
        sar eax, 2
        mov dword ptr [esp + 0x50], eax
        mov eax, dword ptr [esp + 0x60]
        add eax, ecx
        cdq
        and edx, 3
        add eax, edx
        mov edx, dword ptr [esp + 0x5c]
        sar eax, 2
        mov dword ptr [esp + 0x54], eax
        mov eax, dword ptr [esp + 0x38]
        add eax, edx
        cdq
        and edx, 3
        add eax, edx
        sar eax, 2
        mov dword ptr [esp + 0x58], eax
        lea eax, [ebx*4]
        mov dword ptr [esp + 0x10], eax
        mov eax, dword ptr [esp + 0x90]
        shl eax, 2
        xor ecx, ecx
        mov dword ptr [esp + 0x14], eax
        mov eax, dword ptr [esp + 0x94]
        shl eax, 2
        mov dword ptr [esp + 0x18], eax
    loc_437:
        mov eax, dword ptr [esp + ecx + 0x2c]
        mov edx, dword ptr [esp + ecx + 0x10]
        lea eax, [eax + edx + 8]
        mov dword ptr [esp + ecx + 0x10], eax
        cmp eax, 0x3ff
        jle short loc_456
        mov dword ptr [esp + ecx + 0x10], 0x3ff
    loc_456:
        mov eax, dword ptr [esp + ecx + 0x10]
        test eax, eax
        jge short loc_466
        mov dword ptr [esp + ecx + 0x10], 0
    loc_466:
        add ecx, 4
        cmp ecx, 0xc
        jl short loc_437
        mov edx, dword ptr [esp + 0x18]
        mov eax, dword ptr [esp + 0x10]
        and edx, 0x3f0
        and eax, 0x3f0
        shr edx, 4
        xor ecx, ecx
        shl eax, 8
        add edx, eax
        mov eax, dword ptr [esp + 0x14]
        and eax, 0x3f0
        mov cl, byte ptr g_lisaRgbPaletteLookup[edx + eax*4]
        mov eax, dword ptr [esp + 0x24]
        xor edx, edx
        mov byte ptr [edi], cl
        mov dl, byte ptr [esi + ecx*4]
        mov byte ptr [eax], cl
        shl edx, 2
        mov eax, dword ptr [esp + 0x10]
        sub eax, edx
        cdq
        sub eax, edx
        xor edx, edx
        sar eax, 1
        mov dl, byte ptr [esi + ecx*4 + 1]
        shl edx, 2
        mov dword ptr [esp + 0x2c], eax
        mov eax, dword ptr [esp + 0x14]
        sub eax, edx
        cdq
        sub eax, edx
        xor edx, edx
        sar eax, 1
        mov dl, byte ptr [esi + ecx*4 + 2]
        shl edx, 2
        mov dword ptr [esp + 0x30], eax
        mov eax, dword ptr [esp + 0x18]
        mov ecx, dword ptr [esp + 0x50]
        sub eax, edx
        cdq
        sub eax, edx
        mov edx, dword ptr [esp + 0x90]
        sar eax, 1
        mov dword ptr [esp + 0x34], eax
        lea eax, [ebx + ebx*2]
        add eax, ecx
        mov ecx, dword ptr [esp + 0x54]
        mov dword ptr [esp + 0x10], eax
        lea eax, [edx + edx*2]
        add eax, ecx
        mov edx, dword ptr [esp + 0x94]
        mov ecx, dword ptr [esp + 0x58]
        mov dword ptr [esp + 0x14], eax
        lea eax, [edx + edx*2]
        add eax, ecx
        xor ecx, ecx
        mov dword ptr [esp + 0x18], eax
    loc_521:
        mov eax, dword ptr [esp + ecx + 0x2c]
        mov edx, dword ptr [esp + ecx + 0x10]
        lea eax, [eax + edx + 8]
        mov dword ptr [esp + ecx + 0x10], eax
        cmp eax, 0x3ff
        jle short loc_540
        mov dword ptr [esp + ecx + 0x10], 0x3ff
    loc_540:
        mov eax, dword ptr [esp + ecx + 0x10]
        test eax, eax
        jge short loc_550
        mov dword ptr [esp + ecx + 0x10], 0
    loc_550:
        add ecx, 4
        cmp ecx, 0xc
        jl short loc_521
        mov edx, dword ptr [esp + 0x18]
        mov eax, dword ptr [esp + 0x10]
        and edx, 0x3f0
        and eax, 0x3f0
        shr edx, 4
        xor ecx, ecx
        shl eax, 8
        add edx, eax
        mov eax, dword ptr [esp + 0x14]
        and eax, 0x3f0
        mov cl, byte ptr g_lisaRgbPaletteLookup[edx + eax*4]
        mov eax, dword ptr [esp + 0x10]
        xor edx, edx
        mov byte ptr [edi + 1], cl
        mov dl, byte ptr [esi + ecx*4]
        shl edx, 2
        sub eax, edx
        cdq
        sub eax, edx
        xor edx, edx
        sar eax, 1
        mov dl, byte ptr [esi + ecx*4 + 1]
        shl edx, 2
        mov dword ptr [esp + 0x2c], eax
        mov eax, dword ptr [esp + 0x14]
        sub eax, edx
        cdq
        sub eax, edx
        xor edx, edx
        sar eax, 1
        mov dl, byte ptr [esi + ecx*4 + 2]
        shl edx, 2
        mov dword ptr [esp + 0x30], eax
        mov eax, dword ptr [esp + 0x18]
        sub eax, edx
        cdq
        sub eax, edx
        sar eax, 1
        mov ecx, dword ptr [esp + 0x90]
        mov dword ptr [esp + 0x34], eax
        mov eax, dword ptr [esp + 0x50]
        add eax, ebx
        add eax, eax
        mov dword ptr [esp + 0x10], eax
        mov eax, dword ptr [esp + 0x54]
        add eax, ecx
        mov ecx, dword ptr [esp + 0x94]
        add eax, eax
        mov dword ptr [esp + 0x14], eax
        mov eax, dword ptr [esp + 0x58]
        add eax, ecx
        xor ecx, ecx
        add eax, eax
        mov dword ptr [esp + 0x18], eax
    loc_603:
        mov edx, dword ptr [esp + ecx + 0x2c]
        mov eax, dword ptr [esp + ecx + 0x10]
        lea eax, [edx + eax + 8]
        mov dword ptr [esp + ecx + 0x10], eax
        cmp eax, 0x3ff
        jle short loc_622
        mov dword ptr [esp + ecx + 0x10], 0x3ff
    loc_622:
        mov eax, dword ptr [esp + ecx + 0x10]
        test eax, eax
        jge short loc_632
        mov dword ptr [esp + ecx + 0x10], 0
    loc_632:
        add ecx, 4
        cmp ecx, 0xc
        jl short loc_603
        mov edx, dword ptr [esp + 0x18]
        mov eax, dword ptr [esp + 0x10]
        and edx, 0x3f0
        and eax, 0x3f0
        shr edx, 4
        xor ecx, ecx
        shl eax, 8
        add edx, eax
        mov eax, dword ptr [esp + 0x14]
        and eax, 0x3f0
        mov cl, byte ptr g_lisaRgbPaletteLookup[edx + eax*4]
        mov eax, dword ptr [esp + 0x10]
        xor edx, edx
        mov byte ptr [edi + 2], cl
        mov dl, byte ptr [esi + ecx*4]
        shl edx, 2
        sub eax, edx
        cdq
        sub eax, edx
        xor edx, edx
        sar eax, 1
        mov dl, byte ptr [esi + ecx*4 + 1]
        shl edx, 2
        mov dword ptr [esp + 0x2c], eax
        mov eax, dword ptr [esp + 0x14]
        sub eax, edx
        cdq
        sub eax, edx
        xor edx, edx
        sar eax, 1
        mov dl, byte ptr [esi + ecx*4 + 2]
        shl edx, 2
        mov dword ptr [esp + 0x30], eax
        mov eax, dword ptr [esp + 0x18]
        mov ecx, dword ptr [esp + 0x50]
        sub eax, edx
        cdq
        sub eax, edx
        sar eax, 1
        mov dword ptr [esp + 0x34], eax
        lea eax, [ecx + ecx*2]
        add eax, ebx
        mov ecx, dword ptr [esp + 0x54]
        mov ebx, dword ptr [esp + 0x90]
        mov dword ptr [esp + 0x10], eax
        lea eax, [ecx + ecx*2]
        mov ecx, dword ptr [esp + 0x58]
        add eax, ebx
        xor edx, edx
        mov dword ptr [esp + 0x14], eax
        lea eax, [ecx + ecx*2]
        add eax, dword ptr [esp + 0x94]
        mov dword ptr [esp + 0x18], eax
    loc_6e6:
        mov eax, dword ptr [esp + edx + 0x2c]
        mov ecx, dword ptr [esp + edx + 0x10]
        lea eax, [eax + ecx + 8]
        mov dword ptr [esp + edx + 0x10], eax
        cmp eax, 0x3ff
        jle short loc_705
        mov dword ptr [esp + edx + 0x10], 0x3ff
    loc_705:
        mov eax, dword ptr [esp + edx + 0x10]
        test eax, eax
        jge short loc_715
        mov dword ptr [esp + edx + 0x10], 0
    loc_715:
        add edx, 4
        cmp edx, 0xc
        jl short loc_6e6
        mov edx, dword ptr [esp + 0x18]
        mov eax, dword ptr [esp + 0x10]
        and edx, 0x3f0
        and eax, 0x3f0
        shr edx, 4
        xor ecx, ecx
        shl eax, 8
        add edx, eax
        mov eax, dword ptr [esp + 0x14]
        and eax, 0x3f0
        mov cl, byte ptr g_lisaRgbPaletteLookup[edx + eax*4]
        mov eax, dword ptr [esp + 0x10]
        xor edx, edx
        mov byte ptr [edi + 3], cl
        mov dl, byte ptr [esi + ecx*4]
        shl edx, 2
        sub eax, edx
        cdq
        sub eax, edx
        xor edx, edx
        sar eax, 1
        mov dl, byte ptr [esi + ecx*4 + 1]
        shl edx, 2
        mov dword ptr [esp + 0x2c], eax
        mov eax, dword ptr [esp + 0x14]
        sub eax, edx
        cdq
        sub eax, edx
        xor edx, edx
        sar eax, 1
        mov dl, byte ptr [esi + ecx*4 + 2]
        shl edx, 2
        mov dword ptr [esp + 0x30], eax
        mov eax, dword ptr [esp + 0x18]
        add edi, 4
        sub eax, edx
        mov ebx, dword ptr [esp + 0x24]
        cdq
        sub eax, edx
        add ebx, 0x100
        sar eax, 1
        mov ecx, dword ptr [esp + 0x38]
        mov edx, dword ptr [esp + 0xa0]
        mov dword ptr [esp + 0x34], eax
        mov eax, dword ptr [esp + 0xb8]
        mov dword ptr [esp + 0x24], ebx
        add ecx, eax
        mov eax, dword ptr [esp + 0x5c]
        sub eax, edx
        mov dword ptr [esp + 0x38], ecx
        mov ecx, dword ptr [esp + 0xb4]
        mov edx, dword ptr [esp + 0x9c]
        mov dword ptr [esp + 0x5c], eax
        mov eax, dword ptr [esp + 0x60]
        add eax, ecx
        mov ecx, dword ptr [esp + 0xb0]
        mov dword ptr [esp + 0x60], eax
        mov eax, dword ptr [esp + 0x64]
        sub eax, edx
        mov dword ptr [esp + 0x64], eax
        mov eax, dword ptr [esp + 0x68]
        mov edx, dword ptr [esp + 0x98]
        add eax, ecx
        mov ecx, dword ptr [esp + 0xc4]
        mov dword ptr [esp + 0x68], eax
        mov eax, dword ptr [esp + 0x6c]
        sub eax, edx
        mov edx, dword ptr [esp + 0xac]
        mov dword ptr [esp + 0x6c], eax
        mov eax, dword ptr [esp + 0x70]
        add eax, ecx
        mov ecx, dword ptr [esp + 0xc0]
        mov dword ptr [esp + 0x70], eax
        mov eax, dword ptr [esp + 0x74]
        sub eax, edx
        mov edx, dword ptr [esp + 0xa8]
        mov dword ptr [esp + 0x74], eax
        mov eax, dword ptr [esp + 0x78]
        add eax, ecx
        mov ecx, dword ptr [esp + 0xbc]
        mov dword ptr [esp + 0x78], eax
        mov eax, dword ptr [esp + 0x7c]
        sub eax, edx
        mov edx, dword ptr [esp + 0xa4]
        mov dword ptr [esp + 0x7c], eax
        mov eax, dword ptr [esp + 0x80]
        add eax, ecx
        mov ecx, dword ptr [esp + 0x1c]
        mov dword ptr [esp + 0x80], eax
        mov eax, dword ptr [esp + 0x84]
        sub eax, edx
        dec ecx
        mov dword ptr [esp + 0x84], eax
        mov dword ptr [esp + 0x1c], ecx
        jne render_pattern_row
        mov dword ptr [esp + 0x2c], 0
        mov dword ptr [esp + 0x30], 0
        mov dword ptr [esp + 0x34], 0
    copy_cached_pattern:
        mov eax, dword ptr [ebp + 4]
        mov ecx, dword ptr [esp + 0x28]
        mov edx, dword ptr [ebp + 8]
        add ecx, 4
        mov dword ptr [esp + 0x28], ecx
        mov ebx, dword ptr [esp + 0x20]
        inc ebx
        mov dword ptr [ecx - 4], eax
        mov eax, dword ptr [ebp + 0xc]
        mov dword ptr [ecx + 0xfc], edx
        mov edx, dword ptr [ebp + 0x10]
        mov dword ptr [ecx + 0x1fc], eax
        mov dword ptr [ecx + 0x2fc], edx
        mov dword ptr [esp + 0x20], ebx
        cmp ebx, 0x40
        jl read_next_sample
        mov eax, dword ptr [esp + 0x44]
        mov ecx, dword ptr [esp + 0x88]
        add eax, 0x100
        add ecx, 0x400
        mov edx, dword ptr [esp + 0x48]
        mov ebx, dword ptr [esp + SPAN_HEIGHT]
        inc edx
        mov dword ptr [esp + 0x44], eax
        mov dword ptr [esp + 0x88], ecx
        mov dword ptr [esp + 0x48], edx
        cmp edx, ebx
        jl start_strip_row
    advance_strip:
        mov eax, dword ptr [esp + 0x40]
        add eax, 0x40
        mov dword ptr [esp + 0x40], eax
        cmp eax, 0x100
        jl allocate_next_strip
        mov edi, dword ptr [esp + 0x4c]
        push edi
        call free
        add esp, 4
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, SPAN_LOCAL
        ret
    }
}

/* Original readonly calibration span VA47ADC0..47AE20. Natural double
 * alignment supplies the original four-byte gaps; no duplicate legacy backing. */
#pragma pack(push,8)
typedef struct LisaProjectionNumeric {
    double angle_step,angle_radians;
    double viewport[7];
    float center;
    double mip_scale;
    float mip_growth;
} LisaProjectionNumeric;
#pragma pack(pop)
volatile const LisaProjectionNumeric g_lisaProjectionNumeric = {
    0.1,0.017453292519943334,
    {0.003125,253.0,0.005,207.45999999999998,
     0.004166666666666667,0.3333333333333333,40.0},
    0.5f,0.0078125,2.0f
};
typedef char LisaProjectionNumericLayout[(sizeof(LisaProjectionNumeric)==96 &&
    offsetof(LisaProjectionNumeric,angle_step)==0 && offsetof(LisaProjectionNumeric,angle_radians)==8 &&
    offsetof(LisaProjectionNumeric,viewport)==16 && offsetof(LisaProjectionNumeric,center)==72 &&
    offsetof(LisaProjectionNumeric,mip_scale)==80 && offsetof(LisaProjectionNumeric,mip_growth)==88) ? 1 : -1];
#define s_lisaMipEstimateScale g_lisaProjectionNumeric.mip_scale
#define s_lisaMipEstimateGrowth g_lisaProjectionNumeric.mip_growth
#define s_lisaCameraViewportFactors g_lisaProjectionNumeric.viewport
#define s_lisaCameraCenterFactor g_lisaProjectionNumeric.center

/* Original mipmap frame: four saves, sixteen DWORD locals, RGB/padding
 * palette and nine borrowed cdecl slots. No runtime frame object is allocated. */
#pragma pack(push,4)
typedef struct LisaMipmapFrame {
    uint32_t saved_ebp,saved_edi,saved_esi,saved_ebx;
    uint8_t *source;
    LisaTextureBinding *binding;
    int32_t completed;
    float estimate;
    uint8_t *plane;
    uint32_t allocation_bytes;
    uint8_t *destination_cursor,*source_cursor;
    int32_t next_level;
    uint8_t **expanded_planes;
    int32_t tile_rows,columns_remaining,row_stride,rows_remaining,level_limit;
    uint32_t plane_bytes;
    LisaTexturePaletteColor palette[256];
    void *return_address;
    uint8_t * volatile *texture_handle;
    int32_t progress_weight;
    uint32_t unused;
    int32_t levels,tile_width,tile_height,sheet_height;
    uint32_t option;
    const volatile uint8_t *rgb_palette;
} LisaMipmapFrame;
#pragma pack(pop)
enum {
    MP_WORD=sizeof(uint32_t),MP_ARGS2=2*sizeof(uint32_t),
    MP_ARGS5=5*sizeof(uint32_t),MP_ARGS7=7*sizeof(uint32_t),MP_ARGS8=8*sizeof(uint32_t),
    MP_SAVES=4*sizeof(uint32_t),MP_FRAME=offsetof(LisaMipmapFrame,return_address),
    MP_LOCAL=MP_FRAME-MP_SAVES,MP_SOURCE=offsetof(LisaMipmapFrame,source),
    MP_BINDING=offsetof(LisaMipmapFrame,binding),MP_COMPLETED=offsetof(LisaMipmapFrame,completed),
    MP_ESTIMATE=offsetof(LisaMipmapFrame,estimate),MP_PLANE=offsetof(LisaMipmapFrame,plane),
    MP_ALLOCATION=offsetof(LisaMipmapFrame,allocation_bytes),
    MP_DEST_CURSOR=offsetof(LisaMipmapFrame,destination_cursor),MP_SOURCE_CURSOR=offsetof(LisaMipmapFrame,source_cursor),
    MP_NEXT_LEVEL=offsetof(LisaMipmapFrame,next_level),MP_EXPANDED=offsetof(LisaMipmapFrame,expanded_planes),
    MP_TILE_ROWS=offsetof(LisaMipmapFrame,tile_rows),MP_COLUMNS=offsetof(LisaMipmapFrame,columns_remaining),
    MP_ROW_STRIDE=offsetof(LisaMipmapFrame,row_stride),MP_ROWS=offsetof(LisaMipmapFrame,rows_remaining),
    MP_LIMIT=offsetof(LisaMipmapFrame,level_limit),MP_PLANE_BYTES=offsetof(LisaMipmapFrame,plane_bytes),
    MP_PALETTE=offsetof(LisaMipmapFrame,palette),MP_HANDLE=offsetof(LisaMipmapFrame,texture_handle),
    MP_PROGRESS=offsetof(LisaMipmapFrame,progress_weight),MP_UNUSED=offsetof(LisaMipmapFrame,unused),
    MP_LEVELS=offsetof(LisaMipmapFrame,levels),MP_TILE_WIDTH=offsetof(LisaMipmapFrame,tile_width),
    MP_TILE_HEIGHT=offsetof(LisaMipmapFrame,tile_height),MP_SHEET_HEIGHT=offsetof(LisaMipmapFrame,sheet_height),
    MP_OPTION=offsetof(LisaMipmapFrame,option),MP_RGB=offsetof(LisaMipmapFrame,rgb_palette),
    MP_BINDING_EXPANDED=offsetof(LisaTextureBinding,expanded_planes)
};
typedef char LisaMipmapNativeLayout[(sizeof(LisaMipmapFrame)==1144 && sizeof(void *)==4 &&
    MP_WORD==4 && MP_ARGS2==8 && MP_ARGS5==20 && MP_ARGS7==28 && MP_ARGS8==32 &&
    MP_SAVES==16 && MP_LOCAL==1088 && MP_FRAME==1104 && MP_SOURCE==16 && MP_BINDING==20 &&
    MP_COMPLETED==24 && MP_ESTIMATE==28 && MP_PLANE==32 && MP_ALLOCATION==36 &&
    MP_DEST_CURSOR==40 && MP_SOURCE_CURSOR==44 && MP_NEXT_LEVEL==48 && MP_EXPANDED==52 &&
    MP_TILE_ROWS==56 && MP_COLUMNS==60 && MP_ROW_STRIDE==64 && MP_ROWS==68 && MP_LIMIT==72 &&
    MP_PLANE_BYTES==76 && MP_PALETTE==80 && MP_HANDLE==1108 && MP_PROGRESS==1112 && MP_UNUSED==1116 &&
    MP_LEVELS==1120 && MP_TILE_WIDTH==1124 && MP_TILE_HEIGHT==1128 && MP_SHEET_HEIGHT==1132 &&
    MP_OPTION==1136 && MP_RGB==1140 && offsetof(LisaMipmapFrame,saved_ebp)==0 &&
    offsetof(LisaMipmapFrame,saved_edi)==4 && offsetof(LisaMipmapFrame,saved_esi)==8 &&
    offsetof(LisaMipmapFrame,saved_ebx)==12 && sizeof(LisaTextureBinding)==84 && MP_BINDING_EXPANDED==20 &&
    offsetof(LisaTextureBinding,mip_levels)==0 && sizeof(LisaTexturePaletteColor)==4 &&
    offsetof(LisaTexturePaletteColor,opaque)==3) ? 1 : -1];

/* @original Lisa_GenerateMipmaps (IGN_WIN.EXE @ 0x00447280, original source unknown)
 * @fidelity EXACT
 * Native palette loads, local lifetimes, repeated progress accesses and ordered
 * allocation/filter/publication exception after complete-owner C trials.
 * See windows_lisa_mipmap_schedule.md. Four original NOPs remain at
 * +03E/+15F/+186/+2DA; no padding or instruction arrays are introduced.
 */
__declspec(naked)
int32_t Lisa_GenerateMipmaps(uint8_t * volatile *texture_handle,
    int32_t progress_weight, uint32_t unused, int32_t levels,
    int32_t tile_width, int32_t tile_height, int32_t sheet_height,
    uint32_t option, const volatile uint8_t *rgb_palette)
{
    __asm {
        mov ecx, dword ptr [esp+MP_RGB-MP_FRAME]
        sub esp, MP_LOCAL
        lea eax, [esp+MP_PALETTE-MP_SAVES]
        push ebx
        push esi
        push edi
        push ebp
mipmap_at_012:
        mov dl, byte ptr [ecx]
        mov bl, byte ptr [ecx + 1]
        mov byte ptr [eax], dl
        add ecx, 3
        mov byte ptr [eax + 1], bl
        add eax, 4
        mov dl, byte ptr [ecx - 1]
        mov byte ptr [eax - 2], dl
        lea edx, [esp+MP_FRAME]
        cmp eax, edx
        jb mipmap_at_012
        mov eax, dword ptr [esp+MP_PROGRESS]
        push 4
        push 0x15
        nop
        lea esi, [eax + eax*2]
        call calloc
        mov dword ptr [esp+MP_BINDING+MP_ARGS2], eax
        add esp, MP_ARGS2
        mov edx, dword ptr [g_lisaOwnedAllocationCount]
        mov ecx, dword ptr [g_lisaOwnedAllocations]
        inc edx
        mov dword ptr [esp+MP_ALLOCATION], esi
        fild dword ptr [esp+MP_ALLOCATION]
        mov dword ptr [ecx + edx*4 - 4], eax
        mov dword ptr [g_lisaOwnedAllocationCount], edx
        add eax, MP_BINDING_EXPANDED
        fmul qword ptr [g_lisaProjectionNumeric.mip_scale]
        mov dword ptr [esp+MP_EXPANDED], eax
        fst dword ptr [esp+MP_ESTIMATE]
        call _ftol
        mov dword ptr [esp+MP_COMPLETED], 0
        test eax, eax
        jle mipmap_at_0a4
mipmap_at_08f:
        mov ecx, dword ptr [esp+MP_COMPLETED]
        cmp ecx, 0x1770
        jge mipmap_at_0a4
        inc ecx
        mov dword ptr [esp+MP_COMPLETED], ecx
        cmp eax, ecx
        jg mipmap_at_08f
mipmap_at_0a4:
        fld dword ptr [esp+MP_ESTIMATE]
        fmul dword ptr [g_lisaProjectionNumeric.mip_growth]
        fst dword ptr [esp+MP_ESTIMATE]
        call _ftol
        mov esi, eax
        mov ecx, dword ptr [esp+MP_HANDLE]
        mov edx, dword ptr [esp+MP_BINDING]
        mov eax, dword ptr [ecx]
        mov dword ptr [esp+MP_SOURCE], eax
        mov dword ptr [edx], eax
        mov ebx, dword ptr [esp+MP_EXPANDED]
        mov dword ptr [edx + 4], eax
        mov dword ptr [edx + 8], eax
        mov dword ptr [edx + 0xc], eax
        mov dword ptr [edx + 0x10], eax
        mov dword ptr [ebx], eax
        xor ebx, ebx
        mov eax, dword ptr [esp+MP_LEVELS]
        dec eax
        mov dword ptr [esp+MP_LIMIT], eax
        test eax, eax
        jle mipmap_at_2ca
        mov eax, dword ptr [esp+MP_SHEET_HEIGHT]
        shl eax, 8
        add eax, 0xffff
        mov dword ptr [esp+MP_ALLOCATION], eax
        mov eax, dword ptr [esp+MP_SHEET_HEIGHT]
        shl eax, 8
        mov edi, dword ptr [esp+MP_TILE_WIDTH]
        mov dword ptr [esp+MP_PLANE_BYTES], eax
        mov eax, dword ptr [esp+MP_SHEET_HEIGHT]
        cdq
        idiv dword ptr [esp+MP_TILE_HEIGHT]
        mov dword ptr [esp+MP_TILE_ROWS], eax
mipmap_at_12f:
        mov eax, 1
        mov ecx, dword ptr [esp+MP_ALLOCATION]
        push eax
        mov dword ptr [g_lisaMemoryTouchIteration], eax
        push ecx
        mov dword ptr [g_lisaSceneResetState], eax
        call calloc
        add esp, MP_ARGS2
        mov edx, dword ptr [g_lisaOwnedAllocationCount]
        mov ecx, dword ptr [g_lisaOwnedAllocations]
        inc edx
        mov dword ptr [g_lisaOwnedAllocationCount], edx
        nop
        mov dword ptr [ecx + edx*4 - 4], eax
        add eax, 0xffff
        and eax, 0xffff0000
        mov edx, dword ptr [esp+MP_PLANE_BYTES]
        mov dword ptr [esp+MP_PLANE], eax
        mov eax, dword ptr [g_lisaMemoryTouchWordCount]
        mov ecx, dword ptr [esp+MP_PLANE]
        inc eax
        inc eax
        mov dword ptr [g_lisaMemoryTouchWordCount], eax
        nop
        mov dword ptr g_lisaMemoryTouchRegions[eax*4-8], ecx
        lea ecx, [ebx + 1]
        mov dword ptr g_lisaMemoryTouchRegions[eax*4-4], edx
        mov dword ptr [esp+MP_NEXT_LEVEL], ecx
        cmp ecx, 5
        jge mipmap_at_1ad
        mov eax, dword ptr [esp+MP_BINDING]
        mov ecx, dword ptr [esp+MP_PLANE]
        mov dword ptr [eax + ebx*4 + 4], ecx
mipmap_at_1ad:
        xor eax, eax
        test esi, esi
        jle mipmap_at_1c9
mipmap_at_1b3:
        mov ecx, dword ptr [esp+MP_COMPLETED]
        cmp ecx, 0x1770
        jge mipmap_at_1c9
        inc eax
        inc ecx
        mov dword ptr [esp+MP_COMPLETED], ecx
        cmp esi, eax
        jg mipmap_at_1b3
mipmap_at_1c9:
        mov eax, dword ptr [esp+MP_TILE_ROWS]
        test eax, eax
        jle mipmap_at_29d
        mov eax, dword ptr [esp+MP_PLANE]
        mov ecx, dword ptr [esp+MP_SOURCE]
        mov dword ptr [esp+MP_DEST_CURSOR], eax
        mov dword ptr [esp+MP_SOURCE_CURSOR], ecx
        mov eax, dword ptr [esp+MP_TILE_HEIGHT]
        shl eax, 8
        mov dword ptr [esp+MP_ROW_STRIDE], eax
        mov eax, 0x100
        cdq
        idiv edi
        mov edx, dword ptr [esp+MP_TILE_ROWS]
        mov dword ptr [esp+MP_SOURCE], eax
        mov dword ptr [esp+MP_ROWS], edx
mipmap_at_207:
        mov eax, dword ptr [esp+MP_SOURCE]
        test eax, eax
        jle mipmap_at_276
        mov esi, dword ptr [esp+MP_SOURCE_CURSOR]
        mov ebp, dword ptr [esp+MP_DEST_CURSOR]
        mov dword ptr [esp+MP_COLUMNS], eax
mipmap_at_21b:
        test ebx, ebx
        jne mipmap_at_246
        mov eax, dword ptr [esp+MP_OPTION]
        lea ecx, [esp+MP_PALETTE]
        mov edx, dword ptr [esp+MP_TILE_HEIGHT]
        push eax
        push ecx
        push 0x100
        push edx
        push edi
        push ebp
        push esi
        call Lisa_FilterTexture2x2
        add esp, MP_ARGS7
        jmp mipmap_at_26c
mipmap_at_246:
        mov eax, dword ptr [esp+MP_OPTION]
        push ebx
        lea ecx, [esp+MP_PALETTE+MP_WORD]
        push eax
        mov edx, dword ptr [esp+MP_TILE_HEIGHT+MP_ARGS2]
        push ecx
        push 0x100
        push edx
        push edi
        push ebp
        push esi
        call Lisa_FilterTextureBlock
        add esp, MP_ARGS8
mipmap_at_26c:
        add esi, edi
        add ebp, edi
        dec dword ptr [esp+MP_COLUMNS]
        jne mipmap_at_21b
mipmap_at_276:
        mov eax, dword ptr [esp+MP_ROW_STRIDE]
        mov ecx, dword ptr [esp+MP_DEST_CURSOR]
        add ecx, eax
        mov edx, dword ptr [esp+MP_SOURCE_CURSOR]
        add edx, eax
        mov ebp, dword ptr [esp+MP_ROWS]
        dec ebp
        mov dword ptr [esp+MP_DEST_CURSOR], ecx
        mov dword ptr [esp+MP_SOURCE_CURSOR], edx
        mov dword ptr [esp+MP_ROWS], ebp
        jne mipmap_at_207
mipmap_at_29d:
        fld dword ptr [esp+MP_ESTIMATE]
        fmul dword ptr [g_lisaProjectionNumeric.mip_growth]
        fst dword ptr [esp+MP_ESTIMATE]
        call _ftol
        mov esi, eax
        mov ecx, dword ptr [esp+MP_PLANE]
        mov ebx, dword ptr [esp+MP_NEXT_LEVEL]
        mov edx, dword ptr [esp+MP_LIMIT]
        mov dword ptr [esp+MP_SOURCE], ecx
        cmp ebx, edx
        jl mipmap_at_12f
mipmap_at_2ca:
        cmp ebx, 4
        jge mipmap_at_2e5
        mov eax, dword ptr [esp+MP_BINDING]
        mov ecx, 4
        sub ecx, ebx
        nop
        lea edi, [eax + ebx*4 + 4]
        mov eax, dword ptr [esp+MP_SOURCE]
        rep stosd
mipmap_at_2e5:
        mov ecx, dword ptr [esp+MP_HANDLE]
        mov eax, dword ptr [esp+MP_EXPANDED]
        mov edx, dword ptr [g_lisaTextureExpansionMode]
        test edx, edx
        mov dword ptr [ecx], eax
        jne mipmap_at_331
        mov eax, dword ptr [esp+MP_LEVELS]
        cmp eax, 1
        jle mipmap_at_331
        mov eax, dword ptr [esp+MP_EXPANDED]
        mov ecx, dword ptr [esp+MP_SHEET_HEIGHT]
        mov edx, dword ptr [esp+MP_OPTION]
        push eax
        lea eax, [esp+MP_PALETTE+MP_WORD]
        push ecx
        mov ecx, dword ptr [esp+MP_BINDING+MP_ARGS2]
        push edx
        push eax
        mov edx, dword ptr [ecx]
        push edx
        call Lisa_GenerateTextureSpanTable
        add esp, MP_ARGS5
mipmap_at_331:
        xor eax, eax
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, MP_LOCAL
        ret
    }
}

/* The visibility matrix still uses a native frame with three binary64 spills. */
#pragma pack(push,4)
typedef struct LisaMatrixFrame {
    uint32_t saved_esi;
    double roll_cosine,pitch_yaw_sine,pitch_sine_yaw_cosine;
    void *return_address;
    int32_t *matrix;
} LisaMatrixFrame;
#pragma pack(pop)
enum {
    CV_SCALE_X=offsetof(LisaCamera,projection_scale_x),CV_SCALE_Y=offsetof(LisaCamera,projection_scale_y),
    CV_DEPTH=offsetof(LisaCamera,depth_bias),CV_CENTER_X=offsetof(LisaCamera,screen_center_x),
    CV_CENTER_Y=offsetof(LisaCamera,screen_center_y),MX_LOCAL=3*sizeof(double),
    MX_ROLL=offsetof(LisaMatrixFrame,roll_cosine),MX_PITCH_YAW=offsetof(LisaMatrixFrame,pitch_yaw_sine),
    MX_PITCH_SINE=offsetof(LisaMatrixFrame,pitch_sine_yaw_cosine),MX_OUTPUT=offsetof(LisaMatrixFrame,matrix),
    MX_ROT_X=offsetof(LisaCamera,rotation),MX_ROT_Y=offsetof(LisaCamera,rotation)+sizeof(LisaCameraAngle),
    MX_ROT_Z=offsetof(LisaCamera,rotation)+2*sizeof(LisaCameraAngle),MX_WORD=sizeof(int32_t)
};
typedef char LisaCameraNativeFrames[(sizeof(LisaMatrixFrame)==36 &&
    sizeof(void *)==4 && sizeof(double)==8 && sizeof(LisaCameraAngle)==8 && MX_WORD==4 &&
    MX_LOCAL==24 && MX_ROLL==4 && MX_PITCH_YAW==12 &&
    MX_PITCH_SINE==20 && offsetof(LisaMatrixFrame,saved_esi)==0 &&
    offsetof(LisaMatrixFrame,return_address)==28 && MX_OUTPUT==32 &&
    CV_SCALE_X==128 && CV_SCALE_Y==132 && CV_DEPTH==136 && CV_CENTER_X==156 && CV_CENTER_Y==160 &&
    MX_ROT_X==24 && MX_ROT_Y==32 && MX_ROT_Z==40) ? 1 : -1];
/* @original Lisa_SetCameraViewport (IGN_WIN.EXE @ 0x004471E0, original source unknown) */
int Lisa_SetCameraViewport(int32_t width, int32_t height)
{
    const volatile double *factors = s_lisaCameraViewportFactors;
    double scaled_width = width * factors[0];
    volatile int32_t scale_x = (int32_t)(__int64)(scaled_width * factors[1]);
    volatile LisaCamera *camera = g_lisaCamera;
    double scaled_height, depth;

    /* The first conversion precedes the single read of the active camera. */
    camera->projection_scale_x = scale_x;
    scaled_height = height * factors[2];
    camera->projection_scale_y = (int32_t)(__int64)(scaled_height * factors[3]);
    depth = scaled_width + height * factors[4];
    depth *= factors[5];
    camera->depth_bias = (int32_t)(__int64)(depth * factors[6]);
    camera->screen_center_x = (int32_t)(__int64)(width * s_lisaCameraCenterFactor);
    camera->screen_center_y = (int32_t)(__int64)(height * s_lisaCameraCenterFactor);
    return 0;
}

/* The initializer's integer angle occupies its one real local, after four
 * native saves. This view introduces no runtime storage. */
typedef struct LisaEngineFrame {
    uint32_t saved_ebp,saved_edi,saved_esi,saved_ebx;
    int32_t angle;
    void *return_address;
} LisaEngineFrame;
enum {
    LE_WORD=sizeof(uint32_t),LE_ARGS=2*sizeof(uint32_t),LE_ANGLE=offsetof(LisaEngineFrame,angle),
    LE_OPTIONS=offsetof(LisaCamera,render_pass_options),LE_SETTINGS=offsetof(LisaCamera,unclassified_settings),
    LE_POSITION=offsetof(LisaCamera,position),LE_ROTATION=offsetof(LisaCamera,rotation),
    LE_ZOOM=offsetof(LisaCamera,zoom),LE_MODE=offsetof(LisaCamera,projection_mode),
    LE_SAMPLE_BIAS=(1800-1)*sizeof(float),LE_COSINE_BYTES=900*sizeof(float)
};
typedef char LisaEngineNativeLayout[(sizeof(LisaEngineFrame)==24 && LE_WORD==4 && LE_ARGS==8 &&
    LE_ANGLE==16 && offsetof(LisaEngineFrame,return_address)==20 &&
    offsetof(LisaEngineFrame,saved_ebp)==0 && offsetof(LisaEngineFrame,saved_edi)==4 &&
    offsetof(LisaEngineFrame,saved_esi)==8 && offsetof(LisaEngineFrame,saved_ebx)==12 &&
    LE_OPTIONS==56 && LE_SETTINGS==140 && LE_POSITION==0 && LE_ROTATION==24 && LE_ZOOM==48 &&
    LE_MODE==164 && LE_SAMPLE_BIAS==7196 && LE_COSINE_BYTES==3600 && LISA_SINE_SAMPLE_COUNT==8100) ? 1 : -1];

/* @original Lisa_InitEngineMemory (IGN_WIN.EXE @ 0x004468D0, original source unknown)
 * @fidelity EXACT
 * Native allocation/publication, fault-frame and two-FMUL/FSIN exception after
 * full-owner C trials. See windows_lisa_engine_allocation_schedule.md.
 * The two original NOPs are retained at +179/+195; no instruction padding added.
 */
__declspec(naked)
LisaCamera *Lisa_InitEngineMemory(void)
{
    __asm {
        sub esp, LE_WORD
        push ebx
        push esi
        push edi
        push ebp
        push 4
        push 0x1388
        call calloc
        add esp, LE_ARGS
        mov dword ptr [g_lisaOwnedAllocations], eax
        mov dword ptr [g_lisaOwnedAllocationCount], 0
        push 4
        push 0x5dc
        call calloc
        add esp, LE_ARGS
        mov dword ptr [g_lisaVisibleObjects], eax
        push 4
        push 0xbb8
        call calloc
        add esp, LE_ARGS
        mov dword ptr [g_lisaVisibleSubmeshes], eax
        push 4
        push 0x1838
        call calloc
        add esp, LE_ARGS
        mov ecx, dword ptr [g_lisaMemoryTouchWordCount]
        inc ecx
        mov edi, eax
        inc ecx
        mov dword ptr [g_lisaDepthBuckets], eax
        mov dword ptr [g_lisaMemoryTouchWordCount], ecx
        push 0xa8
        push 1
        mov dword ptr g_lisaMemoryTouchRegions[ecx*4-8], eax
        mov dword ptr g_lisaMemoryTouchRegions[ecx*4-4], 0x1a90
        xor eax, eax
        mov ecx, 0x1770
        rep stosd
        call calloc
        add esp, LE_ARGS
        mov dword ptr [g_lisaCamera], eax
        push 0xc
        push 0x4e20
        call calloc
        add esp, LE_ARGS
        mov dword ptr [g_lisaVertexStorage], eax
        push 8
        push 0x36b0
        call calloc
        add esp, LE_ARGS
        mov dword ptr [g_lisaDepthCommands], eax
        push 4
        push 0x3e8
        call calloc
        add esp, LE_ARGS
        mov ecx, dword ptr [g_lisaMemoryTouchWordCount]
        mov dword ptr g_lisaMemoryTouchRegions[ecx*4], eax
        inc ecx
        mov dword ptr [g_lisaTextureSheets], eax
        mov dword ptr g_lisaMemoryTouchRegions[ecx*4], 0xfa0
        inc ecx
        mov eax, dword ptr [g_lisaVertexStorage]
        push 4
        mov dword ptr [g_lisaMemoryTouchWordCount], ecx
        push 0x249f0
        mov dword ptr [g_lisaDrawCommands], eax
        call calloc
        add esp, LE_ARGS
        mov dword ptr [g_lisaRasterPacketStorage], eax
        push 4
        push 0x1fa4
        call calloc
        mov dword ptr [g_lisaSineBacking], eax
        add esp, LE_ARGS
        mov edx, eax
        mov eax, dword ptr [g_lisaMemoryTouchWordCount]
        inc eax
        mov esi, dword ptr [g_lisaOwnedAllocationCount]
        inc eax
        mov ecx, dword ptr [g_lisaOwnedAllocations]
        inc esi
        mov ebx, dword ptr [g_lisaVisibleSubmeshes]
        inc esi
        mov dword ptr g_lisaMemoryTouchRegions[eax*4-8], edx
        mov dword ptr g_lisaMemoryTouchRegions[eax*4-4], 0x2a30
        inc esi
        mov dword ptr [g_lisaMemoryTouchWordCount], eax
        mov eax, dword ptr [g_lisaVisibleObjects]
        mov dword ptr [ecx + esi*4 - 0xc], eax
        inc esi
        mov eax, dword ptr [g_lisaDepthBuckets]
        inc esi
        mov edi, dword ptr [g_lisaDepthCommands]
        nop
        mov dword ptr [ecx + esi*4 - 0x10], ebx
        mov ebx, dword ptr [g_lisaVertexStorage]
        mov dword ptr [ecx + esi*4 - 0xc], eax
        inc esi
        mov eax, dword ptr [g_lisaCamera]
        inc esi
        mov ebp, dword ptr [g_lisaRasterPacketStorage]
        nop
        mov dword ptr [ecx + esi*4 - 0x10], eax
        inc esi
        inc esi
        mov dword ptr [g_lisaOwnedAllocationCount], esi
        test eax, eax
        mov dword ptr [ecx + esi*4 - 0x14], ebx
        mov dword ptr [ecx + esi*4 - 0x10], edi
        mov edi, dword ptr [g_lisaTextureSheets]
        mov dword ptr [ecx + esi*4 - 0xc], edi
        mov dword ptr [ecx + esi*4 - 8], ebp
        mov dword ptr [ecx + esi*4 - 4], edx
        jne engine_at_1ca
        xor eax, eax
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, LE_WORD
        ret
engine_at_1ca:
        mov dword ptr [g_lisaSineBacking], edx
        test ebx, ebx
        jne engine_at_1de
        xor eax, eax
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, LE_WORD
        ret
engine_at_1de:
        mov ecx, dword ptr [g_lisaDepthCommands]
        mov dword ptr [g_lisaSineBacking], edx
        test ecx, ecx
        jne engine_at_1f8
        xor eax, eax
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, LE_WORD
        ret
engine_at_1f8:
        mov ecx, dword ptr [g_lisaVisibleObjects]
        mov dword ptr [g_lisaSineBacking], edx
        test ecx, ecx
        jne engine_at_212
        xor eax, eax
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, LE_WORD
        ret
engine_at_212:
        mov ecx, dword ptr [g_lisaRasterPacketStorage]
        mov dword ptr [g_lisaSineBacking], edx
        test ecx, ecx
        jne engine_at_22c
        xor eax, eax
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, LE_WORD
        ret
engine_at_22c:
        mov ecx, dword ptr [g_lisaDepthBuckets]
        mov dword ptr [g_lisaSineBacking], edx
        test ecx, ecx
        jne engine_at_246
        xor eax, eax
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, LE_WORD
        ret
engine_at_246:
        mov dword ptr [g_lisaSineBacking], edx
        test edx, edx
        jne engine_at_25a
        xor eax, eax
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, LE_WORD
        ret
engine_at_25a:
        mov dword ptr [g_lisaSineBacking], edx
        test edi, edi
        jne engine_at_26e
        xor eax, eax
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, LE_WORD
        ret
engine_at_26e:
        mov ecx, 1
        mov dword ptr [eax+LE_OPTIONS], ecx
        mov dword ptr [eax+LE_OPTIONS+4], ecx
        mov dword ptr [eax+LE_OPTIONS+8], ecx
        mov dword ptr [eax+LE_OPTIONS+12], ecx
        mov dword ptr [eax+LE_OPTIONS+16], ecx
        mov dword ptr [eax+LE_OPTIONS+20], ecx
        mov dword ptr [eax+LE_OPTIONS+24], ecx
        mov dword ptr [eax+LE_OPTIONS+28], ecx
        mov dword ptr [eax+LE_OPTIONS+32], ecx
        mov dword ptr [eax+LE_SETTINGS], ecx
        mov dword ptr [eax+LE_SETTINGS+4], ecx
        mov dword ptr [eax+LE_SETTINGS+8], ecx
        mov dword ptr [eax+CV_SCALE_X], 0xfd
        mov dword ptr [eax+CV_SCALE_Y], 0xcf
        mov dword ptr [eax+CV_DEPTH], 0x2c
        mov dword ptr [eax+LE_SETTINGS+12], 0xa
        xor ecx, ecx
        mov dword ptr [eax+LE_ROTATION], ecx
        mov dword ptr [eax+LE_ROTATION+8], ecx
        mov dword ptr [eax+LE_ROTATION+4], ecx
        mov dword ptr [eax+LE_ROTATION+12], ecx
        mov dword ptr [eax+LE_ROTATION+16], ecx
        mov dword ptr [eax+LE_POSITION], ecx
        mov dword ptr [eax+LE_ROTATION+20], ecx
        mov dword ptr [eax+LE_POSITION+4], ecx
        mov dword ptr [eax+LE_POSITION+8], ecx
        mov dword ptr [eax+LE_POSITION+16], ecx
        mov dword ptr [eax+LE_POSITION+12], ecx
        mov dword ptr [eax+LE_POSITION+20], ecx
        mov dword ptr [eax+LE_ZOOM], ecx
        mov dword ptr [eax+LE_MODE], ecx
        mov dword ptr [eax+CV_CENTER_X], 0xa0
        mov dword ptr [eax+LE_ZOOM+4], 0x3ff00000
        mov dword ptr [eax+CV_CENTER_Y], 0x64
        mov ecx, 0xfffff8f8
        jmp engine_at_31f
engine_at_318:
        fstp dword ptr [edx+ecx*4+LE_SAMPLE_BIAS]
engine_at_31f:
        mov dword ptr [esp+LE_ANGLE], ecx
        inc ecx
        fild dword ptr [esp+LE_ANGLE]
        cmp ecx, 0x189c
        fmul qword ptr [g_lisaProjectionNumeric.angle_step]
        fmul qword ptr [g_lisaProjectionNumeric.angle_radians]
        fsin
        jl engine_at_318
        fstp dword ptr [edx+ecx*4+LE_SAMPLE_BIAS]
        pop ebp
        mov dword ptr [g_lisaSineBacking], edx
        add edx, LE_COSINE_BYTES
        pop edi
        pop esi
        mov dword ptr [g_lisaCosineBacking], edx
        pop ebx
        add esp, LE_WORD
        ret
    }
}

/* @original Lisa_FreeEngineMemory (IGN_WIN.EXE @ 0x00446C30, original source unknown) */
void Lisa_FreeEngineMemory(void)
{
    void **list = g_lisaOwnedAllocations;
    int32_t count, i;

    if (list) {
        count = g_lisaOwnedAllocationCount;
        for (i = 0; i < count; ++i) {
            void *item = list[i];
            if (item) {
                free(item);
                /* Only a free refreshes the list and its signed bound. */
                list = g_lisaOwnedAllocations;
                count = g_lisaOwnedAllocationCount;
            }
        }
        free(list);
    }
    g_lisaOwnedAllocations = NULL;
    g_lisaOwnedAllocationCount = 0;
    g_lisaMemoryTouchWordCount = 0;
    g_lisaMemoryTouchIteration = 1;
    g_lisaSceneResetState = 0;
}

/* Borrowed entry arguments and four saves; this view allocates no object. */
typedef struct LisaGridFrame {
    uint32_t saved_ebp, saved_edi, saved_esi, saved_ebx;
    void *return_address;
    int32_t width, height;
    uint32_t object_count;
} LisaGridFrame;
enum {
    LG_WORD = sizeof(uint32_t),
    LG_WIDTH = offsetof(LisaGridFrame, width),
    LG_HEIGHT = offsetof(LisaGridFrame, height),
    LG_OBJECT_COUNT = offsetof(LisaGridFrame, object_count),
    LG_OBJECT_BYTES = sizeof(LisaSpatialObject)
};
typedef char LisaGridFrameLayout[(sizeof(LisaGridFrame)==32 &&
    LG_WORD==4 && sizeof(void *)==4 && LG_WIDTH==20 && LG_HEIGHT==24 &&
    LG_OBJECT_COUNT==28 && LG_OBJECT_BYTES==42 &&
    offsetof(LisaGridFrame,saved_ebp)==0 && offsetof(LisaGridFrame,saved_edi)==4 &&
    offsetof(LisaGridFrame,saved_esi)==8 && offsetof(LisaGridFrame,saved_ebx)==12 &&
    offsetof(LisaGridFrame,return_address)==16) ? 1 : -1];

/* @original Lisa_InitSpatialGrid (IGN_WIN.EXE @ 0x00446CA0, original source unknown)
 * @fidelity EXACT
 * Native allocation/publication and fault-frame exception after complete-owner
 * C trials; see windows_lisa_spatial_grid_schedule.md. Keep the late object count,
 * attach-before-check order, signed countdown gate and pre-sentinel restores.
 */
__declspec(naked)
int32_t Lisa_InitSpatialGrid(int32_t width, int32_t height, uint32_t object_count)
{
    __asm {
        mov eax, [esp+LG_WIDTH-4*LG_WORD]
        push ebx
        push esi
        mov g_lisaWorldWidth, eax
        mov esi, [esp+LG_HEIGHT-2*LG_WORD]
        push edi
        push ebp
        add eax, 255
        cdq
        and edx, 255
        mov g_lisaWorldHeight, esi
        add eax, edx
        sar eax, 8
        mov ecx, eax
        lea eax, [esi+255]
        push LG_WORD
        mov g_lisaGridColumns, ecx
        cdq
        and edx, 255
        add eax, edx
        sar eax, 8
        imul eax, ecx
        push eax
        call calloc
        mov esi, [esp+LG_OBJECT_COUNT+2*LG_WORD]
        add esp, 2*LG_WORD
        mov g_lisaGridCells, eax
        mov edi, esi
        push LG_WORD
        lea ecx, [esi+5]
        push ecx
        call calloc
        add esp, 2*LG_WORD
        mov g_lisaFreeObjectSlots, eax
        push LG_OBJECT_BYTES
        push edi
        call calloc
        add esp, 2*LG_WORD
        mov ebx, g_lisaFreeObjectSlots
        mov ebp, g_lisaGridCells
        mov edx, g_lisaOwnedAllocationCount
        mov ecx, g_lisaOwnedAllocations
        inc edx
        inc edx
        mov g_lisaSpatialObjects, eax
        inc edx
        mov g_lisaNextFreeObjectSlot, ebx
        mov g_lisaOwnedAllocationCount, edx
        test ebp, ebp
        mov [ecx+edx*LG_WORD-3*LG_WORD], ebp
        mov [ecx+edx*LG_WORD-2*LG_WORD], ebx
        mov [ecx+edx*LG_WORD-LG_WORD], eax
        je grid_failed
        test eax, eax
        je grid_failed
        test ebx, ebx
        je grid_failed
        test esi, esi
        jle grid_sentinel
        mov ecx, ebx
grid_slot:
        mov [ecx], eax
        add ecx, LG_WORD
        add eax, LG_OBJECT_BYTES
        dec edi
        jne grid_slot
grid_sentinel:
        xor eax, eax
        pop ebp
        pop edi
        mov dword ptr [ebx+esi*LG_WORD], -1
        pop esi
        pop ebx
        ret
grid_failed:
        mov eax, -1
        pop ebp
        pop edi
        pop esi
        pop ebx
        ret
    }
}

enum {
    LO_WORD=sizeof(uint32_t), LO_SELF=offsetof(LisaSpatialObject,self),
    LO_MESH=offsetof(LisaSpatialObject,mesh), LO_AUX=offsetof(LisaSpatialObject,auxiliary),
    LO_X=offsetof(LisaSpatialObject,position_x), LO_Y=offsetof(LisaSpatialObject,position_y),
    LO_Z=offsetof(LisaSpatialObject,position_z), LO_PX=offsetof(LisaSpatialObject,parameter_x),
    LO_PY=offsetof(LisaSpatialObject,parameter_y), LO_PZ=offsetof(LisaSpatialObject,parameter_z),
    LO_OPTA=offsetof(LisaSpatialObject,option_a), LO_OPTB=offsetof(LisaSpatialObject,option_b),
    LO_RADIUS=offsetof(LisaSpatialObject,radius), LO_OPTC=offsetof(LisaSpatialObject,option_c),
    LO_LINK=offsetof(LisaSpatialObject,spatial_link), LD_OBJECT=offsetof(LisaObjectDescriptor,object),
    LD_X=offsetof(LisaObjectDescriptor,position_x), LD_Y=offsetof(LisaObjectDescriptor,position_y),
    LD_Z=offsetof(LisaObjectDescriptor,position_z), LD_PX=offsetof(LisaObjectDescriptor,parameter_x),
    LD_PY=offsetof(LisaObjectDescriptor,parameter_y), LD_PZ=offsetof(LisaObjectDescriptor,parameter_z),
    LD_STATE=offsetof(LisaObjectDescriptor,runtime_state), LM_COUNT=offsetof(LisaObjectMesh,vertex_count),
    LM_VERTICES=offsetof(LisaObjectMesh,vertices), LV_X=offsetof(LisaObjectVertex,x),
    LV_Y=offsetof(LisaObjectVertex,y), LV_Z=offsetof(LisaObjectVertex,z), LV_BYTES=sizeof(LisaObjectVertex)
};
typedef char LisaObjectNativeLayouts[(sizeof(void *)==4 && LO_WORD==4 &&
    sizeof(LisaSpatialObject)==42 && sizeof(LisaObjectDescriptor)==32 &&
    LO_SELF==0 && LO_MESH==4 && LO_AUX==8 && LO_X==12 && LO_Y==16 && LO_Z==20 &&
    LO_PX==24 && LO_PY==26 && LO_PZ==28 && LO_OPTA==30 && LO_OPTB==32 && LO_RADIUS==34 &&
    LO_OPTC==36 && LO_LINK==38 && LD_OBJECT==0 && LD_X==4 && LD_Y==8 && LD_Z==12 &&
    LD_PX==16 && LD_PY==20 && LD_PZ==24 && LD_STATE==28 && LM_COUNT==0 && LM_VERTICES==8 &&
    LV_X==0 && LV_Y==4 && LV_Z==8 && LV_BYTES==12) ? 1 : -1];
/* Use unsigned negation so INT_MIN keeps its original bit pattern. */
#define LISA_MAGNITUDE(v) ((v) < 0 ? 0u - (uint32_t)(v) : (uint32_t)(v))

/* @original Lisa_CreateDynamicObject (IGN_WIN.EXE @ 0x00446D90) */
int32_t Lisa_CreateDynamicObject(volatile LisaObjectDescriptor *descriptor,
    const volatile LisaObjectMesh *mesh, void *auxiliary, uint32_t option_a,
    uint32_t option_b, uint32_t radius, uint32_t option_c)
{
    LisaSpatialObject **slot = g_lisaNextFreeObjectSlot;
    LisaSpatialObject *object_ptr = *slot;
    volatile LisaSpatialObject *object = object_ptr;
    volatile int32_t x, y, z;
    int32_t parameter;

    if ((uintptr_t)object == 0xffffffffu)
        return -1;

    g_lisaNextFreeObjectSlot = slot + 1;
    object->auxiliary = auxiliary;
    object->self = object_ptr;
    object->mesh = (const LisaObjectMesh *)mesh;
    x = descriptor->position_x;
    y = descriptor->position_y;
    z = descriptor->position_z;
    object->position_x = x;
    parameter = descriptor->parameter_x;
    object->position_y = y;
    object->parameter_x = (uint16_t)parameter;
    parameter = descriptor->parameter_y;
    object->position_z = z;
    object->parameter_y = (uint16_t)parameter;
    object->parameter_z = (uint16_t)descriptor->parameter_z;
    object->option_a = (uint16_t)option_a;
    descriptor->object = object_ptr;
    object->option_b = (uint16_t)option_b;
    object->radius = (uint16_t)radius;
    object->spatial_link = 0;
    object->option_c = (uint16_t)option_c;
    descriptor->runtime_state = 0;

    if ((uint16_t)radius == 0xffff) {
        int32_t remaining = mesh->vertex_count;
        int32_t maximum = -1000;
        const volatile LisaObjectVertex *vertex = mesh->vertices;

        for (; remaining > 0; --remaining, ++vertex) {
            int32_t x = vertex->x;
            int32_t y = vertex->y;
            int32_t z = vertex->z;
            uint32_t sum = LISA_MAGNITUDE(x) + LISA_MAGNITUDE(y) + LISA_MAGNITUDE(z);

            /* The signed comparison after wrapping can skip a large vertex. */
            if ((int32_t)sum > maximum) {
                double dy = vertex->y;
                double dx = vertex->x;
                double dz = vertex->z;
                int32_t length = (int32_t)sqrt((dx * dx + dy * dy) + dz * dz);
                if (length > maximum)
                    maximum = length;
            }
        }
        object->radius = (uint16_t)maximum;
    }
    return 0;
}

/* @original Lisa_MoveDynamicObject (IGN_WIN.EXE @ 0x00446EB0) */
int32_t Lisa_MoveDynamicObject(volatile LisaObjectDescriptor *descriptor)
{
    volatile LisaSpatialObject *object;
    int32_t x, y, z;
    uint32_t index;
    volatile uint32_t *head;

    if (descriptor->runtime_state == 1)
        return 0;

    object = descriptor->object;
    x = descriptor->position_x;
    y = descriptor->position_y;
    object->parameter_x = (uint16_t)descriptor->parameter_x;
    object->parameter_y = (uint16_t)descriptor->parameter_y;
    object->parameter_z = (uint16_t)descriptor->parameter_z;
    object->position_x = x;
    object->position_y = y;
    z = descriptor->position_z;
    object->position_z = z;

    /* Initial placement skips the updater's world bounds check. Windows
     * marks the descriptor active even if reading the cell then faults. */
    index = (z / 256) * (uint32_t)g_lisaGridColumns + x / 256;
    head = (volatile uint32_t *)((uintptr_t)g_lisaGridCells + index * sizeof(void *));
    descriptor->runtime_state = 1;
    object->spatial_link = *head;
    *head = (uintptr_t)object;
    return 0;
}

/* @original Lisa_UpdateObjectSpatialGrid (IGN_WIN.EXE @ 0x00446F30) */
int32_t Lisa_UpdateObjectSpatialGrid(const volatile LisaObjectDescriptor *descriptor)
{
    volatile LisaSpatialObject *object = descriptor->object;
    int32_t x = descriptor->position_x;
    int32_t old_x = object->position_x;
    int32_t old_z = object->position_z;
    int32_t y, z;
    uint32_t columns, old_index, new_index;
    uintptr_t cells;
    volatile uint32_t *old_head, *new_head;
    volatile LisaSpatialObject *previous;

    if (x < 0)
        return -1;
    z = descriptor->position_z;
    if (z < 0 || x > g_lisaWorldWidth || z > g_lisaWorldHeight)
        return -1;

    y = descriptor->position_y;
    object->position_x = x;
    object->position_y = y;
    object->position_z = z;
    object->parameter_x = (uint16_t)descriptor->parameter_x;
    object->parameter_y = (uint16_t)descriptor->parameter_y;
    object->parameter_z = (uint16_t)descriptor->parameter_z;

    if (descriptor->runtime_state != 1)
        return 0;
    if (x / 256 == old_x / 256 && z / 256 == old_z / 256)
        return 0;

    columns = g_lisaGridColumns;
    cells = (uintptr_t)g_lisaGridCells;
    old_index = (old_z / 256) * columns + old_x / 256;
    new_index = (z / 256) * columns + x / 256;
    old_head = (volatile uint32_t *)(cells + old_index * sizeof(void *));
    new_head = (volatile uint32_t *)(cells + new_index * sizeof(void *));

    /* Every active object must already be linked. Windows follows the
     * chain without a null check, even after publishing the new pose. */
    previous = (LisaSpatialObject *)*old_head;
    if (previous == object) {
        *old_head = object->spatial_link;
    } else {
        while (previous->spatial_link != (uintptr_t)object)
            previous = (LisaSpatialObject *)previous->spatial_link;
        previous->spatial_link = object->spatial_link;
    }
    object->spatial_link = *new_head;
    *new_head = (uintptr_t)object;
    return 0;
}

volatile LisaRasterAttributeLineWork g_lisaLookupLineWork = {0}; /* VA004ABE94..AF */
LisaRasterizerWidthSteps volatile g_lisaWidthStepsA = {0, 0};
extern volatile LisaRasterFlatLineSteps g_lisaFlatLineSteps; /* VA004B3CDE..E3 */
LisaRasterClearWork volatile g_lisaRasterClearWork = {0}; /* VA004B64E8..4B64F7 */
volatile LisaRasterLookupTriangleWork g_lisaRasterLookupTriangleWork = {0}; /* VA004B64F8..4B652F */
volatile LisaRasterAttributeLineWork g_lisaShadedLineWork = {0}; /* VA004B6530..54B */

extern uint32_t volatile g_lisaReciprocalTableAddressB;

extern int32_t volatile g_lisaRasterizerWorkspaceAllocated;
extern void * volatile g_lisaRasterizerWorkspaceA;
extern void * volatile g_lisaRasterizerWorkspaceB;
extern uint32_t volatile g_lisaRasterizerDispatch[12];

extern uint16_t volatile g_lisaSavedControlWord;
extern uint16_t volatile g_lisaPrecisionControlWord;
extern LisaRasterPerspectiveScratch volatile g_lisaPerspectiveScratch;
extern float volatile g_lisaPerspectiveScale;
float volatile g_lisaPerspectiveReciprocals[17] = {0.0f};
int32_t volatile g_lisaPerspectiveSteps[17] = {0};

/* @original Lisa_InitRasterizerWidthStepsA (IGN_WIN.EXE @ 0x00451730, original source unknown) */
void Lisa_InitRasterizerWidthStepsA(int32_t width, int32_t height, int32_t mode)
{
    g_lisaWidthStepsA.step_forward = (int32_t)((uint32_t)width + 1u);
    g_lisaWidthStepsA.step_backward = (int32_t)(1u - (uint32_t)width);
}

/* @original Lisa_InitRasterizerWidthStepsB (IGN_WIN.EXE @ 0x0045498C, original source unknown) */
void Lisa_InitRasterizerWidthStepsB(int32_t width, int32_t height, int32_t mode)
{
    g_lisaWidthStepsB.step_forward = (int32_t)((uint32_t)width + 1u);
    g_lisaWidthStepsB.step_backward = (int32_t)(1u - (uint32_t)width);
}

/* These five callbacks ignore the saved dimensions and mode. The initializer
 * restores its registers and takes no result from them. */
/* @original Lisa_InitRasterizerReciprocalAddressA (IGN_WIN.EXE @ 0x00450684, original source unknown) */
void Lisa_InitRasterizerReciprocalAddressA(int32_t width, int32_t height, int32_t mode)
{
    g_lisaReciprocalTableAddressA = (uintptr_t)g_lisaReciprocalTable >> 2;
}

/* @original Lisa_InitRasterizerReciprocalAddressB (IGN_WIN.EXE @ 0x00452EBC, original source unknown) */
void Lisa_InitRasterizerReciprocalAddressB(int32_t width, int32_t height, int32_t mode)
{
    g_lisaReciprocalTableAddressB = (uintptr_t)g_lisaReciprocalTable >> 2;
}

/* @original Lisa_InitRasterizerWorkspaceA (IGN_WIN.EXE @ 0x0044FF20, original source unknown) */
void Lisa_InitRasterizerWorkspaceA(int32_t width, int32_t height, int32_t mode)
{
    if (!g_lisaRasterizerWorkspaceAllocated) {
        g_lisaRasterizerWorkspaceA = malloc(7208);
        g_lisaRasterizerWorkspaceB = malloc(2408);
        g_lisaRasterizerWorkspaceAllocated = 1;
    }
}

/* @original Lisa_InitRasterizerDispatch (IGN_WIN.EXE @ 0x00452770, original source unknown) */
void Lisa_InitRasterizerDispatch(int32_t width, int32_t height, int32_t mode)
{
    /* Byte offsets to instruction starts in the private span loop. */
    enum {
        PREFIX_ONE = 90, PREFIX_THREE = 105, PREFIX_TWO = 118, GROUP_FOUR = 142,
        TAIL_ONE = 196, TAIL_THREE = 202, TAIL_TWO = 214, ROW_DONE = 225
    };
    uintptr_t span = (uintptr_t)Lisa_DrawOpaqueSpanRows;

    if (!g_lisaRasterizerWorkspaceAllocated) {
        g_lisaRasterizerWorkspaceA = malloc(7208);
        g_lisaRasterizerWorkspaceB = malloc(2408);
        g_lisaRasterizerWorkspaceAllocated = 1;
    }

    /* Refresh both groups even after allocation failure. Slots 4..7 belong
     * to the triangle setup code and must survive repeated initialization. */
    g_lisaRasterizerDispatch[0] = span + ROW_DONE;
    g_lisaRasterizerDispatch[1] = span + TAIL_ONE;
    g_lisaRasterizerDispatch[2] = span + TAIL_TWO;
    g_lisaRasterizerDispatch[3] = span + TAIL_THREE;
    g_lisaRasterizerDispatch[8] = span + GROUP_FOUR;
    g_lisaRasterizerDispatch[9] = span + PREFIX_ONE;
    g_lisaRasterizerDispatch[10] = span + PREFIX_TWO;
    g_lisaRasterizerDispatch[11] = span + PREFIX_THREE;
}

/* @original Lisa_InitRasterizerWorkspaceB (IGN_WIN.EXE @ 0x00452010, original source unknown) */
void Lisa_InitRasterizerWorkspaceB(int32_t width, int32_t height, int32_t mode)
{
    if (!g_lisaRasterizerWorkspaceAllocated) {
        g_lisaRasterizerWorkspaceA = malloc(7208);
        g_lisaRasterizerWorkspaceB = malloc(2408);
        g_lisaRasterizerWorkspaceAllocated = 1;
    }
}

/* @original Lisa_InitRasterizerWidthStepsC (IGN_WIN.EXE @ 0x0044F1E4, original source unknown) */
void Lisa_InitRasterizerWidthStepsC(int32_t width, int32_t height, int32_t mode)
{
    g_lisaWidthStepsC.step_forward = (int32_t)((uint32_t)width + 1u);
    g_lisaWidthStepsC.step_backward = (int32_t)(1u - (uint32_t)width);
}

static __inline unsigned Lisa_CrtPrecision(uint16_t word)
{
    if ((word & 0x0300) == 0)
        return CrtFpPrecision24;
    if ((word & 0x0300) == 0x0200)
        return CrtFpPrecision53;
    return 0;   /* Extended precision in the VC4.2 CRT. */
}

/* @original Lisa_InitRasterizerPerspectiveTables (IGN_WIN.EXE @ 0x00453C33, original source unknown) */
void Lisa_InitRasterizerPerspectiveTables(int32_t width, int32_t height, int32_t mode)
{
    unsigned flags = _control87(0, 0);
    uint16_t word = 0x0040;  /* Fixed bit reported by the x87 control word. */
    int32_t i, step;

    /* The renderer shares raw x87 words. The CRT exposes abstract flags. */
    if (flags & CrtFpInvalid)      word |= 0x0001;
    if (flags & CrtFpDenormal)     word |= 0x0002;
    if (flags & CrtFpDivideByZero) word |= 0x0004;
    if (flags & CrtFpOverflow)     word |= 0x0008;
    if (flags & CrtFpUnderflow)    word |= 0x0010;
    if (flags & CrtFpInexact)      word |= 0x0020;
    if (flags & CrtFpInfinity)     word |= 0x1000;
    word |= (flags & CrtFpRoundingMask) << 2;
    if ((flags & CrtFpPrecisionMask) == CrtFpPrecision53)
        word |= 0x0200;
    else if ((flags & CrtFpPrecisionMask) != CrtFpPrecision24)
        word |= 0x0300;

    g_lisaSavedControlWord = word;
    g_lisaPrecisionControlWord = g_lisaSavedControlWord & 0xfcff;
    _control87(Lisa_CrtPrecision(g_lisaPrecisionControlWord), CrtFpPrecisionMask);

    for (i = 16; i > 0; --i) {
        g_lisaPerspectiveScratch.integer = 15;
        step = g_lisaPerspectiveScratch.integer;
        g_lisaPerspectiveScratch.integer = 16 - i;
        g_lisaPerspectiveSteps[i] = step * g_lisaPerspectiveScratch.integer;
        g_lisaPerspectiveScratch.integer = i;
        g_lisaPerspectiveReciprocals[i] = g_lisaPerspectiveUnitScale / g_lisaPerspectiveScratch.integer;
    }
    g_lisaPerspectiveScratch.integer = 0;
    step = g_lisaPerspectiveScratch.integer;
    g_lisaPerspectiveReciprocals[0] = (float)step;
    g_lisaPerspectiveSteps[0] = step;
    g_lisaPerspectiveScratch.integer = 4096;
    g_lisaPerspectiveScale = (float)g_lisaPerspectiveScratch.integer;
    _control87(Lisa_CrtPrecision(g_lisaSavedControlWord), CrtFpPrecisionMask);
}

/* @original Lisa_InitRasterizerTables (IGN_WIN.EXE @ 0x0044F070, original source unknown) */
int32_t Lisa_InitRasterizerTables(int32_t width, int32_t height, int32_t mode)
{
    LisaRasterizerCallbackFn volatile *slot;
    uint32_t divisor, y, offset;

    /* These signed upper bounds also admit negative dimensions. */
    if (width > 1400 || height > 600)
        return -1;
    g_lisaRasterizerWidth = width;
    g_lisaRasterizerHeight = height;
    for (divisor = 1; divisor <= 15002; ++divisor) {
        g_lisaReciprocalTable[divisor - 1] = 65536u / divisor - 1u;
    }

    /* Carry the original register inputs across every callback. The list
     * is writable and the row stride does not come from the published width. */
    for (slot = g_lisaRasterizerCallbacks; *slot; ++slot)
        (*slot)(width, height, mode);

    offset = 0;
    for (y = 0; y < 600; ++y) {
        g_lisaRowOffsets[y] = (int32_t)offset;
        offset += (uint32_t)width;
    }
    return 0;
}

/* @original Lisa_InitRasterizerBridge (IGN_WIN.EXE @ 0x0043E6A0, decomp/src/lisa3d.c) */
int32_t Lisa_InitRasterizerBridge(int32_t width, int32_t height, int32_t mode)
{
    Lisa_InitRasterizerTables(width, height, mode);
    return 1;
}

typedef char Lisa_RasterClipContinuation20[
    (sizeof(LisaRasterClipContinuation) == 20) ? 1 : -1];
typedef char Lisa_RasterClipContinuationXOffset[
    (offsetof(LisaRasterClipContinuation, x1) == 4) ? 1 : -1];
typedef char Lisa_RasterClipContinuationVOffset[
    (offsetof(LisaRasterClipContinuation, v1) == 16) ? 1 : -1];
typedef char Lisa_OpaquePacket12[(sizeof(LisaOpaqueSpanPacket) == 12) ? 1 : -1];
typedef char Lisa_OpaqueRight8[(offsetof(LisaOpaqueSpanPacket, right_x) == 8) ? 1 : -1];
typedef char Lisa_OpaqueCursor24[(sizeof(LisaOpaqueSpanCursor) == 24) ? 1 : -1];


/* In-place private-register call; no extra runtime function or backing state. */
#define LISA_DRAW_SPAN_CURSOR(value, routine) \
    __asm lea edx, value \
    __asm pushad \
    __asm mov ebp, edx \
    __asm mov eax, [ebp] \
    __asm mov esi, [ebp+4] \
    __asm mov edi, [ebp+8] \
    __asm mov edx, [ebp+12] \
    __asm mov ebx, [ebp+16] \
    __asm mov ecx, [ebp+20] \
    __asm call routine \
    __asm mov [ebp], eax \
    __asm mov [ebp+4], esi \
    __asm mov [ebp+8], edi \
    __asm mov [ebp+12], edx \
    __asm mov [ebp+16], ebx \
    __asm mov [ebp+20], ecx \
    __asm popad

/* Required cursor layout for the register-call adapter. */
typedef char Lisa_OpaqueCursor_left_edges[(offsetof(LisaOpaqueSpanCursor, left_edges) == 0) ? 1 : -1];
typedef char Lisa_OpaqueCursor_packets[(offsetof(LisaOpaqueSpanCursor, packets) == 4) ? 1 : -1];
typedef char Lisa_OpaqueCursor_frame_row[(offsetof(LisaOpaqueSpanCursor, frame_row) == 8) ? 1 : -1];
typedef char Lisa_OpaqueCursor_row_counter[(offsetof(LisaOpaqueSpanCursor, row_counter) == 12) ? 1 : -1];
typedef char Lisa_OpaqueCursor_texture_cursor[(offsetof(LisaOpaqueSpanCursor, texture_cursor) == 16) ? 1 : -1];
typedef char Lisa_OpaqueCursor_fraction[(offsetof(LisaOpaqueSpanCursor, fraction) == 20) ? 1 : -1];

/* @original Lisa_DrawOpaqueSpanRows (IGN_WIN.EXE @ 0x004559A8, original source unknown)
 * @fidelity EXACT
 */
__declspec(naked)
void Lisa_DrawOpaqueSpanRows(LisaOpaqueSpanCursor *cursor)
{
    /* Private EAX/ESI/EDI/EDX inputs and EBX/ECX outputs. The argument names
     * only the existing caller cursor view; no C stack argument is consumed. */
    __asm {
        dec edx
        js opaque_finished
        shl edx, 16
        push ebp
        mov ebx, g_lisaOpaqueTexturePage
        mov dl, g_lisaOpaqueColumnStep
        mov ebp, g_lisaOpaqueFractionStep
    opaque_row:
        mov ecx, [esi+4]
        push eax
        shl ecx, 16
        push esi
        mov cl, [esi+1]
        push edi
        mov ch, [esi+2]
        mov bl, [esi+6]
        mov eax, [eax]
        mov esi, [esi+8]
        sub esi, eax
        js opaque_row_done
        sub esi, 4
        lea edi, [eax+edi]
        mov bh, ch
        js opaque_tail
        lea eax, [edi+esi]
        cmp esi, 8
        js opaque_four
        and eax, 3
        mov eax, g_lisaRasterizerDispatch[eax*4+32]
        jmp eax
    opaque_prefix_one:
        dec esi
        add ecx, ebp
        mov al, [ebx]
        mov bh, ch
        mov [edi+esi+4], al
        adc bl, dl
        jmp opaque_four
    opaque_prefix_three:
        add ecx, ebp
        mov al, [ebx]
        mov bh, ch
        mov [edi+esi+3], al
        adc bl, dl
        dec esi
    opaque_prefix_two:
        add ecx, ebp
        lea esi, [esi-2]
        mov ah, [ebx]
        mov bh, ch
        adc bl, dl
        add ecx, ebp
        mov al, [ebx]
        mov [edi+esi+4], ax
        mov bh, ch
        adc bl, dl
    opaque_four:
        add ecx, ebp
        mov ah, [ebx]
        mov bh, ch
        adc bl, dl
        add ecx, ebp
        mov al, [ebx]
        mov bh, ch
        adc bl, dl
        shl eax, 16
        add ecx, ebp
        mov ah, [ebx]
        mov bh, ch
        adc bl, dl
        add ecx, ebp
        mov al, [ebx]
        mov bh, ch
        adc bl, dl
        mov [edi+esi], eax
        sub esi, 4
        jns opaque_four
    opaque_tail:
        add ecx, ebp
        mov eax, g_lisaRasterizerDispatch[esi*4+16]
        jmp eax
    opaque_one:
        mov al, [ebx]
        mov [edi], al
        jmp opaque_row_done
    opaque_three:
        mov al, [ebx]
        mov bh, ch
        adc bl, dl
        nop /* Original instruction at455A78, inside the complete region. */
        add ecx, ebp
        mov [edi+2], al
    opaque_two:
        mov ah, [ebx]
        mov bh, ch
        adc bl, dl
        mov al, [ebx]
        mov [edi], ax
    opaque_row_done:
        pop edi
        mov eax, g_lisaRasterizerWidth
        pop esi
        add edi, eax
        pop eax
        sub edx, 65536
        mov cl, [esi+24]
        lea esi, [esi+12]
        lea eax, [eax+4]
        jns opaque_row
        pop ebp
    opaque_finished:
        ret
    }
}

#pragma code_seg(".raster")
typedef char LisaLeftCursorLayout28[(sizeof(LisaRasterLeftEdgeCursor)==28 &&
    offsetof(LisaRasterLeftEdgeCursor,x16_16)==4 &&
    offsetof(LisaRasterLeftEdgeCursor,remaining)==24) ? 1 : -1];

/* @original Lisa_EmitRasterLeftEdge (IGN_WIN.EXE @ 0x0064E470) */
void Lisa_EmitRasterLeftEdge(LisaRasterLeftEdgeCursor *cursor)
{
    volatile uint32_t step;
    uint32_t output_address, fixed_x, x_integer, x_fraction;
    uint32_t integer_step, fraction_step, remaining, old_fraction, carry;
    int again;
    step = g_lisaRasterEdgeState.x_step;
    output_address = (uint32_t)(uintptr_t)cursor->output;
    fixed_x = cursor->x16_16;
    remaining = cursor->remaining;
    x_integer = (fixed_x >> 16) | ((0u - (fixed_x >> 31)) << 16);
    x_fraction = fixed_x << 16;
    integer_step = (step >> 16) | ((0u - (step >> 31)) << 16);
    fraction_step = step << 16;
    do {
        *(volatile uint32_t *)(uintptr_t)output_address = x_integer;
        old_fraction = x_fraction;
        x_fraction += fraction_step;
        carry = x_fraction < old_fraction;
        x_integer += integer_step + carry;
        output_address += 4u;
        /* DEC/JG tests the signed pre-decrement count, including overflow. */
        again = (int32_t)remaining > 1;
        remaining--;
    } while (again);
    cursor->output = (uint32_t *)(uintptr_t)output_address;
    cursor->x_integer = x_integer;
    cursor->x_fraction = x_fraction;
    cursor->integer_step = integer_step;
    cursor->fraction_step = fraction_step;
    cursor->remaining = remaining;
}
#pragma code_seg()

/* Extended intermediates live in x87 registers; memory operands are binary32/64. */
typedef char Lisa_PerspectiveExtendedPrecision[(sizeof(float) == 4 && sizeof(double) == 8) ? 1 : -1];
extern volatile LisaRasterPerspectiveGradientWork g_lisaPerspectiveGradientWork; /* VA004B6390..C3 */
extern volatile float g_lisaPerspectiveLongEdgeScale; /* VA004B6364 */
extern volatile LisaRasterFloatWord g_lisaPerspectiveUpperEdgeScale; /* VA004B6370 */
const volatile float g_lisaPerspectiveUnitScale = 1.0f; /* VA0047AEC0 */
extern volatile LisaRasterPerspectiveVertexWork g_lisaPerspectiveCurrentVertex; /* VA004B63D0..E3 */
extern volatile uint32_t g_lisaPerspectiveBlockRemainder; /* VA004B6310 */
extern volatile uint32_t g_lisaPerspectiveBlocks; /* VA004B6314 */
extern volatile uint32_t g_lisaPerspectiveNextPackedUv; /* VA004B631C */
extern volatile LisaRasterPerspectiveUvWork g_lisaPerspectiveStartUv; /* VA004B6320..27 */
extern const volatile int32_t g_lisaPerspectiveRoundingBias; /* VA004B6330 */
extern volatile LisaRasterPerspectiveRowProgress g_lisaPerspectiveRowProgress; /* VA004B634C..6363 */
extern volatile uint32_t g_lisaPerspectiveShortY; /* VA004B6368 */
extern volatile float g_lisaPerspectiveShortFraction; /* VA004B636C */
extern volatile LisaRasterPerspectiveShortEdge g_lisaPerspectiveShortEdge; /* VA004B6374..87 */
extern volatile LisaRasterPerspectiveUvWork g_lisaPerspectiveBaseUv; /* VA004B6388..8F */
extern volatile LisaRasterPerspectiveTextureContext g_lisaPerspectiveTextureContext; /* VA004B63C4..CF */
extern volatile LisaRasterPerspectiveRowWork g_lisaPerspectiveRowWork; /* VA004B63E4..643F */
extern volatile uint32_t g_lisaRasterParentMinimumX; /* VA0063B4E0 */
extern volatile LisaRasterEdgeInput g_lisaRasterParentEdge; /* VA0063B4F0..63B50F */
extern uint8_t * volatile g_lisaRasterParentFrameRow; /* VA0063B510 */
extern volatile uint32_t g_lisaRasterParentLastIndex; /* VA0063B514 */
extern volatile uint32_t g_lisaRasterParentMiddleIndex; /* VA0063B550 */
extern volatile uint32_t g_lisaRasterParentMaximumX; /* VA0063B554 */
typedef char Lisa_TexturedPacket36[(sizeof(LisaRasterTexturedCommand) == 36) ? 1 : -1];
typedef char Lisa_TexturedUv28[(offsetof(LisaRasterTexturedCommand, uv) == 28) ? 1 : -1];
typedef char Lisa_TexturedPage32[(offsetof(LisaRasterTexturedCommand, texture_page) == 32) ? 1 : -1];
typedef char Lisa_CompositedPacket40[(sizeof(LisaRasterCompositedCommand) == 40) ? 1 : -1];
typedef char Lisa_CompositedLookup36[(offsetof(LisaRasterCompositedCommand, lookup_page) == 36) ? 1 : -1];
typedef char Lisa_ParentEdge32[(sizeof(LisaRasterEdgeInput) == 32) ? 1 : -1];
#define LISA_COMPOSITE_READ(a) (*(const volatile uint8_t *)(uintptr_t)(a))
#define LISA_COMPOSITE_WRITE(a,v) (*(volatile uint8_t *)(uintptr_t)(a) = (uint8_t)(v))
#define LISA_COMPOSITE_ADVANCE() do { old_fraction = fraction; fraction += fraction_step; carry = fraction < old_fraction; } while (0)
#define LISA_COMPOSITE_COLUMN() do { texture_address = (texture_address & 0xffffff00u) | (((texture_address & 0xffu) + (counter & 0xffu) + carry) & 0xffu); } while (0)
#define LISA_COMPOSITE_ROW() do { texture_address = (texture_address & 0xffff00ffu) | (fraction & 0xff00u); } while (0)
#define LISA_COMPOSITE_DEST(a) do { lookup_address = (lookup_address & 0xffffff00u) | LISA_COMPOSITE_READ(a); } while (0)
#define LISA_COMPOSITE_TEXEL() do { lookup_address = (lookup_address & 0xffff00ffu) | ((uint32_t)LISA_COMPOSITE_READ(texture_address) << 8); } while (0)
#define LISA_COMPOSITE_RESULT() do { pixel = LISA_COMPOSITE_READ(lookup_address); counter = (counter & 0xffff00ffu) | (pixel << 8); } while (0)

/* @original Lisa_DrawCompositedSpanRows (IGN_WIN.EXE @ 0x004558C0, original source unknown)
 * @fidelity ADAPTED
 * @deviation DEV-007
 */
void Lisa_DrawCompositedSpanRows(LisaOpaqueSpanCursor *cursor)
{
    uint32_t left_address = (uint32_t)(uintptr_t)cursor->left_edges;
    uint32_t packet_address = (uint32_t)(uintptr_t)cursor->packets;
    uint32_t row_address = (uint32_t)(uintptr_t)cursor->frame_row;
    uint32_t counter = cursor->row_counter;
    uint32_t texture_address = (uint32_t)(uintptr_t)cursor->texture_cursor;
    uint32_t fraction = cursor->fraction;
    uint32_t fraction_step, old_fraction, carry;
    volatile uint32_t lookup_address;
    uint32_t left_x, remaining, frame_work, group_index, tail_count, tail_index, pixel;
    const volatile LisaOpaqueSpanPacket *packet;

    /* Preserve DEC/JS, including signed-minimum decrement wrap. */
    counter--;
    if (counter & 0x80000000u) goto finish;
    counter <<= 16;
    texture_address = (uint32_t)(uintptr_t)g_lisaOpaqueTexturePage;
    counter = (counter & 0xffffff00u) | g_lisaOpaqueColumnStep;
    fraction_step = g_lisaOpaqueFractionStep;
row:
    packet = (const volatile LisaOpaqueSpanPacket *)(uintptr_t)packet_address;
    fraction = packet->sampling.packed << 16;
    fraction = (fraction & 0xffffff00u) | packet->fraction_low;
    fraction = (fraction & 0xffff00ffu) | ((uint32_t)packet->fraction_high << 8);
    texture_address = (texture_address & 0xffffff00u) | packet->sampling.fields.texture_column;
    left_x = *(const volatile uint32_t *)(uintptr_t)left_address;
    remaining = (uint32_t)packet->right_x - left_x;
    remaining--;
    frame_work = row_address + left_x;
    if (remaining & 0x80000000u) goto row_done;
    tail_count = remaining & 3u;
    group_index = remaining >> 2;
    frame_work += tail_count;
    /* VC4.2 needs a volatile capture to retain this read before the pixel. */
    lookup_address = (uint32_t)(uintptr_t)g_lisaCompositingPage;
    LISA_COMPOSITE_ROW();
    LISA_COMPOSITE_DEST(frame_work + group_index * 4u);
    LISA_COMPOSITE_ADVANCE();
    LISA_COMPOSITE_TEXEL();
    group_index--;
    if (group_index & 0x80000000u) goto tail_start;
four_loop:
    /* Preload the next destination/texel before publishing this lookup byte. */
    LISA_COMPOSITE_COLUMN();
    LISA_COMPOSITE_RESULT();
    LISA_COMPOSITE_ROW();
    LISA_COMPOSITE_DEST(frame_work + group_index * 4u + 3);
    LISA_COMPOSITE_ADVANCE();
    LISA_COMPOSITE_WRITE(frame_work + group_index * 4u + 4, pixel);
    LISA_COMPOSITE_TEXEL();
    LISA_COMPOSITE_ROW();
    LISA_COMPOSITE_COLUMN();
    LISA_COMPOSITE_ADVANCE();
    LISA_COMPOSITE_RESULT();
    LISA_COMPOSITE_DEST(frame_work + group_index * 4u + 2);
    LISA_COMPOSITE_TEXEL();
    LISA_COMPOSITE_ROW();
    LISA_COMPOSITE_COLUMN();
    LISA_COMPOSITE_WRITE(frame_work + group_index * 4u + 3, pixel);
    LISA_COMPOSITE_RESULT();
    LISA_COMPOSITE_DEST(frame_work + group_index * 4u + 1);
    LISA_COMPOSITE_ADVANCE();
    LISA_COMPOSITE_TEXEL();
    LISA_COMPOSITE_WRITE(frame_work + group_index * 4u + 2, pixel);
    LISA_COMPOSITE_ROW();
    LISA_COMPOSITE_COLUMN();
    LISA_COMPOSITE_RESULT();
    LISA_COMPOSITE_DEST(frame_work + group_index * 4u);
    LISA_COMPOSITE_ADVANCE();
    LISA_COMPOSITE_TEXEL();
    LISA_COMPOSITE_WRITE(frame_work + group_index * 4u + 1, pixel);
    group_index--;
    if (!(group_index & 0x80000000u)) goto four_loop;
tail_start:
    fraction -= fraction_step;
    frame_work -= tail_count;
    LISA_COMPOSITE_ADVANCE();
    tail_index = tail_count - 1u;
    if (tail_index & 0x80000000u) goto last_pixel;
tail_loop:
    LISA_COMPOSITE_COLUMN();
    LISA_COMPOSITE_ROW();
    LISA_COMPOSITE_RESULT();
    LISA_COMPOSITE_DEST(frame_work + tail_index);
    LISA_COMPOSITE_ADVANCE();
    LISA_COMPOSITE_TEXEL();
    LISA_COMPOSITE_WRITE(frame_work + tail_index + 1, pixel);
    tail_index--;
    if (!(tail_index & 0x80000000u)) goto tail_loop;
last_pixel:
    LISA_COMPOSITE_RESULT();
    LISA_COMPOSITE_WRITE(frame_work + tail_index + 1, pixel);
row_done:
    row_address += (uint32_t)g_lisaRasterizerWidth;
    packet_address += 12;
    left_address += 4;
    counter -= 0x10000u;
    if (!(counter & 0x80000000u)) goto row;
finish:
    cursor->left_edges = (const int32_t *)(uintptr_t)left_address;
    cursor->packets = (const LisaOpaqueSpanPacket *)(uintptr_t)packet_address;
    cursor->frame_row = (uint8_t *)(uintptr_t)row_address;
    cursor->row_counter = counter;
    cursor->texture_cursor = (uint8_t *)(uintptr_t)texture_address;
    cursor->fraction = fraction;
}
#undef LISA_COMPOSITE_READ
#undef LISA_COMPOSITE_WRITE
#undef LISA_COMPOSITE_ADVANCE
#undef LISA_COMPOSITE_COLUMN
#undef LISA_COMPOSITE_ROW
#undef LISA_COMPOSITE_DEST
#undef LISA_COMPOSITE_TEXEL
#undef LISA_COMPOSITE_RESULT


#pragma code_seg(".raster")
/* @original Lisa_EmitRasterPackets (IGN_WIN.EXE) */
void Lisa_EmitRasterPackets(LisaRasterPacketCursor *cursor)
{
    volatile uint32_t output_address = (uint32_t)(uintptr_t)cursor->output;
    volatile uint32_t u = cursor->u;
    volatile uint32_t v = cursor->v;
    volatile uint32_t x = cursor->x16_16;
    volatile uint32_t remaining = cursor->remaining;
    volatile uint32_t correction_offset;
    volatile uint32_t u_correction;
    volatile uint32_t v_correction;
    volatile uint32_t u_step;
    volatile uint32_t v_step;
    volatile uint32_t x_step;
    volatile uint32_t x_integer;

    int again;

    do {
        correction_offset = (x >> 11) & 0x1cu;
        u_correction = g_lisaRasterUCorrections[correction_offset >> 2];
        v_correction = g_lisaRasterVCorrections[correction_offset >> 2];
        *(volatile uint32_t *)(uintptr_t)(output_address + 4u) = u + u_correction;
        u_step = g_lisaRasterUStep;
        *(volatile uint32_t *)(uintptr_t)output_address = v + v_correction;
        u += u_step;
        x_step = g_lisaRasterLeftStep;
        x_integer = x >> 16;
        if ((x & 0x80000000u) != 0) {
            x_integer |= 0xffff0000u;
        }
        x += x_step;
        v_step = g_lisaRasterVStep;
        *(volatile uint32_t *)(uintptr_t)(output_address + 8u) = x_integer;
        v += v_step;
        correction_offset = (x >> 11) & 0x1cu;
        output_address += 12u;
        again = (int32_t)remaining > 1;
        remaining--;
    } while (again);

    cursor->output = (uint32_t *)(uintptr_t)output_address;
    cursor->u = u;
    cursor->v = v;
    cursor->x16_16 = x;
    cursor->correction_byte_offset = correction_offset;
    cursor->remaining = remaining;
}

/* @original Lisa_InitRasterEdgeSteps (IGN_WIN.EXE) */
void Lisa_InitRasterEdgeSteps(const volatile LisaRasterEdgeInput *edge)
{
    volatile uint32_t first_y = edge->y1;
    volatile uint32_t second_y = edge->y0;
    volatile uint32_t dy = first_y - second_y;
    volatile uint32_t ratio, remainder;
    volatile uint32_t difference;
    volatile uint32_t first_component;
    volatile uint32_t second_component;
    volatile uint32_t step;
    volatile uint32_t fraction;
    volatile uint32_t product;
    volatile uint32_t start_component;
    volatile uint32_t state_step;
    int64_t signed_difference;
    int64_t signed_product;
    uint64_t product_bits;
    if (dy <= 0x10000u) {
        if (dy <= 2u)
            ratio = 0x7fffffffu;
        else {
            ratio = 0xffffffffu / dy;
            remainder = 0xffffffffu % dy;
            if (remainder == dy - 1u)
                ratio = ratio + 1u;
        }

        first_component = edge->v1;
        second_component = edge->v0;
        difference = first_component - second_component;
        signed_difference = (difference & 0x80000000u) != 0
            ? (int64_t)difference - ((int64_t)1 << 32) : (int64_t)difference;
        signed_product = signed_difference * (int64_t)ratio;
        product_bits = (uint64_t)signed_product;
        step = (uint32_t)(product_bits >> 16);
        g_lisaRasterVStep = step;

        second_component = edge->u0;
        first_component = edge->u1;
        difference = first_component - second_component;
        signed_difference = (difference & 0x80000000u) != 0
            ? (int64_t)difference - ((int64_t)1 << 32) : (int64_t)difference;
        signed_product = signed_difference * (int64_t)ratio;
        product_bits = (uint64_t)signed_product;
        step = (uint32_t)(product_bits >> 16);
        g_lisaRasterUStep = step;

        second_component = edge->x0;
        first_component = edge->x1;
        difference = first_component - second_component;
        signed_difference = (difference & 0x80000000u) != 0
            ? (int64_t)difference - ((int64_t)1 << 32) : (int64_t)difference;
        signed_product = signed_difference * (int64_t)ratio;
        product_bits = (uint64_t)signed_product;
        step = (uint32_t)(product_bits >> 16);
        g_lisaRasterLeftStep = step;
    } else {
        first_component = edge->v1;
        second_component = edge->v0;
        difference = first_component - second_component;
        LISA_DIVIDE_EDGE_STEP(difference, dy, step);
        g_lisaRasterVStep = step;

        second_component = edge->u0;
        first_component = edge->u1;
        difference = first_component - second_component;
        LISA_DIVIDE_EDGE_STEP(difference, dy, step);
        g_lisaRasterUStep = step;

        second_component = edge->x0;
        first_component = edge->x1;
        difference = first_component - second_component;
        LISA_DIVIDE_EDGE_STEP(difference, dy, step);
        g_lisaRasterLeftStep = step;
    }

    first_y = edge->y0;
    fraction = 0x100u - (first_y & 0xffu);
    start_component = edge->u0;
    state_step = g_lisaRasterUStep;
    product = fraction * state_step;
    g_lisaRasterEdgeState.start_u = (start_component << 8) +
        ((product >> 8) | ((product & 0x80000000u) ? 0xff000000u : 0u));
    start_component = edge->v0;
    state_step = g_lisaRasterVStep;
    product = fraction * state_step;
    g_lisaRasterEdgeState.start_v = (start_component << 8) +
        ((product >> 8) | ((product & 0x80000000u) ? 0xff000000u : 0u));
    start_component = edge->x0;
    difference = g_lisaRasterLeftStep;
    product = fraction * ((difference >> 8) |
        ((difference & 0x80000000u) ? 0xff000000u : 0u));
    g_lisaRasterEdgeState.start_x = (start_component << 8) + product;
}

/* @original Lisa_InitRasterLeftSteps (IGN_WIN.EXE @ 0x0064EA00) */
void Lisa_InitRasterLeftSteps(const volatile LisaRasterEdgeInput *edge)
{
    volatile uint32_t first_y, last_y, height, first_x, last_x, difference;
    volatile uint32_t ratio, remainder, fraction, step, product;
    uint64_t wide_product;
    first_y = edge->y0;
    last_y = edge->y1;
    height = last_y - first_y;
    if (height <= 0x10000u) {
        if (height <= 2u)
            ratio = 0x7fffffffu;
        else {
            /* Capture quotient and remainder separately with the pinned optimizer. */
            ratio = 0xffffffffu / height;
            remainder = 0xffffffffu % height;
            if (remainder == height - 1u)
                ratio = ratio + 1u;
        }
        first_x = edge->x0;
        last_x = edge->x1;
        difference = last_x - first_x;
        wide_product = (uint64_t)((int64_t)(int32_t)difference * (int64_t)(uint32_t)ratio);
        g_lisaRasterEdgeState.x_step = (uint32_t)(wide_product >> 16);
    } else {
        first_x = edge->x0;
        last_x = edge->x1;
        difference = last_x - first_x;
        LISA_DIVIDE_EDGE_STEP(difference, height, g_lisaRasterEdgeState.x_step);
    }
    first_y = edge->y0;
    fraction = 0x100u - (first_y & 0xffu);
    first_x = edge->x0;
    step = g_lisaRasterEdgeState.x_step;
    product = fraction * ((step >> 8) | ((0u - (step >> 31)) << 24));
    g_lisaRasterEdgeState.start_x = (first_x << 8) + product;
}

#pragma optimize("s", on)
#define LISA_DIVIDE_GRADIENT_RATIO(numerator_word, denominator_word, result_word) \
    do { \
        uint32_t lisa_ratio_remainder = (numerator_word); \
        uint32_t lisa_ratio_quotient = 0; \
        uint32_t lisa_ratio_carry; \
        int lisa_ratio_bit; \
        if ((denominator_word) == 0 || (numerator_word) >= (denominator_word)) { \
            LISA_RAISE_INTEGER_DIVIDE_FAULT(); \
        } \
        for (lisa_ratio_bit = 31; lisa_ratio_bit >= 0; --lisa_ratio_bit) { \
            lisa_ratio_carry = lisa_ratio_remainder >> 31; \
            lisa_ratio_remainder <<= 1; \
            if (lisa_ratio_carry || lisa_ratio_remainder >= (denominator_word)) { \
                lisa_ratio_remainder -= (denominator_word); \
                lisa_ratio_quotient |= 1u << lisa_ratio_bit; \
            } \
        } \
        (result_word) = lisa_ratio_quotient >> 1; \
    } while (0)

/* @original Lisa_InitRasterGradients (IGN_WIN.EXE @ 0x0064E000) */
void Lisa_InitRasterGradients(void)
{
    volatile uint8_t touched;
    volatile uint32_t y1;
    volatile uint32_t y0;
    volatile uint32_t y2;
    volatile uint32_t dy01;
    volatile uint32_t dy02;
    volatile uint32_t ratio;
    volatile uint32_t x0;
    volatile uint32_t x1;
    volatile uint32_t x2;
    volatile uint32_t u0;
    volatile uint32_t u1;
    volatile uint32_t u2;
    volatile uint32_t v0;
    volatile uint32_t v1;
    volatile uint32_t v2;
    volatile uint32_t difference;
    volatile uint32_t denominator;
    volatile uint32_t interpolated_v;
    volatile uint32_t u_gap;
    volatile uint32_t v_gap;
    volatile uint32_t denominator_test;
    volatile uint32_t denominator_sign;
    volatile uint32_t reciprocal;
    volatile uint32_t reciprocal_denominator;
    volatile uint32_t gradient;
    volatile uint32_t negative_gradient;
    volatile uint32_t negative_u_gradient;
    volatile uint32_t negative_v_gradient;
    volatile uint32_t correction_step;
    volatile uint32_t correction_value;
    volatile uint32_t product;
    volatile uint32_t fraction_step;
    volatile uint32_t column_step;
    volatile uint32_t reciprocal_remainder;
    int use_division;
    int64_t signed_value;
    int64_t signed_product;
    uint64_t product_bits;

    touched = ((volatile uint8_t *)&g_lisaRasterEdgeState)[60];
    touched = ((volatile uint8_t *)&g_lisaRasterTriangle)[0];
    touched = ((volatile uint8_t *)&g_lisaRasterTriangle.u1)[0];
    touched = ((volatile uint8_t *)&g_lisaRasterGradientState.v_gradient)[0];
    touched = ((volatile uint8_t *)&g_lisaRasterEdgeState.u_corrections[4])[0];
    touched = ((volatile uint8_t *)&g_lisaRasterEdgeState.v_corrections[4])[0];
    (void)touched;

    y1 = g_lisaRasterTriangle.y1;
    y0 = g_lisaRasterTriangle.y0;
    dy01 = y1 - y0;
    y2 = g_lisaRasterTriangle.y2;
    dy02 = y2 - y0;
    if (dy02 == dy01) {
        ratio = 0x7fffffffu;
    } else {
        LISA_DIVIDE_GRADIENT_RATIO(dy01, dy02, ratio);
    }

    x1 = g_lisaRasterTriangle.x1;
    x0 = g_lisaRasterTriangle.x0;
    difference = x1 - x0;
    x2 = g_lisaRasterTriangle.x2;
    product = (x2 - x0) << 1;
    signed_value = (product & 0x80000000u) != 0
        ? (int64_t)product - ((int64_t)1 << 32) : (int64_t)product;
    signed_product = signed_value * (int64_t)ratio;
    product_bits = (uint64_t)signed_product;
    denominator = (uint32_t)(product_bits >> 32) - difference;

    v0 = g_lisaRasterTriangle.v0;
    v2 = g_lisaRasterTriangle.v2;
    g_lisaRasterGradientState.horizontal_denominator = denominator;
    product = (v2 - v0) << 1;
    signed_value = (product & 0x80000000u) != 0
        ? (int64_t)product - ((int64_t)1 << 32) : (int64_t)product;
    signed_product = signed_value * (int64_t)ratio;
    product_bits = (uint64_t)signed_product;
    interpolated_v = (uint32_t)(product_bits >> 32);

    u0 = g_lisaRasterTriangle.u0;
    u2 = g_lisaRasterTriangle.u2;
    g_lisaRasterEdgeState.interpolated_v = interpolated_v;
    product = (u2 - u0) << 1;
    signed_value = (product & 0x80000000u) != 0
        ? (int64_t)product - ((int64_t)1 << 32) : (int64_t)product;
    signed_product = signed_value * (int64_t)ratio;
    product_bits = (uint64_t)signed_product;
    u1 = g_lisaRasterTriangle.u1;
    u_gap = (uint32_t)(product_bits >> 32) - u1 + u0;

    denominator = g_lisaRasterGradientState.horizontal_denominator;
    denominator_sign = (denominator & 0x80000000u) ? 0xffffffffu : 0u;
    denominator = g_lisaRasterGradientState.horizontal_denominator;
    denominator_test = denominator ^ denominator_sign;
    use_division = (int32_t)denominator_test > 0x10000;
    if (use_division) {
        LISA_DIVIDE_EDGE_STEP(u_gap, denominator, gradient);
    } else {
        if ((int32_t)denominator_test > 3) {
            reciprocal_denominator = (denominator & 0x80000000u)
                ? 0u - denominator : denominator;
            reciprocal = 0xffffffffu / reciprocal_denominator;
            reciprocal_remainder = 0xffffffffu % reciprocal_denominator;
            if (reciprocal_remainder == reciprocal_denominator - 1u) {
                reciprocal++;
            }
            if ((denominator & 0x80000000u) != 0) {
                reciprocal = 0u - reciprocal;
            }
        } else {
            reciprocal = (denominator & 0x80000000u)
                ? 0x80000000u : 0x7fffffffu;
        }
        signed_value = (u_gap & 0x80000000u) != 0
            ? (int64_t)u_gap - ((int64_t)1 << 32) : (int64_t)u_gap;
        signed_product = signed_value *
            ((reciprocal & 0x80000000u) != 0
                ? (int64_t)reciprocal - ((int64_t)1 << 32)
                : (int64_t)reciprocal);
        product_bits = (uint64_t)signed_product;
        gradient = (uint32_t)(product_bits >> 16);
    }
    g_lisaRasterGradientState.u_gradient = gradient;

    negative_u_gradient = 0u - gradient;
    negative_gradient = negative_u_gradient;
    correction_step = (negative_gradient >> 3) |
        ((negative_gradient & 0x80000000u) ? 0xe0000000u : 0u);
    correction_value = correction_step;
    g_lisaRasterUCorrections[1] = correction_value;
    correction_value += correction_step;
    g_lisaRasterUCorrections[2] = correction_value;
    correction_value += correction_step;
    g_lisaRasterUCorrections[3] = correction_value;
    correction_value += correction_step;
    g_lisaRasterUCorrections[4] = correction_value;
    correction_value += correction_step;
    g_lisaRasterUCorrections[5] = correction_value;
    correction_value += correction_step;
    g_lisaRasterUCorrections[6] = correction_value;
    correction_value += correction_step;
    g_lisaRasterUCorrections[7] = correction_value;

    interpolated_v = g_lisaRasterEdgeState.interpolated_v;
    v1 = g_lisaRasterTriangle.v1;
    v_gap = interpolated_v - v1;
    v0 = g_lisaRasterTriangle.v0;
    v_gap += v0;
    if (use_division) {
        denominator = g_lisaRasterGradientState.horizontal_denominator;
        if (denominator == 0)
            LISA_RAISE_INTEGER_DIVIDE_FAULT();
        LISA_DIVIDE_EDGE_STEP(v_gap, denominator, gradient);
    } else {
        signed_value = (v_gap & 0x80000000u) != 0
            ? (int64_t)v_gap - ((int64_t)1 << 32) : (int64_t)v_gap;
        signed_product = signed_value *
            ((reciprocal & 0x80000000u) != 0
                ? (int64_t)reciprocal - ((int64_t)1 << 32)
                : (int64_t)reciprocal);
        product_bits = (uint64_t)signed_product;
        gradient = (uint32_t)(product_bits >> 16);
    }
    g_lisaRasterGradientState.v_gradient = gradient;

    negative_v_gradient = 0u - gradient;
    column_step = (negative_u_gradient >> 16) & 0xffu;
    fraction_step = (negative_u_gradient << 16) |
        ((negative_v_gradient >> 8) & 0xffffu);
    g_lisaOpaqueColumnStep = (uint8_t)column_step;
    g_lisaOpaqueFractionStep = fraction_step;

    negative_gradient = negative_v_gradient;
    correction_step = (negative_gradient >> 3) |
        ((negative_gradient & 0x80000000u) ? 0xe0000000u : 0u);
    correction_value = correction_step;
    g_lisaRasterVCorrections[1] = correction_value;
    correction_value += correction_step;
    g_lisaRasterVCorrections[2] = correction_value;
    correction_value += correction_step;
    g_lisaRasterVCorrections[3] = correction_value;
    correction_value += correction_step;
    g_lisaRasterVCorrections[4] = correction_value;
    correction_value += correction_step;
    g_lisaRasterVCorrections[5] = correction_value;
    correction_value += correction_step;
    g_lisaRasterVCorrections[6] = correction_value;
    correction_value += correction_step;
    g_lisaRasterVCorrections[7] = correction_value;
}

#undef LISA_DIVIDE_GRADIENT_RATIO

#pragma optimize("", on)

/* @original Lisa_BuildRasterPackets (IGN_WIN.EXE) */
void Lisa_BuildRasterPackets(const volatile LisaRasterEdgeInput *edge,
    uint32_t *workspace)
{
    volatile uint32_t first_y, last_y, row_count, count, start_v, start_x, start_u;
    volatile uint32_t *header = workspace;
    LisaRasterPacketCursor cursor;
    first_y = edge->y0;
    first_y = (first_y >> 8) | ((0u - (first_y >> 31)) << 24);
    last_y = edge->y1;
    last_y = (last_y >> 8) | ((0u - (last_y >> 31)) << 24);
    row_count = last_y - first_y;
    header[1] = row_count;
    if (row_count == 0)
        return;
    Lisa_InitRasterEdgeSteps(edge);
    count = header[1];
    start_v = g_lisaRasterEdgeState.start_v;
    start_x = g_lisaRasterEdgeState.start_x;
    start_u = g_lisaRasterEdgeState.start_u;
    cursor.remaining = count;
    cursor.v = start_v;
    cursor.x16_16 = start_x;
    cursor.u = start_u;
    cursor.output = (uint32_t *)(uintptr_t)((uint32_t)(uintptr_t)workspace + 8u);
    cursor.correction_byte_offset = 0;
    Lisa_EmitRasterPackets(&cursor);
}

/* @original Lisa_BuildRasterLeftEdges (IGN_WIN.EXE @ 0x0064E240) */
void Lisa_BuildRasterLeftEdges(const volatile LisaRasterEdgeInput *edge,
    uint32_t *workspace)
{
    volatile uint32_t *output = workspace;
    volatile uint32_t first_y, last_y, row_count;
    LisaRasterLeftEdgeCursor cursor;
    first_y = edge->y0;
    first_y = (first_y >> 8) | ((0u - (first_y >> 31)) << 24);
    output[0] = first_y;
    last_y = edge->y1;
    last_y = (last_y >> 8) | ((0u - (last_y >> 31)) << 24);
    row_count = last_y - first_y;
    output[1] = row_count;
    if (row_count == 0)
        return;
    Lisa_InitRasterLeftSteps(edge);
    cursor.remaining = output[1];
    cursor.x16_16 = g_lisaRasterEdgeState.start_x;
    cursor.output = (uint32_t *)(uintptr_t)((uint32_t)(uintptr_t)workspace + 8u);
    cursor.x_integer = cursor.x_fraction = 0;
    cursor.integer_step = cursor.fraction_step = 0;
    Lisa_EmitRasterLeftEdge(&cursor);
}

/* @original Lisa_BuildClippedRasterPackets (IGN_WIN.EXE @ 0x0064E270) */
void Lisa_BuildClippedRasterPackets(volatile LisaRasterEdgeInput *edge,
    uint32_t *workspace)
{
    volatile uint32_t y0;
    volatile uint32_t y1;
    volatile uint32_t bound;
    volatile uint32_t first_y;
    volatile uint32_t second_y;
    volatile uint32_t row_count;
    volatile uint32_t saved_x;
    volatile uint32_t saved_y;
    volatile uint32_t saved_u;
    volatile uint32_t saved_v;
    LisaRasterPacketCursor cursor;
    volatile uint32_t *header = workspace;
    volatile uint32_t count, start_v, start_x, start_u, output_address;

    y1 = edge->y1;
    bound = (uint32_t)g_lisaRasterClipTopBound;
    if (!LISA_SIGNED_WORD_GREATER(y1, bound)) {
        header[1] = 0u;
        return;
    }

    y0 = edge->y0;
    bound = (uint32_t)g_lisaRasterClipBottomBound;
    if (LISA_SIGNED_WORD_GREATER_EQUAL(y0, bound)) {
        header[1] = 0u;
        return;
    }

    Lisa_ClipRasterEdgeToViewport(edge);
    g_lisaRasterEdgeState.opaque_clipped_output_cursor =
        (uint32_t)(uintptr_t)(workspace + 2);

    y0 = edge->y0;
    first_y = (y0 >> 8) | ((y0 & 0x80000000u) ? 0xff000000u : 0u);
    y1 = edge->y1;
    second_y = (y1 >> 8) | ((y1 & 0x80000000u) ? 0xff000000u : 0u);
    row_count = second_y - first_y;
    header[1] = row_count;
    if (row_count != 0u) {
        Lisa_InitRasterEdgeSteps(edge);
        count = header[1];
        start_v = g_lisaRasterEdgeState.start_v;
        start_x = g_lisaRasterEdgeState.start_x;
        start_u = g_lisaRasterEdgeState.start_u;
        cursor.remaining = count;
        cursor.v = start_v;
        cursor.x16_16 = start_x;
        cursor.u = start_u;
        cursor.output = (uint32_t *)(uintptr_t)((uint32_t)(uintptr_t)workspace + 8u);
        cursor.correction_byte_offset = 0u;
        Lisa_EmitRasterPackets(&cursor);
        g_lisaRasterEdgeState.opaque_clipped_output_cursor =
            (uint32_t)(uintptr_t)cursor.output;
    }

    if (g_lisaRasterClipContinuation.enabled != 1u) {
        return;
    }

    saved_x = edge->x1;
    saved_y = edge->y1;
    edge->x0 = saved_x;
    edge->y0 = saved_y;
    saved_u = edge->u1;
    saved_v = edge->v1;
    edge->u0 = saved_u;
    edge->v0 = saved_v;
    saved_x = g_lisaRasterClipContinuation.x1;
    saved_y = g_lisaRasterClipContinuation.y1;
    edge->x1 = saved_x;
    edge->y1 = saved_y;
    saved_u = g_lisaRasterClipContinuation.u1;
    saved_v = g_lisaRasterClipContinuation.v1;
    edge->u1 = saved_u;
    edge->v1 = saved_v;

    Lisa_ClipRasterEdgeAtRightBoundary(edge);
    y1 = edge->y1;
    first_y = (y1 >> 8) | ((y1 & 0x80000000u) ? 0xff000000u : 0u);
    y0 = edge->y0;
    second_y = (y0 >> 8) | ((y0 & 0x80000000u) ? 0xff000000u : 0u);
    row_count = first_y - second_y;
    g_lisaRasterClipContinuationRows = row_count;
    if (row_count == 0u) {
        return;
    }

    header[1] += row_count;
    Lisa_InitRasterEdgeSteps(edge);
    count = g_lisaRasterClipContinuationRows;
    start_v = g_lisaRasterEdgeState.start_v;
    start_x = g_lisaRasterEdgeState.start_x;
    start_u = g_lisaRasterEdgeState.start_u;
    output_address = g_lisaRasterEdgeState.opaque_clipped_output_cursor;
    cursor.remaining = count;
    cursor.v = start_v;
    cursor.x16_16 = start_x;
    cursor.u = start_u;
    cursor.output = (uint32_t *)(uintptr_t)output_address;
    cursor.correction_byte_offset = 0u;
    Lisa_EmitRasterPackets(&cursor);
}

/* @original Lisa_ClipRasterEdgeAtRightBoundary (IGN_WIN.EXE @ 0x0064E74B) */
void Lisa_ClipRasterEdgeAtRightBoundary(volatile LisaRasterEdgeInput *edge)
{
    volatile uint32_t x1;
    volatile uint32_t right_bound;
    volatile uint32_t difference;
    volatile uint32_t gradient;
    volatile uint32_t component;
    uint64_t product_bits;
    int64_t signed_difference;
    int64_t signed_gradient;
    int64_t signed_product;

    x1 = edge->x1;
    right_bound = (uint32_t)g_lisaRasterClipRightBound;
    if (((right_bound ^ x1) & 0x80000000u)
            ? (right_bound & 0x80000000u) == 0u : right_bound >= x1) {
        return;
    }

    x1 = edge->x1;
    right_bound = (uint32_t)g_lisaRasterClipRightBound;
    difference = x1 - right_bound;
    gradient = g_lisaRasterGradientState.u_gradient;
    signed_difference = (difference & 0x80000000u)
        ? (int64_t)difference - ((int64_t)1 << 32) : (int64_t)difference;
    signed_gradient = (gradient & 0x80000000u)
        ? (int64_t)gradient - ((int64_t)1 << 32) : (int64_t)gradient;
    signed_product = signed_difference * signed_gradient;
    product_bits = (uint64_t)signed_product;
    component = (uint32_t)(product_bits >> 16);
    edge->u1 = edge->u1 - component;

    gradient = g_lisaRasterGradientState.v_gradient;
    signed_gradient = (gradient & 0x80000000u)
        ? (int64_t)gradient - ((int64_t)1 << 32) : (int64_t)gradient;
    signed_product = signed_difference * signed_gradient;
    product_bits = (uint64_t)signed_product;
    component = (uint32_t)(product_bits >> 16);
    edge->v1 = edge->v1 - component;

    edge->x1 = (uint32_t)g_lisaRasterClipRightBound;
}

#pragma optimize("s", on)
#define LISA_TEXTURE_HALF_RATIO(numerator_word, denominator_word, result_word) \
    do { \
        uint32_t lisa_ratio_remainder = (numerator_word); \
        uint32_t lisa_ratio_quotient = 0; \
        uint32_t lisa_ratio_carry; \
        int lisa_ratio_bit; \
        if ((denominator_word) == 0 || (numerator_word) >= (denominator_word)) { \
            LISA_RAISE_INTEGER_DIVIDE_FAULT(); \
        } \
        for (lisa_ratio_bit = 31; lisa_ratio_bit >= 0; --lisa_ratio_bit) { \
            lisa_ratio_carry = lisa_ratio_remainder >> 31; \
            lisa_ratio_remainder <<= 1; \
            if (lisa_ratio_carry || lisa_ratio_remainder >= (denominator_word)) { \
                lisa_ratio_remainder -= (denominator_word); \
                lisa_ratio_quotient |= 1u << lisa_ratio_bit; \
            } \
        } \
        (result_word) = lisa_ratio_quotient >> 1; \
    } while (0)

#define LISA_TEXTURE_PRODUCT_HIGH(value_word, ratio_word, result_word) \
    do { \
        uint32_t lisa_clip_value_word = (value_word); \
        uint32_t lisa_clip_ratio_word = (ratio_word); \
        int64_t lisa_clip_signed_value = \
            (lisa_clip_value_word & 0x80000000u) \
                ? (int64_t)lisa_clip_value_word - ((int64_t)1 << 32) \
                : (int64_t)lisa_clip_value_word; \
        int64_t lisa_clip_signed_product = \
            lisa_clip_signed_value * (int64_t)lisa_clip_ratio_word; \
        uint64_t lisa_clip_product_bits = (uint64_t)lisa_clip_signed_product; \
        (result_word) = (uint32_t)(lisa_clip_product_bits >> 32); \
    } while (0)
#define LISA_TEXTURE_PRODUCT_FIXED16(value_word, gradient_word, result_word) \
    do { \
        uint32_t lisa_clip_value_word = (value_word); \
        uint32_t lisa_clip_gradient_word = (gradient_word); \
        int64_t lisa_clip_signed_value = \
            (lisa_clip_value_word & 0x80000000u) \
                ? (int64_t)lisa_clip_value_word - ((int64_t)1 << 32) \
                : (int64_t)lisa_clip_value_word; \
        int64_t lisa_clip_signed_gradient = \
            (lisa_clip_gradient_word & 0x80000000u) \
                ? (int64_t)lisa_clip_gradient_word - ((int64_t)1 << 32) \
                : (int64_t)lisa_clip_gradient_word; \
        int64_t lisa_clip_signed_product = \
            lisa_clip_signed_value * lisa_clip_signed_gradient; \
        uint64_t lisa_clip_product_bits = (uint64_t)lisa_clip_signed_product; \
        (result_word) = (uint32_t)(lisa_clip_product_bits >> 16); \
    } while (0)

/* @original Lisa_ClipRasterEdgeToViewport (IGN_WIN.EXE @ 0x0064E530) */
void Lisa_ClipRasterEdgeToViewport(volatile LisaRasterEdgeInput *edge)
{
    volatile uint32_t y0;
    volatile uint32_t y1;
    volatile uint32_t x0;
    volatile uint32_t x1;
    volatile uint32_t bound;
    volatile uint32_t span;
    volatile uint32_t numerator;
    volatile uint32_t ratio;
    volatile uint32_t delta;
    volatile uint32_t doubled_delta;
    volatile uint32_t adjustment;
    volatile uint32_t first_component, last_component, saved_x, saved_y, saved_u, saved_v;

    y0 = edge->y0;
    bound = (uint32_t)g_lisaRasterClipTopBound;
    if (LISA_SIGNED_WORD_GREATER(bound, y0)) {
        y1 = edge->y1;
        span = y1 - y0;
        numerator = (uint32_t)g_lisaRasterClipTopBound - y0;
        LISA_TEXTURE_HALF_RATIO(numerator, span, ratio);

        last_component = edge->v1;
        first_component = edge->v0;
        delta = last_component - first_component;
        doubled_delta = delta << 1;
        LISA_TEXTURE_PRODUCT_HIGH(doubled_delta, ratio, adjustment);
        delta = edge->v0;
        edge->v0 = delta + adjustment;

        last_component = edge->u1;
        first_component = edge->u0;
        delta = last_component - first_component;
        doubled_delta = delta << 1;
        LISA_TEXTURE_PRODUCT_HIGH(doubled_delta, ratio, adjustment);
        delta = edge->u0;
        edge->u0 = delta + adjustment;

        last_component = edge->x1;
        first_component = edge->x0;
        delta = last_component - first_component;
        doubled_delta = delta << 1;
        LISA_TEXTURE_PRODUCT_HIGH(doubled_delta, ratio, adjustment);
        delta = edge->x0;
        edge->x0 = delta + adjustment;

        edge->y0 = (uint32_t)g_lisaRasterClipTopBound;
    }

    y1 = edge->y1;
    bound = (uint32_t)g_lisaRasterClipBottomBound;
    if (LISA_SIGNED_WORD_LESS(bound, y1)) {
        y0 = edge->y0;
        span = y1 - y0;
        numerator = y1 - (uint32_t)g_lisaRasterClipBottomBound;
        LISA_TEXTURE_HALF_RATIO(numerator, span, ratio);

        last_component = edge->v1;
        first_component = edge->v0;
        delta = last_component - first_component;
        doubled_delta = delta << 1;
        LISA_TEXTURE_PRODUCT_HIGH(doubled_delta, ratio, adjustment);
        edge->v1 = edge->v1 - adjustment;

        last_component = edge->u1;
        first_component = edge->u0;
        delta = last_component - first_component;
        doubled_delta = delta << 1;
        LISA_TEXTURE_PRODUCT_HIGH(doubled_delta, ratio, adjustment);
        edge->u1 = edge->u1 - adjustment;

        last_component = edge->x1;
        first_component = edge->x0;
        delta = last_component - first_component;
        doubled_delta = delta << 1;
        LISA_TEXTURE_PRODUCT_HIGH(doubled_delta, ratio, adjustment);
        edge->x1 = edge->x1 - adjustment;

        edge->y1 = (uint32_t)g_lisaRasterClipBottomBound;
    }

    g_lisaRasterClipContinuation.enabled = 0u;
    x0 = edge->x0;
    bound = (uint32_t)g_lisaRasterClipRightBound;
    if (!LISA_SIGNED_WORD_GREATER_EQUAL(bound, x0)) {
        x1 = edge->x1;
        bound = (uint32_t)g_lisaRasterClipRightBound;
        if (LISA_SIGNED_WORD_GREATER(bound, x1)) {
            g_lisaRasterClipContinuation.enabled = 1u;
            g_lisaRasterClipContinuation.x1 = edge->x1;
            g_lisaRasterClipContinuation.y1 = edge->y1;
            g_lisaRasterClipContinuation.u1 = edge->u1;
            g_lisaRasterClipContinuation.v1 = edge->v1;

            x0 = edge->x0;
            bound = (uint32_t)g_lisaRasterClipRightBound;
            x1 = edge->x1;
            span = x0 - x1;
            numerator = bound - x1;
            LISA_TEXTURE_HALF_RATIO(numerator, span, ratio);

            last_component = edge->u1;
            first_component = edge->u0;
            delta = last_component - first_component;
            doubled_delta = delta << 1;
            LISA_TEXTURE_PRODUCT_HIGH(doubled_delta, ratio, adjustment);
            edge->u1 = edge->u1 - adjustment;

            last_component = edge->v1;
            first_component = edge->v0;
            delta = last_component - first_component;
            doubled_delta = delta << 1;
            LISA_TEXTURE_PRODUCT_HIGH(doubled_delta, ratio, adjustment);
            edge->v1 = edge->v1 - adjustment;

            last_component = edge->y1;
            first_component = edge->y0;
            delta = last_component - first_component;
            doubled_delta = delta << 1;
            LISA_TEXTURE_PRODUCT_HIGH(doubled_delta, ratio, adjustment);
            edge->y1 = edge->y1 - adjustment;

            edge->x1 = (uint32_t)g_lisaRasterClipRightBound;
        } else {
            x1 = edge->x1;
            numerator = x1 - (uint32_t)g_lisaRasterClipRightBound;

            doubled_delta = numerator;
            delta = g_lisaRasterGradientState.u_gradient;
            LISA_TEXTURE_PRODUCT_FIXED16(doubled_delta, delta, adjustment);
            edge->u1 = edge->u1 - adjustment;

            delta = g_lisaRasterGradientState.v_gradient;
            LISA_TEXTURE_PRODUCT_FIXED16(doubled_delta, delta, adjustment);
            edge->v1 = edge->v1 - adjustment;
            edge->x1 = (uint32_t)g_lisaRasterClipRightBound;
        }

        x0 = edge->x0;
        numerator = x0 - (uint32_t)g_lisaRasterClipRightBound;
        delta = g_lisaRasterGradientState.u_gradient;
        LISA_TEXTURE_PRODUCT_FIXED16(numerator, delta, adjustment);
        edge->u0 = edge->u0 - adjustment;
        delta = g_lisaRasterGradientState.v_gradient;
        LISA_TEXTURE_PRODUCT_FIXED16(numerator, delta, adjustment);
        edge->v0 = edge->v0 - adjustment;
        edge->x0 = (uint32_t)g_lisaRasterClipRightBound;
    }

    x1 = edge->x1;
    bound = (uint32_t)g_lisaRasterClipRightBound;
    if (LISA_SIGNED_WORD_GREATER_EQUAL(bound, x1)) {
        return;
    }

    g_lisaRasterClipContinuation.enabled = 1u;
    saved_x = edge->x1;
    saved_y = edge->y1;
    g_lisaRasterClipContinuation.x1 = saved_x;
    g_lisaRasterClipContinuation.y1 = saved_y;
    saved_u = edge->u1;
    saved_v = edge->v1;
    g_lisaRasterClipContinuation.u1 = saved_u;
    g_lisaRasterClipContinuation.v1 = saved_v;

    x1 = edge->x1;
    numerator = x1 - (uint32_t)g_lisaRasterClipRightBound;
    x0 = edge->x0;
    span = x1 - x0;
    if (numerator == span) {
        ratio = 0x7fffffffu;
    } else {
        LISA_TEXTURE_HALF_RATIO(numerator, span, ratio);
    }

    delta = edge->u1 - edge->u0;
    doubled_delta = delta << 1;
    LISA_TEXTURE_PRODUCT_HIGH(doubled_delta, ratio, adjustment);
    edge->u1 = edge->u1 - adjustment;

    delta = edge->v1 - edge->v0;
    doubled_delta = delta << 1;
    LISA_TEXTURE_PRODUCT_HIGH(doubled_delta, ratio, adjustment);
    edge->v1 = edge->v1 - adjustment;

    delta = edge->y1 - edge->y0;
    doubled_delta = delta << 1;
    LISA_TEXTURE_PRODUCT_HIGH(doubled_delta, ratio, adjustment);
    edge->y1 = edge->y1 - adjustment;
    edge->x1 = (uint32_t)g_lisaRasterClipRightBound;
}

#undef LISA_TEXTURE_HALF_RATIO
#undef LISA_TEXTURE_PRODUCT_HIGH
#undef LISA_TEXTURE_PRODUCT_FIXED16
#pragma optimize("", on)
#pragma code_seg()


#pragma code_seg(".raster")
/* @original Lisa_EmitClippedRasterLeftEdge (IGN_WIN.EXE @ 0x0064E4A0) */
void Lisa_EmitClippedRasterLeftEdge(LisaRasterLeftEdgeCursor *cursor)
{
    volatile uint32_t step, left_bound;
    uint32_t output_address, fixed_x, x_integer, x_fraction;
    uint32_t integer_step, fraction_step, remaining, old_fraction, carry, emitted;
    int again;
    step = g_lisaRasterEdgeState.x_step;
    output_address = (uint32_t)(uintptr_t)cursor->output;
    fixed_x = cursor->x16_16;
    remaining = cursor->remaining;
    x_integer = (fixed_x >> 16) | ((0u - (fixed_x >> 31)) << 16);
    x_fraction = fixed_x << 16;
    integer_step = (step >> 16) | ((0u - (step >> 31)) << 16);
    fraction_step = step << 16;
    left_bound = (uint32_t)g_lisaRasterClipLeftBound;
    do {
        emitted = ((x_integer - left_bound) & 0x80000000u) ? left_bound : x_integer;
        *(volatile uint32_t *)(uintptr_t)output_address = emitted;
        old_fraction = x_fraction;
        x_fraction += fraction_step;
        carry = x_fraction < old_fraction;
        x_integer += integer_step + carry;
        output_address += 4u;
        /* DEC/JG tests the signed pre-decrement count, including overflow. */
        again = (int32_t)remaining > 1;
        remaining--;
    } while (again);
    cursor->output = (uint32_t *)(uintptr_t)output_address;
    cursor->x_integer = x_integer;
    cursor->x_fraction = x_fraction;
    cursor->integer_step = integer_step;
    cursor->fraction_step = fraction_step;
    cursor->remaining = remaining;
}

/* @original Lisa_ClipRasterLeftEdgeAtRightBoundary (IGN_WIN.EXE @ 0x0064E9DA) */
void Lisa_ClipRasterLeftEdgeAtRightBoundary(volatile LisaRasterEdgeInput *edge)
{
    /* The unused distance still performs the original second endpoint/bound reads. */
    volatile uint32_t endpoint, bound, distance;
    endpoint = edge->x1;
    bound = (uint32_t)g_lisaRasterClipRightBound;
    if ((int32_t)bound >= (int32_t)endpoint)
        return;
    endpoint = edge->x1;
    bound = (uint32_t)g_lisaRasterClipRightBound;
    distance = endpoint - bound;
    bound = (uint32_t)g_lisaRasterClipRightBound;
    edge->x1 = bound;
}

#pragma optimize("s", on)
/* Half of the original unsigned paired-word quotient (high:0)/denominator.
 * Explicit overflow detection preserves DIV faults without a wide divide helper. */
#define LISA_LEFT_HALF_RATIO(high_word, denominator_word, result_word) \
    do { \
        uint32_t ratio_remainder = (high_word); \
        uint32_t ratio_denominator = (denominator_word); \
        uint32_t ratio_quotient = 0; \
        uint32_t ratio_bit, ratio_carry; \
        if (ratio_denominator == 0 || ratio_remainder >= ratio_denominator) { \
            LISA_RAISE_INTEGER_DIVIDE_FAULT(); \
        } \
        for (ratio_bit = 0; ratio_bit < 32; ++ratio_bit) { \
            ratio_carry = ratio_remainder >> 31; \
            ratio_remainder <<= 1; \
            ratio_quotient <<= 1; \
            if (ratio_carry || ratio_remainder >= ratio_denominator) { \
                ratio_remainder -= ratio_denominator; \
                ratio_quotient |= 1u; \
            } \
        } \
        (result_word) = ratio_quotient >> 1; \
    } while (0)

/* @original Lisa_ClipRasterLeftEdgeToViewport (IGN_WIN.EXE @ 0x0064E8A0) */
void Lisa_ClipRasterLeftEdgeToViewport(volatile LisaRasterEdgeInput *edge)
{
    volatile uint32_t y0, y1, x0, x1, x1_again, bound;
    volatile uint32_t span, numerator, ratio, delta, doubled, adjustment;
    uint64_t product;
    y0 = edge->y0;
    bound = (uint32_t)g_lisaRasterClipTopBound;
    if ((int32_t)bound > (int32_t)y0) {
        y1 = edge->y1;
        span = y1 - y0;
        bound = (uint32_t)g_lisaRasterClipTopBound;
        numerator = bound - y0;
        LISA_LEFT_HALF_RATIO(numerator, span, ratio);
        x1 = edge->x1;
        x0 = edge->x0;
        delta = x1 - x0;
        doubled = delta << 1;
        product = (uint64_t)((int64_t)(int32_t)doubled * (int64_t)(uint32_t)ratio);
        adjustment = (uint32_t)(product >> 32);
        x0 = edge->x0;
        edge->x0 = x0 + adjustment;
        bound = (uint32_t)g_lisaRasterClipTopBound;
        edge->y0 = bound;
    }
    y1 = edge->y1;
    bound = (uint32_t)g_lisaRasterClipBottomBound;
    if ((int32_t)bound < (int32_t)y1) {
        y0 = edge->y0;
        span = y1 - y0;
        bound = (uint32_t)g_lisaRasterClipBottomBound;
        numerator = y1 - bound;
        LISA_LEFT_HALF_RATIO(numerator, span, ratio);
        x1 = edge->x1;
        x0 = edge->x0;
        delta = x1 - x0;
        doubled = delta << 1;
        product = (uint64_t)((int64_t)(int32_t)doubled * (int64_t)(uint32_t)ratio);
        adjustment = (uint32_t)(product >> 32);
        x1 = edge->x1;
        edge->x1 = x1 - adjustment;
        bound = (uint32_t)g_lisaRasterClipBottomBound;
        edge->y1 = bound;
    }
    g_lisaRasterClipContinuation.enabled = 0;
    x0 = edge->x0;
    bound = (uint32_t)g_lisaRasterClipRightBound;
    if ((int32_t)bound < (int32_t)x0) {
        x1 = edge->x1;
        bound = (uint32_t)g_lisaRasterClipRightBound;
        if ((int32_t)bound > (int32_t)x1) {
            g_lisaRasterClipContinuation.enabled = 1;
            x1 = edge->x1;
            y1 = edge->y1;
            g_lisaRasterClipContinuation.x1 = x1;
            g_lisaRasterClipContinuation.y1 = y1;
            x0 = edge->x0;
            bound = (uint32_t)g_lisaRasterClipRightBound;
            span = x0 - x1;
            numerator = bound - x1;
            LISA_LEFT_HALF_RATIO(numerator, span, ratio);
            y0 = edge->y0;
            y1 = edge->y1;
            delta = y1 - y0;
            doubled = delta << 1;
            product = (uint64_t)((int64_t)(int32_t)doubled * (int64_t)(uint32_t)ratio);
            adjustment = (uint32_t)(product >> 32);
            y1 = edge->y1;
            edge->y1 = y1 - adjustment;
            bound = (uint32_t)g_lisaRasterClipRightBound;
            edge->x1 = bound;
        } else {
            bound = (uint32_t)g_lisaRasterClipRightBound;
            edge->x1 = bound;
        }
        bound = (uint32_t)g_lisaRasterClipRightBound;
        edge->x0 = bound;
    }
    x1 = edge->x1;
    bound = (uint32_t)g_lisaRasterClipRightBound;
    if ((int32_t)bound >= (int32_t)x1)
        return;
    y1 = edge->y1;
    g_lisaRasterClipContinuation.enabled = 1;
    x1 = edge->x1;
    g_lisaRasterClipContinuation.y1 = y1;
    x1_again = edge->x1;
    g_lisaRasterClipContinuation.x1 = x1;
    bound = (uint32_t)g_lisaRasterClipRightBound;
    x0 = edge->x0;
    span = x1_again - x0;
    numerator = x1_again - bound;
    if (numerator == span)
        ratio = 0x7fffffffu;
    else
        LISA_LEFT_HALF_RATIO(numerator, span, ratio);
    y1 = edge->y1;
    y0 = edge->y0;
    delta = y1 - y0;
    doubled = delta << 1;
    product = (uint64_t)((int64_t)(int32_t)doubled * (int64_t)(uint32_t)ratio);
    adjustment = (uint32_t)(product >> 32);
    y1 = edge->y1;
    edge->y1 = y1 - adjustment;
    bound = (uint32_t)g_lisaRasterClipRightBound;
    edge->x1 = bound;
}
#undef LISA_LEFT_HALF_RATIO
#pragma optimize("", on)

/* @original Lisa_BuildClippedRasterLeftEdges (IGN_WIN.EXE @ 0x0064E380) */
void Lisa_BuildClippedRasterLeftEdges(volatile LisaRasterEdgeInput *edge,
    uint32_t *workspace)
{
    volatile uint32_t *header = (volatile uint32_t *)workspace;
    volatile uint32_t y0;
    volatile uint32_t y1;
    volatile uint32_t bound;
    volatile uint32_t first_y;
    volatile uint32_t second_y;
    volatile uint32_t row_count;
    volatile uint32_t saved_x;
    volatile uint32_t saved_y;
    LisaRasterLeftEdgeCursor cursor;
    volatile uint32_t count, start, output_address;

    y1 = edge->y1;
    bound = (uint32_t)g_lisaRasterClipTopBound;
    if (!LISA_SIGNED_WORD_GREATER(y1, bound)) {
        header[1] = 0u;
        header[0] = (uint32_t)g_lisaRasterClipTopRow;
        return;
    }

    y0 = edge->y0;
    bound = (uint32_t)g_lisaRasterClipBottomBound;
    if (LISA_SIGNED_WORD_GREATER_EQUAL(y0, bound)) {
        header[1] = 0u;
        header[0] = (uint32_t)g_lisaRasterClipBottomRow;
        return;
    }

    Lisa_ClipRasterLeftEdgeToViewport(edge);
    g_lisaRasterEdgeState.opaque_clipped_output_cursor =
        (uint32_t)(uintptr_t)(workspace + 2);

    y0 = edge->y0;
    first_y = (y0 >> 8) | ((y0 & 0x80000000u) ? 0xff000000u : 0u);
    header[0] = first_y;
    y1 = edge->y1;
    second_y = (y1 >> 8) | ((y1 & 0x80000000u) ? 0xff000000u : 0u);
    row_count = second_y - first_y;
    header[1] = row_count;
    if (row_count != 0u) {
        Lisa_InitRasterLeftSteps(edge);
        count = header[1];
        start = g_lisaRasterEdgeState.start_x;
        cursor.remaining = count;
        cursor.x16_16 = start;
        cursor.output = (uint32_t *)(uintptr_t)((uint32_t)(uintptr_t)workspace + 8u);
        cursor.x_integer = 0u;
        cursor.x_fraction = 0u;
        cursor.integer_step = 0u;
        cursor.fraction_step = 0u;
        Lisa_EmitClippedRasterLeftEdge(&cursor);
        g_lisaRasterEdgeState.opaque_clipped_output_cursor =
            (uint32_t)(uintptr_t)cursor.output;
    }

    if (g_lisaRasterClipContinuation.enabled != 1u) {
        return;
    }

    saved_x = edge->x1;
    saved_y = edge->y1;
    edge->x0 = saved_x;
    edge->y0 = saved_y;
    saved_x = g_lisaRasterClipContinuation.x1;
    saved_y = g_lisaRasterClipContinuation.y1;
    edge->x1 = saved_x;
    edge->y1 = saved_y;

    Lisa_ClipRasterLeftEdgeAtRightBoundary(edge);
    y1 = edge->y1;
    second_y = (y1 >> 8) | ((y1 & 0x80000000u) ? 0xff000000u : 0u);
    y0 = edge->y0;
    first_y = (y0 >> 8) | ((y0 & 0x80000000u) ? 0xff000000u : 0u);
    row_count = second_y - first_y;
    g_lisaRasterClipContinuationRows = row_count;
    if (row_count == 0u) {
        return;
    }

    header[1] += row_count;
    Lisa_InitRasterLeftSteps(edge);
    count = g_lisaRasterClipContinuationRows;
    start = g_lisaRasterEdgeState.start_x;
    output_address = g_lisaRasterEdgeState.opaque_clipped_output_cursor;
    cursor.remaining = count;
    cursor.x16_16 = start;
    cursor.output = (uint32_t *)(uintptr_t)output_address;
    cursor.x_integer = 0u;
    cursor.x_fraction = 0u;
    cursor.integer_step = 0u;
    cursor.fraction_step = 0u;
    Lisa_EmitClippedRasterLeftEdge(&cursor);
}
#pragma code_seg()

/* @original Lisa_DrawRasterCompositedTriangle (IGN_WIN.EXE @ 0x0044FF60, original source unknown)
 * @fidelity ADAPTED
 * @deviation DEV-007
 */
void Lisa_DrawRasterCompositedTriangle(const LisaRasterCompositedCommand *command)
{
    const volatile LisaRasterTexturedCommand *packet = &command->triangle;
    const volatile LisaRasterTexCoord *uv;
    uint32_t first = 1u;
    uint32_t middle = 3u;
    uint32_t last = 5u;
    volatile uint32_t x = packet->vertices[0].x8_8;
    volatile uint32_t y = packet->vertices[1].x8_8;
    uint32_t value;
    uint32_t other;
    uint32_t first_y;
    uint32_t last_y;
    uint32_t clip_signs;
    uint32_t clipped;
    uint32_t denominator;
    uint32_t * volatile left_workspace;
    uint32_t * volatile packet_workspace;
    volatile uint32_t frame_address;
    volatile uint32_t pitch;
    volatile uint32_t start_row;
    uint8_t * volatile texture;
    LisaOpaqueSpanCursor cursor;

    if (LISA_SIGNED_WORD_GREATER(x, y)) {
        g_lisaRasterParentMaximumX = x;
        g_lisaRasterParentMinimumX = y;
    } else {
        g_lisaRasterParentMaximumX = y;
        g_lisaRasterParentMinimumX = x;
    }
    value = packet->vertices[2].x8_8;
    other = g_lisaRasterParentMaximumX;
    if (LISA_SIGNED_WORD_GREATER(value, other)) {
        g_lisaRasterParentMaximumX = value;
    } else {
        other = g_lisaRasterParentMinimumX;
        if (LISA_SIGNED_WORD_GREATER(other, value)) g_lisaRasterParentMinimumX = value;
    }
    x = packet->vertices[0].y8_8;
    y = packet->vertices[2].y8_8;
    g_lisaRasterParentFirstIndex = first;
    g_lisaRasterParentLastIndex = last;
    if (LISA_SIGNED_WORD_LESS(y, x)) { first = last; last = 1u; }
    y = packet->vertices[1].y8_8;
    x = packet->vertices[(first - 1u) >> 1].y8_8;
    g_lisaRasterParentMiddleIndex = middle;
    if (LISA_SIGNED_WORD_GREATER(x, y)) {
        middle = first; first = 3u;
    } else {
        x = packet->vertices[(last - 1u) >> 1].y8_8;
        g_lisaRasterParentMiddleIndex = middle;
        if (LISA_SIGNED_WORD_LESS(x, y)) { middle = last; last = 3u; }
    }
    last_y = packet->vertices[(last - 1u) >> 1].y8_8;
    first_y = packet->vertices[(first - 1u) >> 1].y8_8;
    g_lisaRasterParentFirstIndex = first;
    g_lisaRasterParentLastIndex = last;
    clip_signs = (uint32_t)g_lisaRasterClipBottomBound - last_y;
    value = (uint32_t)g_lisaRasterClipRightBound;
    value -= g_lisaRasterParentMaximumX;
    clip_signs |= value;
    value = first_y - (uint32_t)g_lisaRasterClipTopBound;
    clip_signs |= value;
    value = g_lisaRasterParentMinimumX;
    g_lisaRasterParentMiddleIndex = middle;
    value -= (uint32_t)g_lisaRasterClipLeftFixed;
    clip_signs |= value;
    clipped = clip_signs >> 31;
    if (clipped) {
        clip_signs = (uint32_t)g_lisaRasterClipRightBound;
        clip_signs -= g_lisaRasterParentMinimumX;
        value = (uint32_t)g_lisaRasterClipBottomBound - first_y;
        clip_signs |= value;
        value = last_y - (uint32_t)g_lisaRasterClipTopBound;
        clip_signs |= value;
        value = g_lisaRasterParentMaximumX;
        value -= (uint32_t)g_lisaRasterClipLeftFixed;
        clip_signs |= value;
        if (clip_signs & 0x80000000u) return;
    }
    texture = packet->texture_page;
    value = packet->vertices[(first - 1u) >> 1].x8_8;
    g_lisaOpaqueTexturePage = texture;
    g_lisaCompositingPage = command->lookup_page;
    g_lisaRasterTriangle.x0 = value;
    value = packet->vertices[(first - 1u) >> 1].y8_8;
    g_lisaRasterTriangle.y0 = value;
    value = packet->vertices[(middle - 1u) >> 1].x8_8;
    g_lisaRasterTriangle.x1 = value;
    value = packet->vertices[(middle - 1u) >> 1].y8_8;
    g_lisaRasterTriangle.y1 = value;
    value = packet->vertices[(last - 1u) >> 1].x8_8;
    g_lisaRasterTriangle.x2 = value;
    value = packet->vertices[(last - 1u) >> 1].y8_8;
    g_lisaRasterTriangle.y2 = value;
    uv = packet->uv;
    value = uv[(first - 1u) >> 1].u;
    g_lisaRasterTriangle.u0 = value;
    value = uv[(first - 1u) >> 1].v;
    g_lisaRasterTriangle.v0 = value;
    value = uv[(middle - 1u) >> 1].u;
    g_lisaRasterTriangle.u1 = value;
    value = uv[(middle - 1u) >> 1].v;
    g_lisaRasterTriangle.v1 = value;
    value = uv[(last - 1u) >> 1].u;
    g_lisaRasterTriangle.u2 = value;
    value = uv[(last - 1u) >> 1].v;
    g_lisaRasterTriangle.v2 = value;
    Lisa_InitRasterGradients();
    denominator = g_lisaRasterGradientState.horizontal_denominator;
    if (LISA_SIGNED_WORD_GREATER(denominator, 0u)) {
        x = g_lisaRasterTriangle.x0;
        y = g_lisaRasterTriangle.y0;
        g_lisaRasterParentEdge.x0 = x;
        g_lisaRasterParentEdge.y0 = y;
        x = g_lisaRasterTriangle.x1;
        y = g_lisaRasterTriangle.y1;
        g_lisaRasterParentEdge.x1 = x;
        g_lisaRasterParentEdge.y1 = y;
        left_workspace = (uint32_t *)g_lisaRasterizerWorkspaceB;
        if (clipped) {
            Lisa_BuildClippedRasterLeftEdges(&g_lisaRasterParentEdge, left_workspace);
        } else {
            Lisa_BuildRasterLeftEdges(&g_lisaRasterParentEdge, left_workspace);
        }
        packet_workspace = (uint32_t *)g_lisaRasterizerWorkspaceA;
        /* Clipping changed the input; the raw path retains its first endpoint. */
        if (clipped) {
            x = g_lisaRasterTriangle.x0;
            y = g_lisaRasterTriangle.y0;
            g_lisaRasterParentEdge.x0 = x;
            g_lisaRasterParentEdge.y0 = y;
        }
        x = g_lisaRasterTriangle.x2;
        y = g_lisaRasterTriangle.y2;
        g_lisaRasterParentEdge.x1 = x;
        g_lisaRasterParentEdge.y1 = y;
        x = g_lisaRasterTriangle.u0;
        y = g_lisaRasterTriangle.v0;
        g_lisaRasterParentEdge.u0 = x;
        g_lisaRasterParentEdge.v0 = y;
        x = g_lisaRasterTriangle.u2;
        y = g_lisaRasterTriangle.v2;
        g_lisaRasterParentEdge.u1 = x;
        g_lisaRasterParentEdge.v1 = y;
        if (clipped) {
            Lisa_BuildClippedRasterPackets(&g_lisaRasterParentEdge, packet_workspace);
        } else {
            Lisa_BuildRasterPackets(&g_lisaRasterParentEdge, packet_workspace);
        }
        left_workspace = (uint32_t *)g_lisaRasterizerWorkspaceB;
        packet_workspace = (uint32_t *)g_lisaRasterizerWorkspaceA;
        frame_address = (uint32_t)(uintptr_t)g_lisaRasterCommandFrame;
        pitch = (uint32_t)g_lisaRasterizerWidth;
        start_row = *(const volatile uint32_t *)left_workspace;
        cursor.row_counter = *(const volatile uint32_t *)(left_workspace + 1);
        cursor.frame_row = (uint8_t *)(uintptr_t)(frame_address + start_row * pitch);
        cursor.left_edges = (const int32_t *)(left_workspace + 2);
        cursor.packets = (const LisaOpaqueSpanPacket *)(packet_workspace + 2);
        cursor.texture_cursor = (uint8_t *)left_workspace;
        cursor.fraction = pitch;
        Lisa_DrawCompositedSpanRows(&cursor);
        if (!clipped) g_lisaRasterParentFrameRow = cursor.frame_row;
        left_workspace = (uint32_t *)g_lisaRasterizerWorkspaceB;
        x = g_lisaRasterTriangle.x1;
        y = g_lisaRasterTriangle.y1;
        g_lisaRasterParentEdge.x0 = x;
        g_lisaRasterParentEdge.y0 = y;
        if (clipped) {
            x = g_lisaRasterTriangle.x2;
            y = g_lisaRasterTriangle.y2;
            g_lisaRasterParentEdge.x1 = x;
            g_lisaRasterParentEdge.y1 = y;
        }
        if (clipped) {
            Lisa_BuildClippedRasterLeftEdges(&g_lisaRasterParentEdge, left_workspace);
        } else {
            Lisa_BuildRasterLeftEdges(&g_lisaRasterParentEdge, left_workspace);
        }
        left_workspace = (uint32_t *)g_lisaRasterizerWorkspaceB;
        if (!clipped) cursor.frame_row = g_lisaRasterParentFrameRow;
        cursor.row_counter = *(const volatile uint32_t *)(left_workspace + 1);
        cursor.left_edges = (const int32_t *)(left_workspace + 2);
        cursor.texture_cursor = (uint8_t *)left_workspace;
        Lisa_DrawCompositedSpanRows(&cursor);
    } else {
        x = g_lisaRasterTriangle.x0;
        y = g_lisaRasterTriangle.y0;
        g_lisaRasterParentEdge.x0 = x;
        g_lisaRasterParentEdge.y0 = y;
        x = g_lisaRasterTriangle.x1;
        y = g_lisaRasterTriangle.y1;
        g_lisaRasterParentEdge.x1 = x;
        g_lisaRasterParentEdge.y1 = y;
        x = g_lisaRasterTriangle.u0;
        y = g_lisaRasterTriangle.v0;
        g_lisaRasterParentEdge.u0 = x;
        g_lisaRasterParentEdge.v0 = y;
        x = g_lisaRasterTriangle.u1;
        y = g_lisaRasterTriangle.v1;
        g_lisaRasterParentEdge.u1 = x;
        g_lisaRasterParentEdge.v1 = y;
        packet_workspace = (uint32_t *)g_lisaRasterizerWorkspaceA;
        if (clipped) {
            Lisa_BuildClippedRasterPackets(&g_lisaRasterParentEdge, packet_workspace);
        } else {
            Lisa_BuildRasterPackets(&g_lisaRasterParentEdge, packet_workspace);
        }
        left_workspace = (uint32_t *)g_lisaRasterizerWorkspaceB;
        if (clipped) {
            x = g_lisaRasterTriangle.x0;
            y = g_lisaRasterTriangle.y0;
            g_lisaRasterParentEdge.x0 = x;
            g_lisaRasterParentEdge.y0 = y;
        }
        x = g_lisaRasterTriangle.x2;
        y = g_lisaRasterTriangle.y2;
        g_lisaRasterParentEdge.x1 = x;
        g_lisaRasterParentEdge.y1 = y;
        if (clipped) {
            Lisa_BuildClippedRasterLeftEdges(&g_lisaRasterParentEdge, left_workspace);
        } else {
            Lisa_BuildRasterLeftEdges(&g_lisaRasterParentEdge, left_workspace);
        }
        left_workspace = (uint32_t *)g_lisaRasterizerWorkspaceB;
        packet_workspace = (uint32_t *)g_lisaRasterizerWorkspaceA;
        frame_address = (uint32_t)(uintptr_t)g_lisaRasterCommandFrame;
        pitch = (uint32_t)g_lisaRasterizerWidth;
        start_row = *(const volatile uint32_t *)left_workspace;
        cursor.row_counter = *(const volatile uint32_t *)(packet_workspace + 1);
        cursor.frame_row = (uint8_t *)(uintptr_t)(frame_address + start_row * pitch);
        cursor.left_edges = (const int32_t *)(left_workspace + 2);
        cursor.packets = (const LisaOpaqueSpanPacket *)(packet_workspace + 2);
        cursor.texture_cursor = (uint8_t *)left_workspace;
        cursor.fraction = pitch;
        Lisa_DrawCompositedSpanRows(&cursor);
        packet_workspace = (uint32_t *)g_lisaRasterizerWorkspaceA;
        x = g_lisaRasterTriangle.x1;
        y = g_lisaRasterTriangle.y1;
        g_lisaRasterParentEdge.x0 = x;
        g_lisaRasterParentEdge.y0 = y;
        if (clipped) {
            x = g_lisaRasterTriangle.x2;
            y = g_lisaRasterTriangle.y2;
            g_lisaRasterParentEdge.x1 = x;
            g_lisaRasterParentEdge.y1 = y;
        }
        x = g_lisaRasterTriangle.u1;
        y = g_lisaRasterTriangle.v1;
        g_lisaRasterParentEdge.u0 = x;
        g_lisaRasterParentEdge.v0 = y;
        x = g_lisaRasterTriangle.u2;
        y = g_lisaRasterTriangle.v2;
        g_lisaRasterParentEdge.u1 = x;
        g_lisaRasterParentEdge.v1 = y;
        if (clipped) {
            Lisa_BuildClippedRasterPackets(&g_lisaRasterParentEdge, packet_workspace);
        } else {
            Lisa_BuildRasterPackets(&g_lisaRasterParentEdge, packet_workspace);
        }
        packet_workspace = (uint32_t *)g_lisaRasterizerWorkspaceA;
        cursor.row_counter = *(const volatile uint32_t *)(packet_workspace + 1);
        cursor.packets = (const LisaOpaqueSpanPacket *)(packet_workspace + 2);
        cursor.texture_cursor = (uint8_t *)packet_workspace;
        Lisa_DrawCompositedSpanRows(&cursor);
    }
}

/* @original Lisa_DrawRasterWrappedUvTriangle (IGN_WIN.EXE @ 0x00452050, original source unknown)
 * @fidelity ADAPTED
 * @deviation DEV-007
 */
void Lisa_DrawRasterWrappedUvTriangle(const LisaRasterTexturedCommand *command)
{
    const volatile LisaRasterTexturedCommand *packet = command;
    const volatile LisaRasterTexCoord *uv;
    uint32_t first = 1u;
    uint32_t middle = 3u;
    uint32_t last = 5u;
    uint32_t x = packet->vertices[0].x8_8;
    uint32_t y = packet->vertices[1].x8_8;
    uint32_t value;
    uint32_t other;
    uint32_t first_y;
    uint32_t last_y;
    uint32_t clip_signs;
    uint32_t clipped;
    uint32_t denominator;
    uint32_t *left_workspace;
    uint32_t *packet_workspace;
    uint32_t frame_address;
    uint32_t pitch;
    uint32_t start_row;
    uint8_t * volatile texture;
    volatile LisaOpaqueSpanCursor cursor;

    if (LISA_SIGNED_WORD_GREATER(x, y)) {
        g_lisaRasterParentMaximumX = x;
        g_lisaRasterParentMinimumX = y;
    } else {
        g_lisaRasterParentMaximumX = y;
        g_lisaRasterParentMinimumX = x;
    }
    value = packet->vertices[2].x8_8;
    other = g_lisaRasterParentMaximumX;
    if (LISA_SIGNED_WORD_GREATER(value, other)) {
        g_lisaRasterParentMaximumX = value;
    } else {
        other = g_lisaRasterParentMinimumX;
        if (LISA_SIGNED_WORD_GREATER(other, value)) g_lisaRasterParentMinimumX = value;
    }
    x = packet->vertices[0].y8_8;
    y = packet->vertices[2].y8_8;
    g_lisaRasterParentFirstIndex = first;
    g_lisaRasterParentLastIndex = last;
    if (LISA_SIGNED_WORD_LESS(y, x)) { first = last; last = 1u; }
    y = packet->vertices[1].y8_8;
    x = packet->vertices[(first - 1u) >> 1].y8_8;
    g_lisaRasterParentMiddleIndex = middle;
    if (LISA_SIGNED_WORD_GREATER(x, y)) {
        middle = first; first = 3u;
    } else {
        x = packet->vertices[(last - 1u) >> 1].y8_8;
        g_lisaRasterParentMiddleIndex = middle;
        if (LISA_SIGNED_WORD_LESS(x, y)) { middle = last; last = 3u; }
    }
    last_y = packet->vertices[(last - 1u) >> 1].y8_8;
    first_y = packet->vertices[(first - 1u) >> 1].y8_8;
    g_lisaRasterParentFirstIndex = first;
    g_lisaRasterParentLastIndex = last;
    clip_signs = (uint32_t)g_lisaRasterClipBottomBound - last_y;
    value = (uint32_t)g_lisaRasterClipRightBound;
    value -= g_lisaRasterParentMaximumX;
    clip_signs |= value;
    value = first_y - (uint32_t)g_lisaRasterClipTopBound;
    clip_signs |= value;
    value = g_lisaRasterParentMinimumX;
    g_lisaRasterParentMiddleIndex = middle;
    value -= (uint32_t)g_lisaRasterClipLeftFixed;
    clip_signs |= value;
    clipped = clip_signs >> 31;
    if (clipped) {
        clip_signs = (uint32_t)g_lisaRasterClipRightBound;
        clip_signs -= g_lisaRasterParentMinimumX;
        value = (uint32_t)g_lisaRasterClipBottomBound - first_y;
        clip_signs |= value;
        value = last_y - (uint32_t)g_lisaRasterClipTopBound;
        clip_signs |= value;
        value = g_lisaRasterParentMaximumX;
        value -= (uint32_t)g_lisaRasterClipLeftFixed;
        clip_signs |= value;
        if (clip_signs & 0x80000000u) return;
    }
    texture = packet->texture_page;
    value = packet->vertices[(first - 1u) >> 1].x8_8;
    g_lisaOpaqueTexturePage = texture;

    g_lisaRasterTriangle.x0 = value;
    value = packet->vertices[(first - 1u) >> 1].y8_8;
    g_lisaRasterTriangle.y0 = value;
    value = packet->vertices[(middle - 1u) >> 1].x8_8;
    g_lisaRasterTriangle.x1 = value;
    value = packet->vertices[(middle - 1u) >> 1].y8_8;
    g_lisaRasterTriangle.y1 = value;
    value = packet->vertices[(last - 1u) >> 1].x8_8;
    g_lisaRasterTriangle.x2 = value;
    value = packet->vertices[(last - 1u) >> 1].y8_8;
    g_lisaRasterTriangle.y2 = value;
    uv = packet->uv;
    value = uv[(first - 1u) >> 1].u;
    value = (value & 0x3fffu) << 2;
    g_lisaRasterTriangle.u0 = value;
    value = uv[(first - 1u) >> 1].v;
    value = (value & 0x3fffu) << 2;
    g_lisaRasterTriangle.v0 = value;
    value = uv[(middle - 1u) >> 1].u;
    value = (value & 0x3fffu) << 2;
    g_lisaRasterTriangle.u1 = value;
    value = uv[(middle - 1u) >> 1].v;
    value = (value & 0x3fffu) << 2;
    g_lisaRasterTriangle.v1 = value;
    value = uv[(last - 1u) >> 1].u;
    value = (value & 0x3fffu) << 2;
    g_lisaRasterTriangle.u2 = value;
    value = uv[(last - 1u) >> 1].v;
    value = (value & 0x3fffu) << 2;
    g_lisaRasterTriangle.v2 = value;
    Lisa_InitRasterGradients();
    denominator = g_lisaRasterGradientState.horizontal_denominator;
    if (LISA_SIGNED_WORD_GREATER(denominator, 0u)) {
        x = g_lisaRasterTriangle.x0;
        y = g_lisaRasterTriangle.y0;
        g_lisaRasterParentEdge.x0 = x;
        g_lisaRasterParentEdge.y0 = y;
        x = g_lisaRasterTriangle.x1;
        y = g_lisaRasterTriangle.y1;
        g_lisaRasterParentEdge.x1 = x;
        g_lisaRasterParentEdge.y1 = y;
        left_workspace = (uint32_t *)g_lisaRasterizerWorkspaceB;
        if (clipped) {
            Lisa_BuildClippedRasterLeftEdges(&g_lisaRasterParentEdge, left_workspace);
        } else {
            Lisa_BuildRasterLeftEdges(&g_lisaRasterParentEdge, left_workspace);
        }
        packet_workspace = (uint32_t *)g_lisaRasterizerWorkspaceA;
        /* Clipping changed the input; the raw path retains its first endpoint. */
        if (clipped) {
            x = g_lisaRasterTriangle.x0;
            y = g_lisaRasterTriangle.y0;
            g_lisaRasterParentEdge.x0 = x;
            g_lisaRasterParentEdge.y0 = y;
        }
        x = g_lisaRasterTriangle.x2;
        y = g_lisaRasterTriangle.y2;
        g_lisaRasterParentEdge.x1 = x;
        g_lisaRasterParentEdge.y1 = y;
        x = g_lisaRasterTriangle.u0;
        y = g_lisaRasterTriangle.v0;
        g_lisaRasterParentEdge.u0 = x;
        g_lisaRasterParentEdge.v0 = y;
        x = g_lisaRasterTriangle.u2;
        y = g_lisaRasterTriangle.v2;
        g_lisaRasterParentEdge.u1 = x;
        g_lisaRasterParentEdge.v1 = y;
        if (clipped) {
            Lisa_BuildClippedRasterPackets(&g_lisaRasterParentEdge, packet_workspace);
        } else {
            Lisa_BuildRasterPackets(&g_lisaRasterParentEdge, packet_workspace);
        }
        left_workspace = (uint32_t *)g_lisaRasterizerWorkspaceB;
        packet_workspace = (uint32_t *)g_lisaRasterizerWorkspaceA;
        frame_address = (uint32_t)(uintptr_t)g_lisaRasterCommandFrame;
        pitch = (uint32_t)g_lisaRasterizerWidth;
        start_row = *(const volatile uint32_t *)left_workspace;
        cursor.row_counter = *(const volatile uint32_t *)(left_workspace + 1);
        cursor.frame_row = (uint8_t *)(uintptr_t)(frame_address + start_row * pitch);
        cursor.left_edges = (const int32_t *)(left_workspace + 2);
        cursor.packets = (const LisaOpaqueSpanPacket *)(packet_workspace + 2);
        cursor.texture_cursor = (uint8_t *)left_workspace;
        cursor.fraction = pitch;
        LISA_DRAW_SPAN_CURSOR(cursor, Lisa_DrawOpaqueSpanRows);
        if (!clipped) g_lisaRasterParentFrameRow = cursor.frame_row;
        left_workspace = (uint32_t *)g_lisaRasterizerWorkspaceB;
        x = g_lisaRasterTriangle.x1;
        y = g_lisaRasterTriangle.y1;
        g_lisaRasterParentEdge.x0 = x;
        g_lisaRasterParentEdge.y0 = y;
        if (clipped) {
            x = g_lisaRasterTriangle.x2;
            y = g_lisaRasterTriangle.y2;
            g_lisaRasterParentEdge.x1 = x;
            g_lisaRasterParentEdge.y1 = y;
        }
        if (clipped) {
            Lisa_BuildClippedRasterLeftEdges(&g_lisaRasterParentEdge, left_workspace);
        } else {
            Lisa_BuildRasterLeftEdges(&g_lisaRasterParentEdge, left_workspace);
        }
        left_workspace = (uint32_t *)g_lisaRasterizerWorkspaceB;
        if (!clipped) cursor.frame_row = g_lisaRasterParentFrameRow;
        cursor.row_counter = *(const volatile uint32_t *)(left_workspace + 1);
        cursor.left_edges = (const int32_t *)(left_workspace + 2);
        cursor.texture_cursor = (uint8_t *)left_workspace;
        LISA_DRAW_SPAN_CURSOR(cursor, Lisa_DrawOpaqueSpanRows);
    } else {
        x = g_lisaRasterTriangle.x0;
        y = g_lisaRasterTriangle.y0;
        g_lisaRasterParentEdge.x0 = x;
        g_lisaRasterParentEdge.y0 = y;
        x = g_lisaRasterTriangle.x1;
        y = g_lisaRasterTriangle.y1;
        g_lisaRasterParentEdge.x1 = x;
        g_lisaRasterParentEdge.y1 = y;
        x = g_lisaRasterTriangle.u0;
        y = g_lisaRasterTriangle.v0;
        g_lisaRasterParentEdge.u0 = x;
        g_lisaRasterParentEdge.v0 = y;
        x = g_lisaRasterTriangle.u1;
        y = g_lisaRasterTriangle.v1;
        g_lisaRasterParentEdge.u1 = x;
        g_lisaRasterParentEdge.v1 = y;
        packet_workspace = (uint32_t *)g_lisaRasterizerWorkspaceA;
        if (clipped) {
            Lisa_BuildClippedRasterPackets(&g_lisaRasterParentEdge, packet_workspace);
        } else {
            Lisa_BuildRasterPackets(&g_lisaRasterParentEdge, packet_workspace);
        }
        left_workspace = (uint32_t *)g_lisaRasterizerWorkspaceB;
        if (clipped) {
            x = g_lisaRasterTriangle.x0;
            y = g_lisaRasterTriangle.y0;
            g_lisaRasterParentEdge.x0 = x;
            g_lisaRasterParentEdge.y0 = y;
        }
        x = g_lisaRasterTriangle.x2;
        y = g_lisaRasterTriangle.y2;
        g_lisaRasterParentEdge.x1 = x;
        g_lisaRasterParentEdge.y1 = y;
        if (clipped) {
            Lisa_BuildClippedRasterLeftEdges(&g_lisaRasterParentEdge, left_workspace);
        } else {
            Lisa_BuildRasterLeftEdges(&g_lisaRasterParentEdge, left_workspace);
        }
        left_workspace = (uint32_t *)g_lisaRasterizerWorkspaceB;
        packet_workspace = (uint32_t *)g_lisaRasterizerWorkspaceA;
        frame_address = (uint32_t)(uintptr_t)g_lisaRasterCommandFrame;
        pitch = (uint32_t)g_lisaRasterizerWidth;
        start_row = *(const volatile uint32_t *)left_workspace;
        cursor.row_counter = *(const volatile uint32_t *)(packet_workspace + 1);
        cursor.frame_row = (uint8_t *)(uintptr_t)(frame_address + start_row * pitch);
        cursor.left_edges = (const int32_t *)(left_workspace + 2);
        cursor.packets = (const LisaOpaqueSpanPacket *)(packet_workspace + 2);
        cursor.texture_cursor = (uint8_t *)left_workspace;
        cursor.fraction = pitch;
        LISA_DRAW_SPAN_CURSOR(cursor, Lisa_DrawOpaqueSpanRows);
        packet_workspace = (uint32_t *)g_lisaRasterizerWorkspaceA;
        x = g_lisaRasterTriangle.x1;
        y = g_lisaRasterTriangle.y1;
        g_lisaRasterParentEdge.x0 = x;
        g_lisaRasterParentEdge.y0 = y;
        if (clipped) {
            x = g_lisaRasterTriangle.x2;
            y = g_lisaRasterTriangle.y2;
            g_lisaRasterParentEdge.x1 = x;
            g_lisaRasterParentEdge.y1 = y;
        }
        x = g_lisaRasterTriangle.u1;
        y = g_lisaRasterTriangle.v1;
        g_lisaRasterParentEdge.u0 = x;
        g_lisaRasterParentEdge.v0 = y;
        x = g_lisaRasterTriangle.u2;
        y = g_lisaRasterTriangle.v2;
        g_lisaRasterParentEdge.u1 = x;
        g_lisaRasterParentEdge.v1 = y;
        if (clipped) {
            Lisa_BuildClippedRasterPackets(&g_lisaRasterParentEdge, packet_workspace);
        } else {
            Lisa_BuildRasterPackets(&g_lisaRasterParentEdge, packet_workspace);
        }
        packet_workspace = (uint32_t *)g_lisaRasterizerWorkspaceA;
        cursor.row_counter = *(const volatile uint32_t *)(packet_workspace + 1);
        cursor.packets = (const LisaOpaqueSpanPacket *)(packet_workspace + 2);
        cursor.texture_cursor = (uint8_t *)packet_workspace;
        LISA_DRAW_SPAN_CURSOR(cursor, Lisa_DrawOpaqueSpanRows);
    }
}

/* @original Lisa_DrawRasterTexturedTriangle (IGN_WIN.EXE @ 0x00452800, original source unknown)
 * @fidelity ADAPTED
 * @deviation DEV-007
 */
void Lisa_DrawRasterTexturedTriangle(const LisaRasterTexturedCommand *command)
{
    const volatile LisaRasterTexturedCommand *packet = command;
    const volatile LisaRasterTexCoord *uv;
    uint32_t first = 1u;
    uint32_t middle = 3u;
    uint32_t last = 5u;
    uint32_t x = packet->vertices[0].x8_8;
    uint32_t y = packet->vertices[1].x8_8;
    uint32_t value;
    uint32_t other;
    uint32_t first_y;
    uint32_t last_y;
    uint32_t clip_signs;
    uint32_t clipped;
    uint32_t denominator;
    uint32_t *left_workspace;
    uint32_t *packet_workspace;
    uint32_t frame_address;
    uint32_t pitch;
    uint32_t start_row;
    uint8_t * volatile texture;
    volatile LisaOpaqueSpanCursor cursor;

    if (LISA_SIGNED_WORD_GREATER(x, y)) {
        g_lisaRasterParentMaximumX = x;
        g_lisaRasterParentMinimumX = y;
    } else {
        g_lisaRasterParentMaximumX = y;
        g_lisaRasterParentMinimumX = x;
    }
    value = packet->vertices[2].x8_8;
    other = g_lisaRasterParentMaximumX;
    if (LISA_SIGNED_WORD_GREATER(value, other)) {
        g_lisaRasterParentMaximumX = value;
    } else {
        other = g_lisaRasterParentMinimumX;
        if (LISA_SIGNED_WORD_GREATER(other, value)) g_lisaRasterParentMinimumX = value;
    }
    x = packet->vertices[0].y8_8;
    y = packet->vertices[2].y8_8;
    g_lisaRasterParentFirstIndex = first;
    g_lisaRasterParentLastIndex = last;
    if (LISA_SIGNED_WORD_LESS(y, x)) { first = last; last = 1u; }
    y = packet->vertices[1].y8_8;
    x = packet->vertices[(first - 1u) >> 1].y8_8;
    g_lisaRasterParentMiddleIndex = middle;
    if (LISA_SIGNED_WORD_GREATER(x, y)) {
        middle = first; first = 3u;
    } else {
        x = packet->vertices[(last - 1u) >> 1].y8_8;
        g_lisaRasterParentMiddleIndex = middle;
        if (LISA_SIGNED_WORD_LESS(x, y)) { middle = last; last = 3u; }
    }
    last_y = packet->vertices[(last - 1u) >> 1].y8_8;
    first_y = packet->vertices[(first - 1u) >> 1].y8_8;
    g_lisaRasterParentFirstIndex = first;
    g_lisaRasterParentLastIndex = last;
    clip_signs = (uint32_t)g_lisaRasterClipBottomBound - last_y;
    value = (uint32_t)g_lisaRasterClipRightBound;
    value -= g_lisaRasterParentMaximumX;
    clip_signs |= value;
    value = first_y - (uint32_t)g_lisaRasterClipTopBound;
    clip_signs |= value;
    value = g_lisaRasterParentMinimumX;
    g_lisaRasterParentMiddleIndex = middle;
    value -= (uint32_t)g_lisaRasterClipLeftFixed;
    clip_signs |= value;
    clipped = clip_signs >> 31;
    if (clipped) {
        clip_signs = (uint32_t)g_lisaRasterClipRightBound;
        clip_signs -= g_lisaRasterParentMinimumX;
        value = (uint32_t)g_lisaRasterClipBottomBound - first_y;
        clip_signs |= value;
        value = last_y - (uint32_t)g_lisaRasterClipTopBound;
        clip_signs |= value;
        value = g_lisaRasterParentMaximumX;
        value -= (uint32_t)g_lisaRasterClipLeftFixed;
        clip_signs |= value;
        if (clip_signs & 0x80000000u) return;
    }
    texture = packet->texture_page;
    value = packet->vertices[(first - 1u) >> 1].x8_8;
    g_lisaOpaqueTexturePage = texture;

    g_lisaRasterTriangle.x0 = value;
    value = packet->vertices[(first - 1u) >> 1].y8_8;
    g_lisaRasterTriangle.y0 = value;
    value = packet->vertices[(middle - 1u) >> 1].x8_8;
    g_lisaRasterTriangle.x1 = value;
    value = packet->vertices[(middle - 1u) >> 1].y8_8;
    g_lisaRasterTriangle.y1 = value;
    value = packet->vertices[(last - 1u) >> 1].x8_8;
    g_lisaRasterTriangle.x2 = value;
    value = packet->vertices[(last - 1u) >> 1].y8_8;
    g_lisaRasterTriangle.y2 = value;
    uv = packet->uv;
    value = uv[(first - 1u) >> 1].u;
    g_lisaRasterTriangle.u0 = value;
    value = uv[(first - 1u) >> 1].v;
    g_lisaRasterTriangle.v0 = value;
    value = uv[(middle - 1u) >> 1].u;
    g_lisaRasterTriangle.u1 = value;
    value = uv[(middle - 1u) >> 1].v;
    g_lisaRasterTriangle.v1 = value;
    value = uv[(last - 1u) >> 1].u;
    g_lisaRasterTriangle.u2 = value;
    value = uv[(last - 1u) >> 1].v;
    g_lisaRasterTriangle.v2 = value;
    Lisa_InitRasterGradients();
    denominator = g_lisaRasterGradientState.horizontal_denominator;
    if (LISA_SIGNED_WORD_GREATER(denominator, 0u)) {
        x = g_lisaRasterTriangle.x0;
        y = g_lisaRasterTriangle.y0;
        g_lisaRasterParentEdge.x0 = x;
        g_lisaRasterParentEdge.y0 = y;
        x = g_lisaRasterTriangle.x1;
        y = g_lisaRasterTriangle.y1;
        g_lisaRasterParentEdge.x1 = x;
        g_lisaRasterParentEdge.y1 = y;
        left_workspace = (uint32_t *)g_lisaRasterizerWorkspaceB;
        if (clipped) {
            Lisa_BuildClippedRasterLeftEdges(&g_lisaRasterParentEdge, left_workspace);
        } else {
            Lisa_BuildRasterLeftEdges(&g_lisaRasterParentEdge, left_workspace);
        }
        packet_workspace = (uint32_t *)g_lisaRasterizerWorkspaceA;
        /* Clipping changed the input; the raw path retains its first endpoint. */
        if (clipped) {
            x = g_lisaRasterTriangle.x0;
            y = g_lisaRasterTriangle.y0;
            g_lisaRasterParentEdge.x0 = x;
            g_lisaRasterParentEdge.y0 = y;
        }
        x = g_lisaRasterTriangle.x2;
        y = g_lisaRasterTriangle.y2;
        g_lisaRasterParentEdge.x1 = x;
        g_lisaRasterParentEdge.y1 = y;
        x = g_lisaRasterTriangle.u0;
        y = g_lisaRasterTriangle.v0;
        g_lisaRasterParentEdge.u0 = x;
        g_lisaRasterParentEdge.v0 = y;
        x = g_lisaRasterTriangle.u2;
        y = g_lisaRasterTriangle.v2;
        g_lisaRasterParentEdge.u1 = x;
        g_lisaRasterParentEdge.v1 = y;
        if (clipped) {
            Lisa_BuildClippedRasterPackets(&g_lisaRasterParentEdge, packet_workspace);
        } else {
            Lisa_BuildRasterPackets(&g_lisaRasterParentEdge, packet_workspace);
        }
        left_workspace = (uint32_t *)g_lisaRasterizerWorkspaceB;
        packet_workspace = (uint32_t *)g_lisaRasterizerWorkspaceA;
        frame_address = (uint32_t)(uintptr_t)g_lisaRasterCommandFrame;
        pitch = (uint32_t)g_lisaRasterizerWidth;
        start_row = *(const volatile uint32_t *)left_workspace;
        cursor.row_counter = *(const volatile uint32_t *)(left_workspace + 1);
        cursor.frame_row = (uint8_t *)(uintptr_t)(frame_address + start_row * pitch);
        cursor.left_edges = (const int32_t *)(left_workspace + 2);
        cursor.packets = (const LisaOpaqueSpanPacket *)(packet_workspace + 2);
        cursor.texture_cursor = (uint8_t *)left_workspace;
        cursor.fraction = pitch;
        LISA_DRAW_SPAN_CURSOR(cursor, Lisa_DrawOpaqueSpanRows);
        if (!clipped) g_lisaRasterParentFrameRow = cursor.frame_row;
        left_workspace = (uint32_t *)g_lisaRasterizerWorkspaceB;
        x = g_lisaRasterTriangle.x1;
        y = g_lisaRasterTriangle.y1;
        g_lisaRasterParentEdge.x0 = x;
        g_lisaRasterParentEdge.y0 = y;
        if (clipped) {
            x = g_lisaRasterTriangle.x2;
            y = g_lisaRasterTriangle.y2;
            g_lisaRasterParentEdge.x1 = x;
            g_lisaRasterParentEdge.y1 = y;
        }
        if (clipped) {
            Lisa_BuildClippedRasterLeftEdges(&g_lisaRasterParentEdge, left_workspace);
        } else {
            Lisa_BuildRasterLeftEdges(&g_lisaRasterParentEdge, left_workspace);
        }
        left_workspace = (uint32_t *)g_lisaRasterizerWorkspaceB;
        if (!clipped) cursor.frame_row = g_lisaRasterParentFrameRow;
        cursor.row_counter = *(const volatile uint32_t *)(left_workspace + 1);
        cursor.left_edges = (const int32_t *)(left_workspace + 2);
        cursor.texture_cursor = (uint8_t *)left_workspace;
        LISA_DRAW_SPAN_CURSOR(cursor, Lisa_DrawOpaqueSpanRows);
    } else {
        x = g_lisaRasterTriangle.x0;
        y = g_lisaRasterTriangle.y0;
        g_lisaRasterParentEdge.x0 = x;
        g_lisaRasterParentEdge.y0 = y;
        x = g_lisaRasterTriangle.x1;
        y = g_lisaRasterTriangle.y1;
        g_lisaRasterParentEdge.x1 = x;
        g_lisaRasterParentEdge.y1 = y;
        x = g_lisaRasterTriangle.u0;
        y = g_lisaRasterTriangle.v0;
        g_lisaRasterParentEdge.u0 = x;
        g_lisaRasterParentEdge.v0 = y;
        x = g_lisaRasterTriangle.u1;
        y = g_lisaRasterTriangle.v1;
        g_lisaRasterParentEdge.u1 = x;
        g_lisaRasterParentEdge.v1 = y;
        packet_workspace = (uint32_t *)g_lisaRasterizerWorkspaceA;
        if (clipped) {
            Lisa_BuildClippedRasterPackets(&g_lisaRasterParentEdge, packet_workspace);
        } else {
            Lisa_BuildRasterPackets(&g_lisaRasterParentEdge, packet_workspace);
        }
        left_workspace = (uint32_t *)g_lisaRasterizerWorkspaceB;
        if (clipped) {
            x = g_lisaRasterTriangle.x0;
            y = g_lisaRasterTriangle.y0;
            g_lisaRasterParentEdge.x0 = x;
            g_lisaRasterParentEdge.y0 = y;
        }
        x = g_lisaRasterTriangle.x2;
        y = g_lisaRasterTriangle.y2;
        g_lisaRasterParentEdge.x1 = x;
        g_lisaRasterParentEdge.y1 = y;
        if (clipped) {
            Lisa_BuildClippedRasterLeftEdges(&g_lisaRasterParentEdge, left_workspace);
        } else {
            Lisa_BuildRasterLeftEdges(&g_lisaRasterParentEdge, left_workspace);
        }
        left_workspace = (uint32_t *)g_lisaRasterizerWorkspaceB;
        packet_workspace = (uint32_t *)g_lisaRasterizerWorkspaceA;
        frame_address = (uint32_t)(uintptr_t)g_lisaRasterCommandFrame;
        pitch = (uint32_t)g_lisaRasterizerWidth;
        start_row = *(const volatile uint32_t *)left_workspace;
        cursor.row_counter = *(const volatile uint32_t *)(packet_workspace + 1);
        cursor.frame_row = (uint8_t *)(uintptr_t)(frame_address + start_row * pitch);
        cursor.left_edges = (const int32_t *)(left_workspace + 2);
        cursor.packets = (const LisaOpaqueSpanPacket *)(packet_workspace + 2);
        cursor.texture_cursor = (uint8_t *)left_workspace;
        cursor.fraction = pitch;
        LISA_DRAW_SPAN_CURSOR(cursor, Lisa_DrawOpaqueSpanRows);
        packet_workspace = (uint32_t *)g_lisaRasterizerWorkspaceA;
        x = g_lisaRasterTriangle.x1;
        y = g_lisaRasterTriangle.y1;
        g_lisaRasterParentEdge.x0 = x;
        g_lisaRasterParentEdge.y0 = y;
        if (clipped) {
            x = g_lisaRasterTriangle.x2;
            y = g_lisaRasterTriangle.y2;
            g_lisaRasterParentEdge.x1 = x;
            g_lisaRasterParentEdge.y1 = y;
        }
        x = g_lisaRasterTriangle.u1;
        y = g_lisaRasterTriangle.v1;
        g_lisaRasterParentEdge.u0 = x;
        g_lisaRasterParentEdge.v0 = y;
        x = g_lisaRasterTriangle.u2;
        y = g_lisaRasterTriangle.v2;
        g_lisaRasterParentEdge.u1 = x;
        g_lisaRasterParentEdge.v1 = y;
        if (clipped) {
            Lisa_BuildClippedRasterPackets(&g_lisaRasterParentEdge, packet_workspace);
        } else {
            Lisa_BuildRasterPackets(&g_lisaRasterParentEdge, packet_workspace);
        }
        packet_workspace = (uint32_t *)g_lisaRasterizerWorkspaceA;
        cursor.row_counter = *(const volatile uint32_t *)(packet_workspace + 1);
        cursor.packets = (const LisaOpaqueSpanPacket *)(packet_workspace + 2);
        cursor.texture_cursor = (uint8_t *)packet_workspace;
        LISA_DRAW_SPAN_CURSOR(cursor, Lisa_DrawOpaqueSpanRows);
    }
}

/* Explicit arithmetic shifts retain the original fixed-point word bits. */
#define LISA_LOOKUP_SAR8(value) (((value) >> 8) | (((value) & 0x80000000u) ? 0xff000000u : 0u))
#define LISA_LOOKUP_SAR16(value) (((value) >> 16) | (((value) & 0x80000000u) ? 0xffff0000u : 0u))

/* Both entries take vertices in ESI and EDI. The small-height case uses
 * the flags from SUB to choose the magnitude, then rereads both X values. */
#define LISA_LOOKUP_EDGE_DELTA() \
    __asm mov ecx, [edi + LOOKUP_VERTEX_Y] \
    __asm sub ecx, [esi + LOOKUP_VERTEX_Y] \
    __asm cmp ecx, 40h \
    __asm ja slope \
    __asm mov eax, [edi + LOOKUP_VERTEX_X] \
    __asm sub eax, [esi + LOOKUP_VERTEX_X] \
    __asm jg magnitude \
    __asm neg eax \
    __asm magnitude: \
    __asm cmp eax, 10000h \
    __asm ja steep \
    __asm mov ecx, 41h \
    __asm jmp slope \
    __asm steep: \
    __asm cmp ecx, 3 \
    __asm ja slope \
    __asm mov ecx, 3 \
    __asm slope: \
    __asm mov eax, [edi + LOOKUP_VERTEX_X] \
    __asm sub eax, [esi + LOOKUP_VERTEX_X] \
    __asm mov edx, eax

#define LISA_STORE_LOOKUP_EDGE(step_field, x_field) \
    __asm idiv ecx \
    __asm mov g_lisaRasterLookupTriangleWork.step_field, eax \
    __asm mov eax, [esi + LOOKUP_VERTEX_Y] \
    __asm and eax, 0ffh \
    __asm mov edx, 100h \
    __asm sub edx, eax \
    __asm mov ecx, [esi + LOOKUP_VERTEX_X] \
    __asm shl ecx, 8 \
    __asm mov eax, g_lisaRasterLookupTriangleWork.step_field \
    __asm sar eax, 8 \
    __asm imul edx, eax \
    __asm add edx, ecx \
    __asm mov g_lisaRasterLookupTriangleWork.x_field, edx \
    __asm ret

enum {
    LOOKUP_VERTEX_X = offsetof(LisaRasterVertex8, x8_8),
    LOOKUP_VERTEX_Y = offsetof(LisaRasterVertex8, y8_8)
};

/* @original Lisa_InitLookupTriangleLeftEdge (IGN_WIN.EXE @ 0x004548C0, original source unknown)
 * @fidelity EXACT
 */
__declspec(naked)
void Lisa_InitLookupTriangleLeftEdge(const volatile LisaRasterVertex8 *first,
    const volatile LisaRasterVertex8 *last)
{
    LISA_LOOKUP_EDGE_DELTA()
    __asm sar edx, 16
    __asm shl eax, 16
    LISA_STORE_LOOKUP_EDGE(left_step16_16, left_x16_16)
}

/* @original Lisa_InitLookupTriangleRightEdge (IGN_WIN.EXE @ 0x00454926, original source unknown)
 * @fidelity EXACT
 */
__declspec(naked)
void Lisa_InitLookupTriangleRightEdge(const volatile LisaRasterVertex8 *first,
    const volatile LisaRasterVertex8 *last)
{
    LISA_LOOKUP_EDGE_DELTA()
    __asm shl eax, 16
    __asm sar edx, 16
    LISA_STORE_LOOKUP_EDGE(right_step16_16, right_x16_16)
}

#undef LISA_LOOKUP_EDGE_DELTA
#undef LISA_STORE_LOOKUP_EDGE

/* @original Lisa_DrawLookupTriangleRows (IGN_WIN.EXE @ 0x004547C8, original source unknown)
 * @fidelity EXACT
 * Private scanline entry. DL selects the destination byte and EBP tracks the
 * row base minus one. Read the next pixel before storing the previous one.
 */
__declspec(naked)
void Lisa_DrawLookupTriangleRows(void)
{
    __asm {
        mov eax, g_lisaRasterLookupTriangleWork.left_x16_16
        mov ebx, g_lisaRasterLookupTriangleWork.right_x16_16
        mov edx, g_lisaRasterLookupTriangleWork.row_start
        cmp edx, g_lisaRasterCommandClip.top
        jge clip_bottom
        mov ecx, g_lisaRasterCommandClip.top
        sub ecx, edx
        sub g_lisaRasterLookupTriangleWork.row_count, ecx
        jle finished
        mov edx, ecx
        imul ecx, g_lisaRasterLookupTriangleWork.left_step16_16
        add eax, ecx
        imul edx, g_lisaRasterLookupTriangleWork.right_step16_16
        add ebx, edx
        mov edx, g_lisaRasterCommandClip.top
    clip_bottom:
        mov ecx, g_lisaRasterClipBottomRow
        sub ecx, edx
        cmp ecx, g_lisaRasterLookupTriangleWork.row_count
        jge first_row
        cmp edx, g_lisaRasterClipBottomRow
        jg finished
        cmp ecx, 0
        je finished
        mov g_lisaRasterLookupTriangleWork.row_count, ecx
    first_row:
        mov ebp, g_lisaRowOffsets[edx*4]
        add ebp, g_lisaRasterCommandFrame
        dec ebp
        mov edx, g_lisaRasterLookupTriangleWork.lookup_word
        mov edi, eax
    scan_row:
        mov ecx, ebx
        mov esi, edi
        sar ecx, 16
        sar esi, 16
        cmp esi, g_lisaRasterCommandClip.left
        jge clip_right
        cmp ecx, g_lisaRasterCommandClip.left
        jl next_row
        mov esi, g_lisaRasterCommandClip.left
    clip_right:
        cmp ecx, g_lisaRasterClipRightEnd
        jle clipped
        cmp esi, g_lisaRasterClipRightEnd
        jg next_row
        mov ecx, g_lisaRasterClipRightEnd
    clipped:
        sub ecx, esi
        jle next_row
        add esi, ebp
        mov dl, [esi + ecx]
        dec ecx
        je last_pixel
    previous_pixel:
        mov al, [edx]
        mov dl, [esi + ecx]
        mov [esi + ecx + 1], al
        dec ecx
        jne previous_pixel
    last_pixel:
        mov al, [edx]
        mov [esi + 1], al
    next_row:
        add edi, g_lisaRasterLookupTriangleWork.left_step16_16
        add ebx, g_lisaRasterLookupTriangleWork.right_step16_16
        add ebp, g_lisaRasterizerWidth
        dec g_lisaRasterLookupTriangleWork.row_count
        jne scan_row
        mov eax, edi
    finished:
        ret
    }
}

/* @original Lisa_DrawRasterLookupTriangle (IGN_WIN.EXE @ 0x00454604, original source unknown)
 * @fidelity EXACT
 * Opcode 19 takes its packet in ESI and saves the dispatcher's EDI cursor.
 * Keep the original tie ordering and the repeated lower bound test on X.
 */
__declspec(naked)
void Lisa_DrawRasterLookupTriangle(const LisaRasterLookupTriangleCommand *command)
{
    enum {
        PACKET_COLOR = offsetof(LisaRasterLookupTriangleCommand, color_index_word),
        PACKET_LOOKUP = offsetof(LisaRasterLookupTriangleCommand, lookup_word),
        PACKET_VERTEX0 = offsetof(LisaRasterLookupTriangleCommand, vertices),
        PACKET_VERTEX1 = PACKET_VERTEX0 + sizeof(LisaRasterVertex8),
        PACKET_VERTEX2 = PACKET_VERTEX1 + sizeof(LisaRasterVertex8),
        WORK_VERTEX0 = offsetof(LisaRasterLookupTriangleWork, vertices),
        WORK_VERTEX1 = WORK_VERTEX0 + sizeof(LisaRasterVertex8),
        WORK_VERTEX2 = WORK_VERTEX1 + sizeof(LisaRasterVertex8),
        VERTEX0_X = 0 * sizeof(LisaRasterVertex8) + LOOKUP_VERTEX_X,
        VERTEX0_Y = 0 * sizeof(LisaRasterVertex8) + LOOKUP_VERTEX_Y,
        VERTEX1_X = 1 * sizeof(LisaRasterVertex8) + LOOKUP_VERTEX_X,
        VERTEX1_Y = 1 * sizeof(LisaRasterVertex8) + LOOKUP_VERTEX_Y,
        VERTEX2_X = 2 * sizeof(LisaRasterVertex8) + LOOKUP_VERTEX_X,
        VERTEX2_Y = 2 * sizeof(LisaRasterVertex8) + LOOKUP_VERTEX_Y
    };
    __asm {
        push edi
        mov edx, [esi + PACKET_LOOKUP]
        mov dh, [esi + PACKET_COLOR]
        mov g_lisaRasterLookupTriangleWork.lookup_word, edx
        lea ecx, [esi + PACKET_VERTEX1]
        lea ebx, [esi + PACKET_VERTEX0]
        mov eax, [ecx + LOOKUP_VERTEX_Y]
        lea edx, [esi + PACKET_VERTEX2]
        cmp eax, [ebx + LOOKUP_VERTEX_Y]
        jl middle_before_first
        cmp eax, [edx + LOOKUP_VERTEX_Y]
        jl sorted
        mov eax, [ebx + LOOKUP_VERTEX_Y]
        xchg ecx, edx
        cmp eax, [ecx + LOOKUP_VERTEX_Y]
        jl sorted
        xchg ebx, ecx
        jmp sorted
    middle_before_first:
        mov eax, [edx + LOOKUP_VERTEX_Y]
        xchg ebx, ecx
        cmp eax, [ecx + LOOKUP_VERTEX_Y]
        jg sorted
        xchg ecx, edx
        cmp eax, [ebx + LOOKUP_VERTEX_Y]
        jg sorted
        xchg ebx, ecx
    sorted:
        mov esi, offset g_lisaRasterLookupTriangleWork + WORK_VERTEX0
        mov eax, [ebx + LOOKUP_VERTEX_X]
        cmp eax, -8192000
        jl finished
        cmp eax, 8192000
        jg finished
        mov [esi + VERTEX0_X], eax
        cmp eax, -8192000
        jl finished
        mov eax, [ebx + LOOKUP_VERTEX_Y]
        mov [esi + VERTEX0_Y], eax
        mov eax, [ecx + LOOKUP_VERTEX_X]
        cmp eax, -8192000
        jl finished
        cmp eax, 8192000
        jg finished
        mov [esi + VERTEX1_X], eax
        mov eax, [ecx + LOOKUP_VERTEX_Y]
        mov [esi + VERTEX1_Y], eax
        mov eax, [edx + LOOKUP_VERTEX_X]
        cmp eax, -8192000
        jl finished
        cmp eax, 8192000
        jg finished
        mov [esi + VERTEX2_X], eax
        mov eax, [edx + LOOKUP_VERTEX_Y]
        cmp eax, 8192000
        jg finished
        mov [esi + VERTEX2_Y], eax
        mov ebx, [esi + VERTEX0_Y]
        mov eax, [esi + VERTEX1_Y]
        sar ebx, 8
        sar eax, 8
        mov g_lisaRasterLookupTriangleWork.row_start, ebx
        sub eax, ebx
        je bottom_half
        mov g_lisaRasterLookupTriangleWork.row_count, eax
        mov esi, offset g_lisaRasterLookupTriangleWork + WORK_VERTEX0
        mov edi, offset g_lisaRasterLookupTriangleWork + WORK_VERTEX1
        call Lisa_InitLookupTriangleLeftEdge
        mov esi, offset g_lisaRasterLookupTriangleWork + WORK_VERTEX0
        mov edi, offset g_lisaRasterLookupTriangleWork + WORK_VERTEX2
        call Lisa_InitLookupTriangleRightEdge
        mov eax, g_lisaRasterLookupTriangleWork.left_step16_16
        mov ebx, g_lisaRasterLookupTriangleWork.right_step16_16
        cmp eax, ebx
        jle draw_top
        mov g_lisaRasterLookupTriangleWork.left_step16_16, ebx
        mov g_lisaRasterLookupTriangleWork.right_step16_16, eax
        mov eax, g_lisaRasterLookupTriangleWork.left_x16_16
        mov ebx, g_lisaRasterLookupTriangleWork.right_x16_16
        mov g_lisaRasterLookupTriangleWork.left_x16_16, ebx
        mov g_lisaRasterLookupTriangleWork.right_x16_16, eax
    draw_top:
        call Lisa_DrawLookupTriangleRows
    bottom_half:
        mov esi, offset g_lisaRasterLookupTriangleWork + WORK_VERTEX0
        mov ebx, [esi + VERTEX1_Y]
        mov eax, [esi + VERTEX2_Y]
        sar ebx, 8
        sar eax, 8
        mov g_lisaRasterLookupTriangleWork.row_start, ebx
        sub eax, ebx
        je finished
        mov g_lisaRasterLookupTriangleWork.row_count, eax
        mov esi, offset g_lisaRasterLookupTriangleWork + WORK_VERTEX0
        mov edi, offset g_lisaRasterLookupTriangleWork + WORK_VERTEX2
        call Lisa_InitLookupTriangleLeftEdge
        mov esi, offset g_lisaRasterLookupTriangleWork + WORK_VERTEX1
        mov edi, offset g_lisaRasterLookupTriangleWork + WORK_VERTEX2
        call Lisa_InitLookupTriangleRightEdge
        mov esi, offset g_lisaRasterLookupTriangleWork + WORK_VERTEX0
        mov eax, [esi + VERTEX1_Y]
        mov ebx, [esi + VERTEX0_Y]
        sar eax, 8
        sar ebx, 8
        sub eax, ebx
        imul eax, g_lisaRasterLookupTriangleWork.left_step16_16
        add g_lisaRasterLookupTriangleWork.left_x16_16, eax
        mov eax, g_lisaRasterLookupTriangleWork.left_step16_16
        mov ebx, g_lisaRasterLookupTriangleWork.right_step16_16
        cmp eax, ebx
        jge draw_bottom
        mov g_lisaRasterLookupTriangleWork.left_step16_16, ebx
        mov g_lisaRasterLookupTriangleWork.right_step16_16, eax
        mov eax, g_lisaRasterLookupTriangleWork.left_x16_16
        mov ebx, g_lisaRasterLookupTriangleWork.right_x16_16
        mov g_lisaRasterLookupTriangleWork.left_x16_16, ebx
        mov g_lisaRasterLookupTriangleWork.right_x16_16, eax
    draw_bottom:
        call Lisa_DrawLookupTriangleRows
    finished:
        pop edi
        ret
    }
}

/* The dispatcher verifies its packet loop at this offset from its entry. */
#define LISA_PACKET_LOOP_OFFSET 0x94

/* @original Lisa_DrawRasterPoint (IGN_WIN.EXE @ 0x00450630, original source unknown)
 * Private threaded command. ESI is the packet and EDI is the advanced list.
 */
__declspec(naked)
void Lisa_DrawRasterPoint(const LisaRasterPointCommand *command)
{
    enum { COLOR_INDEX = offsetof(LisaRasterPointCommand, color_index_word), SHADE_BYTE = offsetof(LisaRasterPointCommand, shading_word) + 1 };
    __asm {
        mov eax, [esi]LisaRasterPointCommand.x8_8
        mov ebx, [esi]LisaRasterPointCommand.y8_8
        cmp eax, g_lisaRasterPointClip.left8_8
        jl short resume_list
        cmp eax, g_lisaRasterPointClip.right8_8
        jg short resume_list
        cmp ebx, g_lisaRasterPointClip.top8_8
        jl short resume_list
        cmp ebx, g_lisaRasterPointClip.bottom8_8
        jg short resume_list
        sar ebx, 8
        sar eax, 8
        mov ebx, g_lisaRowOffsets[ebx*4]
        add eax, ebx
        add eax, g_lisaRasterCommandFrame
        xor ebx, ebx
        mov bh, byte ptr [esi + COLOR_INDEX]
        mov bl, byte ptr [esi + SHADE_BYTE]
        add ebx, g_lisaRasterCommandLookup
        mov bl, [ebx]
        mov [eax], bl
    resume_list:
        jmp Lisa_ExecuteRasterCommands + LISA_PACKET_LOOP_OFFSET
    }
}

/* @original Lisa_DrawRasterLookupPoint (IGN_WIN.EXE @ 0x00453790, original source unknown)
 * Private threaded command. ESI is the packet and EDI is the advanced list.
 */
__declspec(naked)
void Lisa_DrawRasterLookupPoint(const LisaRasterLookupPointCommand *command)
{
    enum { COLOR_INDEX = offsetof(LisaRasterLookupPointCommand, color_index_word), LOOKUP = offsetof(LisaRasterLookupPointCommand, lookup_word) };
    __asm {
        mov eax, [esi]LisaRasterLookupPointCommand.x8_8
        mov ebx, [esi]LisaRasterLookupPointCommand.y8_8
        cmp eax, g_lisaRasterPointClip.left8_8
        jl short resume_list
        cmp eax, g_lisaRasterPointClip.right8_8
        jg short resume_list
        cmp ebx, g_lisaRasterPointClip.top8_8
        jl short resume_list
        cmp ebx, g_lisaRasterPointClip.bottom8_8
        jg short resume_list
        sar ebx, 8
        sar eax, 8
        mov ebx, g_lisaRowOffsets[ebx*4]
        add eax, ebx
        add eax, g_lisaRasterCommandFrame
        mov ebx, [esi + LOOKUP]
        mov bh, byte ptr [esi + COLOR_INDEX]
        mov bl, [eax]
        mov bl, [ebx]
        mov [eax], bl
    resume_list:
        jmp Lisa_ExecuteRasterCommands + LISA_PACKET_LOOP_OFFSET
    }
}


/* @original Lisa_DrawRasterTransformedQuad (IGN_WIN.EXE @ 0x00455648, original source unknown) */
__declspec(naked)
void Lisa_DrawRasterTransformedQuad(const LisaRasterQuadCommand *command)
{
    enum {
        QUAD_VERTEX_SIZE = sizeof(LisaRasterVertex8),
        X_POS = offsetof(LisaRasterVertex8, x8_8),
        Y_POS = offsetof(LisaRasterVertex8, y8_8),
        TRI_VERTICES = offsetof(LisaRasterTexturedCommand, vertices),
        UV_POINTER = offsetof(LisaRasterTexturedCommand, uv),
        TEXTURE_PAGE = offsetof(LisaRasterTexturedCommand, texture_page),
        LOOKUP_PAGE = offsetof(LisaRasterCompositedCommand, lookup_page),
        UV = offsetof(LisaRasterQuadTemporary, uv),
        UV_SIZE = sizeof(LisaRasterTexCoord),
        U = offsetof(LisaRasterTexCoord, u),
        V = offsetof(LisaRasterTexCoord, v)
    };
/* The private packet entry preserves EDI and passes the two constructed
 * packets to the ordinary composited-triangle callee on the stack. */
#define QUAD_VERTEX(index, axis) g_lisaRasterQuadWork[index * QUAD_VERTEX_SIZE + axis]
#define QUAD_PRODUCT() \
    __asm imul ebx \
    __asm mov ax, dx \
    __asm rol eax, 16
#define QUAD_TRANSLATE(index, axis, translation) \
    __asm mov eax, QUAD_VERTEX(index, axis) \
    __asm add eax, [esi]LisaRasterQuadCommand.translation \
    __asm mov QUAD_VERTEX(index, axis), eax
#define QUAD_COPY_VERTEX(from, to) \
    __asm mov eax, QUAD_VERTEX(from, X_POS) \
    __asm mov [esi + TRI_VERTICES + to * QUAD_VERTEX_SIZE + X_POS], eax \
    __asm mov eax, QUAD_VERTEX(from, Y_POS) \
    __asm mov [esi + TRI_VERTICES + to * QUAD_VERTEX_SIZE + Y_POS], eax
#define QUAD_SUBMIT() \
    __asm mov eax, g_lisaRasterQuadWork.texture_page \
    __asm mov [esi + TEXTURE_PAGE], eax \
    __asm mov eax, g_lisaRasterQuadWork.lookup_page \
    __asm mov [esi + LOOKUP_PAGE], eax \
    __asm mov eax, esi \
    __asm push eax \
    __asm call Lisa_DrawRasterCompositedTriangle \
    __asm pop eax

    __asm {
        push edi
        mov ebp, [esi]LisaRasterQuadCommand.source
        mov eax, [ebp]LisaRasterQuadSource.v_top
        mov g_lisaRasterQuadWork.v_top, eax
        mov eax, [ebp]LisaRasterQuadSource.v_bottom
        mov g_lisaRasterQuadWork.v_bottom, eax
        mov eax, [ebp]LisaRasterQuadSource.u_left
        mov g_lisaRasterQuadWork.u_left, eax
        mov eax, [ebp]LisaRasterQuadSource.u_right
        mov g_lisaRasterQuadWork.u_right, eax
        mov eax, [ebp]LisaRasterQuadSource.lookup_page
        mov g_lisaRasterQuadWork.lookup_page, eax
        mov eax, [ebp]LisaRasterQuadSource.texture_page
        mov g_lisaRasterQuadWork.texture_page, eax
        mov ecx, [esi]LisaRasterQuadCommand.matrix
        mov eax, [ebp]LisaRasterQuadSource.origin_x
        neg eax
        mov ebx, [ecx]LisaRasterQuadMatrix.u_axis_x16_16
    }
    QUAD_PRODUCT()
    __asm {
        mov QUAD_VERTEX(0, X_POS), eax
        mov eax, [ebp]LisaRasterQuadSource.origin_y
        neg eax
        mov ebx, [ecx]LisaRasterQuadMatrix.v_axis_x16_16
    }
    QUAD_PRODUCT()
    __asm {
        add QUAD_VERTEX(0, X_POS), eax
        mov eax, [ebp]LisaRasterQuadSource.origin_x
        neg eax
        mov ebx, [ecx]LisaRasterQuadMatrix.u_axis_y16_16
    }
    QUAD_PRODUCT()
    __asm {
        mov QUAD_VERTEX(0, Y_POS), eax
        mov eax, [ebp]LisaRasterQuadSource.origin_y
        neg eax
        mov ebx, [ecx]LisaRasterQuadMatrix.v_axis_y16_16
    }
    QUAD_PRODUCT()
    __asm {
        add QUAD_VERTEX(0, Y_POS), eax
        mov ebx, [ebp]LisaRasterQuadSource.u_right
        sub ebx, [ebp]LisaRasterQuadSource.u_left
        mov eax, [ecx]LisaRasterQuadMatrix.u_axis_y16_16
    }
    QUAD_PRODUCT()
    __asm {
        mov QUAD_VERTEX(1, Y_POS), eax
        mov eax, [ecx]LisaRasterQuadMatrix.u_axis_x16_16
    }
    QUAD_PRODUCT()
    __asm {
        mov QUAD_VERTEX(1, X_POS), eax
        mov ebx, [ebp]LisaRasterQuadSource.v_bottom
        sub ebx, [ebp]LisaRasterQuadSource.v_top
        mov eax, [ecx]LisaRasterQuadMatrix.v_axis_y16_16
    }
    QUAD_PRODUCT()
    __asm {
        add eax, QUAD_VERTEX(0, Y_POS)
        mov QUAD_VERTEX(2, Y_POS), eax
        add eax, QUAD_VERTEX(1, Y_POS)
        mov QUAD_VERTEX(3, Y_POS), eax
        mov eax, QUAD_VERTEX(1, Y_POS)
        add eax, QUAD_VERTEX(0, Y_POS)
        mov QUAD_VERTEX(1, Y_POS), eax
        mov eax, [ecx]LisaRasterQuadMatrix.v_axis_x16_16
    }
    QUAD_PRODUCT()
    __asm {
        add eax, QUAD_VERTEX(0, X_POS)
        mov QUAD_VERTEX(2, X_POS), eax
        add eax, QUAD_VERTEX(1, X_POS)
        mov QUAD_VERTEX(3, X_POS), eax
        mov eax, QUAD_VERTEX(1, X_POS)
        add eax, QUAD_VERTEX(0, X_POS)
        mov QUAD_VERTEX(1, X_POS), eax
    }
    QUAD_TRANSLATE(0, X_POS, translate_x8_8)
    QUAD_TRANSLATE(0, Y_POS, translate_y8_8)
    QUAD_TRANSLATE(1, X_POS, translate_x8_8)
    QUAD_TRANSLATE(1, Y_POS, translate_y8_8)
    QUAD_TRANSLATE(2, X_POS, translate_x8_8)
    QUAD_TRANSLATE(2, Y_POS, translate_y8_8)
    QUAD_TRANSLATE(3, X_POS, translate_x8_8)
    QUAD_TRANSLATE(3, Y_POS, translate_y8_8)

    __asm mov esi, offset g_lisaRasterQuadTemporary
    QUAD_COPY_VERTEX(0, 0)
    QUAD_COPY_VERTEX(1, 1)
    QUAD_COPY_VERTEX(2, 2)
    __asm {
        lea eax, [esi + UV]
        mov [esi + UV_POINTER], eax
        mov eax, g_lisaRasterQuadWork.v_top
        mov [esi + UV + V], eax
        mov [esi + UV + UV_SIZE + V], eax
        mov eax, g_lisaRasterQuadWork.v_bottom
        mov [esi + UV + 2 * UV_SIZE + V], eax
        mov eax, g_lisaRasterQuadWork.u_left
        mov [esi + UV + U], eax
        mov [esi + UV + 2 * UV_SIZE + U], eax
        mov eax, g_lisaRasterQuadWork.u_right
        mov [esi + UV + UV_SIZE + U], eax
    }
    QUAD_SUBMIT()
    __asm mov esi, offset g_lisaRasterQuadTemporary
    QUAD_COPY_VERTEX(1, 0)
    QUAD_COPY_VERTEX(2, 1)
    QUAD_COPY_VERTEX(3, 2)
    __asm {
        lea eax, [esi + UV]
        mov [esi + UV_POINTER], eax
        mov eax, g_lisaRasterQuadWork.v_top
        mov [esi + UV + V], eax
        mov eax, g_lisaRasterQuadWork.v_bottom
        mov [esi + UV + UV_SIZE + V], eax
        mov [esi + UV + 2 * UV_SIZE + V], eax
        mov eax, g_lisaRasterQuadWork.u_right
        mov [esi + UV + U], eax
        mov [esi + UV + 2 * UV_SIZE + U], eax
        mov eax, g_lisaRasterQuadWork.u_left
        mov [esi + UV + UV_SIZE + U], eax
    }
    QUAD_SUBMIT()
    __asm pop edi
    __asm ret
}

#undef QUAD_SUBMIT
#undef QUAD_COPY_VERTEX
#undef QUAD_TRANSLATE
#undef QUAD_PRODUCT
#undef QUAD_VERTEX

#define FLAT_SAVE_ENDPOINTS() \
    __asm mov dword ptr g_lisaFlatLineClipWork.first_x, eax \
    __asm mov dword ptr g_lisaFlatLineClipWork.first_y, ebx \
    __asm mov dword ptr g_lisaFlatLineClipWork.last_x, ecx \
    __asm mov dword ptr g_lisaFlatLineClipWork.last_y, edx
#define FLAT_RELOAD_ENDPOINTS() \
    __asm mov eax, dword ptr g_lisaFlatLineClipWork.first_x \
    __asm mov ebx, dword ptr g_lisaFlatLineClipWork.first_y \
    __asm mov ecx, dword ptr g_lisaFlatLineClipWork.last_x \
    __asm mov edx, dword ptr g_lisaFlatLineClipWork.last_y

#pragma optimize("s", on)
extern void Lisa_RasterPacketLoop(void);
extern unsigned long g_lisaFlatLineTables[];
enum {
    FLAT_SHADE_BYTE = offsetof(LisaRasterFlatLineCommand, shading_word) + 1,
    FLAT_COLOR_BYTE = offsetof(LisaRasterFlatLineCommand, color_index_word),
    LINE_BANK_DOWN_STEEP = 0,
    LINE_BANK_DOWN_SHALLOW = 605 * 4,
    LINE_BANK_UP_STEEP = (605 + 1405) * 4,
    LINE_BANK_UP_SHALLOW = (605 + 1405 + 605) * 4
};
/* @original Lisa_DrawRasterFlatLine (IGN_WIN.EXE @ 0x00451747, threaded ESI entry)
 * Writable quotient dispatch and cross-handler exits require the private register ABI.
 * See windows_lisa_attribute_lines.md. */
__declspec(naked)
void Lisa_DrawRasterFlatLine(void)
{
    __asm {
        /* ESI supplies the packet. EDI remains the live list cursor. */
        xor ebx, ebx
        mov bl, byte ptr [esi + FLAT_SHADE_BYTE]
        mov bh, byte ptr [esi + FLAT_COLOR_BYTE]
        add ebx, dword ptr g_lisaRasterCommandLookup
        mov bl, byte ptr [ebx]
        mov byte ptr g_lisaFlatLineColor, bl
        mov eax, dword ptr [esi + 4]
        mov ebx, dword ptr [esi + 8]
        sar eax, 8
        sar ebx, 8
        mov ecx, dword ptr [esi + 0x10]
        mov edx, dword ptr [esi + 0x14]
        sar ecx, 8
        sar edx, 8
        cmp eax, ecx
        jle check_left
        xchg ecx, eax
        xchg ebx, edx
check_left:
        cmp eax, dword ptr g_lisaRasterCommandClip.left
        jl clip_left
check_right:
        cmp ecx, dword ptr g_lisaRasterCommandClip.right
        jg clip_right
sort_y:
        cmp ebx, edx
        jg up_check_bottom
        cmp edx, dword ptr g_lisaRasterCommandClip.bottom
        jg clip_down_bottom
down_check_top:
        cmp ebx, dword ptr g_lisaRasterCommandClip.top
        jge draw
        jmp clip_down_top
up_check_bottom:
        cmp ebx, dword ptr g_lisaRasterCommandClip.bottom
        jg clip_up_bottom
    }
up_check_top:
    __asm {
        cmp edx, dword ptr g_lisaRasterCommandClip.top
        jl clip_up_top
    }
draw:
    __asm {
        mov esi, dword ptr g_lisaRowOffsets[ebx*4]
        add esi, eax
        add esi, dword ptr g_lisaRasterCommandFrame
        sub ecx, eax
        sub edx, ebx
        inc ecx
        cmp edx, 0
        jl up_line
        inc edx
        cmp ecx, edx
        jg down_shallow
        mov eax, edx
        xor edx, edx
        div cx
        mov word ptr g_lisaFlatLineSteps.major_per_minor, ax
        xor ax, ax
        div cx
        mov word ptr g_lisaFlatLineSteps.minor_remaining, cx
        mov word ptr g_lisaFlatLineSteps.fraction, ax
        mov dh, byte ptr g_lisaFlatLineColor
        mov bx, word ptr g_lisaFlatLineSteps.major_per_minor
        mov ecx, 0x7fff
        jmp dword ptr g_lisaFlatLineTables[ebx*4 + LINE_BANK_DOWN_STEEP]
down_shallow:
        mov eax, ecx
        mov word ptr g_lisaFlatLineSteps.minor_remaining, dx
        mov bx, dx
        xor edx, edx
        div bx
        mov word ptr g_lisaFlatLineSteps.major_per_minor, ax
        xor ax, ax
        div bx
        mov word ptr g_lisaFlatLineSteps.fraction, ax
        mov dh, byte ptr g_lisaFlatLineColor
        mov bx, word ptr g_lisaFlatLineSteps.major_per_minor
        mov ecx, 0x7fff
        jmp dword ptr g_lisaFlatLineTables[ebx*4 + LINE_BANK_DOWN_SHALLOW]
up_line:
        neg edx
        inc edx
        cmp ecx, edx
        jg up_shallow
        mov eax, edx
        xor edx, edx
        div cx
        mov word ptr g_lisaFlatLineSteps.major_per_minor, ax
        mov word ptr g_lisaFlatLineSteps.minor_remaining, cx
        xor ax, ax
        div cx
        mov word ptr g_lisaFlatLineSteps.fraction, ax
        mov dh, byte ptr g_lisaFlatLineColor
        mov bx, word ptr g_lisaFlatLineSteps.major_per_minor
        mov ecx, 0x7fff
        jmp dword ptr g_lisaFlatLineTables[ebx*4 + LINE_BANK_UP_STEEP]
up_shallow:
        mov eax, ecx
        mov word ptr g_lisaFlatLineSteps.minor_remaining, dx
        mov bx, dx
        xor edx, edx
        div bx
        mov word ptr g_lisaFlatLineSteps.major_per_minor, ax
        xor ax, ax
        div bx
        mov word ptr g_lisaFlatLineSteps.fraction, ax
        mov dh, byte ptr g_lisaFlatLineColor
        mov bx, word ptr g_lisaFlatLineSteps.major_per_minor
        mov ecx, 0x7fff
        jmp dword ptr g_lisaFlatLineTables[ebx*4 + LINE_BANK_UP_SHALLOW]
clip_right:
        cmp eax, dword ptr g_lisaRasterCommandClip.right
        jg Lisa_RasterPacketLoop
    }
    FLAT_SAVE_ENDPOINTS()
    __asm {
        mov edx, dword ptr g_lisaRasterCommandClip.right
        sub edx, dword ptr g_lisaFlatLineClipWork.first_x
        inc edx
        mov ebx, dword ptr g_lisaFlatLineClipWork.last_x
        sub ebx, dword ptr g_lisaFlatLineClipWork.first_x
        inc ebx
        xor eax, eax
        div ebx
        shr eax, 1
        mov dword ptr g_lisaFlatLineClipWork.ratio31, eax
        mov eax, dword ptr g_lisaFlatLineClipWork.last_y
        sub eax, dword ptr g_lisaFlatLineClipWork.first_y
        add eax, eax
        imul dword ptr g_lisaFlatLineClipWork.ratio31
        add edx, dword ptr g_lisaFlatLineClipWork.first_y
        mov dword ptr g_lisaFlatLineClipWork.last_y, edx
        mov eax, dword ptr g_lisaRasterCommandClip.right
        mov dword ptr g_lisaFlatLineClipWork.last_x, eax
    }
    FLAT_RELOAD_ENDPOINTS()
    __asm {
        jmp sort_y
clip_left:
        cmp ecx, dword ptr g_lisaRasterCommandClip.left
        jl Lisa_RasterPacketLoop
    }
    FLAT_SAVE_ENDPOINTS()
    __asm {
        mov edx, dword ptr g_lisaFlatLineClipWork.last_x
        sub edx, dword ptr g_lisaRasterCommandClip.left
        inc edx
        mov ebx, dword ptr g_lisaFlatLineClipWork.last_x
        sub ebx, dword ptr g_lisaFlatLineClipWork.first_x
        inc ebx
        xor eax, eax
        div ebx
        shr eax, 1
        mov dword ptr g_lisaFlatLineClipWork.ratio31, eax
        mov eax, dword ptr g_lisaFlatLineClipWork.last_y
        sub eax, dword ptr g_lisaFlatLineClipWork.first_y
        mov ebx, eax
        add eax, eax
        imul dword ptr g_lisaFlatLineClipWork.ratio31
        sub ebx, edx
        add dword ptr g_lisaFlatLineClipWork.first_y, ebx
        mov eax, dword ptr g_lisaRasterCommandClip.left
        mov dword ptr g_lisaFlatLineClipWork.first_x, eax
    }
    FLAT_RELOAD_ENDPOINTS()
    __asm {
        jmp check_right
clip_up_top:
        cmp ebx, dword ptr g_lisaRasterCommandClip.top
        jl Lisa_RasterPacketLoop
    }
    FLAT_SAVE_ENDPOINTS()
    __asm {
        mov edx, dword ptr g_lisaFlatLineClipWork.first_y
        sub edx, dword ptr g_lisaRasterCommandClip.top
        inc edx
        mov ebx, dword ptr g_lisaFlatLineClipWork.first_y
        sub ebx, dword ptr g_lisaFlatLineClipWork.last_y
        inc ebx
        xor eax, eax
        div ebx
        shr eax, 1
        mov dword ptr g_lisaFlatLineClipWork.ratio31, eax
        mov eax, dword ptr g_lisaFlatLineClipWork.last_x
        sub eax, dword ptr g_lisaFlatLineClipWork.first_x
        add eax, eax
        imul dword ptr g_lisaFlatLineClipWork.ratio31
        add edx, dword ptr g_lisaFlatLineClipWork.first_x
        mov dword ptr g_lisaFlatLineClipWork.last_x, edx
        mov eax, dword ptr g_lisaRasterCommandClip.top
        mov dword ptr g_lisaFlatLineClipWork.last_y, eax
    }
    FLAT_RELOAD_ENDPOINTS()
    __asm {
        jmp draw
clip_up_bottom:
        cmp edx, dword ptr g_lisaRasterCommandClip.bottom
        jg Lisa_RasterPacketLoop
    }
    FLAT_SAVE_ENDPOINTS()
    __asm {
        mov edx, dword ptr g_lisaRasterCommandClip.bottom
        sub edx, dword ptr g_lisaFlatLineClipWork.last_y
        inc edx
        mov ebx, dword ptr g_lisaFlatLineClipWork.first_y
        sub ebx, dword ptr g_lisaFlatLineClipWork.last_y
        inc ebx
        xor eax, eax
        div ebx
        shr eax, 1
        mov dword ptr g_lisaFlatLineClipWork.ratio31, eax
        mov eax, dword ptr g_lisaFlatLineClipWork.last_x
        sub eax, dword ptr g_lisaFlatLineClipWork.first_x
        add eax, eax
        imul dword ptr g_lisaFlatLineClipWork.ratio31
        neg edx
        add edx, dword ptr g_lisaFlatLineClipWork.last_x
        mov dword ptr g_lisaFlatLineClipWork.first_x, edx
        mov eax, dword ptr g_lisaRasterCommandClip.bottom
        mov dword ptr g_lisaFlatLineClipWork.first_y, eax
    }
    FLAT_RELOAD_ENDPOINTS()
    __asm {
        jmp up_check_top
clip_down_bottom:
        cmp ebx, dword ptr g_lisaRasterCommandClip.bottom
        jg Lisa_RasterPacketLoop
    }
    FLAT_SAVE_ENDPOINTS()
    __asm {
        mov edx, dword ptr g_lisaRasterCommandClip.bottom
        sub edx, dword ptr g_lisaFlatLineClipWork.first_y
        inc edx
        mov ebx, dword ptr g_lisaFlatLineClipWork.last_y
        sub ebx, dword ptr g_lisaFlatLineClipWork.first_y
        inc ebx
        xor eax, eax
        div ebx
        shr eax, 1
        mov dword ptr g_lisaFlatLineClipWork.ratio31, eax
        mov eax, dword ptr g_lisaFlatLineClipWork.last_x
        sub eax, dword ptr g_lisaFlatLineClipWork.first_x
        add eax, eax
        imul dword ptr g_lisaFlatLineClipWork.ratio31
        add edx, dword ptr g_lisaFlatLineClipWork.first_x
        mov dword ptr g_lisaFlatLineClipWork.last_x, edx
        mov eax, dword ptr g_lisaRasterCommandClip.bottom
        mov dword ptr g_lisaFlatLineClipWork.last_y, eax
    }
    FLAT_RELOAD_ENDPOINTS()
    __asm {
        jmp down_check_top
clip_down_top:
        cmp edx, dword ptr g_lisaRasterCommandClip.top
        jl Lisa_RasterPacketLoop
    }
    FLAT_SAVE_ENDPOINTS()
    __asm {
        mov edx, dword ptr g_lisaFlatLineClipWork.last_y
        sub edx, dword ptr g_lisaRasterCommandClip.top
        inc edx
        mov ebx, dword ptr g_lisaFlatLineClipWork.last_y
        sub ebx, dword ptr g_lisaFlatLineClipWork.first_y
        inc ebx
        xor eax, eax
        div ebx
        shr eax, 1
        mov dword ptr g_lisaFlatLineClipWork.ratio31, eax
        mov eax, dword ptr g_lisaFlatLineClipWork.last_x
        sub eax, dword ptr g_lisaFlatLineClipWork.first_x
        add eax, eax
        imul dword ptr g_lisaFlatLineClipWork.ratio31
        neg edx
        add edx, dword ptr g_lisaFlatLineClipWork.last_x
        mov dword ptr g_lisaFlatLineClipWork.first_x, edx
        mov eax, dword ptr g_lisaRasterCommandClip.top
        mov dword ptr g_lisaFlatLineClipWork.first_y, eax
    }
    FLAT_RELOAD_ENDPOINTS()
    __asm {
        jmp draw
        /* The four writable tables enter these pixel loops directly. */
down_steep_general_run:
        add cx, word ptr g_lisaFlatLineSteps.fraction
        jae down_steep_general_no_carry
        mov byte ptr [esi], dh
        add esi, dword ptr g_lisaRasterizerWidth
down_steep_general_no_carry:
        mov bx, word ptr g_lisaFlatLineSteps.major_per_minor
down_steep_general_repeat:
        mov byte ptr [esi], dh
        add esi, dword ptr g_lisaRasterizerWidth
        dec bx
        jne down_steep_general_repeat
        inc esi
        dec word ptr g_lisaFlatLineSteps.minor_remaining
        jne down_steep_general_run
        jmp Lisa_ExecuteRasterCommands + LISA_PACKET_LOOP_OFFSET
down_steep1_run:
        add cx, word ptr g_lisaFlatLineSteps.fraction
        jae down_steep1_no_carry
        mov byte ptr [esi], dh
        add esi, dword ptr g_lisaRasterizerWidth
down_steep1_no_carry:
        mov byte ptr [esi], dh
        add esi, dword ptr g_lisaWidthStepsA.step_forward
        dec word ptr g_lisaFlatLineSteps.minor_remaining
        jne down_steep1_run
        jmp Lisa_ExecuteRasterCommands + LISA_PACKET_LOOP_OFFSET
        mov eax, dword ptr g_lisaRasterizerWidth
down_steep2_run:
        add cx, word ptr g_lisaFlatLineSteps.fraction
        jae down_steep2_no_carry
        mov byte ptr [esi], dh
        add esi, eax
down_steep2_no_carry:
        mov byte ptr [esi], dh
        add esi, eax
        mov byte ptr [esi], dh
        add esi, dword ptr g_lisaWidthStepsA.step_forward
        dec word ptr g_lisaFlatLineSteps.minor_remaining
        jne down_steep2_run
        jmp Lisa_ExecuteRasterCommands + LISA_PACKET_LOOP_OFFSET
        mov eax, dword ptr g_lisaRasterizerWidth
down_steep3_run:
        add cx, word ptr g_lisaFlatLineSteps.fraction
        jae down_steep3_no_carry
        mov byte ptr [esi], dh
        add esi, eax
down_steep3_no_carry:
        mov byte ptr [esi], dh
        add esi, eax
        mov byte ptr [esi], dh
        add esi, eax
        mov byte ptr [esi], dh
        add esi, dword ptr g_lisaWidthStepsA.step_forward
        dec word ptr g_lisaFlatLineSteps.minor_remaining
        jne down_steep3_run
        jmp Lisa_ExecuteRasterCommands + LISA_PACKET_LOOP_OFFSET
        mov eax, dword ptr g_lisaRasterizerWidth
down_steep4_run:
        add cx, word ptr g_lisaFlatLineSteps.fraction
        jae down_steep4_no_carry
        mov byte ptr [esi], dh
        add esi, eax
down_steep4_no_carry:
        mov byte ptr [esi], dh
        add esi, eax
        mov byte ptr [esi], dh
        add esi, eax
        mov byte ptr [esi], dh
        add esi, eax
        mov byte ptr [esi], dh
        add esi, dword ptr g_lisaWidthStepsA.step_forward
        dec word ptr g_lisaFlatLineSteps.minor_remaining
        jne down_steep4_run
        jmp Lisa_ExecuteRasterCommands + LISA_PACKET_LOOP_OFFSET
down_shallow_general_run:
        add cx, word ptr g_lisaFlatLineSteps.fraction
        jae down_shallow_general_no_carry
        mov byte ptr [esi], dh
        inc esi
down_shallow_general_no_carry:
        mov bx, word ptr g_lisaFlatLineSteps.major_per_minor
down_shallow_general_repeat:
        mov byte ptr [esi], dh
        inc esi
        dec bx
        jne down_shallow_general_repeat
        add esi, dword ptr g_lisaRasterizerWidth
        dec word ptr g_lisaFlatLineSteps.minor_remaining
        jne down_shallow_general_run
        jmp Lisa_ExecuteRasterCommands + LISA_PACKET_LOOP_OFFSET
        mov dl, dh
        mov eax, dword ptr g_lisaWidthStepsA.step_forward
        inc eax
down_shallow1_run:
        add cx, word ptr g_lisaFlatLineSteps.fraction
        jae down_shallow1_no_carry
        mov word ptr [esi], dx
        add esi, eax
        dec word ptr g_lisaFlatLineSteps.minor_remaining
        jne down_shallow1_run
        jmp Lisa_ExecuteRasterCommands + LISA_PACKET_LOOP_OFFSET
down_shallow1_no_carry:
        mov byte ptr [esi], dh
        add esi, dword ptr g_lisaWidthStepsA.step_forward
        dec word ptr g_lisaFlatLineSteps.minor_remaining
        jne down_shallow1_run
        jmp Lisa_ExecuteRasterCommands + LISA_PACKET_LOOP_OFFSET
        mov dl, dh
down_shallow2_run:
        add cx, word ptr g_lisaFlatLineSteps.fraction
        jae down_shallow2_no_carry
        mov byte ptr [esi], dh
        mov word ptr [esi + 1], dx
        add esi, 2
        add esi, dword ptr g_lisaWidthStepsA.step_forward
        dec word ptr g_lisaFlatLineSteps.minor_remaining
        jne down_shallow2_run
        jmp Lisa_ExecuteRasterCommands + LISA_PACKET_LOOP_OFFSET
down_shallow2_no_carry:
        mov word ptr [esi], dx
        inc esi
        add esi, dword ptr g_lisaWidthStepsA.step_forward
        dec word ptr g_lisaFlatLineSteps.minor_remaining
        jne down_shallow2_run
        jmp Lisa_ExecuteRasterCommands + LISA_PACKET_LOOP_OFFSET
        mov dl, dh
down_shallow3_run:
        add cx, word ptr g_lisaFlatLineSteps.fraction
        jae down_shallow3_no_carry
        mov byte ptr [esi], dh
        inc esi
down_shallow3_no_carry:
        mov word ptr [esi], dx
        add esi, 2
        mov byte ptr [esi], dh
        add esi, dword ptr g_lisaWidthStepsA.step_forward
        dec word ptr g_lisaFlatLineSteps.minor_remaining
        jne down_shallow3_run
        jmp Lisa_ExecuteRasterCommands + LISA_PACKET_LOOP_OFFSET
        mov dl, dh
        mov eax, dword ptr g_lisaRasterizerWidth
        add eax, 4
down_shallow4_run:
        add cx, word ptr g_lisaFlatLineSteps.fraction
        jae down_shallow4_no_carry
        mov byte ptr [esi], dh
        inc esi
down_shallow4_no_carry:
        mov word ptr [esi], dx
        mov word ptr [esi + 2], dx
        add esi, eax
        dec word ptr g_lisaFlatLineSteps.minor_remaining
        jne down_shallow4_run
        jmp Lisa_ExecuteRasterCommands + LISA_PACKET_LOOP_OFFSET
up_steep_general_run:
        add cx, word ptr g_lisaFlatLineSteps.fraction
        jae up_steep_general_no_carry
        mov byte ptr [esi], dh
        sub esi, dword ptr g_lisaRasterizerWidth
up_steep_general_no_carry:
        mov bx, word ptr g_lisaFlatLineSteps.major_per_minor
up_steep_general_repeat:
        mov byte ptr [esi], dh
        sub esi, dword ptr g_lisaRasterizerWidth
        dec bx
        jne up_steep_general_repeat
        inc esi
        dec word ptr g_lisaFlatLineSteps.minor_remaining
        jne up_steep_general_run
        jmp Lisa_ExecuteRasterCommands + LISA_PACKET_LOOP_OFFSET
up_steep1_run:
        add cx, word ptr g_lisaFlatLineSteps.fraction
        jae up_steep1_no_carry
        mov byte ptr [esi], dh
        sub esi, dword ptr g_lisaRasterizerWidth
up_steep1_no_carry:
        mov byte ptr [esi], dh
        add esi, dword ptr g_lisaWidthStepsA.step_backward
        dec word ptr g_lisaFlatLineSteps.minor_remaining
        jne up_steep1_run
        jmp Lisa_ExecuteRasterCommands + LISA_PACKET_LOOP_OFFSET
        mov eax, dword ptr g_lisaRasterizerWidth
up_steep2_run:
        add cx, word ptr g_lisaFlatLineSteps.fraction
        jae up_steep2_no_carry
        mov byte ptr [esi], dh
        sub esi, eax
up_steep2_no_carry:
        mov byte ptr [esi], dh
        sub esi, eax
        mov byte ptr [esi], dh
        add esi, dword ptr g_lisaWidthStepsA.step_backward
        dec word ptr g_lisaFlatLineSteps.minor_remaining
        jne up_steep2_run
        jmp Lisa_ExecuteRasterCommands + LISA_PACKET_LOOP_OFFSET
        mov eax, dword ptr g_lisaRasterizerWidth
up_steep3_run:
        add cx, word ptr g_lisaFlatLineSteps.fraction
        jae up_steep3_no_carry
        mov byte ptr [esi], dh
        sub esi, eax
up_steep3_no_carry:
        mov byte ptr [esi], dh
        sub esi, eax
        mov byte ptr [esi], dh
        sub esi, eax
        mov byte ptr [esi], dh
        add esi, dword ptr g_lisaWidthStepsA.step_backward
        dec word ptr g_lisaFlatLineSteps.minor_remaining
        jne up_steep3_run
        jmp Lisa_ExecuteRasterCommands + LISA_PACKET_LOOP_OFFSET
        mov eax, dword ptr g_lisaRasterizerWidth
up_steep4_run:
        add cx, word ptr g_lisaFlatLineSteps.fraction
        jae up_steep4_no_carry
        mov byte ptr [esi], dh
        sub esi, eax
up_steep4_no_carry:
        mov byte ptr [esi], dh
        sub esi, eax
        mov byte ptr [esi], dh
        sub esi, eax
        mov byte ptr [esi], dh
        sub esi, eax
        mov byte ptr [esi], dh
        add esi, dword ptr g_lisaWidthStepsA.step_backward
        dec word ptr g_lisaFlatLineSteps.minor_remaining
        jne up_steep4_run
        jmp Lisa_ExecuteRasterCommands + LISA_PACKET_LOOP_OFFSET
up_shallow_general_run:
        add cx, word ptr g_lisaFlatLineSteps.fraction
        jae up_shallow_general_no_carry
        mov byte ptr [esi], dh
        inc esi
up_shallow_general_no_carry:
        mov bx, word ptr g_lisaFlatLineSteps.major_per_minor
up_shallow_general_repeat:
        mov byte ptr [esi], dh
        inc esi
        dec bx
        jne up_shallow_general_repeat
        sub esi, dword ptr g_lisaRasterizerWidth
        dec word ptr g_lisaFlatLineSteps.minor_remaining
        jne up_shallow_general_run
        jmp Lisa_ExecuteRasterCommands + LISA_PACKET_LOOP_OFFSET
        mov dl, dh
        mov eax, 2
        sub eax, dword ptr g_lisaRasterizerWidth
up_shallow1_run:
        add cx, word ptr g_lisaFlatLineSteps.fraction
        jae up_shallow1_no_carry
        mov word ptr [esi], dx
        add esi, eax
        dec word ptr g_lisaFlatLineSteps.minor_remaining
        jne up_shallow1_run
        jmp Lisa_ExecuteRasterCommands + LISA_PACKET_LOOP_OFFSET
up_shallow1_no_carry:
        mov byte ptr [esi], dh
        add esi, dword ptr g_lisaWidthStepsA.step_backward
        dec word ptr g_lisaFlatLineSteps.minor_remaining
        jne up_shallow1_run
        jmp Lisa_ExecuteRasterCommands + LISA_PACKET_LOOP_OFFSET
        mov dl, dh
        mov eax, 2
        sub eax, dword ptr g_lisaRasterizerWidth
up_shallow2_run:
        add cx, word ptr g_lisaFlatLineSteps.fraction
        jae up_shallow2_no_carry
        mov byte ptr [esi], dh
        inc esi
up_shallow2_no_carry:
        mov word ptr [esi], dx
        add esi, eax
        dec word ptr g_lisaFlatLineSteps.minor_remaining
        jne up_shallow2_run
        jmp Lisa_ExecuteRasterCommands + LISA_PACKET_LOOP_OFFSET
        mov dl, dh
        mov eax, 4
        sub eax, dword ptr g_lisaRasterizerWidth
up_shallow3_run:
        add cx, word ptr g_lisaFlatLineSteps.fraction
        jae up_shallow3_no_carry
        mov word ptr [esi], dx
        mov word ptr [esi + 2], dx
        add esi, eax
        dec word ptr g_lisaFlatLineSteps.minor_remaining
        jne up_shallow3_run
        jmp Lisa_ExecuteRasterCommands + LISA_PACKET_LOOP_OFFSET
up_shallow3_no_carry:
        mov word ptr [esi], dx
        add esi, 2
        mov byte ptr [esi], dh
        add esi, dword ptr g_lisaWidthStepsA.step_backward
        dec word ptr g_lisaFlatLineSteps.minor_remaining
        jne up_shallow3_run
        jmp Lisa_ExecuteRasterCommands + LISA_PACKET_LOOP_OFFSET
        mov dl, dh
up_shallow4_run:
        add cx, word ptr g_lisaFlatLineSteps.fraction
        jae up_shallow4_no_carry
        mov byte ptr [esi], dh
        inc esi
up_shallow4_no_carry:
        mov word ptr [esi], dx
        mov word ptr [esi + 2], dx
        add esi, 3
        add esi, dword ptr g_lisaWidthStepsA.step_backward
        dec word ptr g_lisaFlatLineSteps.minor_remaining
        jne up_shallow4_run
        jmp Lisa_ExecuteRasterCommands + LISA_PACKET_LOOP_OFFSET
    }
}
#undef FLAT_SAVE_ENDPOINTS
#undef FLAT_RELOAD_ENDPOINTS
#pragma optimize("", on)


#define LISA_ATTR_SIGNED_DIVIDE(n, d, result) \
    do { \
        uint32_t attr_n = (n), attr_d = (d); \
        uint32_t attr_nm = (attr_n & 0x80000000u) ? 0u - attr_n : attr_n; \
        uint32_t attr_dm = (attr_d & 0x80000000u) ? 0u - attr_d : attr_d; \
        uint32_t attr_negative = (attr_n ^ attr_d) & 0x80000000u; \
        uint32_t attr_q; \
        if (attr_dm == 0) LISA_RAISE_INTEGER_DIVIDE_FAULT(); \
        attr_q = attr_nm / attr_dm; \
        if (attr_q > (attr_negative ? 0x80000000u : 0x7fffffffu)) \
            LISA_RAISE_INTEGER_DIVIDE_FAULT(); \
        (result) = attr_negative ? 0u - attr_q : attr_q; \
    } while (0)
#define LINE_WORK g_lisaShadedLineWork
#define LINE_STEPS g_lisaShadedLineSteps
#define LINE_TABLES g_lisaShadedLineTables
#define WIDTH_STEPS g_lisaWidthStepsB
#define LINE_PALETTE_BASE() \
    __asm mov bh, byte ptr [esi + 0x1c] \
    __asm add ebx, g_lisaRasterCommandLookup
#define LINE_PIXEL() \
    __asm mov dl, bh \
    __asm mov dl, [edx] \
    __asm mov [esi], dl \
    __asm add bx, LINE_STEPS.shade_step
#pragma optimize("s", on)
/* @original Lisa_DrawRasterShadedLine (IGN_WIN.EXE @ 0x004549A3, threaded ESI entry) */
__declspec(naked)
void Lisa_DrawRasterShadedLine(void)
{
#include "lisa_attribute_line_body.h"
}
#pragma optimize("", on)
#undef LINE_WORK
#undef LINE_STEPS
#undef LINE_TABLES
#undef WIDTH_STEPS
#undef LINE_PALETTE_BASE
#undef LINE_PIXEL

#define LINE_WORK g_lisaLookupLineWork
#define LINE_STEPS g_lisaLookupLineSteps
#define LINE_TABLES g_lisaLookupLineTables
#define WIDTH_STEPS g_lisaWidthStepsC
#define LINE_PALETTE_BASE() \
    __asm mov ebx, [esi + 0x1c]
#define LINE_PIXEL() \
    __asm mov dh, bh \
    __asm mov dl, [esi] \
    __asm mov dl, [edx] \
    __asm mov [esi], dl \
    __asm add bx, LINE_STEPS.shade_step
#pragma optimize("s", on)
/* @original Lisa_DrawRasterLookupLine (IGN_WIN.EXE @ 0x0044F1FB, threaded ESI entry) */
__declspec(naked)
void Lisa_DrawRasterLookupLine(void)
{
#include "lisa_attribute_line_body.h"
}
#pragma optimize("", on)
#undef LINE_WORK
#undef LINE_STEPS
#undef LINE_TABLES
#undef WIDTH_STEPS
#undef LINE_PALETTE_BASE
#undef LINE_PIXEL

#define LISA_TRI_HALF_SIGNED(v) (((v) & 0x8000u) ? ((v) & 0xffffu) | 0xffff0000u : (v) & 0xffffu)
#define LISA_TRI_RECIP(i) (*(const volatile uint32_t *)(uintptr_t)((i) << 2))
#define LISA_TRI_RECIP_PREVIOUS(i) (*(const volatile uint32_t *)(uintptr_t)(((i) << 2) - 4u))

/* Checked existing views; no new state or row allocation. */
typedef char Lisa_ShadedRowsWorkSize[(sizeof(LisaRasterShadedTriangleWork)==108) ? 1 : -1];
typedef char Lisa_ShadedRowsPacketCount[(offsetof(LisaRasterShadedTriangleWork,packet_count)==48) ? 1 : -1];
typedef char Lisa_ShadedRowsRowsRemaining[(offsetof(LisaRasterShadedTriangleWork,rows_remaining)==80) ? 1 : -1];
typedef char Lisa_ShadedRowsLeft[(offsetof(LisaRasterShadedTriangleWork,left)==84) ? 1 : -1];
typedef char Lisa_ShadedRowsRight[(offsetof(LisaRasterShadedTriangleWork,right)==90) ? 1 : -1];
typedef char Lisa_ShadedRowsTop[(offsetof(LisaRasterShadedTriangleWork,top_y)==104) ? 1 : -1];
typedef char Lisa_ShadedRowsPackedX[(sizeof(LisaRasterTriangleX)==6) ? 1 : -1];
/* VC4.2 cannot fold nested union-member offsetof. With declaration order,
 * these complete six-byte packed views and member widths prove +2 and +4. */
typedef char Lisa_ShadedRowsIntegerPart[(offsetof(LisaRasterTriangleX,parts)==0 &&
    sizeof(((LisaRasterTriangleX *)0)->parts)==6 &&
    sizeof(((LisaRasterTriangleX *)0)->parts.fraction)==2 &&
    sizeof(((LisaRasterTriangleX *)0)->parts.integer_word)==4) ? 1 : -1];
typedef char Lisa_ShadedRowsExtension[(offsetof(LisaRasterTriangleX,fixed)==0 &&
    sizeof(((LisaRasterTriangleX *)0)->fixed)==6 &&
    sizeof(((LisaRasterTriangleX *)0)->fixed.value16_16)==4 &&
    sizeof(((LisaRasterTriangleX *)0)->fixed.integer_extension)==2) ? 1 : -1];
typedef char Lisa_ShadedRowsRowSize[(sizeof(LisaRasterShadedTriangleRow)==16) ? 1 : -1];
typedef char Lisa_ShadedRowsWidth[(offsetof(LisaRasterShadedTriangleRow,width_difference)==4) ? 1 : -1];
typedef char Lisa_ShadedRowsShade[(offsetof(LisaRasterShadedTriangleRow,right_shade)==8) ? 1 : -1];
typedef char Lisa_ShadedRowsStep[(offsetof(LisaRasterShadedTriangleRow,shade_step)==12) ? 1 : -1];
typedef char Lisa_ShadedRowsColor[(offsetof(LisaRasterShadedTriangleWorkPacket,color_index_word)==52) ? 1 : -1];

/* @original Lisa_DrawShadedTriangleRows (IGN_WIN.EXE @ 0x004535AB, original source unknown)
 * Native ESI packet input, ordinary RET and volatile integer registers.
 * Retain partial/overlapping reads, true IDIV, inclusive pixels and ADC carry.
 * The adapted C parent uses the inline bridge below. See
 * docs/ghidra/windows_lisa_shaded_rows_matching.md.
 * @fidelity EXACT
 */
__declspec(naked)
void Lisa_DrawShadedTriangleRows(void)
{
    __asm {
        mov word ptr [g_lisaShadedTriangleWork.left.fixed.integer_extension], 0
        mov word ptr [g_lisaShadedTriangleWork.right.fixed.integer_extension], 0
        mov edi, g_lisaShadedTriangleWork.top_y
        cmp edi, g_lisaRasterCommandClip.top
        jge shaded_rows_bottom_clip
        sub edi, g_lisaRasterCommandClip.top
        neg edi
        sub g_lisaShadedTriangleWork.rows_remaining, edi
        js shaded_rows_return
        mov eax, g_lisaShadedTriangleWork.right_step
        imul eax, edi
        add g_lisaShadedTriangleWork.right.fixed.value16_16, eax
        mov eax, g_lisaShadedTriangleWork.left_step
        imul eax, edi
        add g_lisaShadedTriangleWork.left.fixed.value16_16, eax
        mov eax, g_lisaShadedTriangleWork.left_shade_step
        imul eax, edi
        add g_lisaShadedTriangleWork.left_shade, eax
        mov eax, g_lisaShadedTriangleWork.right_shade_step
        imul eax, edi
        add g_lisaShadedTriangleWork.right_shade, eax
        mov edi, g_lisaRasterCommandClip.top
        mov g_lisaShadedTriangleWork.top_y, edi
shaded_rows_bottom_clip:
        add edi, g_lisaShadedTriangleWork.rows_remaining
        cmp edi, g_lisaRasterCommandClip.bottom
        jle shaded_rows_begin
        sub edi, g_lisaRasterCommandClip.bottom
        sub g_lisaShadedTriangleWork.rows_remaining, edi
        js shaded_rows_return
shaded_rows_begin:
        mov g_lisaShadedTriangleWork.previous_frame_offset, 0
        mov g_lisaShadedTriangleWork.packet_count, 0
        mov eax, g_lisaShadedTriangleWork.top_y
        imul g_lisaRasterizerWidth
        mov g_lisaShadedTriangleWork.frame_row_offset, eax
        mov edi, offset g_lisaShadedTriangleRows
shaded_rows_build:
        mov eax, g_lisaShadedTriangleWork.right_shade
        mov [edi+8], eax
        mov ebx, g_lisaShadedTriangleWork.right.parts.integer_word
        sub ebx, g_lisaShadedTriangleWork.left.parts.integer_word
        jz shaded_rows_left_clip
        mov eax, g_lisaShadedTriangleWork.left_shade
        sub eax, g_lisaShadedTriangleWork.right_shade
        cdq
        idiv ebx
        mov [edi+12], eax
shaded_rows_left_clip:
        mov ebx, g_lisaShadedTriangleWork.left.parts.integer_word
        mov ecx, g_lisaShadedTriangleWork.right.parts.integer_word
        cmp bx, word ptr [g_lisaRasterCommandClip.left]
        jge shaded_rows_right_clip
        cmp cx, word ptr [g_lisaRasterCommandClip.left]
        jl shaded_rows_next
        mov ebx, g_lisaRasterCommandClip.left
shaded_rows_right_clip:
        cmp cx, word ptr [g_lisaRasterCommandClip.right]
        jle shaded_rows_publish
        cmp bx, word ptr [g_lisaRasterCommandClip.right]
        jg shaded_rows_next
        sub ecx, g_lisaRasterCommandClip.right
        imul ecx
        add [edi+8], eax
        mov ecx, g_lisaRasterCommandClip.right
shaded_rows_publish:
        mov eax, ecx
        sub eax, ebx
        mov [edi+4], eax
        mov eax, ebx
        add eax, g_lisaShadedTriangleWork.frame_row_offset
        mov ebx, eax
        sub eax, g_lisaShadedTriangleWork.previous_frame_offset
        mov g_lisaShadedTriangleWork.previous_frame_offset, ebx
        mov [edi], eax
        add edi, 16
        inc g_lisaShadedTriangleWork.packet_count
shaded_rows_next:
        mov eax, g_lisaRasterizerWidth
        add g_lisaShadedTriangleWork.frame_row_offset, eax
        mov eax, g_lisaShadedTriangleWork.left_shade_step
        add g_lisaShadedTriangleWork.left_shade, eax
        mov eax, g_lisaShadedTriangleWork.right_shade_step
        add g_lisaShadedTriangleWork.right_shade, eax
        mov eax, g_lisaShadedTriangleWork.right_step
        add g_lisaShadedTriangleWork.right.fixed.value16_16, eax
        mov eax, g_lisaShadedTriangleWork.left_step
        add g_lisaShadedTriangleWork.left.fixed.value16_16, eax
        dec g_lisaShadedTriangleWork.rows_remaining
        jns shaded_rows_build
        cmp g_lisaShadedTriangleWork.packet_count, 0
        je shaded_rows_return
        xor eax, eax
        mov ah, [esi+52]
        add eax, g_lisaRasterCommandLookup
        mov edx, offset g_lisaShadedTriangleRows
        mov edi, g_lisaRasterCommandFrame
shaded_rows_draw:
        add edi, [edx]
        mov ebx, [edx+8]
        mov esi, [edx+12]
        ror ebx, 8
        ror esi, 8
        mov ecx, [edx+4]
        add edx, 16
        mov al, bh
shaded_rows_pixel:
        mov al, [eax]
        adc ebx, esi
        mov [edi+ecx], al
        dec cx
        mov al, bh
        jns shaded_rows_pixel
        dec g_lisaShadedTriangleWork.packet_count
        jne shaded_rows_draw
shaded_rows_return:
        ret
    }
}

/* The single adapted C parent always supplies the prepared global packet.
 * PUSHAD/POPAD preserve its C register contract; the native leaf consumes ESI. */
#define LISA_DRAW_SHADED_TRIANGLE_ROWS() \
    __asm pushad \
    __asm mov esi, offset g_lisaShadedTrianglePacket \
    __asm call Lisa_DrawShadedTriangleRows \
    __asm popad



/* @original Lisa_DrawRasterShadedTriangle (IGN_WIN.EXE @ 0x00452ECB, original source unknown)
 * @fidelity ADAPTED
 * @deviation DEV-007
 */
void Lisa_DrawRasterShadedTriangle(const LisaRasterShadedTriangleCommand *command)
{
    const volatile LisaRasterShadedTriangleCommand *packet = command;
    volatile LisaRasterShadedTriangleWorkPacket *copy = &g_lisaShadedTrianglePacket;
    volatile LisaRasterShadedTriangleWork *work = &g_lisaShadedTriangleWork;
    const volatile LisaRasterShadedTriangleWorkVertex *top, *middle, *bottom, *swap;
    uint32_t value, other, index, shade;
    uint32_t i;

    for (i = 0; i < 3; ++i) {
        value = packet->vertices[i].x8_8;
        value = (uint32_t)((int32_t)value >> 8);
        if ((int32_t)value < -16000) value = 0xffffc180u;
        if ((int32_t)value > 16000) value = 16000;
        copy->vertices[i].x = value;
        value = packet->vertices[i].y8_8;
        value = (uint32_t)((int32_t)value >> 8);
        if ((int32_t)value < -16000) value = 0xffffc180u;
        if ((int32_t)value > 16000) value = 16000;
        copy->vertices[i].y = value;
        copy->vertices[i].opaque_word = packet->vertices[i].opaque_word;
        copy->vertices[i].shade8_8 = packet->vertices[i].shade8_8;
    }
    copy->color_index_word = packet->color_index_word;
    top = &copy->vertices[0]; middle = &copy->vertices[1]; bottom = &copy->vertices[2];
    value = middle->y;
    other = top->y;
    if ((int32_t)value < (int32_t)other) {
        value = bottom->y;
        swap = middle; middle = top; top = swap;
        other = middle->y;
        if ((int32_t)value > (int32_t)other) goto sorted;
        swap = bottom; bottom = middle; middle = swap;
        other = top->y;
        if ((int32_t)value > (int32_t)other) goto sorted;
        swap = middle; middle = top; top = swap;
    } else {
        other = bottom->y;
        if ((int32_t)value < (int32_t)other) goto sorted;
        value = top->y;
        swap = bottom; bottom = middle; middle = swap;
        other = middle->y;
        if ((int32_t)value < (int32_t)other) goto sorted;
        swap = middle; middle = top; top = swap;
    }
sorted:
    value = bottom->y;
    value -= top->y;
    if ((int32_t)value > 15000) return;
    value = top->y;
    other = bottom->y;
    if (value == other) goto all_flat;
    other = middle->y;
    if (value == other) goto flat_top;
    value = middle->y;
    other = bottom->y;
    if (value == other) goto flat_bottom;
    work->top_y = top->y;
    work->middle_y = middle->y;
    value = middle->y; value -= top->y;
    work->rows_remaining = value;
    value = bottom->y; value -= middle->y;
    work->lower_rows = value;
    value = top->x;
    work->left.parts.integer_word = value;
    work->right.parts.integer_word = value;
    value = top->shade8_8; value <<= 8;
    work->left_shade = value; work->right_shade = value;
    index = bottom->y; index -= top->y; index += g_lisaReciprocalTableAddressB;
    value = bottom->x; value -= top->x;
    value *= LISA_TRI_RECIP(index);
    value *= work->rows_remaining;
    value += 0x8000u; value = (uint32_t)((int32_t)value >> 16); value += top->x;
    other = middle->x;
    if ((int32_t)value >= (int32_t)other) goto long_right;
    work->next_left.parts.integer_word = value;
    value = bottom->shade8_8; value -= top->shade8_8;
    value *= LISA_TRI_RECIP_PREVIOUS(index); value *= work->rows_remaining;
    value = (uint32_t)((int32_t)value >> 8);
    shade = top->shade8_8; shade <<= 8; value += shade;
    work->next_left_shade = value;
    value = bottom->x; value -= top->x;
    if ((int32_t)value > 0) {
        value++; value *= LISA_TRI_RECIP(index);
        work->left.parts.fraction = 0; work->next_left.parts.fraction = 0;
    } else {
        value--; value *= LISA_TRI_RECIP(index);
        work->left.parts.fraction = 0xffff; work->next_left.parts.fraction = 0xffff;
        work->left.fixed.value16_16 += value; work->next_left.fixed.value16_16 += value;
    }
    work->left_step = value; work->next_left_step = value;
    value = bottom->shade8_8; value -= top->shade8_8;
    value *= LISA_TRI_RECIP_PREVIOUS(index); value = (uint32_t)((int32_t)value >> 8);
    work->left_shade_step = value; work->next_left_shade_step = value;
    index = work->rows_remaining; index += g_lisaReciprocalTableAddressB;
    value = middle->x; value -= top->x;
    if ((value & 0x80000000u)) {
        value--; value *= LISA_TRI_RECIP(index); work->right.parts.fraction = 0xffff;
    } else {
        value++; value *= LISA_TRI_RECIP(index); work->right.parts.fraction = 0;
        work->right.fixed.value16_16 += value;
    }
    work->right_step = value;
    value = middle->shade8_8; value -= top->shade8_8;
    value *= LISA_TRI_RECIP_PREVIOUS(index); value = (uint32_t)((int32_t)value >> 8);
    work->right_shade_step = value;
    value = middle->shade8_8; value <<= 8; work->next_right_shade = value;
    work->next_right.parts.integer_word = middle->x;
    index = work->lower_rows; index += g_lisaReciprocalTableAddressB;
    value = bottom->x; value -= middle->x;
    if ((int32_t)value > 0) {
        value++; work->next_right.parts.fraction = 0; value *= LISA_TRI_RECIP(index);
        work->next_right.fixed.value16_16 += value;
    } else {
        value--; value *= LISA_TRI_RECIP(index); work->next_right.parts.fraction = 0xffff;
    }
    work->next_right_step = value;
    value = bottom->shade8_8; value -= middle->shade8_8;
    value *= LISA_TRI_RECIP_PREVIOUS(index); value = (uint32_t)((int32_t)value >> 8);
    work->next_right_shade_step = value;
    goto first_half;
long_right:
    work->next_right.parts.integer_word = value;
    value = bottom->shade8_8; value -= top->shade8_8;
    value *= LISA_TRI_RECIP(index); value *= work->rows_remaining;
    value = (uint32_t)((int32_t)value >> 8);
    shade = top->shade8_8; shade <<= 8; value += shade;
    work->next_right_shade = value;
    value = bottom->x; value -= top->x;
    if ((value & 0x80000000u)) {
        value--; value *= LISA_TRI_RECIP(index);
        work->right.parts.fraction = 0xffff; work->next_right.parts.fraction = 0xffff;
    } else {
        value++; work->right.parts.fraction = 0; value *= LISA_TRI_RECIP(index);
        work->next_right.parts.fraction = 0;
        work->right.fixed.value16_16 += value; work->next_right.fixed.value16_16 += value;
    }
    work->right_step = value; work->next_right_step = value;
    value = bottom->shade8_8; value -= top->shade8_8;
    value *= LISA_TRI_RECIP_PREVIOUS(index); value = (uint32_t)((int32_t)value >> 8);
    work->right_shade_step = value; work->next_right_shade_step = value;
    index = work->rows_remaining; index += g_lisaReciprocalTableAddressB;
    value = middle->x; value -= top->x;
    if ((int32_t)value > 0) {
        value++; value *= LISA_TRI_RECIP(index); work->left.parts.fraction = 0;
    } else {
        value--; value *= LISA_TRI_RECIP(index); work->left.parts.fraction = 0xffff;
        work->left.fixed.value16_16 += value;
    }
    work->left_step = value;
    value = middle->shade8_8; value -= top->shade8_8;
    value *= LISA_TRI_RECIP_PREVIOUS(index); value = (uint32_t)((int32_t)value >> 8);
    work->left_shade_step = value;
    value = middle->shade8_8; value <<= 8; work->next_left_shade = value;
    work->next_left.parts.integer_word = middle->x;
    index = work->lower_rows; index += g_lisaReciprocalTableAddressB;
    value = bottom->x; value -= middle->x;
    if ((value & 0x80000000u)) {
        value--; value *= LISA_TRI_RECIP(index); work->next_left.parts.fraction = 0xffff;
        work->next_left.fixed.value16_16 += value;
    } else {
        value++; value *= LISA_TRI_RECIP(index); work->next_left.parts.fraction = 0;
    }
    work->next_left_step = value;
    value = bottom->shade8_8; value -= middle->shade8_8;
    value *= LISA_TRI_RECIP_PREVIOUS(index); value = (uint32_t)((int32_t)value >> 8);
    work->next_left_shade_step = value;
first_half:
    LISA_DRAW_SHADED_TRIANGLE_ROWS();
    work->top_y = work->middle_y;
    work->rows_remaining = work->lower_rows;
    work->left.parts.integer_word = work->next_left.parts.integer_word;
    work->right.parts.integer_word = work->next_right.parts.integer_word;
    work->left_step = work->next_left_step;
    work->right_step = work->next_right_step;
    work->left.parts.fraction = work->next_left.parts.fraction;
    work->right.parts.fraction = work->next_right.parts.fraction;
    work->left_shade_step = work->next_left_shade_step;
    work->right_shade_step = work->next_right_shade_step;
    work->left_shade = work->next_left_shade;
    work->right_shade = work->next_right_shade;
    LISA_DRAW_SHADED_TRIANGLE_ROWS();
    return;
all_flat:
    value = top->x; other = middle->x;
    if ((int32_t)value > (int32_t)other) { swap = middle; middle = top; top = swap; }
    value = bottom->x; shade = bottom->shade8_8;
    other = middle->x;
    if (!((int32_t)value > (int32_t)other)) {
        other = top->x;
        if (!((int32_t)value > (int32_t)other)) { swap = bottom; bottom = top; top = swap; }
        value = middle->x; shade = middle->shade8_8;
    }
    work->right.parts.integer_word = value;
    work->left.parts.integer_word = top->x;
    work->top_y = top->y;
    work->rows_remaining = 0;
    value = top->shade8_8; value <<= 8; shade <<= 8;
    work->right_shade = shade; work->left_shade = value;
    LISA_DRAW_SHADED_TRIANGLE_ROWS();
    return;
flat_top:
    value = top->x; other = middle->x;
    if ((int32_t)value > (int32_t)other) { swap = middle; middle = top; top = swap; }
    work->top_y = top->y;
    index = bottom->y; index -= top->y; work->rows_remaining = index;
    value = top->shade8_8; value <<= 8; work->left_shade = value;
    value = middle->shade8_8; value <<= 8; work->right_shade = value;
    work->left.parts.integer_word = top->x;
    value = middle->x; work->right.parts.integer_word = value;
    value -= bottom->x; value = 0u - value; index += g_lisaReciprocalTableAddressB;
    if ((int32_t)value > 0) {
        value++; work->right.parts.fraction = 0; value *= LISA_TRI_RECIP(index);
        work->right.fixed.value16_16 += value;
    } else { value--; work->right.parts.fraction = 0xffff; value *= LISA_TRI_RECIP(index); }
    work->right_step = value;
    value = bottom->x; value -= top->x;
    if ((value & 0x80000000u)) {
        value--; work->left.parts.fraction = 0xffff; value *= LISA_TRI_RECIP(index);
        work->left.fixed.value16_16 += value;
    } else { value++; work->left.parts.fraction = 0; value *= LISA_TRI_RECIP(index); }
    work->left_step = value;
    value = bottom->shade8_8; value -= top->shade8_8;
    value *= LISA_TRI_RECIP(index); value = (uint32_t)((int32_t)value >> 8); work->left_shade_step = value;
    value = bottom->shade8_8; value -= middle->shade8_8;
    value *= LISA_TRI_RECIP(index); value = (uint32_t)((int32_t)value >> 8); work->right_shade_step = value;
    LISA_DRAW_SHADED_TRIANGLE_ROWS();
    return;
flat_bottom:
    value = middle->x; other = bottom->x;
    if ((int32_t)value > (int32_t)other) { swap = bottom; bottom = middle; middle = swap; }
    value = top->shade8_8; value <<= 8; work->left_shade = value; work->right_shade = value;
    work->top_y = top->y;
    index = bottom->y; index -= top->y; work->rows_remaining = index;
    value = top->x; work->left.parts.integer_word = value; work->right.parts.integer_word = value;
    value -= bottom->x; value = 0u - value; index += g_lisaReciprocalTableAddressB;
    if ((int32_t)value > 0) {
        value++; work->right.parts.fraction = 0; value *= LISA_TRI_RECIP(index);
        work->right.fixed.value16_16 += value;
    } else { value--; work->right.parts.fraction = 0xffff; value *= LISA_TRI_RECIP(index); }
    work->right_step = value;
    value = middle->x; value -= top->x;
    if ((value & 0x80000000u)) {
        value--; work->left.parts.fraction = 0xffff; value *= LISA_TRI_RECIP(index);
        work->left.fixed.value16_16 += value;
    } else { value++; work->left.parts.fraction = 0; value *= LISA_TRI_RECIP(index); }
    work->left_step = value;
    value = middle->shade8_8; value -= top->shade8_8;
    value *= LISA_TRI_RECIP(index); value = (uint32_t)((int32_t)value >> 8); work->left_shade_step = value;
    value = bottom->shade8_8; value -= top->shade8_8;
    value *= LISA_TRI_RECIP(index); value = (uint32_t)((int32_t)value >> 8); work->right_shade_step = value;
    LISA_DRAW_SHADED_TRIANGLE_ROWS();
}


/* @original Lisa_DrawRasterFlatTriangle (IGN_WIN.EXE @ 0x00450693, original source unknown)
 * @fidelity ADAPTED
 * @deviation DEV-007
 */
void Lisa_DrawRasterFlatTriangle(const LisaRasterFlatTriangleCommand *command)
{
    const volatile LisaRasterFlatTriangleCommand *packet = command;
    const volatile LisaRasterLineEndpoint *first, *second, *third, *exchange;
    volatile LisaRasterFlatTriangleWork *work = &g_lisaFlatTriangleWork;
    volatile LisaRasterTriangleIntegerVertex *top, *middle, *bottom, *swap;
    uintptr_t clip_address = (uintptr_t)&g_lisaRasterCommandClip;
    uint32_t value, other, index, bound, y, skip, rows;
    uint32_t left, right, right_step, left_step, frame_row, pattern, destination;
    uint32_t i, phase;

    first = &packet->vertices[0]; second = &packet->vertices[1]; third = &packet->vertices[2];
    value = second->y8_8;
    other = first->y8_8;
    if ((int32_t)value < (int32_t)other) {
        value = third->y8_8;
        exchange = second; second = first; first = exchange;
        other = second->y8_8;
        if ((int32_t)value > (int32_t)other) goto sorted_input;
        exchange = third; third = second; second = exchange;
        other = first->y8_8;
        if ((int32_t)value > (int32_t)other) goto sorted_input;
        exchange = second; second = first; first = exchange;
    } else {
        other = third->y8_8;
        if ((int32_t)value < (int32_t)other) goto sorted_input;
        value = first->y8_8;
        exchange = third; third = second; second = exchange;
        other = second->y8_8;
        if ((int32_t)value < (int32_t)other) goto sorted_input;
        exchange = second; second = first; first = exchange;
    }
sorted_input:
    value = first->x8_8; work->vertices[0].x = (uint32_t)((int32_t)value >> 8);
    value = first->y8_8; work->vertices[0].y = (uint32_t)((int32_t)value >> 8);
    value = second->x8_8; work->vertices[1].x = (uint32_t)((int32_t)value >> 8);
    value = second->y8_8; work->vertices[1].y = (uint32_t)((int32_t)value >> 8);
    value = third->x8_8; work->vertices[2].x = (uint32_t)((int32_t)value >> 8);
    value = third->y8_8; work->vertices[2].y = (uint32_t)((int32_t)value >> 8);
    top = &work->vertices[0]; middle = &work->vertices[1]; bottom = &work->vertices[2];
    value = bottom->y; value -= top->y;
    if ((int32_t)value > 15000) return;
    for (i = 0; i < 3; i++) {
        value = work->vertices[i].x;
        if ((int32_t)value < -32000) work->vertices[i].x = 0xffff8300u;
        else if ((int32_t)value > 32000) work->vertices[i].x = 32000;
    }
    value = top->y; other = bottom->y;
    if (value == other) goto all_flat;
    other = middle->y;
    if (value == other) goto flat_top;
    value = middle->y; other = bottom->y;
    if (value == other) goto flat_bottom;
    work->top_y = top->y;
    work->middle_y = middle->y;
    value = middle->y; value -= top->y; work->rows_remaining = value;
    value = bottom->y; value -= middle->y; work->lower_rows = value;
    value = top->x;
    work->left.parts.integer_word = value; work->right.parts.integer_word = value;
    index = bottom->y; index -= top->y; index += g_lisaReciprocalTableAddressA;
    value = bottom->x; value -= top->x; value *= LISA_TRI_RECIP(index);
    value *= work->rows_remaining; value += 0x8000u; value = (uint32_t)((int32_t)value >> 16);
    value += top->x; other = middle->x;
    if ((int32_t)value >= (int32_t)other) goto long_right;
    work->next_left.parts.integer_word = value;
    value = bottom->x; value -= top->x;
    if ((int32_t)value > 0) {
        value++; work->left.parts.fraction = 0;
        value *= LISA_TRI_RECIP(index); work->next_left.parts.fraction = 0;
    } else {
        work->left.parts.fraction = 0xffffu; value--; work->next_left.parts.fraction = 0xffffu;
        value *= LISA_TRI_RECIP(index);
        work->left.fixed.value16_16 += value; work->next_left.fixed.value16_16 += value;
    }
    work->left_step = value; work->next_left_step = value;
    index = work->rows_remaining; index += g_lisaReciprocalTableAddressA;
    value = middle->x; value -= top->x;
    if (value & 0x80000000u) {
        value--; value *= LISA_TRI_RECIP(index); work->right.parts.fraction = 0xffffu;
    } else {
        value++; value *= LISA_TRI_RECIP(index); work->right.parts.fraction = 0;
        work->right.fixed.value16_16 += value;
    }
    work->right_step = value;
    work->next_right.parts.integer_word = middle->x;
    index = work->lower_rows; index += g_lisaReciprocalTableAddressA;
    value = bottom->x; value -= middle->x;
    if ((int32_t)value > 0) {
        value++; work->next_right.parts.fraction = 0; value *= LISA_TRI_RECIP(index);
        work->next_right.fixed.value16_16 += value;
    } else {
        value--; value *= LISA_TRI_RECIP(index); work->next_right.parts.fraction = 0xffffu;
    }
    work->next_right_step = value;
    goto general_ready;
long_right:
    work->next_right.parts.integer_word = value;
    value = bottom->x; value -= top->x;
    if (value & 0x80000000u) {
        value--; value *= LISA_TRI_RECIP(index);
        work->right.parts.fraction = 0xffffu; work->next_right.parts.fraction = 0xffffu;
    } else {
        value++; work->right.parts.fraction = 0; value *= LISA_TRI_RECIP(index);
        work->next_right.parts.fraction = 0;
        work->right.fixed.value16_16 += value; work->next_right.fixed.value16_16 += value;
    }
    work->right_step = value; work->next_right_step = value;
    index = work->rows_remaining; index += g_lisaReciprocalTableAddressA;
    value = middle->x; value -= top->x;
    if ((int32_t)value > 0) {
        value++; value *= LISA_TRI_RECIP(index); work->left.parts.fraction = 0;
    } else {
        value--; value *= LISA_TRI_RECIP(index); work->left.parts.fraction = 0xffffu;
        work->left.fixed.value16_16 += value;
    }
    work->left_step = value;
    work->next_left.parts.integer_word = middle->x;
    index = work->lower_rows; index += g_lisaReciprocalTableAddressA;
    value = bottom->x; value -= middle->x;
    if (value & 0x80000000u) {
        value--; value *= LISA_TRI_RECIP(index); work->next_left.parts.fraction = 0xffffu;
        work->next_left.fixed.value16_16 += value;
    } else {
        value++; value *= LISA_TRI_RECIP(index); work->next_left.parts.fraction = 0;
    }
    work->next_left_step = value;
general_ready:
    value = *((const volatile uint8_t *)packet + 45);
    value |= (uint32_t)*((const volatile uint8_t *)packet + 40) << 8;
    value += (uint32_t)(uintptr_t)g_lisaRasterCommandLookup;
    value = *(const volatile uint8_t *)(uintptr_t)value;
    pattern = value * 0x01010101u;
    work->color_pattern = pattern;
    phase = 0;
    goto first_half;
all_flat:
    value = top->x; other = middle->x;
    if ((int32_t)value > (int32_t)other) { swap = top; top = middle; middle = swap; }
    value = bottom->x; other = middle->x;
    if (!((int32_t)value > (int32_t)other)) {
        other = top->x;
        if (!((int32_t)value > (int32_t)other)) { swap = bottom; bottom = top; top = swap; }
        value = middle->x;
    }
    work->right.parts.integer_word = value;
    work->left.parts.integer_word = top->x;
    work->top_y = top->y;
    work->rows_remaining = 0;
    goto one_half;
flat_top:
    value = top->x; other = middle->x;
    if ((int32_t)value > (int32_t)other) { swap = top; top = middle; middle = swap; }
    work->top_y = top->y;
    index = bottom->y; index -= top->y; work->rows_remaining = index;
    work->left.parts.integer_word = top->x;
    value = middle->x; work->right.parts.integer_word = value;
    value -= bottom->x; value = 0u - value; index += g_lisaReciprocalTableAddressA;
    if ((int32_t)value > 0) {
        value++; work->right.parts.fraction = 0; value *= LISA_TRI_RECIP(index);
        work->right.fixed.value16_16 += value;
    } else {
        value--; work->right.parts.fraction = 0xffffu; value *= LISA_TRI_RECIP(index);
    }
    work->right_step = value;
    value = bottom->x; value -= top->x;
    if (value & 0x80000000u) {
        value--; work->left.parts.fraction = 0xffffu; value *= LISA_TRI_RECIP(index);
        work->left.fixed.value16_16 += value;
    } else {
        value++; work->left.parts.fraction = 0; value *= LISA_TRI_RECIP(index);
    }
    work->left_step = value;
    goto one_half;
flat_bottom:
    value = middle->x; other = bottom->x;
    if ((int32_t)value > (int32_t)other) { swap = middle; middle = bottom; bottom = swap; }
    work->top_y = top->y;
    index = bottom->y; index -= top->y; work->rows_remaining = index;
    value = top->x; work->left.parts.integer_word = value; work->right.parts.integer_word = value;
    value -= bottom->x; value = 0u - value; index += g_lisaReciprocalTableAddressA;
    if ((int32_t)value > 0) {
        value++; work->right.parts.fraction = 0; value *= LISA_TRI_RECIP(index);
        work->right.fixed.value16_16 += value;
    } else {
        value--; work->right.parts.fraction = 0xffffu; value *= LISA_TRI_RECIP(index);
    }
    work->right_step = value;
    value = middle->x; value -= top->x;
    if (value & 0x80000000u) {
        value--; work->left.parts.fraction = 0xffffu; value *= LISA_TRI_RECIP(index);
        work->left.fixed.value16_16 += value;
    } else {
        value++; work->left.parts.fraction = 0; value *= LISA_TRI_RECIP(index);
    }
    work->left_step = value;
one_half:
    phase = 2;
first_half:
    work->left.fixed.integer_extension = 0; work->right.fixed.integer_extension = 0;
    right_step = work->right_step; left_step = work->left_step;
    y = work->top_y;
    bound = (uint32_t)g_lisaRasterCommandClip.top;
    if ((int32_t)y < (int32_t)bound) {
        skip = y; skip -= (uint32_t)g_lisaRasterCommandClip.top; skip = 0u - skip;
        rows = work->rows_remaining; rows -= skip; work->rows_remaining = rows;
        if (rows & 0x80000000u) { if (phase == 0) goto second_half; return; }
        value = right_step; value *= skip; work->right.fixed.value16_16 += value;
        value = left_step; value *= skip; work->left.fixed.value16_16 += value;
        y = (uint32_t)g_lisaRasterCommandClip.top; work->top_y = y;
    }
    y += work->rows_remaining;
    bound = (uint32_t)g_lisaRasterCommandClip.bottom;
    if ((int32_t)y > (int32_t)bound) {
        y -= (uint32_t)g_lisaRasterCommandClip.bottom;
        rows = work->rows_remaining; rows -= y; work->rows_remaining = rows;
        if (rows & 0x80000000u) { if (phase == 0) goto second_half; return; }
    }
    value = work->top_y;
    frame_row = g_lisaRowOffsets[value];
    frame_row += (uint32_t)(uintptr_t)g_lisaRasterCommandFrame;
    if (phase == 0) pattern = work->color_pattern;
    else {
        value = *((const volatile uint8_t *)packet + 45);
        value |= (uint32_t)*((const volatile uint8_t *)packet + 40) << 8;
        value += (uint32_t)(uintptr_t)g_lisaRasterCommandLookup;
        value = *(const volatile uint8_t *)(uintptr_t)value;
        pattern = value * 0x01010101u;
    }
    goto draw_first;
second_half:
    work->lower_rows--; work->middle_y++;
    work->next_left.fixed.integer_extension = 0; work->next_right.fixed.integer_extension = 0;
    right_step = work->next_right_step; left_step = work->next_left_step;
    y = work->middle_y;
    bound = (uint32_t)g_lisaRasterCommandClip.top;
    if ((int32_t)y < (int32_t)bound) {
        skip = y; skip -= (uint32_t)g_lisaRasterCommandClip.top; skip = 0u - skip;
        rows = work->lower_rows; rows -= skip; work->lower_rows = rows;
        if (rows & 0x80000000u) return;
        value = right_step; value *= skip; work->next_right.fixed.value16_16 += value;
        value = left_step; value *= skip; work->next_left.fixed.value16_16 += value;
        y = (uint32_t)g_lisaRasterCommandClip.top; work->middle_y = y;
    }
    y += work->lower_rows;
    bound = (uint32_t)g_lisaRasterCommandClip.bottom;
    if ((int32_t)y > (int32_t)bound) {
        y -= (uint32_t)g_lisaRasterCommandClip.bottom;
        rows = work->lower_rows; rows -= y; work->lower_rows = rows;
        if (rows & 0x80000000u) return;
    }
    value = work->middle_y; frame_row = g_lisaRowOffsets[value];
    frame_row += (uint32_t)(uintptr_t)g_lisaRasterCommandFrame;
    pattern = work->color_pattern;
    phase = 1;
draw_second:
    work->next_right.fixed.value16_16 += right_step;
    work->next_left.fixed.value16_16 += left_step;
    left = work->next_left.parts.integer_word; right = work->next_right.parts.integer_word;
    goto clip_row;
draw_first:
    left = work->left.parts.integer_word; right = work->right.parts.integer_word;
clip_row:
    bound = *(const volatile uint16_t *)clip_address;
    value = LISA_TRI_HALF_SIGNED(left); other = LISA_TRI_HALF_SIGNED(bound);
    if ((int32_t)value < (int32_t)other) {
        bound = *(const volatile uint16_t *)clip_address;
        value = LISA_TRI_HALF_SIGNED(right); other = LISA_TRI_HALF_SIGNED(bound);
        if ((int32_t)value < (int32_t)other) goto row_done;
        left = (uint32_t)g_lisaRasterCommandClip.left;
    }
    bound = *(const volatile uint16_t *)(clip_address + 8u);
    value = LISA_TRI_HALF_SIGNED(right); other = LISA_TRI_HALF_SIGNED(bound);
    if ((int32_t)value > (int32_t)other) {
        bound = *(const volatile uint16_t *)(clip_address + 8u);
        value = LISA_TRI_HALF_SIGNED(left); other = LISA_TRI_HALF_SIGNED(bound);
        if ((int32_t)value > (int32_t)other) goto row_done;
        right = (uint32_t)g_lisaRasterCommandClip.right;
    }
    right -= left; destination = left; destination += frame_row;
    if (!(right & 0x8000u)) {
        right -= 3;
        if (!(right & 0x80000000u)) {
            do {
                *(volatile uint32_t *)(uintptr_t)(destination + right) = pattern;
                right -= 4;
            } while (!(right & 0x80000000u));
        }
        if (!((int32_t)right < -2))
            *(volatile uint16_t *)(uintptr_t)destination = (uint16_t)pattern;
        if ((int32_t)right > -4)
            *(volatile uint8_t *)(uintptr_t)(destination + right + 3u) = (uint8_t)pattern;
    }
row_done:
    if (phase != 1) {
        work->right.fixed.value16_16 += right_step;
        work->left.fixed.value16_16 += left_step;
    }
    frame_row += (uint32_t)g_lisaRasterizerWidth;
    if (phase == 1) {
        rows = work->lower_rows; rows--; work->lower_rows = rows;
        if (!(rows & 0x80000000u)) goto draw_second;
        return;
    }
    rows = work->rows_remaining; rows--; work->rows_remaining = rows;
    if (!(rows & 0x80000000u)) goto draw_first;
    if (phase == 0) goto second_half;
}

typedef struct LisaPerspectiveSorterFrame {
    uint32_t saved_ebp, saved_edi, saved_esi, saved_ebx;
    uint32_t unused_word;
    const LisaRasterPerspectivePosition *first_end;
    uint32_t return_address;
    const LisaRasterPerspectiveTriangleCommand *command;
} LisaPerspectiveSorterFrame;
typedef char LisaPerspectiveSorterFrameLayout[(sizeof(LisaPerspectiveSorterFrame) == 32 &&
    offsetof(LisaPerspectiveSorterFrame, unused_word) == 16 &&
    offsetof(LisaPerspectiveSorterFrame, first_end) == 20 &&
    offsetof(LisaPerspectiveSorterFrame, return_address) == 24 &&
    offsetof(LisaPerspectiveSorterFrame, command) == 28 &&
    sizeof(LisaRasterPerspectivePosition) == 12 && sizeof(LisaRasterPerspectiveUv) == 8 &&
    sizeof(LisaRasterPerspectiveVertexWork) == 20 && sizeof(LisaRasterPerspectiveSortWork) == 84 &&
    offsetof(LisaRasterPerspectiveTriangleCommand, vertices) == 8 &&
    offsetof(LisaRasterPerspectiveTriangleCommand, uv) == 44) ? 1 : -1];
enum { PST_WORD=sizeof(uint32_t), PST_LOCAL=2*sizeof(uint32_t),
    PST_ARG=offsetof(LisaPerspectiveSorterFrame, command),
    PST_FIRST_END=offsetof(LisaPerspectiveSorterFrame, first_end),
    PST_POS=offsetof(LisaRasterPerspectiveTriangleCommand, vertices),
    PST_VERTEX=sizeof(LisaRasterPerspectivePosition),
    PST_Y=offsetof(LisaRasterPerspectivePosition, y8_8),
    PST_UV=offsetof(LisaRasterPerspectiveTriangleCommand, uv)-PST_POS-sizeof(LisaRasterPerspectiveUv),
    PST_UV_V=PST_UV+offsetof(LisaRasterPerspectiveUv, v_word),
    PST_X0=offsetof(LisaRasterPerspectiveSortWork, vertices) + 0*sizeof(LisaRasterPerspectiveVertexWork) + offsetof(LisaRasterPerspectiveVertexWork, x8_8),
    PST_X1=offsetof(LisaRasterPerspectiveSortWork, vertices) + 1*sizeof(LisaRasterPerspectiveVertexWork) + offsetof(LisaRasterPerspectiveVertexWork, x8_8),
    PST_X2=offsetof(LisaRasterPerspectiveSortWork, vertices) + 2*sizeof(LisaRasterPerspectiveVertexWork) + offsetof(LisaRasterPerspectiveVertexWork, x8_8),
    PST_Y0=offsetof(LisaRasterPerspectiveSortWork, vertices) + 0*sizeof(LisaRasterPerspectiveVertexWork) + offsetof(LisaRasterPerspectiveVertexWork, y8_8),
    PST_Y1=offsetof(LisaRasterPerspectiveSortWork, vertices) + 1*sizeof(LisaRasterPerspectiveVertexWork) + offsetof(LisaRasterPerspectiveVertexWork, y8_8),
    PST_Y2=offsetof(LisaRasterPerspectiveSortWork, vertices) + 2*sizeof(LisaRasterPerspectiveVertexWork) + offsetof(LisaRasterPerspectiveVertexWork, y8_8),
    PST_Z0=offsetof(LisaRasterPerspectiveSortWork, vertices) + 0*sizeof(LisaRasterPerspectiveVertexWork) + offsetof(LisaRasterPerspectiveVertexWork, depth_word),
    PST_Z1=offsetof(LisaRasterPerspectiveSortWork, vertices) + 1*sizeof(LisaRasterPerspectiveVertexWork) + offsetof(LisaRasterPerspectiveVertexWork, depth_word),
    PST_Z2=offsetof(LisaRasterPerspectiveSortWork, vertices) + 2*sizeof(LisaRasterPerspectiveVertexWork) + offsetof(LisaRasterPerspectiveVertexWork, depth_word),
    PST_U0=offsetof(LisaRasterPerspectiveSortWork, vertices) + 0*sizeof(LisaRasterPerspectiveVertexWork) + offsetof(LisaRasterPerspectiveVertexWork, u_word),
    PST_U1=offsetof(LisaRasterPerspectiveSortWork, vertices) + 1*sizeof(LisaRasterPerspectiveVertexWork) + offsetof(LisaRasterPerspectiveVertexWork, u_word),
    PST_U2=offsetof(LisaRasterPerspectiveSortWork, vertices) + 2*sizeof(LisaRasterPerspectiveVertexWork) + offsetof(LisaRasterPerspectiveVertexWork, u_word),
    PST_V0=offsetof(LisaRasterPerspectiveSortWork, vertices) + 0*sizeof(LisaRasterPerspectiveVertexWork) + offsetof(LisaRasterPerspectiveVertexWork, v_word),
    PST_V1=offsetof(LisaRasterPerspectiveSortWork, vertices) + 1*sizeof(LisaRasterPerspectiveVertexWork) + offsetof(LisaRasterPerspectiveVertexWork, v_word),
    PST_V2=offsetof(LisaRasterPerspectiveSortWork, vertices) + 2*sizeof(LisaRasterPerspectiveVertexWork) + offsetof(LisaRasterPerspectiveVertexWork, v_word),
    PST_IX0=offsetof(LisaRasterPerspectiveSortWork, integer_x) + 0*sizeof(uint32_t),
    PST_IX1=offsetof(LisaRasterPerspectiveSortWork, integer_x) + 1*sizeof(uint32_t),
    PST_IX2=offsetof(LisaRasterPerspectiveSortWork, integer_x) + 2*sizeof(uint32_t),
    PST_IY0=offsetof(LisaRasterPerspectiveSortWork, integer_y) + 0*sizeof(uint32_t),
    PST_IY1=offsetof(LisaRasterPerspectiveSortWork, integer_y) + 1*sizeof(uint32_t),
    PST_IY2=offsetof(LisaRasterPerspectiveSortWork, integer_y) + 2*sizeof(uint32_t),
    PST_CURRENT_X=offsetof(LisaRasterPerspectiveVertexWork, x8_8),
    PST_CURRENT_Y=offsetof(LisaRasterPerspectiveVertexWork, y8_8),
    PST_CURRENT_Z=offsetof(LisaRasterPerspectiveVertexWork, depth_word),
    PST_CURRENT_U=offsetof(LisaRasterPerspectiveVertexWork, u_word),
    PST_CURRENT_V=offsetof(LisaRasterPerspectiveVertexWork, v_word)
};

/* @original Lisa_SortPerspectiveTriangle (IGN_WIN.EXE @ 0x004512E0, original source unknown)
 * @fidelity ADAPTED
 * @deviation DEV-007
 * Native ordered-copy/register schedule; see windows_lisa_perspective_sort.md.
 */
__declspec(naked)
void Lisa_SortPerspectiveTriangle(const LisaRasterPerspectiveTriangleCommand *command)
{
    __asm {
        sub esp, PST_LOCAL
        push ebx
        push esi
        mov esi, [esp+PST_ARG-2*PST_WORD]
        push edi
        push ebp
        add esi, PST_POS
        mov edi, 1
        mov edx, 2
        mov ebx, edi
        lea ecx, [esi+PST_VERTEX+PST_Y]
perspective_sort_y:
        mov eax, [ecx]
        lea ebp, [ebx+ebx*2]
        cmp [esi+ebp*4-PST_VERTEX+PST_Y], eax
        jle perspective_sort_maximum
        mov ebx, edx
perspective_sort_maximum:
        lea ebp, [edi+edi*2]
        cmp [esi+ebp*4-PST_VERTEX+PST_Y], eax
        jge perspective_sort_next
        mov edi, edx
perspective_sort_next:
        add ecx, PST_VERTEX
        inc edx
        cmp edx, 4
        jl perspective_sort_y
        mov eax, ebx
        lea ecx, [edi+ebx]
        sub eax, edi
        cdq
        xor eax, edx
        sub eax, edx
        cmp ecx, 3
        jne perspective_sort_middle
        mov eax, 3
perspective_sort_middle:
        lea ecx, [ebx+ebx*2]
        lea ebp, [eax+eax*2]
        lea edx, [esi+ecx*4]
        mov [esp+PST_FIRST_END], edx
        /* Original scheduler NOP at VA00451341. */
        nop
        mov ecx, [edx-PST_VERTEX]
        lea edx, [esi+ebp*4]
        mov dword ptr [g_lisaPerspectiveSortWork+PST_X0], ecx
        mov ecx, [edx-PST_VERTEX]
        mov dword ptr [g_lisaPerspectiveSortWork+PST_X1], ecx
        lea ecx, [edi+edi*2]
        lea ebp, [esi+ecx*4]
        mov ecx, [esi+ecx*4-PST_VERTEX]
        mov dword ptr [g_lisaPerspectiveSortWork+PST_X2], ecx
        mov ecx, [esp+PST_FIRST_END]
        mov ecx, [ecx-PST_VERTEX+PST_Y]
        mov dword ptr [g_lisaPerspectiveSortWork+PST_Y0], ecx
        mov ecx, [edx-PST_VERTEX+PST_Y]
        mov dword ptr [g_lisaPerspectiveSortWork+PST_Y1], ecx
        mov ecx, [ebp-PST_VERTEX+PST_Y]
        mov dword ptr [g_lisaPerspectiveSortWork+PST_Y2], ecx
        mov ecx, [esp+PST_FIRST_END]
        mov ecx, [ecx-PST_WORD]
        mov dword ptr [g_lisaPerspectiveSortWork+PST_Z0], ecx
        mov edx, [edx-PST_WORD]
        mov dword ptr [g_lisaPerspectiveSortWork+PST_Z1], edx
        mov ebp, [ebp-PST_WORD]
        mov dword ptr [g_lisaPerspectiveSortWork+PST_Z2], ebp
        mov ecx, [esi+ebx*8+PST_UV]
        mov dword ptr [g_lisaPerspectiveSortWork+PST_U0], ecx
        mov edx, [esi+eax*8+PST_UV]
        mov dword ptr [g_lisaPerspectiveSortWork+PST_U1], edx
        mov ebp, [esi+edi*8+PST_UV]
        mov dword ptr [g_lisaPerspectiveSortWork+PST_U2], ebp
        mov ecx, [esi+ebx*8+PST_UV_V]
        mov dword ptr [g_lisaPerspectiveSortWork+PST_V0], ecx
        mov eax, [esi+eax*8+PST_UV_V]
        mov dword ptr [g_lisaPerspectiveSortWork+PST_V1], eax
        mov eax, dword ptr [g_lisaPerspectiveSortWork+PST_X0]
        sar eax, 8
        mov edx, [esi+edi*8+PST_UV_V]
        mov dword ptr [g_lisaPerspectiveSortWork+PST_V2], edx
        mov dword ptr [g_lisaPerspectiveSortWork+PST_IX0], eax
        mov eax, dword ptr [g_lisaPerspectiveSortWork+PST_X1]
        sar eax, 8
        mov dword ptr [g_lisaPerspectiveSortWork+PST_IX1], eax
        mov eax, dword ptr [g_lisaPerspectiveSortWork+PST_X2]
        sar eax, 8
        mov dword ptr [g_lisaPerspectiveSortWork+PST_IX2], eax
        mov eax, dword ptr [g_lisaPerspectiveSortWork+PST_Y0]
        sar eax, 8
        mov dword ptr [g_lisaPerspectiveSortWork+PST_IY0], eax
        mov eax, dword ptr [g_lisaPerspectiveSortWork+PST_Y1]
        sar eax, 8
        mov dword ptr [g_lisaPerspectiveSortWork+PST_IY1], eax
        mov eax, dword ptr [g_lisaPerspectiveSortWork+PST_Y2]
        sar eax, 8
        mov dword ptr [g_lisaPerspectiveSortWork+PST_IY2], eax
        mov eax, dword ptr [g_lisaPerspectiveSortWork+PST_X0]
        mov dword ptr [g_lisaPerspectiveCurrentVertex+PST_CURRENT_X], eax
        mov eax, dword ptr [g_lisaPerspectiveSortWork+PST_Y0]
        mov dword ptr [g_lisaPerspectiveCurrentVertex+PST_CURRENT_Y], eax
        mov eax, dword ptr [g_lisaPerspectiveSortWork+PST_Z0]
        pop ebp
        pop edi
        mov dword ptr [g_lisaPerspectiveCurrentVertex+PST_CURRENT_Z], eax
        mov eax, dword ptr [g_lisaPerspectiveSortWork+PST_U0]
        pop esi
        pop ebx
        mov dword ptr [g_lisaPerspectiveCurrentVertex+PST_CURRENT_U], eax
        add esp, PST_LOCAL
        mov dword ptr [g_lisaPerspectiveCurrentVertex+PST_CURRENT_V], ecx
        ret
    }
}

/* @original Lisa_InitPerspectiveGradients (IGN_WIN.EXE @ 0x00450F90, original source unknown)
 * The handwritten frame and x87 stack preserve the original spill and store order.
 */
__declspec(naked)
void Lisa_InitPerspectiveGradients(void)
{
    enum {
        LOCAL_BYTES = 48,
        SAVED_REGISTERS = 16,
        INTEGER_SCRATCH = SAVED_REGISTERS,
        UPPER_LENGTH = SAVED_REGISTERS + 4,
        RECIPROCAL_OR_LOWER_LENGTH = SAVED_REGISTERS + 12,
        LONG_LENGTH = SAVED_REGISTERS + 20,
        LOWER_LENGTH_WORD = SAVED_REGISTERS + 28,
        LONG_DY = SAVED_REGISTERS + 32,
        LONG_DX = SAVED_REGISTERS + 36,
        UPPER_DX = SAVED_REGISTERS + 40,
        LOWER_DX = SAVED_REGISTERS + 44
    };
    __asm {
        /* Keep the first reciprocal live across the edge differences. */
        fild dword ptr g_lisaPerspectiveSortWork.vertices[8]
        sub esp, LOCAL_BYTES
        mov eax, dword ptr g_lisaPerspectiveSortWork.vertices[52]
        mov ecx, dword ptr g_lisaPerspectiveSortWork.vertices[12]
        fdivr dword ptr g_lisaPerspectiveUnitScale
        sub eax, ecx
        push ebx
        push esi
        push edi
        push ebp
        mov dword ptr g_lisaPerspectiveGradientWork.long_u_delta, eax
        mov esi, dword ptr g_lisaPerspectiveSortWork.vertices[48]
        mov ebx, dword ptr g_lisaPerspectiveSortWork.vertices[8]
        mov eax, dword ptr g_lisaPerspectiveSortWork.vertices[56]
        sub esi, ebx
        mov edx, dword ptr g_lisaPerspectiveSortWork.vertices[16]
        mov dword ptr g_lisaPerspectiveGradientWork.long_z_delta, esi
        sub eax, edx
        mov dword ptr g_lisaPerspectiveGradientWork.long_v_delta, eax
        mov eax, dword ptr g_lisaPerspectiveSortWork.vertices[32]
        sub eax, ecx
        mov ebx, dword ptr g_lisaPerspectiveSortWork.vertices[28]
        mov ebp, dword ptr g_lisaPerspectiveSortWork.vertices[8]
        mov dword ptr g_lisaPerspectiveGradientWork.upper_u_delta, eax
        sub ebx, ebp
        mov eax, dword ptr g_lisaPerspectiveSortWork.vertices[36]
        mov edi, dword ptr g_lisaPerspectiveSortWork.vertices[32]
        sub eax, edx
        mov dword ptr g_lisaPerspectiveGradientWork.upper_z_delta, ebx
        mov dword ptr g_lisaPerspectiveGradientWork.upper_v_delta, eax
        mov ecx, dword ptr g_lisaPerspectiveSortWork.vertices[36]
        mov eax, dword ptr g_lisaPerspectiveSortWork.vertices[52]
        sub eax, edi
        mov ebp, dword ptr g_lisaPerspectiveSortWork.vertices[48]
        mov dword ptr g_lisaPerspectiveEdgeSetup.lower_u_delta, eax
        mov eax, dword ptr g_lisaPerspectiveSortWork.vertices[56]
        sub eax, ecx
        mov dword ptr g_lisaPerspectiveEdgeSetup.lower_v_delta, eax
        mov ecx, dword ptr g_lisaPerspectiveSortWork.vertices[4]
        sub ebp, dword ptr g_lisaPerspectiveSortWork.vertices[28]
        mov dword ptr g_lisaPerspectiveEdgeSetup.lower_z_delta, ebp
        mov eax, dword ptr g_lisaPerspectiveSortWork.vertices[44]
        sub eax, ecx
        /* Keep the original signed lengths and vertical deltas. */
        mov dword ptr [esp + LONG_DY], eax
        mov ecx, dword ptr g_lisaPerspectiveSortWork.vertices[0]
        mov eax, dword ptr g_lisaPerspectiveSortWork.vertices[40]
        sub eax, ecx
        mov dword ptr [esp + LONG_DX], eax
        mov eax, dword ptr [esp + LONG_DY]
        cdq
        xor eax, edx
        sub eax, edx
        mov ecx, eax
        mov eax, dword ptr [esp + LONG_DX]
        cdq
        xor eax, edx
        sub eax, edx
        cmp ecx, eax
        fstp qword ptr [esp + RECIPROCAL_OR_LOWER_LENGTH]
        jg short long_length_ready
        mov ecx, eax
    long_length_ready:
        mov eax, dword ptr g_lisaPerspectiveSortWork.vertices[4]
        mov edx, dword ptr g_lisaPerspectiveSortWork.vertices[0]
        mov dword ptr [esp + LONG_LENGTH], ecx
        mov ecx, dword ptr g_lisaPerspectiveSortWork.vertices[24]
        sub ecx, eax
        mov eax, dword ptr g_lisaPerspectiveSortWork.vertices[20]
        sub eax, edx
        mov dword ptr [esp + UPPER_DX], eax
        mov eax, ecx
        cdq
        xor eax, edx
        sub eax, edx
        mov edi, eax
        mov eax, dword ptr [esp + UPPER_DX]
        cdq
        xor eax, edx
        sub eax, edx
        cmp edi, eax
        jg short upper_length_ready
        mov edi, eax
    upper_length_ready:
        mov eax, dword ptr g_lisaPerspectiveSortWork.vertices[40]
        mov edx, dword ptr g_lisaPerspectiveSortWork.vertices[20]
        sub eax, edx
        mov dword ptr [esp + INTEGER_SCRATCH], edi
        mov edi, dword ptr g_lisaPerspectiveSortWork.vertices[44]
        mov dword ptr [esp + LOWER_DX], eax
        sub edi, dword ptr g_lisaPerspectiveSortWork.vertices[24]
        mov eax, dword ptr [esp + LOWER_DX]
        cdq
        xor eax, edx
        sub eax, edx
        mov dword ptr [esp + LOWER_LENGTH_WORD], eax
        mov eax, edi
        cdq
        xor eax, edx
        sub eax, edx
        mov edx, dword ptr [esp + LOWER_LENGTH_WORD]
        cmp edx, eax
        jg short lower_length_ready
        mov dword ptr [esp + LOWER_LENGTH_WORD], eax
    lower_length_ready:
        fild dword ptr g_lisaPerspectiveSortWork.vertices[28]
        fld dword ptr g_lisaPerspectiveUnitScale
        mov dword ptr g_lisaPerspectiveGradientWork.long_x_slope, 0
        fdiv st(0), st(1)
        mov dword ptr g_lisaPerspectiveEdgeSetup.upper_delta_y8_8, ecx
        mov edx, dword ptr g_lisaPerspectiveSortWork.integer_y[0]
        mov dword ptr g_lisaPerspectiveEdgeSetup.lower_delta_y8_8, edi
        mov eax, dword ptr g_lisaPerspectiveSortWork.integer_y[4]
        mov dword ptr g_lisaPerspectiveLowerGradients.x_slope, 0
        sub eax, edx
        mov dword ptr g_lisaPerspectiveGradientWork.upper_x_slope, 0
        mov edx, dword ptr g_lisaPerspectiveSortWork.vertices[24]
        mov dword ptr g_lisaPerspectiveEdgeSetup.upper_rows, eax
        dec edx
        mov dword ptr g_lisaPerspectiveGradientWork.upper_is_left, 0
        mov eax, dword ptr g_lisaPerspectiveSortWork.vertices[44]
        sar edx, 8
        sar eax, 8
        sub eax, edx
        mov dword ptr g_lisaPerspectiveEdgeSetup.lower_rows, eax
        /* Retain the mixed binary64 spills and extended x87 products. */
        fild dword ptr [esp + LONG_LENGTH]
        fild dword ptr g_lisaPerspectiveSortWork.vertices[48]
        fild dword ptr [esp + INTEGER_SCRATCH]
        fxch st(2)
        fstp qword ptr [esp + LONG_LENGTH]
        fxch st(1)
        fst qword ptr [esp + UPPER_LENGTH]
        fmul qword ptr [esp + RECIPROCAL_OR_LOWER_LENGTH]
        neg esi
        mov dword ptr [esp + INTEGER_SCRATCH], esi
        fmul st(0), st(3)
        fild dword ptr [esp + INTEGER_SCRATCH]
        fld qword ptr [esp + RECIPROCAL_OR_LOWER_LENGTH]
        fmul qword ptr [esp + LONG_LENGTH]
        fxch st(2)
        fstp dword ptr g_lisaPerspectiveGradientWork.upper_depth_length
        fmul qword ptr [esp + RECIPROCAL_OR_LOWER_LENGTH]
        fxch st(1)
        fmul st(0), st(2)
        neg ebx
        fxch st(1)
        fstp dword ptr g_lisaPerspectiveGradientWork.long_depth_delta
        fstp dword ptr g_lisaPerspectiveGradientWork.long_depth_length
        fild dword ptr [esp + LOWER_LENGTH_WORD]
        mov dword ptr [esp + INTEGER_SCRATCH], ebx
        fild dword ptr [esp + INTEGER_SCRATCH]
        neg ebp
        mov dword ptr [esp + INTEGER_SCRATCH], ebp
        fmul qword ptr [esp + RECIPROCAL_OR_LOWER_LENGTH]
        fxch st(1)
        fst qword ptr [esp + RECIPROCAL_OR_LOWER_LENGTH]
        fmul st(0), st(3)
        fxch st(1)
        fstp dword ptr g_lisaPerspectiveGradientWork.upper_depth_delta
        fmulp st(1), st(0)
        fild dword ptr [esp + INTEGER_SCRATCH]
        fxch st(3)
        fstp st(0)
        fstp dword ptr g_lisaPerspectiveLowerGradients.depth_length
        fmulp st(1), st(0)
        mov eax, dword ptr g_lisaPerspectiveSortWork.vertices[4]
        mov edx, dword ptr g_lisaPerspectiveSortWork.vertices[44]
        cmp edx, eax
        fstp dword ptr g_lisaPerspectiveLowerGradients.depth_delta
        je short long_slope_ready
        /* Nonhorizontal edges publish both their slope and scale. */
        fild dword ptr [esp + LONG_DY]
        fild dword ptr [esp + LONG_DX]
        fxch st(1)
        fdivr dword ptr g_lisaPerspectiveUnitScale
        fmul st(1), st(0)
        fmul qword ptr [esp + LONG_LENGTH]
        fxch st(1)
        fstp dword ptr g_lisaPerspectiveGradientWork.long_x_slope
        fstp dword ptr g_lisaPerspectiveLongEdgeScale
    long_slope_ready:
        mov eax, dword ptr g_lisaPerspectiveSortWork.vertices[4]
        mov edx, dword ptr g_lisaPerspectiveSortWork.vertices[24]
        cmp edx, eax
        je short upper_slope_ready
        fild dword ptr [esp + UPPER_DX]
        mov dword ptr [esp + LONG_LENGTH], ecx
        fild dword ptr [esp + LONG_LENGTH]
        fdivr dword ptr g_lisaPerspectiveUnitScale
        fmul st(1), st(0)
        fmul qword ptr [esp + UPPER_LENGTH]
        fxch st(1)
        fstp dword ptr g_lisaPerspectiveGradientWork.upper_x_slope
        fstp dword ptr g_lisaPerspectiveUpperEdgeScale
    upper_slope_ready:
        mov eax, dword ptr g_lisaPerspectiveSortWork.vertices[24]
        mov edx, dword ptr g_lisaPerspectiveSortWork.vertices[44]
        cmp edx, eax
        je short lower_slope_ready
        fild dword ptr [esp + LOWER_DX]
        mov dword ptr [esp + UPPER_LENGTH], edi
        fild dword ptr [esp + UPPER_LENGTH]
        fdivr dword ptr g_lisaPerspectiveUnitScale
        fmul st(1), st(0)
        fmul qword ptr [esp + RECIPROCAL_OR_LOWER_LENGTH]
        fxch st(1)
        fstp dword ptr g_lisaPerspectiveLowerGradients.x_slope
        fstp dword ptr g_lisaPerspectiveLowerGradients.length_scale
    lower_slope_ready:
        /* The upper-left test includes the unordered x87 condition. */
        fld dword ptr g_lisaPerspectiveGradientWork.upper_x_slope
        fcomp dword ptr g_lisaPerspectiveGradientWork.long_x_slope
        fnstsw ax
        test ah, 0x41
        je short check_horizontal_upper
        mov dword ptr g_lisaPerspectiveGradientWork.upper_is_left, 1
    check_horizontal_upper:
        test ecx, ecx
        jne short finished
        mov ecx, dword ptr g_lisaPerspectiveSortWork.vertices[0]
        mov edx, dword ptr g_lisaPerspectiveSortWork.vertices[20]
        mov dword ptr g_lisaPerspectiveGradientWork.upper_is_left, 0
        cmp edx, ecx
        jge short finished
        mov dword ptr g_lisaPerspectiveGradientWork.upper_is_left, 1
    finished:
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, LOCAL_BYTES
        ret
    }
}

#define LISA_PERSPECTIVE_SAR4(v) (((v) >> 4) | (((v) & 0x80000000u) ? 0xf0000000u : 0u))

/* A full-block sample uses U before the DWORD add and V after it. */
#define LISA_PERSPECTIVE_BLOCK_INDEX(index, packed, step) \
    do { \
        (index) = (packed) >> 24; \
        (packed) += (step); \
        (index) |= (packed) & 0xff00u; \
    } while (0)

typedef char Lisa_RowAsm_GradientWork_long_depth_delta[(offsetof(LisaRasterPerspectiveGradientWork, long_depth_delta) == 12) ? 1 : -1];
typedef char Lisa_RowAsm_GradientWork_long_depth_length[(offsetof(LisaRasterPerspectiveGradientWork, long_depth_length) == 8) ? 1 : -1];
typedef char Lisa_RowAsm_GradientWork_long_u_delta[(offsetof(LisaRasterPerspectiveGradientWork, long_u_delta) == 24) ? 1 : -1];
typedef char Lisa_RowAsm_GradientWork_long_v_delta[(offsetof(LisaRasterPerspectiveGradientWork, long_v_delta) == 28) ? 1 : -1];
typedef char Lisa_RowAsm_GradientWork_long_x_slope[(offsetof(LisaRasterPerspectiveGradientWork, long_x_slope) == 0) ? 1 : -1];
typedef char Lisa_RowAsm_GradientWork_long_z_delta[(offsetof(LisaRasterPerspectiveGradientWork, long_z_delta) == 40) ? 1 : -1];
typedef char Lisa_RowAsm_GradientWork_upper_depth_delta[(offsetof(LisaRasterPerspectiveGradientWork, upper_depth_delta) == 20) ? 1 : -1];
typedef char Lisa_RowAsm_GradientWork_upper_depth_length[(offsetof(LisaRasterPerspectiveGradientWork, upper_depth_length) == 16) ? 1 : -1];
typedef char Lisa_RowAsm_GradientWork_upper_u_delta[(offsetof(LisaRasterPerspectiveGradientWork, upper_u_delta) == 32) ? 1 : -1];
typedef char Lisa_RowAsm_GradientWork_upper_v_delta[(offsetof(LisaRasterPerspectiveGradientWork, upper_v_delta) == 36) ? 1 : -1];
typedef char Lisa_RowAsm_GradientWork_upper_x_slope[(offsetof(LisaRasterPerspectiveGradientWork, upper_x_slope) == 4) ? 1 : -1];
typedef char Lisa_RowAsm_GradientWork_upper_z_delta[(offsetof(LisaRasterPerspectiveGradientWork, upper_z_delta) == 44) ? 1 : -1];
typedef char Lisa_RowAsm_RowProgress_long_fraction[(offsetof(LisaRasterPerspectiveRowProgress, long_fraction) == 20) ? 1 : -1];
typedef char Lisa_RowAsm_RowProgress_long_y8_8[(offsetof(LisaRasterPerspectiveRowProgress, long_y8_8) == 16) ? 1 : -1];
typedef char Lisa_RowAsm_RowProgress_u_delta[(offsetof(LisaRasterPerspectiveRowProgress, u_delta) == 4) ? 1 : -1];
typedef char Lisa_RowAsm_RowProgress_v_delta[(offsetof(LisaRasterPerspectiveRowProgress, v_delta) == 8) ? 1 : -1];
typedef char Lisa_RowAsm_RowWork_depth_scale[(offsetof(LisaRasterPerspectiveRowWork, depth_scale) == 84) ? 1 : -1];
typedef char Lisa_RowAsm_RowWork_depth_span[(offsetof(LisaRasterPerspectiveRowWork, depth_span) == 80) ? 1 : -1];
typedef char Lisa_RowAsm_RowWork_left_depth[(offsetof(LisaRasterPerspectiveRowWork, left_depth) == 52) ? 1 : -1];
typedef char Lisa_RowAsm_RowWork_left_fraction[(offsetof(LisaRasterPerspectiveRowWork, left_fraction) == 48) ? 1 : -1];
typedef char Lisa_RowAsm_RowWork_left_x8_8[(offsetof(LisaRasterPerspectiveRowWork, left_x8_8) == 68) ? 1 : -1];
typedef char Lisa_RowAsm_RowWork_other_u[(offsetof(LisaRasterPerspectiveRowWork, other_u) == 0) ? 1 : -1];
typedef char Lisa_RowAsm_RowWork_other_v[(offsetof(LisaRasterPerspectiveRowWork, other_v) == 4) ? 1 : -1];
typedef char Lisa_RowAsm_RowWork_right_depth[(offsetof(LisaRasterPerspectiveRowWork, right_depth) == 56) ? 1 : -1];
typedef char Lisa_RowAsm_RowWork_right_fraction[(offsetof(LisaRasterPerspectiveRowWork, right_fraction) == 44) ? 1 : -1];
typedef char Lisa_RowAsm_RowWork_right_x8_8[(offsetof(LisaRasterPerspectiveRowWork, right_x8_8) == 24) ? 1 : -1];
typedef char Lisa_RowAsm_RowWork_span8_8[(offsetof(LisaRasterPerspectiveRowWork, span8_8) == 76) ? 1 : -1];
typedef char Lisa_RowAsm_ShortEdge_depth_word[(offsetof(LisaRasterPerspectiveShortEdge, depth_word) == 8) ? 1 : -1];
typedef char Lisa_RowAsm_ShortEdge_u_word[(offsetof(LisaRasterPerspectiveShortEdge, u_word) == 12) ? 1 : -1];
typedef char Lisa_RowAsm_ShortEdge_v_word[(offsetof(LisaRasterPerspectiveShortEdge, v_word) == 16) ? 1 : -1];
typedef char Lisa_RowAsm_ShortEdge_x8_8[(offsetof(LisaRasterPerspectiveShortEdge, x8_8) == 0) ? 1 : -1];
typedef char Lisa_RowAsm_UvWork_u[(offsetof(LisaRasterPerspectiveUvWork, u) == 0) ? 1 : -1];
typedef char Lisa_RowAsm_UvWork_v[(offsetof(LisaRasterPerspectiveUvWork, v) == 4) ? 1 : -1];
typedef char Lisa_RowAsm_VertexWork_depth_word[(offsetof(LisaRasterPerspectiveVertexWork, depth_word) == 8) ? 1 : -1];
typedef char Lisa_RowAsm_VertexWork_u_word[(offsetof(LisaRasterPerspectiveVertexWork, u_word) == 12) ? 1 : -1];
typedef char Lisa_RowAsm_VertexWork_v_word[(offsetof(LisaRasterPerspectiveVertexWork, v_word) == 16) ? 1 : -1];
typedef char Lisa_RowAsm_VertexWork_x8_8[(offsetof(LisaRasterPerspectiveVertexWork, x8_8) == 0) ? 1 : -1];

/* Native row control transfers cross two authenticated complete fragments. The
 * independent149-byte initializer between them remains a separate function.
 * These offsets name original instruction starts, not callable C entry points.
 * See windows_lisa_perspective_native_matching.md for ABI/CFG/FP evidence.
 */
#define LISA_PERSPECTIVE_ROW_ADVANCE 475
#define LISA_PERSPECTIVE_COMPOSITE_ENTRY 1084
void Lisa_DrawPerspectiveRowsSampling(void);

/* @original Lisa_DrawPerspectiveRows (IGN_WIN.EXE @ 0x004537DC, original source unknown)
 * @fidelity EXACT
 * Original private ABI: EBP is preserved; EBX/ESI/EDI are working registers.
 * Integer carries, x87 stack/rounding and fault order require symbolic assembly.
 */
__declspec(naked)
void Lisa_DrawPerspectiveRows(void)
{
    volatile LisaRasterPerspectiveRowWork *row;
    volatile LisaRasterPerspectiveRowProgress *progress;
    const volatile LisaRasterPerspectiveGradientWork *gradient;
    const volatile LisaRasterPerspectiveVertexWork *current;
    uint32_t value, other, u, v, old_u, old_v;
    uint32_t output, page, lookup, width, blocks, tail, packed, step;
    uint32_t next_u, next_v, u_step, v_step, index, pixel, group, groups, word;
    uint32_t sample_address, old_fraction, fraction, integer_step, carry;
    uint32_t sample0, sample1, destination0, destination1, result0, result1;
    uint32_t composite;
    __asm {
        push ebp
        fwait
        fninit
        fnstcw word ptr [g_lisaSavedControlWord]
        mov ax, word ptr [g_lisaSavedControlWord]
        and ax, 0xfcff
        mov word ptr [g_lisaPrecisionControlWord], ax
        fldcw word ptr [g_lisaPrecisionControlWord]
        mov eax, dword ptr [g_lisaPerspectiveShortY]
        cmp eax, dword ptr [g_lisaPerspectiveRowProgress + 12]
        jg perspective_done
        mov eax, dword ptr [g_lisaPerspectiveRowProgress + 16]
        add eax, dword ptr [g_lisaPerspectiveCurrentVertex + 4]
        shr eax, 8
        mul dword ptr [g_lisaRasterizerWidth]
        add eax, dword ptr [g_lisaRasterCommandFrame]
        sub eax, dword ptr [g_lisaRasterizerWidth]
        mov dword ptr [g_lisaPerspectiveRowWork + 12], eax
        jmp short perspective_row_start
perspective_next_row:
        mov eax, dword ptr [g_lisaRasterizerWidth]
        add dword ptr [g_lisaPerspectiveRowWork + 12], eax
/* Interpolate both edges and depth at the current long/short fractions. */
perspective_row_start:
        fld dword ptr [g_lisaPerspectiveRowProgress + 20]
        fld st(0)
        fild dword ptr [g_lisaPerspectiveShortY]
        fild dword ptr [g_lisaPerspectiveRowProgress + 16]
        fmul dword ptr [g_lisaPerspectiveGradientWork]
        fxch st(1)
        fmul dword ptr [g_lisaPerspectiveGradientWork + 4]
        fxch st(1)
        fiadd dword ptr [g_lisaPerspectiveCurrentVertex]
        fxch st(1)
        fiadd dword ptr [g_lisaPerspectiveShortEdge]
        fxch st(1)
        fistp dword ptr [g_lisaPerspectiveRowWork + 24]
        fistp dword ptr [g_lisaPerspectiveRowWork + 68]
        fmul dword ptr [g_lisaPerspectiveGradientWork + 12]
        fadd dword ptr [g_lisaPerspectiveGradientWork + 8]
        fdivp st(1), st(0)
        test dword ptr [g_lisaPerspectiveGradientWork + 48], 0xffffffff
        jne short perspective_upper_on_left
        mov eax, dword ptr [g_lisaPerspectiveRowWork + 24]
        mov ebx, dword ptr [g_lisaRasterClipLeftFixed]
        cmp eax, dword ptr [g_lisaRasterClipRightBound]
        jge perspective_skip_fraction
        cmp ebx, dword ptr [g_lisaPerspectiveRowWork + 68]
        jg perspective_skip_fraction
        jmp short perspective_measure_span
perspective_upper_on_left:
        mov eax, dword ptr [g_lisaPerspectiveRowWork + 24]
        mov ebx, dword ptr [g_lisaRasterClipRightBound]
        cmp eax, dword ptr [g_lisaRasterClipLeftFixed]
        jl perspective_skip_fraction
        cmp ebx, dword ptr [g_lisaPerspectiveRowWork + 68]
        jle perspective_skip_fraction
perspective_measure_span:
        sar eax, 8
        mov ebx, dword ptr [g_lisaPerspectiveRowWork + 68]
        sar ebx, 8
        sub eax, ebx
        je perspective_skip_fraction
        fild dword ptr [g_lisaPerspectiveGradientWork + 40]
        fild dword ptr [g_lisaPerspectiveGradientWork + 28]
        fild dword ptr [g_lisaPerspectiveGradientWork + 24]
        fmul st(0), st(3)
        fild dword ptr [g_lisaPerspectiveCurrentVertex + 12]
        fxch st(2)
        fmul st(0), st(4)
        fild dword ptr [g_lisaPerspectiveCurrentVertex + 16]
        fxch st(4)
        fmul st(0), st(5)
        fild dword ptr [g_lisaPerspectiveCurrentVertex + 8]
        fxch st(4)
        faddp st(3), st(0)
        fxch st(1)
        faddp st(4), st(0)
        faddp st(2), st(0)
        fistp dword ptr [g_lisaPerspectiveStartUv]
        fxch st(1)
        fistp dword ptr [g_lisaPerspectiveStartUv + 4]
        fistp dword ptr [g_lisaPerspectiveRowWork + 52]
        fstp dword ptr [g_lisaPerspectiveScratch]
        fld dword ptr [g_lisaPerspectiveShortFraction]
        fld st(0)
        fmul dword ptr [g_lisaPerspectiveGradientWork + 20]
        fadd dword ptr [g_lisaPerspectiveGradientWork + 16]
        fdivp st(1), st(0)
        fild dword ptr [g_lisaPerspectiveGradientWork + 44]
        fild dword ptr [g_lisaPerspectiveGradientWork + 36]
        fild dword ptr [g_lisaPerspectiveGradientWork + 32]
        fmul st(0), st(3)
        fild dword ptr [g_lisaPerspectiveShortEdge + 12]
        fxch st(2)
        fmul st(0), st(4)
        fild dword ptr [g_lisaPerspectiveShortEdge + 16]
        fxch st(4)
        fmul st(0), st(5)
        fild dword ptr [g_lisaPerspectiveShortEdge + 8]
        fxch st(4)
        faddp st(3), st(0)
        fxch st(1)
        faddp st(4), st(0)
        faddp st(2), st(0)
        fistp dword ptr [g_lisaPerspectiveRowWork]
        fxch st(1)
        fistp dword ptr [g_lisaPerspectiveRowWork + 4]
        fistp dword ptr [g_lisaPerspectiveRowWork + 56]
        fstp dword ptr [g_lisaPerspectiveScratch]
        jmp short perspective_orient_edges
perspective_skip_fraction:
        fstp dword ptr [g_lisaPerspectiveScratch]
perspective_advance:
        add dword ptr [g_lisaPerspectiveRowProgress + 16], 0x100
        add dword ptr [g_lisaPerspectiveShortY], 0x100
        fild dword ptr [g_lisaPerspectiveRowProgress + 16]
        fmul dword ptr [g_lisaPerspectiveLongEdgeScale]
        fstp dword ptr [g_lisaPerspectiveRowProgress + 20]
        fild dword ptr [g_lisaPerspectiveShortY]
        fmul dword ptr [g_lisaPerspectiveUpperEdgeScale]
        fstp dword ptr [g_lisaPerspectiveShortFraction]
        mov eax, dword ptr [g_lisaPerspectiveShortY]
        cmp eax, dword ptr [g_lisaPerspectiveRowProgress + 12]
        jg short perspective_done
        jmp perspective_next_row
perspective_done:
        fwait
        fninit
        fldcw word ptr [g_lisaSavedControlWord]
        fwait
        pop ebp
        ret
/* Reorient the two real edges before left/right clip correction. */
perspective_orient_edges:
        test dword ptr [g_lisaPerspectiveGradientWork + 48], 0xffffffff
        jne short perspective_oriented_edges
        mov eax, dword ptr [g_lisaPerspectiveRowWork + 52]
        mov ebx, dword ptr [g_lisaPerspectiveRowWork + 56]
        mov dword ptr [g_lisaPerspectiveRowWork + 52], ebx
        mov dword ptr [g_lisaPerspectiveRowWork + 56], eax
        mov eax, dword ptr [g_lisaPerspectiveRowWork + 24]
        mov ecx, dword ptr [g_lisaPerspectiveRowWork + 68]
        mov dword ptr [g_lisaPerspectiveRowWork + 24], ecx
        mov dword ptr [g_lisaPerspectiveRowWork + 68], eax
        mov eax, dword ptr [g_lisaPerspectiveStartUv]
        mov ebx, dword ptr [g_lisaPerspectiveStartUv + 4]
        mov ecx, dword ptr [g_lisaPerspectiveRowWork]
        mov edx, dword ptr [g_lisaPerspectiveRowWork + 4]
        mov dword ptr [g_lisaPerspectiveStartUv], ecx
        mov dword ptr [g_lisaPerspectiveStartUv + 4], edx
        mov dword ptr [g_lisaPerspectiveRowWork], eax
        mov dword ptr [g_lisaPerspectiveRowWork + 4], ebx
perspective_oriented_edges:
        mov eax, dword ptr [g_lisaPerspectiveRowWork + 24]
        sub eax, dword ptr [g_lisaPerspectiveRowWork + 68]
        mov dword ptr [g_lisaPerspectiveRowWork + 76], eax
        mov eax, dword ptr [g_lisaPerspectiveStartUv]
        mov ebx, dword ptr [g_lisaPerspectiveStartUv + 4]
        mov dword ptr [g_lisaPerspectiveBaseUv], eax
        mov dword ptr [g_lisaPerspectiveBaseUv + 4], ebx
        fild dword ptr [g_lisaPerspectiveRowWork + 56]
        fidiv dword ptr [g_lisaPerspectiveRowWork + 52]
        mov eax, dword ptr [g_lisaPerspectiveRowWork]
        mov ebx, dword ptr [g_lisaPerspectiveRowWork + 4]
        sub eax, dword ptr [g_lisaPerspectiveStartUv]
        sub ebx, dword ptr [g_lisaPerspectiveStartUv + 4]
        mov dword ptr [g_lisaPerspectiveRowProgress + 4], eax
        mov dword ptr [g_lisaPerspectiveRowProgress + 8], ebx
        mov eax, dword ptr [g_lisaPerspectiveRowWork + 56]
        sub eax, dword ptr [g_lisaPerspectiveRowWork + 52]
        mov dword ptr [g_lisaPerspectiveRowWork + 88], eax
        mov eax, dword ptr [g_lisaPerspectiveRowWork + 24]
        mov ebx, dword ptr [g_lisaPerspectiveRowWork + 68]
        mov ecx, dword ptr [g_lisaRasterClipLeftFixed]
        cmp ebx, ecx
        jg short perspective_left_clipped
        mov ebx, ecx
        add ebx, 0x10
perspective_left_clipped:
        mov dword ptr [g_lisaPerspectiveRowWork + 68], ebx
        and ebx, 0xffffff00
        add ebx, 0x100
        sub eax, ebx
        mov dword ptr [g_lisaPerspectiveRowWork + 48], eax
        fld st(0)
        fimul dword ptr [g_lisaPerspectiveRowWork + 76]
        fstp dword ptr [g_lisaPerspectiveRowWork + 80]
        fchs
        fld1
        faddp st(1), st(0)
        fstp dword ptr [g_lisaPerspectiveRowWork + 84]
        mov eax, dword ptr [g_lisaPerspectiveRowWork + 24]
        mov ebx, eax
        and eax, 0xff
        mov dword ptr [g_lisaPerspectiveRowWork + 44], eax
        mov ecx, dword ptr [g_lisaRasterClipRightBound]
        cmp ebx, ecx
        jl short perspective_right_clipped
        mov eax, dword ptr [g_lisaPerspectiveRowWork + 24]
        mov dword ptr [g_lisaPerspectiveRowWork + 24], ecx
        and ecx, 0xffffff00
        sub eax, ecx
        mov dword ptr [g_lisaPerspectiveRowWork + 44], eax
perspective_right_clipped:
        fild dword ptr [g_lisaPerspectiveRowWork + 44]
        fld st(0)
        fmul dword ptr [g_lisaPerspectiveRowWork + 84]
        fadd dword ptr [g_lisaPerspectiveRowWork + 80]
        fdivp st(1), st(0)
        mov eax, dword ptr [g_lisaPerspectiveRowWork + 24]
        shr eax, 8
        mov ebx, dword ptr [g_lisaPerspectiveRowWork + 68]
        shr ebx, 8
        sub eax, ebx
        jle perspective_skip_fraction
        mov dword ptr [g_lisaPerspectiveRowWork + 32], eax
        mov eax, dword ptr [g_lisaPerspectiveRowWork + 24]
        and eax, 0xffffff00
        sub eax, 0x100
        mov dword ptr [g_lisaPerspectiveRowWork + 24], eax
        fild dword ptr [g_lisaPerspectiveRowProgress + 4]
        fild dword ptr [g_lisaPerspectiveRowProgress + 8]
        fxch st(1)
        fmul st(0), st(2)
        fild dword ptr [g_lisaPerspectiveBaseUv]
        fxch st(2)
        fmul st(0), st(3)
        fild dword ptr [g_lisaPerspectiveBaseUv + 4]
        fxch st(2)
        faddp st(3), st(0)
        faddp st(1), st(0)
        fxch st(1)
        fistp dword ptr [g_lisaPerspectiveStartUv]
        fistp dword ptr [g_lisaPerspectiveStartUv + 4]
        fstp dword ptr [g_lisaPerspectiveScratch]
        mov eax, dword ptr [g_lisaPerspectiveStartUv]
        mov ebx, dword ptr [g_lisaPerspectiveStartUv + 4]
        shl eax, 0x10
        and ebx, 0xffff
        or eax, ebx
        mov dword ptr [g_lisaPerspectiveRowWork + 8], eax
        mov eax, dword ptr [g_lisaPerspectiveTextureContext]
        mov dword ptr [g_lisaPerspectiveRowWork + 20], eax
        mov eax, dword ptr [g_lisaPerspectiveRowWork + 24]
        cmp eax, dword ptr [g_lisaRasterClipRightBound]
        jg short perspective_skip_pixels
        mov eax, dword ptr [g_lisaPerspectiveRowWork + 32]
        cmp eax, dword ptr [g_lisaRasterizerWidth]
        jg short perspective_skip_pixels
        test dword ptr [g_lisaPerspectiveTextureContext + 8], 1
        jne short perspective_dispatch_composite
        jmp Lisa_DrawPerspectiveRowsSampling
perspective_dispatch_composite:
        jmp Lisa_DrawPerspectiveRowsSampling + LISA_PERSPECTIVE_COMPOSITE_ENTRY
perspective_skip_pixels:
        jmp perspective_advance
    }
}

/* Second complete region at453CC8, owned by Lisa_DrawPerspectiveRows. This
 * fragment shares the entry's saved EBP/return stack and returns only through
 * the first fragment; it is not a second conventional function or C API.
 */
__declspec(naked)
void Lisa_DrawPerspectiveRowsSampling(void)
{
    __asm {
/* Opaque full blocks retain interleaved x87 work and four-byte stores. */
perspective_opaque_start:
        mov edx, dword ptr [g_lisaPerspectiveRowWork + 8]
        mov esi, dword ptr [g_lisaPerspectiveRowWork + 20]
        mov ecx, dword ptr [g_lisaPerspectiveRowWork + 32]
        mov edi, dword ptr [g_lisaPerspectiveRowWork + 12]
        mov eax, dword ptr [g_lisaPerspectiveRowWork + 24]
        shr eax, 8
        add edi, eax
        cmp ecx, 0x10
        jle perspective_opaque_short_span
        fild dword ptr [g_lisaPerspectiveRoundingBias]
        fild dword ptr [g_lisaPerspectiveRowProgress + 8]
        fild dword ptr [g_lisaPerspectiveRowProgress + 4]
        fld dword ptr [g_lisaPerspectiveRowWork + 84]
        fld dword ptr [g_lisaPerspectiveRowWork + 80]
        fild dword ptr [g_lisaPerspectiveRowWork + 44]
        fadd dword ptr [g_lisaPerspectiveScale]
        dec ecx
        fld st(0)
        fmul st(0), st(3)
        mov eax, ecx
        and ecx, 0xf
        fld st(1)
        fxch st(1)
        fadd st(0), st(3)
        shr eax, 4
        fdivp st(1), st(0)
        cmp al, byte ptr [edi - 0x10]
        fld st(0)
        fmul st(0), st(5)
        fxch st(1)
        inc ecx
        mov dword ptr [g_lisaPerspectiveRowProgress], ecx
        mov dword ptr [g_lisaPerspectiveBlocks], eax
        fmul st(0), st(6)
        fxch st(1)
        fistp dword ptr [g_lisaPerspectiveScratch]
        inc edi
        mov ebx, dword ptr [g_lisaPerspectiveScratch]
        fistp dword ptr [g_lisaPerspectiveScratch]
        mov ecx, dword ptr [g_lisaPerspectiveScratch]
        add ebx, dword ptr [g_lisaPerspectiveBaseUv]
        add ecx, dword ptr [g_lisaPerspectiveBaseUv + 4]
        shl eax, 0xc
        mov edx, dword ptr [g_lisaPerspectiveRowWork + 48]
        add eax, dword ptr [g_lisaPerspectiveRowWork + 44]
        sub edx, eax
        mov dword ptr [g_lisaPerspectiveBlockRemainder], edx
        mov edx, dword ptr [g_lisaPerspectiveRowWork + 8]
        jmp perspective_opaque_check_blocks
perspective_opaque_last_block:
        fiadd dword ptr [g_lisaPerspectiveBlockRemainder]
        jmp short perspective_opaque_block_parameters
perspective_opaque_full_block:
        fadd dword ptr [g_lisaPerspectiveScale]
perspective_opaque_block_parameters:
        mov dword ptr [g_lisaPerspectiveScratch], edx
        mov eax, ebx
        shl eax, 0x10
        and ecx, 0xffff
        or eax, ecx
        mov dword ptr [g_lisaPerspectiveNextPackedUv], eax
        mov eax, edx
        shr eax, 0x10
        and edx, 0xffff
        sub ebx, eax
        sub ecx, edx
        sar ebx, 4
        sar ecx, 4
        shl ebx, 0x10
        and ecx, 0xffff
        or ebx, ecx
        mov edx, dword ptr [g_lisaPerspectiveScratch]
        mov ebp, ebx
        sub dx, bx
        mov ebx, edx
        add edx, ebp
        shr ebx, 0x18
        mov bh, dh
        fld st(0)
        fld st(0)
        fmul st(0), st(4)
        mov ecx, edx
        add edx, ebp
        shr ecx, 0x18
        mov ah, byte ptr [esi + ebx]
        fadd st(0), st(3)
        mov ch, dh
        mov ebx, edx
        shr ebx, 0x18
        add edx, ebp
        mov al, byte ptr [esi + ecx]
        mov bh, dh
        fdivp st(1), st(0)
        shl eax, 0x10
        mov ecx, edx
        shr ecx, 0x18
        add edx, ebp
        mov ah, byte ptr [esi + ebx]
        mov ch, dh
        mov ebx, edx
        add edx, ebp
        shr ebx, 0x18
        mov al, byte ptr [esi + ecx]
        mov dword ptr [edi - 4], eax
        mov bh, dh
        mov ecx, edx
        add edx, ebp
        shr ecx, 0x18
        mov ah, byte ptr [esi + ebx]
        mov ch, dh
        mov ebx, edx
        shr ebx, 0x18
        add edx, ebp
        mov al, byte ptr [esi + ecx]
        mov bh, dh
        shl eax, 0x10
        mov ecx, edx
        shr ecx, 0x18
        add edx, ebp
        mov ah, byte ptr [esi + ebx]
        mov ch, dh
        mov ebx, edx
        add edx, ebp
        shr ebx, 0x18
        mov al, byte ptr [esi + ecx]
        mov bh, dh
        mov dword ptr [edi - 8], eax
        mov ecx, edx
        add edx, ebp
        fld st(0)
        fmul st(0), st(5)
        shr ecx, 0x18
        mov ah, byte ptr [esi + ebx]
        mov ch, dh
        mov ebx, edx
        fadd st(0), st(7)
        shr ebx, 0x18
        add edx, ebp
        mov al, byte ptr [esi + ecx]
        mov bh, dh
        shl eax, 0x10
        mov ecx, edx
        fstp dword ptr [g_lisaPerspectiveScratch]
        shr ecx, 0x18
        add edx, ebp
        fmul st(0), st(5)
        mov ah, byte ptr [esi + ebx]
        mov ch, dh
        mov ebx, edx
        add edx, ebp
        shr ebx, 0x18
        mov al, byte ptr [esi + ecx]
        fadd st(0), st(6)
        mov dword ptr [edi - 0xc], eax
        mov bh, dh
        mov ecx, edx
        add edx, ebp
        shr ecx, 0x18
        mov ah, byte ptr [esi + ebx]
        mov ch, dh
        mov ebx, edx
        shr ebx, 0x18
        add edx, ebp
        mov al, byte ptr [esi + ecx]
        mov bh, dh
        shl eax, 0x10
        mov ecx, edx
        shr ecx, 0x18
        add edx, ebp
        mov ah, byte ptr [esi + ebx]
        mov ebx, dword ptr [g_lisaPerspectiveScratch]
        add ebx, dword ptr [g_lisaPerspectiveBaseUv]
        mov ch, dh
        fstp dword ptr [g_lisaPerspectiveScratch]
        mov edx, dword ptr [g_lisaPerspectiveNextPackedUv]
        mov al, byte ptr [esi + ecx]
        mov ecx, dword ptr [g_lisaPerspectiveScratch]
        add ecx, dword ptr [g_lisaPerspectiveBaseUv + 4]
        mov dword ptr [edi - 0x10], eax
        sub edi, 0x10
perspective_opaque_check_blocks:
        dec dword ptr [g_lisaPerspectiveBlocks]
        jg perspective_opaque_full_block
        je perspective_opaque_last_block
        mov dword ptr [g_lisaPerspectiveRowWork + 8], edx
        mov eax, edx
        shr eax, 0x10
        and edx, 0xffff
        and ebx, 0xffff
        and ecx, 0xffff
        sub ebx, eax
        sub ecx, edx
        mov dword ptr [g_lisaPerspectiveRowProgress + 4], ebx
        mov dword ptr [g_lisaPerspectiveRowProgress + 8], ecx
        mov ecx, dword ptr [g_lisaPerspectiveRowProgress]
        dec edi
        mov ebx, offset g_lisaPerspectiveReciprocals
        fild dword ptr [g_lisaPerspectiveRowProgress + 4]
        fmul dword ptr [ebx + ecx*4]
        fild dword ptr [g_lisaPerspectiveRowProgress + 8]
        fmul dword ptr [ebx + ecx*4]
        fxch st(1)
        mov eax, ecx
        and eax, 0xfffffffc
        sub ecx, eax
        shl ecx, 8
        fadd st(0), st(7)
        fxch st(1)
        fadd st(0), st(7)
        shr eax, 2
        mov cl, al
        shl ecx, 8
        fxch st(1)
        fstp dword ptr [g_lisaPerspectiveScratch]
        mov ebx, dword ptr [g_lisaPerspectiveScratch]
        mov cl, bh
        fstp dword ptr [g_lisaPerspectiveScratch]
        shl ebx, 0x18
        mov edx, dword ptr [g_lisaPerspectiveScratch]
        and edx, 0xffff
        mov ebp, ebx
        or ebp, edx
        mov edx, dword ptr [g_lisaPerspectiveRowWork + 8]
        shl edx, 8
        mov ebx, dword ptr [g_lisaPerspectiveRowWork + 20]
        mov dx, word ptr [g_lisaPerspectiveRowWork + 8]
        mov bh, byte ptr [g_lisaPerspectiveRowWork + 9]
        mov bl, byte ptr [g_lisaPerspectiveRowWork + 11]
        jmp perspective_opaque_check_quads
/* The short opaque path retains its otherwise dead DWORD texture read. */
perspective_opaque_short_span:
        fild dword ptr [g_lisaPerspectiveRoundingBias]
        fild dword ptr [g_lisaPerspectiveRowWork + 48]
        fld st(0)
        fmul dword ptr [g_lisaPerspectiveRowWork + 84]
        fadd dword ptr [g_lisaPerspectiveRowWork + 80]
        fdivp st(1), st(0)
        cmp eax, dword ptr [esi + ebx]
        fild dword ptr [g_lisaPerspectiveRowProgress + 4]
        mov eax, ecx
        mov edx, ecx
        and edx, 0xfffffffc
        fmul st(0), st(1)
        fild dword ptr [g_lisaPerspectiveRowProgress + 8]
        and eax, 3
        shr edx, 2
        fmul st(0), st(2)
        fxch st(1)
        fistp dword ptr [g_lisaPerspectiveRowProgress + 4]
        fistp dword ptr [g_lisaPerspectiveRowProgress + 8]
        mov ebx, dword ptr [g_lisaPerspectiveBaseUv]
        sub ebx, dword ptr [g_lisaPerspectiveStartUv]
        add dword ptr [g_lisaPerspectiveRowProgress + 4], ebx
        mov ebx, dword ptr [g_lisaPerspectiveBaseUv + 4]
        sub ebx, dword ptr [g_lisaPerspectiveStartUv + 4]
        add dword ptr [g_lisaPerspectiveRowProgress + 8], ebx
        mov dh, al
        shl edx, 8
        mov ebx, offset g_lisaPerspectiveReciprocals
        fild dword ptr [g_lisaPerspectiveRowProgress + 4]
        fild dword ptr [g_lisaPerspectiveRowProgress + 8]
        fxch st(1)
        fmul dword ptr [ebx + ecx*4]
        fxch st(1)
        fmul dword ptr [ebx + ecx*4]
        fxch st(1)
        fistp dword ptr [g_lisaPerspectiveScratch]
        mov ecx, edx
        mov ebx, dword ptr [g_lisaPerspectiveScratch]
        mov cl, bh
        fistp dword ptr [g_lisaPerspectiveScratch]
        shl ebx, 0x18
        mov edx, dword ptr [g_lisaPerspectiveScratch]
        and edx, 0xffff
        mov ebp, ebx
        or ebp, edx
        mov edx, dword ptr [g_lisaPerspectiveRowWork + 8]
        shl edx, 8
        mov ebx, dword ptr [g_lisaPerspectiveRowWork + 20]
        mov dx, word ptr [g_lisaPerspectiveRowWork + 8]
        mov bh, byte ptr [g_lisaPerspectiveRowWork + 9]
        and edx, 0xff00ffff
        mov bl, byte ptr [g_lisaPerspectiveRowWork + 11]
perspective_opaque_check_quads:
        dec ch
        jl short perspective_opaque_prepare_tail
        inc edi
/* Capture four source bytes before publishing the DWORD. */
perspective_opaque_quad:
        add edx, ebp
        mov ah, byte ptr [ebx]
        adc bl, cl
        sub edi, 4
        mov bh, dh
        add edx, ebp
        mov esi, ebx
        mov bh, dh
        adc bl, cl
        /* Authenticated native NOP at4540BC, inside the live opaque quad. */
        nop
        mov al, byte ptr [esi]
        mov esi, ebx
        shl eax, 0x10
        add edx, ebp
        adc bl, cl
        mov ah, byte ptr [esi]
        mov bh, dh
        add edx, ebp
        mov esi, ebx
        mov bh, dh
        adc bl, cl
        dec ch
        mov al, byte ptr [esi]
        mov dword ptr [edi], eax
        jge short perspective_opaque_quad
        dec edi
perspective_opaque_prepare_tail:
        mov al, cl
        shr ecx, 8
        mov cl, al
        jmp short perspective_opaque_check_tail
perspective_opaque_tail_pixel:
        mov al, byte ptr [ebx]
        add edx, ebp
        adc bl, cl
        mov byte ptr [edi], al
        mov bh, dh
        dec edi
perspective_opaque_check_tail:
        dec ch
        jge short perspective_opaque_tail_pixel
        fwait
        fninit
        fldcw word ptr [g_lisaPrecisionControlWord]
        fwait
        jmp Lisa_DrawPerspectiveRows + LISA_PERSPECTIVE_ROW_ADVANCE
/* Composited blocks retain two texel/destination reads before paired stores. */
perspective_composite_start:
        mov edx, dword ptr [g_lisaPerspectiveRowWork + 8]
        mov esi, dword ptr [g_lisaPerspectiveRowWork + 20]
        mov ecx, dword ptr [g_lisaPerspectiveRowWork + 32]
        mov edi, dword ptr [g_lisaPerspectiveRowWork + 12]
        mov eax, dword ptr [g_lisaPerspectiveRowWork + 24]
        shr eax, 8
        add edi, eax
        cmp ecx, 0x10
        jle perspective_composite_short_span
        fild dword ptr [g_lisaPerspectiveRoundingBias]
        fild dword ptr [g_lisaPerspectiveRowProgress + 8]
        fild dword ptr [g_lisaPerspectiveRowProgress + 4]
        fld dword ptr [g_lisaPerspectiveRowWork + 84]
        fld dword ptr [g_lisaPerspectiveRowWork + 80]
        fild dword ptr [g_lisaPerspectiveRowWork + 44]
        fadd dword ptr [g_lisaPerspectiveScale]
        dec ecx
        fld st(0)
        fmul st(0), st(3)
        mov eax, ecx
        and ecx, 0xf
        fld st(1)
        fxch st(1)
        fadd st(0), st(3)
        shr eax, 4
        fdivp st(1), st(0)
        fld st(0)
        fmul st(0), st(5)
        fxch st(1)
        inc ecx
        mov dword ptr [g_lisaPerspectiveRowProgress], ecx
        mov dword ptr [g_lisaPerspectiveBlocks], eax
        fmul st(0), st(6)
        fxch st(1)
        fistp dword ptr [g_lisaPerspectiveScratch]
        mov ebx, dword ptr [g_lisaPerspectiveScratch]
        fistp dword ptr [g_lisaPerspectiveScratch]
        mov ecx, dword ptr [g_lisaPerspectiveScratch]
        add ebx, dword ptr [g_lisaPerspectiveBaseUv]
        add ecx, dword ptr [g_lisaPerspectiveBaseUv + 4]
        shl eax, 0xc
        mov edx, dword ptr [g_lisaPerspectiveRowWork + 48]
        add eax, dword ptr [g_lisaPerspectiveRowWork + 44]
        sub edx, eax
        mov dword ptr [g_lisaPerspectiveBlockRemainder], edx
        mov edx, dword ptr [g_lisaPerspectiveRowWork + 8]
        jmp perspective_composite_check_blocks
perspective_composite_last_block:
        fiadd dword ptr [g_lisaPerspectiveBlockRemainder]
        jmp short perspective_composite_block_parameters
perspective_composite_full_block:
        fadd dword ptr [g_lisaPerspectiveScale]
perspective_composite_block_parameters:
        mov dword ptr [g_lisaPerspectiveScratch], edx
        mov eax, ebx
        shl eax, 0x10
        and ecx, 0xffff
        or eax, ecx
        mov dword ptr [g_lisaPerspectiveNextPackedUv], eax
        mov eax, edx
        shr eax, 0x10
        and edx, 0xffff
        sub ebx, eax
        sub ecx, edx
        sar ebx, 4
        sar ecx, 4
        shl ebx, 0x10
        and ecx, 0xffff
        or ebx, ecx
        mov edx, dword ptr [g_lisaPerspectiveScratch]
        mov ebp, ebx
        sub dx, bx
        mov ebx, dword ptr [g_lisaPerspectiveTextureContext + 4]
        mov ecx, edx
        fld st(0)
        fld st(0)
        fmul st(0), st(4)
        shr ecx, 0x18
        add edx, ebp
        mov ch, dh
        mov eax, edx
        shr eax, 0x18
        add edx, ebp
        mov ch, byte ptr [esi + ecx]
        mov ah, dh
        mov cl, byte ptr [edi]
        mov ah, byte ptr [esi + eax]
        mov al, byte ptr [edi - 1]
        mov cl, byte ptr [ebx + ecx]
        mov al, byte ptr [ebx + eax]
        mov byte ptr [edi], cl
        mov byte ptr [edi - 1], al
        mov ecx, edx
        shr ecx, 0x18
        add edx, ebp
        mov ch, dh
        mov eax, edx
        shr eax, 0x18
        add edx, ebp
        mov ch, byte ptr [esi + ecx]
        mov ah, dh
        mov cl, byte ptr [edi - 2]
        mov ah, byte ptr [esi + eax]
        mov al, byte ptr [edi - 3]
        mov cl, byte ptr [ebx + ecx]
        mov al, byte ptr [ebx + eax]
        mov byte ptr [edi - 2], cl
        mov byte ptr [edi - 3], al
        mov ecx, edx
        shr ecx, 0x18
        add edx, ebp
        mov ch, dh
        mov eax, edx
        fadd st(0), st(3)
        shr eax, 0x18
        add edx, ebp
        mov ch, byte ptr [esi + ecx]
        mov ah, dh
        mov cl, byte ptr [edi - 4]
        mov ah, byte ptr [esi + eax]
        fdivp st(1), st(0)
        mov al, byte ptr [edi - 5]
        mov cl, byte ptr [ebx + ecx]
        mov al, byte ptr [ebx + eax]
        mov byte ptr [edi - 4], cl
        mov byte ptr [edi - 5], al
        mov ecx, edx
        shr ecx, 0x18
        add edx, ebp
        mov ch, dh
        mov eax, edx
        shr eax, 0x18
        add edx, ebp
        mov ch, byte ptr [esi + ecx]
        mov ah, dh
        mov cl, byte ptr [edi - 6]
        mov ah, byte ptr [esi + eax]
        mov al, byte ptr [edi - 7]
        mov cl, byte ptr [ebx + ecx]
        mov al, byte ptr [ebx + eax]
        mov byte ptr [edi - 6], cl
        mov byte ptr [edi - 7], al
        mov ecx, edx
        shr ecx, 0x18
        add edx, ebp
        mov ch, dh
        mov eax, edx
        shr eax, 0x18
        add edx, ebp
        mov ch, byte ptr [esi + ecx]
        mov ah, dh
        mov cl, byte ptr [edi - 8]
        mov ah, byte ptr [esi + eax]
        fld st(0)
        mov al, byte ptr [edi - 9]
        mov cl, byte ptr [ebx + ecx]
        mov al, byte ptr [ebx + eax]
        mov byte ptr [edi - 8], cl
        mov byte ptr [edi - 9], al
        mov ecx, edx
        shr ecx, 0x18
        add edx, ebp
        mov ch, dh
        mov eax, edx
        shr eax, 0x18
        add edx, ebp
        mov ch, byte ptr [esi + ecx]
        mov ah, dh
        mov cl, byte ptr [edi - 0xa]
        mov ah, byte ptr [esi + eax]
        fmul st(0), st(5)
        mov al, byte ptr [edi - 0xb]
        mov cl, byte ptr [ebx + ecx]
        mov al, byte ptr [ebx + eax]
        mov byte ptr [edi - 0xa], cl
        mov byte ptr [edi - 0xb], al
        mov ecx, edx
        fadd st(0), st(7)
        shr ecx, 0x18
        add edx, ebp
        mov ch, dh
        mov eax, edx
        shr eax, 0x18
        add edx, ebp
        mov ch, byte ptr [esi + ecx]
        mov ah, dh
        mov cl, byte ptr [edi - 0xc]
        mov ah, byte ptr [esi + eax]
        fstp dword ptr [g_lisaPerspectiveScratch]
        mov al, byte ptr [edi - 0xd]
        mov cl, byte ptr [ebx + ecx]
        mov al, byte ptr [ebx + eax]
        mov byte ptr [edi - 0xc], cl
        mov byte ptr [edi - 0xd], al
        mov ecx, edx
        fmul st(0), st(5)
        shr ecx, 0x18
        add edx, ebp
        mov ch, dh
        mov eax, edx
        shr eax, 0x18
        add edx, ebp
        fadd st(0), st(6)
        mov ch, byte ptr [esi + ecx]
        mov ah, dh
        mov cl, byte ptr [edi - 0xe]
        mov ah, byte ptr [esi + eax]
        mov al, byte ptr [edi - 0xf]
        mov edx, dword ptr [g_lisaPerspectiveNextPackedUv]
        mov cl, byte ptr [ebx + ecx]
        mov al, byte ptr [ebx + eax]
        mov byte ptr [edi - 0xe], cl
        mov byte ptr [edi - 0xf], al
        mov ebx, dword ptr [g_lisaPerspectiveScratch]
        add ebx, dword ptr [g_lisaPerspectiveBaseUv]
        fstp dword ptr [g_lisaPerspectiveScratch]
        mov ecx, dword ptr [g_lisaPerspectiveScratch]
        sub edi, 0x10
        add ecx, dword ptr [g_lisaPerspectiveBaseUv + 4]
perspective_composite_check_blocks:
        dec dword ptr [g_lisaPerspectiveBlocks]
        jg perspective_composite_full_block
        je perspective_composite_last_block
        mov dword ptr [g_lisaPerspectiveRowWork + 8], edx
        mov eax, edx
        shr eax, 0x10
        and edx, 0xffff
        and ebx, 0xffff
        and ecx, 0xffff
        sub ebx, eax
        sub ecx, edx
        mov dword ptr [g_lisaPerspectiveRowProgress + 4], ebx
        mov dword ptr [g_lisaPerspectiveRowProgress + 8], ecx
        mov ecx, dword ptr [g_lisaPerspectiveRowProgress]
        cmp ecx, 0
        je short perspective_composite_row_done
        mov ebx, offset g_lisaPerspectiveReciprocals
        fild dword ptr [g_lisaPerspectiveRowProgress + 4]
        fmul dword ptr [ebx + ecx*4]
        fild dword ptr [g_lisaPerspectiveRowProgress + 8]
        fmul dword ptr [ebx + ecx*4]
        sub edi, ecx
        fxch st(1)
        fistp dword ptr [g_lisaPerspectiveScratch]
        mov esi, dword ptr [g_lisaPerspectiveRowWork + 20]
        mov ebx, dword ptr [g_lisaPerspectiveScratch]
        fistp dword ptr [g_lisaPerspectiveScratch]
        shl ebx, 0x10
        mov edx, dword ptr [g_lisaPerspectiveScratch]
        and edx, 0xffff
        mov ebp, ebx
        or ebp, edx
        mov edx, dword ptr [g_lisaPerspectiveRowWork + 8]
        mov ebx, dword ptr [g_lisaPerspectiveTextureContext + 4]
perspective_composite_tail_pixel:
        mov eax, edx
        shr eax, 0x18
        mov ah, dh
        mov ah, byte ptr [esi + eax]
        mov al, byte ptr [edi + ecx]
        add edx, ebp
        mov al, byte ptr [ebx + eax]
        mov byte ptr [edi + ecx], al
        dec ecx
        jg short perspective_composite_tail_pixel
perspective_composite_row_done:
        fwait
        fninit
        fldcw word ptr [g_lisaSavedControlWord]
        fwait
        jmp Lisa_DrawPerspectiveRows + LISA_PERSPECTIVE_ROW_ADVANCE
/* Short composited conversion is FISTP; both final FSTP stores stay live. */
perspective_composite_short_span:
        fild dword ptr [g_lisaPerspectiveRoundingBias]
        cmp ecx, 0
        je short perspective_composite_row_done
        fild dword ptr [g_lisaPerspectiveRowWork + 48]
        fld st(0)
        fmul dword ptr [g_lisaPerspectiveRowWork + 84]
        fadd dword ptr [g_lisaPerspectiveRowWork + 80]
        fdivp st(1), st(0)
        cmp eax, dword ptr [esi + ebx]
        fild dword ptr [g_lisaPerspectiveRowProgress + 4]
        fmul st(0), st(1)
        fild dword ptr [g_lisaPerspectiveRowProgress + 8]
        fmul st(0), st(2)
        fxch st(1)
        fistp dword ptr [g_lisaPerspectiveRowProgress + 4]
        fistp dword ptr [g_lisaPerspectiveRowProgress + 8]
        mov ebx, dword ptr [g_lisaPerspectiveBaseUv]
        sub ebx, dword ptr [g_lisaPerspectiveStartUv]
        add dword ptr [g_lisaPerspectiveRowProgress + 4], ebx
        mov ebx, dword ptr [g_lisaPerspectiveBaseUv + 4]
        sub ebx, dword ptr [g_lisaPerspectiveStartUv + 4]
        add dword ptr [g_lisaPerspectiveRowProgress + 8], ebx
        mov ebx, offset g_lisaPerspectiveReciprocals
        fild dword ptr [g_lisaPerspectiveRowProgress + 4]
        fild dword ptr [g_lisaPerspectiveRowProgress + 8]
        fxch st(1)
        fmul dword ptr [ebx + ecx*4]
        fxch st(1)
        fmul dword ptr [ebx + ecx*4]
        fxch st(1)
        fistp dword ptr [g_lisaPerspectiveScratch]
        mov ebx, dword ptr [g_lisaPerspectiveScratch]
        fistp dword ptr [g_lisaPerspectiveScratch]
        shl ebx, 0x10
        mov edx, dword ptr [g_lisaPerspectiveScratch]
        and edx, 0xffff
        mov ebp, ebx
        or ebp, edx
        mov edx, dword ptr [g_lisaPerspectiveRowWork + 8]
        mov ebx, dword ptr [g_lisaPerspectiveRowWork + 20]
        fstp dword ptr [g_lisaPerspectiveScratch]
        fstp dword ptr [g_lisaPerspectiveScratch]
        mov ebx, dword ptr [g_lisaPerspectiveTextureContext + 4]
        mov esi, dword ptr [g_lisaPerspectiveRowWork + 20]
        sub edi, ecx
        jmp perspective_composite_tail_pixel
    }
}
#undef LISA_PERSPECTIVE_ROW_ADVANCE
#undef LISA_PERSPECTIVE_COMPOSITE_ENTRY

/* @original Lisa_DrawPerspectiveTrianglePhases (IGN_WIN.EXE @ 0x00451470, original source unknown)
 * @fidelity ADAPTED
 * @deviation DEV-007
 */
void Lisa_DrawPerspectiveTrianglePhases(void)
{
    volatile LisaRasterPerspectiveClipWork *clip = &g_lisaPerspectiveClipWork;
    volatile LisaRasterPerspectiveEdgeSetup *edge = &g_lisaPerspectiveEdgeSetup;
    const volatile LisaRasterPerspectiveSortWork *sorted = &g_lisaPerspectiveSortWork;
    volatile LisaRasterPerspectiveRowProgress *progress = &g_lisaPerspectiveRowProgress;
    volatile LisaRasterPerspectiveShortEdge *short_edge = &g_lisaPerspectiveShortEdge;
    volatile LisaRasterPerspectiveGradientWork *gradient = &g_lisaPerspectiveGradientWork;
    const volatile LisaRasterPerspectiveLowerGradients *lower = &g_lisaPerspectiveLowerGradients;
    uint32_t top_skip, bottom_skip, upper_length, lower_length, value, short_y, long_y;

    value = sorted->vertices[0].y8_8;
    top_skip = (uint32_t)g_lisaRasterClipTopBound - value;
    clip->top_skip8_8 = top_skip;
    if ((int32_t)top_skip < 0) top_skip = 0;
    bottom_skip = sorted->vertices[2].y8_8;
    bottom_skip -= (uint32_t)g_lisaRasterClipBottomBound;
    clip->bottom_skip8_8 = bottom_skip;
    if ((int32_t)bottom_skip < 0) bottom_skip = 0;
    upper_length = edge->upper_delta_y8_8;
    if ((int32_t)upper_length <= (int32_t)top_skip) {
        lower_length = edge->lower_delta_y8_8;
        goto perspective_lower_phase;
    }
    value = edge->upper_rows;
    lower_length = edge->lower_delta_y8_8;
    if (value == 0) goto perspective_lower_phase;
    if ((int32_t)lower_length < (int32_t)bottom_skip) {
        upper_length -= bottom_skip;
        upper_length += lower_length;
    }
    clip->top_skip8_8 = top_skip;
    if (top_skip == 0) {
        top_skip = 0x100u;
        value = sorted->vertices[0].y8_8;
        top_skip -= value & 0xffu;
    } else {
        clip->top_skip8_8 = top_skip;
        top_skip += 0x100u;
    }
    clip->bottom_skip8_8 = bottom_skip;
    edge->upper_delta_y8_8 = upper_length;
    progress->long_y8_8 = top_skip;
    g_lisaPerspectiveShortY = top_skip;
    __asm {
        fild dword ptr g_lisaPerspectiveShortY
        fild dword ptr g_lisaPerspectiveShortY
        fxch st(1)
        fmul dword ptr g_lisaPerspectiveUpperEdgeScale
        fxch st(1)
        fmul g_lisaPerspectiveLongEdgeScale
    }
    value = sorted->vertices[0].x8_8;
    __asm {
        fxch st(1)
        fstp g_lisaPerspectiveShortFraction
        fstp dword ptr [g_lisaPerspectiveRowProgress + 14h]
    }
    short_edge->x8_8 = value;
    value = sorted->vertices[0].y8_8;
    short_edge->y8_8 = value;
    value = sorted->vertices[0].depth_word;
    short_edge->depth_word = value;
    progress->last_y8_8 = upper_length;
    value = sorted->vertices[0].u_word;
    short_edge->u_word = value;
    value = sorted->vertices[0].v_word;
    short_edge->v_word = value;
    if ((int32_t)lower_length > (int32_t)bottom_skip) {
        upper_length--;
        progress->last_y8_8 = upper_length;
    }
    /* Native rows clobber private EBX/ESI/EDI; retain this C phase's locals. */
    __asm {
        pushad
        call Lisa_DrawPerspectiveRows
        popad
    }
    bottom_skip = clip->bottom_skip8_8;
    top_skip = clip->top_skip8_8;
    upper_length = edge->upper_delta_y8_8;
    lower_length = edge->lower_delta_y8_8;

perspective_lower_phase:
    clip->bottom_skip8_8 = bottom_skip;
    clip->top_skip8_8 = top_skip;
    if ((int32_t)lower_length < (int32_t)bottom_skip) return;
    value = edge->lower_rows;
    if (value == 0) return;
    g_lisaPerspectiveUpperEdgeScale.bits = lower->length_scale.bits;
    short_y = 0x100u;
    value = sorted->vertices[1].y8_8;
    short_y -= value & 0xffu;
    g_lisaPerspectiveShortY = short_y;
    if (short_y == 0x100u) short_y = 0;
    long_y = upper_length + short_y;
    clip->top_skip8_8 = top_skip;
    g_lisaPerspectiveShortY = short_y;
    progress->long_y8_8 = long_y;
    if ((int32_t)upper_length < (int32_t)top_skip) {
        short_y = top_skip - upper_length;
        long_y = top_skip + 0x100u;
        short_y += 0x100u;
    }
    clip->bottom_skip8_8 = bottom_skip;
    progress->long_y8_8 = long_y;
    __asm fild dword ptr [g_lisaPerspectiveRowProgress + 10h]
    lower_length -= bottom_skip;
    g_lisaPerspectiveShortY = short_y;
    __asm {
        fild dword ptr g_lisaPerspectiveShortY
        fxch st(1)
        fmul g_lisaPerspectiveLongEdgeScale
        fxch st(1)
        fmul dword ptr [g_lisaPerspectiveLowerGradients + 4]
    }
    value = sorted->vertices[1].x8_8;
    edge->lower_delta_y8_8 = lower_length;
    __asm {
        fxch st(1)
        fstp dword ptr [g_lisaPerspectiveRowProgress + 14h]
        fstp g_lisaPerspectiveShortFraction
    }
    short_edge->x8_8 = value;
    value = sorted->vertices[1].y8_8;
    short_edge->y8_8 = value;
    value = sorted->vertices[1].depth_word;
    short_edge->depth_word = value;
    value = sorted->vertices[1].u_word;
    short_edge->u_word = value;
    gradient->upper_x_slope.bits = lower->x_slope.bits;
    value = sorted->vertices[1].v_word;
    short_edge->v_word = value;
    gradient->upper_u_delta = edge->lower_u_delta;
    gradient->upper_v_delta = edge->lower_v_delta;
    gradient->upper_z_delta = edge->lower_z_delta;
    gradient->upper_depth_length.bits = lower->depth_length.bits;
    gradient->upper_depth_delta.bits = lower->depth_delta.bits;
    edge->upper_delta_y8_8 = lower_length;
    progress->last_y8_8 = lower_length;
    /* Native rows clobber private EBX/ESI/EDI; retain this C phase's locals. */
    __asm {
        pushad
        call Lisa_DrawPerspectiveRows
        popad
    }
}

/* @original Lisa_DrawRasterPerspectiveTriangle (IGN_WIN.EXE @ 0x004516F0, original source unknown)
 * @fidelity ADAPTED
 * @deviation DEV-007
 */
void Lisa_DrawRasterPerspectiveTriangle(const LisaRasterPerspectiveTriangleCommand *command)
{
    const volatile LisaRasterPerspectiveTriangleCommand *packet = command;
    const volatile LisaRasterPerspectiveCompositedTriangleCommand *composited;
    g_lisaPerspectiveTextureContext.flags = 0;
    if (packet->opcode == 21u) {
        g_lisaPerspectiveTextureContext.flags = 1;
        composited = (const volatile LisaRasterPerspectiveCompositedTriangleCommand *)(uintptr_t)command;
        g_lisaPerspectiveTextureContext.lookup = (uint8_t *)(uintptr_t)composited->lookup_word;
    }
    g_lisaPerspectiveTextureContext.page = (uint8_t *)(uintptr_t)packet->material_word;
    Lisa_SortPerspectiveTriangle(command);
    Lisa_InitPerspectiveGradients();
    /* Original final JMP becomes a normal C89 child call/return. */
    Lisa_DrawPerspectiveTrianglePhases();
}

#undef LISA_PERSPECTIVE_SAR4
#undef LISA_PERSPECTIVE_BLOCK_INDEX

#undef LISA_TRI_HALF_SIGNED
#undef LISA_TRI_RECIP
#undef LISA_TRI_RECIP_PREVIOUS
#undef LISA_DRAW_SHADED_TRIANGLE_ROWS
#undef LISA_ATTR_SIGNED_DIVIDE

#undef LISA_LOOKUP_SAR8
#undef LISA_LOOKUP_SAR16

#undef LISA_DIVIDE_EDGE_STEP
#undef LISA_SIGNED_WORD_GREATER
#undef LISA_SIGNED_WORD_GREATER_EQUAL
#undef LISA_SIGNED_WORD_LESS
#undef LISA_CLIP_PRODUCT_HIGH
#undef LISA_RAISE_INTEGER_DIVIDE_FAULT

/* @original Lisa_ClearRasterCommand (IGN_WIN.EXE @ 0x00454548, original source unknown)
 * ESI supplies the packet; EDI remains the live list cursor. The block
 * loop starts unconditionally, including when its count is zero. */
__declspec(naked)
void Lisa_ClearRasterCommand(const LisaRasterClearCommand *command)
{
    enum { CLEAR_COLOR = offsetof(LisaRasterClearCommand, color_index_word) };
    __asm {
        mov eax, g_lisaRasterCommandClip.bottom
        sub eax, g_lisaRasterCommandClip.top
        inc eax
        mov g_lisaRasterClearWork.rows, eax
        mov eax, g_lisaRasterCommandClip.right
        sub eax, g_lisaRasterCommandClip.left
        inc eax
        mov ebx, g_lisaRasterizerWidth
        sub ebx, eax
        mov g_lisaRasterClearWork.row_skip, ebx
        mov ebx, eax
        shr eax, 4
        mov g_lisaRasterClearWork.block_columns, eax
        and ebx, 15
        mov g_lisaRasterClearWork.tail_pixels, ebx
        mov eax, g_lisaRasterCommandClip.top
        imul eax, g_lisaRasterizerWidth
        add eax, g_lisaRasterCommandClip.left
        add eax, g_lisaRasterCommandFrame
        mov ecx, [esi]LisaRasterClearCommand.shading_word
        shr ecx, 8
        mov ch, byte ptr [esi + CLEAR_COLOR]
        add ecx, g_lisaRasterCommandLookup
        mov bl, [ecx]
        mov bh, [ecx]
        shl ebx, 16
        mov bl, [ecx]
        mov bh, [ecx]
    clear_row:
        mov edx, g_lisaRasterClearWork.block_columns
    clear_block:
        mov [eax], ebx
        mov [eax+4], ebx
        mov [eax+8], ebx
        mov [eax+12], ebx
        add eax, 16
        dec edx
        jne short clear_block
        cmp g_lisaRasterClearWork.tail_pixels, 0
        je short end_row
        mov edx, g_lisaRasterClearWork.tail_pixels
    clear_pixel:
        mov [eax], bl
        inc eax
        dec edx
        jne short clear_pixel
    end_row:
        add eax, g_lisaRasterClearWork.row_skip
        add esi, g_lisaRasterClearWork.row_skip
        add esi, g_lisaRasterClearWork.row_skip
        dec g_lisaRasterClearWork.rows
        jne short clear_row
        jmp Lisa_ExecuteRasterCommands + LISA_PACKET_LOOP_OFFSET
    }
}

#undef LISA_PACKET_LOOP_OFFSET

/* @original Lisa_ExecuteRasterCommands (IGN_WIN.EXE @ 0x0044F0E9, original source unknown)
 * @fidelity ADAPTED
 * @deviation DEV-007
 * @deviation DEV-009
 */
__declspec(naked)
int32_t Lisa_ExecuteRasterCommands(void)
{
    /* ESI carries the context, then the packet. EDI carries the next list
     * slot. PUSHAD remains live across every indirect threaded transfer. */
    __asm {
        pushad
        mov g_lisaRasterActiveContext, esi
        mov edi, [esi]MenuRasterContext.command_list
        mov g_lisaRasterInitialList, edi
        mov eax, [esi]MenuRasterContext.framebuffer
        mov ebx, [esi]MenuRasterContext.lookup
        mov g_lisaRasterCommandFrame, eax
        mov g_lisaRasterCommandLookup, ebx
        mov eax, [esi]MenuRasterContext.left
        mov ebx, [esi]MenuRasterContext.top
        mov g_lisaRasterCommandClip.left, eax
        mov g_lisaRasterCommandClip.top, ebx
        mov g_lisaRasterClipLeftBound, eax
        shl eax, 8
        mov g_lisaRasterClipTopRow, ebx
        shl ebx, 8
        mov g_lisaRasterPointClip.left8_8, eax
        mov g_lisaRasterPointClip.top8_8, ebx
        mov g_lisaRasterClipLeftFixed, eax
        mov g_lisaRasterClipTopBound, ebx
        mov eax, [esi]MenuRasterContext.right
        mov ebx, [esi]MenuRasterContext.bottom
        mov g_lisaRasterCommandClip.right, eax
        mov g_lisaRasterCommandClip.bottom, ebx
        inc eax
        inc ebx
        mov g_lisaRasterClipRightEnd, eax
        shl eax, 8
        mov g_lisaRasterClipBottomRow, ebx
        mov g_lisaRasterClipRightBound, eax
        dec eax
        shl ebx, 8
        mov g_lisaRasterPointClip.right8_8, eax
        mov g_lisaRasterClipBottomBound, ebx
        dec ebx
        mov g_lisaRasterPointClip.bottom8_8, ebx
    next_command:
        mov esi, [edi]
        mov g_lisaRasterActiveCommand, esi
        add edi, 4
        cmp esi, 0
        je short list_finished
        mov eax, [esi]
        jmp dword ptr g_lisaRasterCommandDispatch[eax*4]
    list_finished:
        popad
        xor eax, eax
        ret
    invalid_command:
        popad
        mov eax, -1
        ret
    draw_quad:
        call Lisa_DrawRasterTransformedQuad
        jmp next_command
    draw_textured:
        push edi
        mov eax, esi
        push esi
        call Lisa_DrawRasterTexturedTriangle
        pop eax
        pop edi
        jmp next_command
    draw_wrapped:
        push edi
        mov eax, esi
        push esi
        call Lisa_DrawRasterWrappedUvTriangle
        pop eax
        pop edi
        jmp next_command
    draw_composited:
        push edi
        mov eax, esi
        push esi
        call Lisa_DrawRasterCompositedTriangle
        pop eax
        pop edi
        jmp next_command
    draw_lookup_triangle:
        call Lisa_DrawRasterLookupTriangle
        jmp next_command
    draw_perspective:
        push edi
        mov eax, esi
        push esi
        call Lisa_DrawRasterPerspectiveTriangle
        pop eax
        pop edi
        jmp next_command
    draw_flat_triangle:
        push esi
        call Lisa_DrawRasterFlatTriangle
        pop eax
        jmp next_command
    draw_shaded_triangle:
        push esi
        call Lisa_DrawRasterShadedTriangle
        pop eax
        jmp next_command
    }
}


typedef char Lisa_CameraPosition0[(offsetof(LisaCamera, position) == 0) ? 1 : -1];
typedef char Lisa_CameraRotation24[(offsetof(LisaCamera, rotation) == 0x18) ? 1 : -1];
typedef char Lisa_CameraTargetRoll124[(offsetof(LisaCamera, target_roll) == 0x7c) ? 1 : -1];

const double g_lisaOrientationToTenths = 572.957795130822;
const double g_lisaOrientationAngle2700 = 2700.0;
const double g_lisaOrientationAngle900 = 900.0;
const double g_lisaOrientationAngle1800 = 1800.0;

/* @original Lisa_UpdateCameraOrientation (IGN_WIN.EXE @ 0x00448990, original source unknown)
 * @fidelity EXACT
 */
#pragma optimize("", on)
#pragma optimize("s", on)
__declspec(naked)
int32_t Lisa_UpdateCameraOrientation(void)
{
    __asm {
        sub esp, 8
        push ebx
        push esi
        push edi
        mov esi, dword ptr [g_lisaCamera]
        push ebp
        fild dword ptr [esi + 0x70]
        fsub qword ptr [esi]
        fld st(0)
        call _ftol
        mov edi, eax
        mov eax, dword ptr [esi + 0x74]
        neg eax
        mov dword ptr [esp + 0x10], eax
        fild dword ptr [esp + 0x10]
        fadd qword ptr [esi + 8]
        call _ftol
        fild dword ptr [esi + 0x78]
        mov ebp, eax
        fsub qword ptr [esi + 0x10]
        fld st(0)
        call _ftol
        fmul st(0), st(0)
        fxch st(1)
        fmul st(0), st(0)
        mov ebx, eax
        test ebp, ebp
        faddp st(1), st(0)
        fsqrt
        fstp dword ptr [esp + 0x14]
        jle short loc_08a
        mov eax, dword ptr [esp + 0x14]
        test eax, eax
        jle short loc_088
        fld1
        mov dword ptr [esp + 0x10], ebp
        fild dword ptr [esp + 0x10]
        fdiv dword ptr [esp + 0x14]
        fxch st(1)
        fpatan
        fmul qword ptr [g_lisaOrientationToTenths]
        call _ftol
        mov dword ptr [esp + 0x10], eax
        fild dword ptr [esp + 0x10]
        fstp qword ptr [esi + 0x18]
        jmp select_horizontal_quadrant
    loc_088:
        test ebp, ebp
    loc_08a:
        jge short loc_0c6
        mov eax, dword ptr [esp + 0x14]
        test eax, eax
        jle short loc_0c6
        fld1
        neg ebp
        mov dword ptr [esp + 0x10], ebp
        fild dword ptr [esp + 0x10]
        fdivr dword ptr [esp + 0x14]
        fxch st(1)
        fpatan
        fmul qword ptr [g_lisaOrientationToTenths]
        fadd qword ptr [g_lisaOrientationAngle2700]
        call _ftol
        mov dword ptr [esp + 0x10], eax
        fild dword ptr [esp + 0x10]
        fstp qword ptr [esi + 0x18]
        jmp short select_horizontal_quadrant
    loc_0c6:
        xor eax, eax
        test ebp, ebp
        jne short loc_0d4
        mov dword ptr [esi + 0x18], eax
        mov dword ptr [esi + 0x1c], eax
        jmp short select_horizontal_quadrant
    loc_0d4:
        xor eax, eax
        test ebp, ebp
        jne short loc_0f0
        mov ecx, dword ptr [esp + 0x14]
        test ecx, 0x7fffffff
        jne short loc_0ee
        mov dword ptr [esi + 0x18], eax
        mov dword ptr [esi + 0x1c], eax
        jmp short select_horizontal_quadrant
    loc_0ee:
        test ebp, ebp
    loc_0f0:
        jge short loc_10d
        mov eax, dword ptr [esp + 0x14]
        test eax, 0x7fffffff
        jne short loc_10d
        mov dword ptr [esi + 0x18], 0
        mov dword ptr [esi + 0x1c], 0x40a51800
        jmp short select_horizontal_quadrant
    loc_10d:
        test ebp, ebp
        jle short select_horizontal_quadrant
        mov eax, dword ptr [esp + 0x14]
        test eax, 0x7fffffff
        jne short select_horizontal_quadrant
        mov dword ptr [esi + 0x18], 0
        mov dword ptr [esi + 0x1c], 0x408c2000
    select_horizontal_quadrant:
        test edi, edi
        jle short loc_165
        test ebx, ebx
        jle short loc_167
        fld1
        mov dword ptr [esp + 0x10], edi
        fild dword ptr [esp + 0x10]
        mov dword ptr [esp + 0x10], ebx
        fild dword ptr [esp + 0x10]
        fdivp st(1), st(0)
        fxch st(1)
        fpatan
        fmul qword ptr [g_lisaOrientationToTenths]
        call _ftol
        mov dword ptr [esp + 0x10], eax
        fild dword ptr [esp + 0x10]
        fstp qword ptr [esi + 0x20]
        jmp store_target_roll
    loc_165:
        test ebx, ebx
    loc_167:
        jge short loc_1a8
        test edi, edi
        jle short loc_1aa
        fld1
        neg ebx
        mov dword ptr [esp + 0x10], ebx
        fild dword ptr [esp + 0x10]
        mov dword ptr [esp + 0x10], edi
        fild dword ptr [esp + 0x10]
        fdivp st(1), st(0)
        fxch st(1)
        fpatan
        fmul qword ptr [g_lisaOrientationToTenths]
        fadd qword ptr [g_lisaOrientationAngle900]
        call _ftol
        mov dword ptr [esp + 0x10], eax
        fild dword ptr [esp + 0x10]
        fstp qword ptr [esi + 0x20]
        jmp store_target_roll
    loc_1a8:
        test edi, edi
    loc_1aa:
        jge short loc_1e9
        test ebx, ebx
        jge short loc_1eb
        fld1
        mov dword ptr [esp + 0x10], edi
        fild dword ptr [esp + 0x10]
        mov dword ptr [esp + 0x10], ebx
        fild dword ptr [esp + 0x10]
        fdivp st(1), st(0)
        fxch st(1)
        fpatan
        fmul qword ptr [g_lisaOrientationToTenths]
        fadd qword ptr [g_lisaOrientationAngle1800]
        call _ftol
        mov dword ptr [esp + 0x10], eax
        fild dword ptr [esp + 0x10]
        fstp qword ptr [esi + 0x20]
        jmp store_target_roll
    loc_1e9:
        test ebx, ebx
    loc_1eb:
        jle short loc_229
        test edi, edi
        jge short loc_229
        fld1
        neg edi
        mov dword ptr [esp + 0x10], ebx
        fild dword ptr [esp + 0x10]
        mov dword ptr [esp + 0x10], edi
        fild dword ptr [esp + 0x10]
        fdivp st(1), st(0)
        fxch st(1)
        fpatan
        fmul qword ptr [g_lisaOrientationToTenths]
        fadd qword ptr [g_lisaOrientationAngle2700]
        call _ftol
        mov dword ptr [esp + 0x10], eax
        fild dword ptr [esp + 0x10]
        fstp qword ptr [esi + 0x20]
        jmp short store_target_roll
    loc_229:
        xor eax, eax
        test edi, edi
        jne short loc_253
        test ebx, ebx
        jle short loc_23b
        mov dword ptr [esi + 0x20], eax
        mov dword ptr [esi + 0x24], eax
        jmp short store_target_roll
    loc_23b:
        test edi, edi
        jne short loc_253
        test ebx, ebx
        jge short loc_255
        mov dword ptr [esi + 0x20], 0
        mov dword ptr [esi + 0x24], 0x409c2000
        jmp short store_target_roll
    loc_253:
        test ebx, ebx
    loc_255:
        jne short loc_26b
        test edi, edi
        jle short loc_26b
        mov dword ptr [esi + 0x20], 0
        mov dword ptr [esi + 0x24], 0x408c2000
        jmp short store_target_roll
    loc_26b:
        test ebx, ebx
        jne short store_target_roll
        test edi, edi
        jge short store_target_roll
        mov dword ptr [esi + 0x20], 0
        mov dword ptr [esi + 0x24], 0x40a51800
    store_target_roll:
        fild dword ptr [esi + 0x7c]
        xor eax, eax
        pop ebp
        pop edi
        fstp qword ptr [esi + 0x28]
        pop esi
        pop ebx
        add esp, 8
        ret
    }
}


volatile int32_t g_lisaSceneOrientationMask = 0;        /* VA0049C9A8 */

#define LISA_SCENE_ADD(a, b) ((int32_t)((uint32_t)(a) + (uint32_t)(b)))
#define LISA_SCENE_SUB(a, b) ((int32_t)((uint32_t)(a) - (uint32_t)(b)))
#define LISA_SCENE_MUL(a, b) ((int32_t)((uint32_t)(a) * (uint32_t)(b)))

const double g_lisaSceneAngleScale = -0.0017453292519943333;
const double g_lisaSceneScale1024 = 1024.0;
const double g_lisaSceneScale262144 = 262144.0;
const double g_lisaSceneScale4096 = 4096.0;
const double g_lisaSceneScale256 = 256.0;

/* @original Lisa_TransformObjectVertices (IGN_WIN.EXE @ 0x0044A900, original source unknown)
 * @fidelity EXACT
 * Native x87 and integer schedule. See windows_lisa_scene_pipeline.md.
 */
__declspec(naked)
int32_t Lisa_TransformObjectVertices(int32_t x, int32_t y, int32_t z,
                                     volatile LisaSpatialObject *object,
                                     const volatile LisaObjectMesh *mesh)
{
    __asm {
        sub esp, 0x5c
        push ebx
        push esi
        mov esi, dword ptr [esp + 0x70]
        push edi
        push ebp
        mov edi, dword ptr [g_lisaSceneTranslationMatrix+8]
        mov eax, dword ptr [g_lisaSceneTranslationMatrix+4]
        mov edx, dword ptr [esp + 0x74]
        imul edi, esi
        imul eax, edx
        add edi, eax
        mov ecx, dword ptr [esp + 0x70]
        mov eax, dword ptr [g_lisaSceneTranslationMatrix]
        mov ebx, dword ptr [g_lisaSceneOriginX]
        imul eax, ecx
        add edi, eax
        mov eax, dword ptr [g_lisaSceneTranslationMatrix+16]
        sub edi, ebx
        mov dword ptr [esp + 0x60], edi
        mov edi, dword ptr [g_lisaSceneTranslationMatrix+20]
        imul eax, edx
        imul edi, esi
        add edi, eax
        mov ebx, dword ptr [g_lisaSceneOriginY]
        mov eax, dword ptr [g_lisaSceneTranslationMatrix+12]
        imul eax, ecx
        add edi, eax
        mov eax, dword ptr [g_lisaSceneTranslationMatrix+28]
        sub edi, ebx
        mov dword ptr [esp + 0x64], edi
        mov edi, dword ptr [g_lisaSceneTranslationMatrix+32]
        imul eax, edx
        imul edi, esi
        add edi, eax
        mov eax, dword ptr [g_lisaSceneTranslationMatrix+24]
        imul eax, ecx
        add edi, eax
        mov ecx, dword ptr [g_lisaSceneOriginZ]
        sub edi, ecx
        mov ecx, dword ptr [esp + 0x7c]
        mov si, word ptr [ecx + 0x1a]
        mov dword ptr [esp + 0x68], edi
        mov di, word ptr [ecx + 0x18]
        mov bx, word ptr [ecx + 0x1c]
        mov ax, di
        or ax, si
        or ax, bx
        movsx edx, ax
        cmp edx, 0xe10
        jbe object_load_angles
        test di, di
        jge short object_wrap_negative_yaw
        mov ax, 0xe0f
        sub ax, di
        mov bp, 0xe10
        sub dx, dx
        div bp
        imul ax, bp
        add ax, di
        mov word ptr [ecx + 0x18], ax
object_wrap_negative_yaw:
        test si, si
        jge short object_wrap_negative_roll
        mov ax, 0xe0f
        sub ax, si
        mov di, 0xe10
        sub dx, dx
        div di
        imul ax, di
        add ax, si
        mov word ptr [ecx + 0x1a], ax
object_wrap_negative_roll:
        test bx, bx
        jge short object_wrap_pitch_upper
        mov ax, 0xe0f
        sub ax, bx
        mov si, 0xe10
        sub dx, dx
        div si
        imul ax, si
        add ax, bx
        mov word ptr [ecx + 0x1c], ax
object_wrap_pitch_upper:
        mov si, word ptr [ecx + 0x18]
        cmp si, 0xe10
        jle short object_wrap_yaw_upper
        mov di, 0xe10
        lea eax, [esi - 1]
        sub dx, dx
        div di
        imul ax, ax, 0xf1f0
        add ax, si
        mov word ptr [ecx + 0x18], ax
object_wrap_yaw_upper:
        mov si, word ptr [ecx + 0x1a]
        cmp si, 0xe10
        jle short object_wrap_roll_upper
        mov di, 0xe10
        lea eax, [esi - 1]
        sub dx, dx
        div di
        imul ax, ax, 0xf1f0
        add ax, si
        mov word ptr [ecx + 0x1a], ax
object_wrap_roll_upper:
        mov si, word ptr [ecx + 0x1c]
        cmp si, 0xe10
        jle short object_load_angles
        mov di, 0xe10
        lea eax, [esi - 1]
        sub dx, dx
        div di
        imul ax, ax, 0xf1f0
        add ax, si
        mov word ptr [ecx + 0x1c], ax
object_load_angles:
        movsx eax, word ptr [ecx + 0x18]
        movsx ebx, word ptr [ecx + 0x1a]
        lea edx, [eax*4]
        mov edi, dword ptr [g_lisaCosineBacking]
        mov eax, edi
        lea esi, [ebx*4]
        movsx ecx, word ptr [ecx + 0x1c]
        sub eax, edx
        nop
        lea ebx, [ecx*4]
        mov ecx, dword ptr [g_lisaSineBacking]
        fld dword ptr [eax + 0x5460]
        mov eax, edi
        sub eax, esi
        fld dword ptr [eax + 0x5460]
        fld dword ptr [ebx + edi + 0x1c20]
        mov eax, ecx
        sub eax, edx
        fld dword ptr [eax + 0x5460]
        mov eax, ecx
        mov ecx, dword ptr [ebx + ecx + 0x1c20]
        sub eax, esi
        mov dword ptr [esp + 0x10], ecx
        fld dword ptr [eax + 0x5460]
        fld st(1)
        fmul st(0), st(1)
        fld st(4)
        fmul st(0), st(4)
        fxch st(1)
        fstp dword ptr [esp + 0x3c]
        fld dword ptr [esp + 0x10]
        fmul dword ptr [esp + 0x3c]
        faddp st(1), st(0)
        fld dword ptr [esp + 0x3c]
        fmul st(0), st(4)
        fxch st(1)
        fstp dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x10]
        fmul st(0), st(5)
        fsubp st(1), st(0)
        fld st(5)
        fmul st(0), st(2)
        fxch st(1)
        fstp dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x20]
        fld dword ptr [esp + 0x10]
        fmul st(0), st(5)
        fld st(5)
        fmul st(0), st(4)
        fxch st(1)
        fchs
        fxch st(1)
        fchs
        fxch st(1)
        fstp dword ptr [esp + 0x24]
        fstp dword ptr [esp + 0x28]
        fld st(1)
        fmul st(0), st(4)
        fld st(1)
        fmul st(0), st(4)
        fxch st(1)
        fst dword ptr [esp + 0x3c]
        fmul dword ptr [esp + 0x10]
        fxch st(2)
        fmul dword ptr [esp + 0x10]
        fxch st(1)
        fsubp st(2), st(0)
        fxch st(5)
        fmul st(0), st(4)
        fld dword ptr [esp + 0x3c]
        fmul st(0), st(4)
        fxch st(2)
        fstp dword ptr [esp + 0x30]
        fxch st(1)
        faddp st(5), st(0)
        fxch st(4)
        fstp dword ptr [esp + 0x34]
        fxch st(3)
        fstp dword ptr [esp + 0x38]
        fld dword ptr [esp + 0x30]
        fmul dword ptr [g_lisaSceneCameraMatrix+8]
        fld dword ptr [esp + 0x24]
        fmul dword ptr [g_lisaSceneCameraMatrix+4]
        fld dword ptr [esp + 0x18]
        fmul dword ptr [g_lisaSceneCameraMatrix]
        fxch st(1)
        faddp st(2), st(0)
        faddp st(1), st(0)
        call _ftol
        mov dword ptr [esp + 0x3c], eax
        fld dword ptr [esp + 0x34]
        fmul dword ptr [g_lisaSceneCameraMatrix+8]
        fld dword ptr [esp + 0x28]
        fmul dword ptr [g_lisaSceneCameraMatrix+4]
        fld dword ptr [esp + 0x1c]
        fmul dword ptr [g_lisaSceneCameraMatrix]
        fxch st(1)
        faddp st(2), st(0)
        faddp st(1), st(0)
        call _ftol
        mov dword ptr [esp + 0x40], eax
        fld dword ptr [esp + 0x38]
        fmul dword ptr [g_lisaSceneCameraMatrix+8]
        fld dword ptr [esp + 0x20]
        fmul dword ptr [g_lisaSceneCameraMatrix]
        fld dword ptr [g_lisaSceneCameraMatrix+4]
        fmul st(0), st(5)
        fxch st(1)
        faddp st(2), st(0)
        faddp st(1), st(0)
        call _ftol
        mov dword ptr [esp + 0x44], eax
        fld dword ptr [esp + 0x30]
        fmul dword ptr [g_lisaSceneCameraMatrix+20]
        fld dword ptr [esp + 0x24]
        fmul dword ptr [g_lisaSceneCameraMatrix+16]
        fld dword ptr [esp + 0x18]
        fmul dword ptr [g_lisaSceneCameraMatrix+12]
        fxch st(1)
        faddp st(2), st(0)
        faddp st(1), st(0)
        call _ftol
        mov dword ptr [esp + 0x48], eax
        fld dword ptr [esp + 0x34]
        fmul dword ptr [g_lisaSceneCameraMatrix+20]
        fld dword ptr [esp + 0x1c]
        fmul dword ptr [g_lisaSceneCameraMatrix+12]
        fld dword ptr [esp + 0x28]
        fmul dword ptr [g_lisaSceneCameraMatrix+16]
        fxch st(1)
        faddp st(2), st(0)
        faddp st(1), st(0)
        call _ftol
        mov dword ptr [esp + 0x4c], eax
        fld dword ptr [esp + 0x38]
        fmul dword ptr [g_lisaSceneCameraMatrix+20]
        fld dword ptr [esp + 0x20]
        fmul dword ptr [g_lisaSceneCameraMatrix+12]
        fld dword ptr [g_lisaSceneCameraMatrix+16]
        fmul st(0), st(5)
        fxch st(1)
        faddp st(2), st(0)
        faddp st(1), st(0)
        call _ftol
        mov dword ptr [esp + 0x50], eax
        fld dword ptr [esp + 0x24]
        fmul dword ptr [g_lisaSceneCameraMatrix+28]
        fld dword ptr [esp + 0x30]
        fmul dword ptr [g_lisaSceneCameraMatrix+32]
        fld dword ptr [esp + 0x18]
        fmul dword ptr [g_lisaSceneCameraMatrix+24]
        fxch st(1)
        faddp st(2), st(0)
        faddp st(1), st(0)
        call _ftol
        mov dword ptr [esp + 0x54], eax
        fld dword ptr [esp + 0x1c]
        fmul dword ptr [g_lisaSceneCameraMatrix+24]
        fld dword ptr [esp + 0x28]
        fmul dword ptr [g_lisaSceneCameraMatrix+28]
        fld dword ptr [esp + 0x34]
        fmul dword ptr [g_lisaSceneCameraMatrix+32]
        fxch st(1)
        faddp st(2), st(0)
        faddp st(1), st(0)
        call _ftol
        mov dword ptr [esp + 0x58], eax
        fld dword ptr [esp + 0x20]
        fmul dword ptr [g_lisaSceneCameraMatrix+24]
        fld dword ptr [esp + 0x38]
        fmul dword ptr [g_lisaSceneCameraMatrix+32]
        fld dword ptr [g_lisaSceneCameraMatrix+28]
        fmul st(0), st(5)
        fxch st(1)
        faddp st(2), st(0)
        faddp st(1), st(0)
        call _ftol
        fstp st(0)
        fstp st(0)
        fstp st(0)
        mov ecx, 2
        mov edx, dword ptr [esp + 0x80]
        mov dword ptr [esp + 0x5c], eax
        mov eax, dword ptr [edx]
        mov dword ptr [esp + 0x14], eax
        test eax, eax
        jle object_return_result
        mov ebx, dword ptr [g_lisaCamera]
        mov eax, dword ptr [g_lisaVertexStorage]
        mov ebp, dword ptr [esp + 0x14]
        mov edi, dword ptr [ebx + 0x5c]
        lea edx, [edi + edi*2]
        add edi, ebp
        mov dword ptr [ebx + 0x5c], edi
        nop
        lea esi, [eax + edx*4]
object_transform_vertex:
        mov eax, dword ptr [esp + 0x80]
        inc ecx
        inc ecx
        mov edx, dword ptr [eax + ecx*4 - 8]
        mov edi, dword ptr [eax + ecx*4 - 4]
        mov ebx, dword ptr [eax + ecx*4]
        inc ecx
        mov eax, edi
        mov dword ptr [esp + 0x10], ebx
        imul eax, dword ptr [esp + 0x40]
        imul ebx, dword ptr [esp + 0x44]
        add ebx, eax
        mov ebp, dword ptr [esp + 0x10]
        mov eax, edx
        imul ebp, dword ptr [esp + 0x50]
        imul eax, dword ptr [esp + 0x3c]
        add ebx, eax
        mov eax, dword ptr [esp + 0x60]
        add eax, ebx
        mov ebx, edi
        imul ebx, dword ptr [esp + 0x4c]
        add ebp, ebx
        mov ebx, edx
        imul edi, dword ptr [esp + 0x58]
        imul ebx, dword ptr [esp + 0x48]
        add ebp, ebx
        mov ebx, dword ptr [esp + 0x64]
        add ebx, ebp
        mov ebp, dword ptr [esp + 0x10]
        imul edx, dword ptr [esp + 0x54]
        imul ebp, dword ptr [esp + 0x5c]
        add ebp, edi
        mov edi, dword ptr [g_lisaSceneProjectionDepth]
        add ebp, edx
        mov edx, dword ptr [esp + 0x68]
        add ebp, edx
        mov edx, dword ptr [g_lisaSceneProjectionDepth]
        sar ebp, 0x10
        add edi, ebp
        cmp edx, edi
        jle short object_project_vertex
        mov edi, edx
object_project_vertex:
        cdq
        idiv edi
        mov edx, dword ptr [g_lisaSceneScreenX]
        add esi, 0xc
        add edx, eax
        mov eax, ebx
        mov dword ptr [esi - 0xc], edx
        cdq
        idiv edi
        mov edx, dword ptr [g_lisaSceneScreenY]
        mov dword ptr [esi - 4], edi
        add edx, eax
        mov eax, dword ptr [esp + 0x14]
        dec eax
        mov dword ptr [esi - 8], edx
        mov dword ptr [esp + 0x14], eax
        jne object_transform_vertex
object_return_result:
        xor eax, eax
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, 0x5c
        ret
    }
}

/* @original Lisa_TransformVertices (IGN_WIN.EXE @ 0x00449E70, original source unknown)
 * @fidelity EXACT
 * Native x87 and integer schedule. See windows_lisa_scene_pipeline.md.
 */
__declspec(naked)
void Lisa_TransformVertices(void)
{
    __asm {
        sub esp, 0x34
        mov ecx, dword ptr [g_lisaCamera]
        fldz
        fcomp qword ptr [ecx + 0x30]
        push ebx
        add ecx, 0x30
        mov dword ptr [g_lisaSceneOrientationMask], 0
        push esi
        push edi
        fnstsw ax
        push ebp
        test ah, 1
        jne short camera_check_camera_depth
        mov dword ptr [g_lisaSceneOrientationMask], 0xffffffff
camera_check_camera_depth:
        mov edi, dword ptr [g_lisaCamera]
        mov edx, dword ptr [edi + 0x80]
        cmp edx, 0x12c
        jle short camera_prepare_camera
        call Lisa_TransformVerticesPanorama
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, 0x34
        ret
camera_prepare_camera:
        xor esi, esi
        mov edi, dword ptr [g_lisaCamera]
        mov eax, dword ptr [edi + 0x88]
        mov dword ptr [edi + 0x5c], esi
        shl eax, 2
        mov dword ptr [g_lisaSceneProjectionDepth], eax
        mov eax, dword ptr [edi + 0x9c]
        fld qword ptr [edi + 0x18]
        fmul qword ptr [g_lisaSceneAngleScale]
        shl eax, 8
        mov dword ptr [g_lisaSceneScreenX], eax
        mov eax, dword ptr [edi + 0xa0]
        fld st(0)
        fcos
        shl eax, 8
        mov dword ptr [g_lisaSceneScreenY], eax
        fld qword ptr [edi + 0x20]
        fmul qword ptr [g_lisaSceneAngleScale]
        fld st(0)
        fcos
        fxch st(3)
        fsin
        fld qword ptr [edi + 0x28]
        fmul qword ptr [g_lisaSceneAngleScale]
        fxch st(2)
        fsin
        fld st(2)
        fcos
        neg edx
        mov dword ptr [esp + 0x10], edx
        fild dword ptr [esp + 0x10]
        fxch st(4)
        fsin
        fxch st(4)
        fmul qword ptr [ecx]
        fxch st(1)
        fstp dword ptr [esp + 0x14]
        fmul qword ptr [g_lisaSceneScale1024]
        mov eax, dword ptr [edi + 0x84]
        neg eax
        mov dword ptr [esp + 0x10], eax
        fstp dword ptr [esp + 0x18]
        fild dword ptr [esp + 0x10]
        fld st(2)
        fmul st(0), st(2)
        fxch st(1)
        fmul qword ptr [g_lisaSceneScale1024]
        fxch st(1)
        fstp dword ptr [esp + 0x24]
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x14]
        fmul st(0), st(5)
        fld dword ptr [esp + 0x24]
        fmul st(0), st(4)
        fsubp st(1), st(0)
        fld dword ptr [esp + 0x18]
        fmul st(0), st(5)
        fxch st(1)
        fmul dword ptr [esp + 0x18]
        fxch st(1)
        fmul st(0), st(4)
        fchs
        fxch st(1)
        fstp dword ptr [g_lisaSceneCameraMatrix]
        fstp dword ptr [g_lisaSceneCameraMatrix+4]
        fld st(1)
        fmul st(0), st(5)
        fld dword ptr [esp + 0x14]
        fmul st(0), st(2)
        fxch st(1)
        fst dword ptr [esp + 0x10]
        fmul st(0), st(4)
        faddp st(1), st(0)
        fld st(5)
        fmul st(0), st(4)
        fxch st(1)
        fmul dword ptr [esp + 0x18]
        fstp dword ptr [g_lisaSceneCameraMatrix+8]
        fld dword ptr [esp + 0x24]
        fmul dword ptr [esp + 0x14]
        faddp st(1), st(0)
        fld dword ptr [esp + 0x1c]
        fmul st(0), st(5)
        fxch st(1)
        fmul dword ptr [esp + 0x1c]
        fxch st(1)
        fmul dword ptr [esp + 0x14]
        fxch st(1)
        fstp dword ptr [g_lisaSceneCameraMatrix+12]
        fstp dword ptr [g_lisaSceneCameraMatrix+16]
        fld st(0)
        fmulp st(3), st(0)
        fmul st(0), st(3)
        fld dword ptr [esp + 0x10]
        fmul dword ptr [esp + 0x14]
        fxch st(1)
        fchs
        fmul qword ptr [g_lisaSceneScale262144]
        fxch st(1)
        fsubp st(3), st(0)
        fxch st(1)
        fmul qword ptr [g_lisaSceneScale262144]
        fxch st(1)
        fstp dword ptr [g_lisaSceneCameraMatrix+24]
        fstp dword ptr [g_lisaSceneCameraMatrix+28]
        fmul dword ptr [esp + 0x1c]
        fld dword ptr [g_lisaSceneCameraMatrix]
        fxch st(1)
        fstp dword ptr [g_lisaSceneCameraMatrix+20]
        fxch st(1)
        fmulp st(2), st(0)
        fxch st(1)
        fmul qword ptr [g_lisaSceneScale262144]
        fstp dword ptr [g_lisaSceneCameraMatrix+32]
        call _ftol
        mov dword ptr [g_lisaSceneTranslationMatrix], eax
        fld dword ptr [g_lisaSceneCameraMatrix+4]
        call _ftol
        fld dword ptr [g_lisaSceneCameraMatrix+8]
        mov dword ptr [g_lisaSceneTranslationMatrix+4], eax
        call _ftol
        fld dword ptr [g_lisaSceneCameraMatrix+12]
        mov dword ptr [g_lisaSceneTranslationMatrix+8], eax
        call _ftol
        fld dword ptr [g_lisaSceneCameraMatrix+16]
        mov dword ptr [g_lisaSceneTranslationMatrix+12], eax
        call _ftol
        mov dword ptr [g_lisaSceneTranslationMatrix+16], eax
        fld dword ptr [g_lisaSceneCameraMatrix+20]
        call _ftol
        mov dword ptr [g_lisaSceneTranslationMatrix+20], eax
        fld dword ptr [g_lisaSceneCameraMatrix+24]
        call _ftol
        mov dword ptr [g_lisaSceneTranslationMatrix+24], eax
        fld dword ptr [g_lisaSceneCameraMatrix+28]
        call _ftol
        mov dword ptr [g_lisaSceneTranslationMatrix+28], eax
        fld dword ptr [g_lisaSceneCameraMatrix+32]
        call _ftol
        mov edi, dword ptr [g_lisaCamera]
        mov dword ptr [g_lisaSceneTranslationMatrix+32], eax
        fld qword ptr [edi]
        call _ftol
        mov edi, dword ptr [g_lisaCamera]
        mov dword ptr [esp + 0x24], eax
        fild dword ptr [esp + 0x24]
        fsubr qword ptr [edi]
        fmul qword ptr [g_lisaSceneScale4096]
        call _ftol
        mov ebx, eax
        mov edi, dword ptr [g_lisaCamera]
        fld qword ptr [edi + 8]
        call _ftol
        mov edi, dword ptr [g_lisaCamera]
        mov dword ptr [esp + 0x18], eax
        fild dword ptr [esp + 0x18]
        fsubr qword ptr [edi + 8]
        fmul qword ptr [g_lisaSceneScale4096]
        call _ftol
        mov ebp, eax
        mov edi, dword ptr [g_lisaCamera]
        fld qword ptr [edi + 0x10]
        call _ftol
        mov edi, dword ptr [g_lisaCamera]
        mov dword ptr [esp + 0x1c], eax
        fild dword ptr [esp + 0x1c]
        fsubr qword ptr [edi + 0x10]
        fmul qword ptr [g_lisaSceneScale4096]
        call _ftol
        mov ecx, eax
        mov edx, ebx
        mov eax, dword ptr [g_lisaSceneTranslationMatrix+8]
        imul edx, dword ptr [g_lisaSceneTranslationMatrix]
        imul eax, ecx
        add edx, eax
        mov eax, dword ptr [g_lisaSceneTranslationMatrix+4]
        imul eax, ebp
        add eax, edx
        cdq
        and edx, 0xfff
        add eax, edx
        mov edx, ebx
        sar eax, 0xc
        mov dword ptr [g_lisaSceneOriginX], eax
        mov eax, dword ptr [g_lisaSceneTranslationMatrix+20]
        imul edx, dword ptr [g_lisaSceneTranslationMatrix+12]
        imul eax, ecx
        add edx, eax
        mov eax, dword ptr [g_lisaSceneTranslationMatrix+16]
        imul eax, ebp
        add eax, edx
        cdq
        and edx, 0xfff
        add eax, edx
        sar eax, 0xc
        mov dword ptr [g_lisaSceneOriginY], eax
        mov eax, dword ptr [g_lisaSceneTranslationMatrix+32]
        imul ebx, dword ptr [g_lisaSceneTranslationMatrix+24]
        imul eax, ecx
        add ebx, eax
        mov eax, dword ptr [g_lisaSceneTranslationMatrix+28]
        imul eax, ebp
        add eax, ebx
        mov dword ptr [esp + 0x38], esi
        cdq
        and edx, 0xfff
        mov edi, dword ptr [g_lisaCamera]
        add eax, edx
        sar eax, 0xc
        mov ecx, dword ptr [edi + 0x60]
        mov dword ptr [g_lisaSceneOriginZ], eax
        cmp ecx, esi
        jle camera_return_result
        mov dword ptr [esp + 0x2c], esi
        mov dword ptr [esp + 0x34], esi
camera_visit_object:
        mov ecx, dword ptr [g_lisaVisibleObjects]
        mov eax, dword ptr [esp + 0x34]
        mov esi, dword ptr [ecx + eax]
        mov eax, dword ptr [g_lisaCamera]
        mov ebx, dword ptr [g_lisaVisibleSubmeshes]
        mov edi, dword ptr [esp + 0x2c]
        mov ecx, dword ptr [esi + 4]
        mov edx, dword ptr [eax + 0x5c]
        mov eax, dword ptr [g_lisaVertexStorage]
        mov dword ptr [esp + 0x20], ecx
        mov ebp, dword ptr [esp + 0x24]
        mov dword ptr [ebx + edi], ecx
        lea ecx, [edx + edx*2]
        lea ecx, [eax + ecx*4]
        mov eax, dword ptr [esi + 0xc]
        sub eax, ebp
        mov dword ptr [ebx + edi + 4], ecx
        mov ebx, dword ptr [esp + 0x18]
        mov dword ptr [esp + 0x14], eax
        mov eax, dword ptr [esi + 0x10]
        sub eax, ebx
        mov ebx, dword ptr [esp + 0x1c]
        mov dword ptr [esp + 0x3c], eax
        mov eax, dword ptr [esi + 0x14]
        sub eax, ebx
        mov dword ptr [esp + 0x40], eax
        mov ax, word ptr [esi + 0x18]
        or ax, word ptr [esi + 0x1a]
        or ax, word ptr [esi + 0x1c]
        je short camera_project_object
        mov eax, dword ptr [esp + 0x20]
        mov ecx, dword ptr [esp + 0x40]
        mov edx, dword ptr [esp + 0x3c]
        push eax
        mov eax, dword ptr [esp + 0x18]
        push esi
        push ecx
        push edx
        push eax
        call Lisa_TransformObjectVertices
        add esp, 0x14
        jmp camera_next_object
camera_project_object:
        mov esi, 2
        mov eax, dword ptr [esp + 0x20]
        mov ebx, dword ptr [eax]
        mov dword ptr [esp + 0x28], ebx
        test ebx, ebx
        jle camera_next_object
        add edx, ebx
        mov edi, dword ptr [g_lisaCamera]
        mov dword ptr [edi + 0x5c], edx
camera_transform_vertex:
        mov eax, dword ptr [esp + 0x20]
        inc esi
        mov edi, dword ptr [esp + 0x3c]
        mov ebx, dword ptr [g_lisaSceneTranslationMatrix+8]
        mov edx, dword ptr [eax + esi*4 - 4]
        mov ebp, dword ptr [eax + esi*4]
        add edx, dword ptr [esp + 0x14]
        sub edi, ebp
        mov ebp, dword ptr [eax + esi*4 + 4]
        inc esi
        mov eax, dword ptr [esp + 0x40]
        inc esi
        add eax, ebp
        mov ebp, dword ptr [g_lisaSceneTranslationMatrix+20]
        mov dword ptr [esp + 0x30], eax
        mov eax, edx
        imul eax, dword ptr [g_lisaSceneTranslationMatrix]
        imul ebx, dword ptr [esp + 0x30]
        add eax, ebx
        mov ebx, dword ptr [g_lisaSceneTranslationMatrix+4]
        imul ebp, dword ptr [esp + 0x30]
        imul ebx, edi
        add eax, ebx
        mov ebx, dword ptr [g_lisaSceneOriginX]
        sub eax, ebx
        mov ebx, edx
        imul ebx, dword ptr [g_lisaSceneTranslationMatrix+12]
        add ebx, ebp
        mov ebp, dword ptr [g_lisaSceneTranslationMatrix+16]
        imul edx, dword ptr [g_lisaSceneTranslationMatrix+24]
        imul ebp, edi
        add ebx, ebp
        mov ebp, dword ptr [g_lisaSceneOriginY]
        sub ebx, ebp
        mov dword ptr [esp + 0x10], ebx
        mov ebx, dword ptr [g_lisaSceneTranslationMatrix+32]
        imul ebx, dword ptr [esp + 0x30]
        add edx, ebx
        mov ebx, dword ptr [g_lisaSceneTranslationMatrix+28]
        imul ebx, edi
        add edx, ebx
        mov edi, dword ptr [g_lisaSceneProjectionDepth]
        sub edx, dword ptr [g_lisaSceneOriginZ]
        sar edx, 0x10
        add edi, edx
        mov edx, dword ptr [g_lisaSceneProjectionDepth]
        cmp edx, edi
        jle short camera_project_vertex
        mov edi, edx
camera_project_vertex:
        cdq
        idiv edi
        mov edx, dword ptr [g_lisaSceneScreenX]
        add ecx, 0xc
        add edx, eax
        mov eax, dword ptr [esp + 0x10]
        mov dword ptr [ecx - 0xc], edx
        cdq
        idiv edi
        mov edx, dword ptr [g_lisaSceneScreenY]
        mov dword ptr [ecx - 4], edi
        add edx, eax
        mov eax, dword ptr [esp + 0x28]
        dec eax
        mov dword ptr [ecx - 8], edx
        mov dword ptr [esp + 0x28], eax
        jne camera_transform_vertex
camera_next_object:
        mov eax, dword ptr [esp + 0x2c]
        mov ecx, dword ptr [esp + 0x34]
        add eax, 8
        add ecx, 4
        mov edx, dword ptr [esp + 0x38]
        mov edi, dword ptr [g_lisaCamera]
        inc edx
        mov dword ptr [esp + 0x2c], eax
        mov ebx, dword ptr [edi + 0x60]
        mov dword ptr [esp + 0x34], ecx
        mov dword ptr [esp + 0x38], edx
        cmp ebx, edx
        jg camera_visit_object
camera_return_result:
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, 0x34
        ret
    }
}


typedef struct LisaScenePolygon {
    int32_t opcode;
    uint32_t index[3];
    int32_t uv[6];
    uint32_t texture_offset;
} LisaScenePolygon;
typedef char LisaScenePolygonSize[(sizeof(LisaScenePolygon) == 44) ? 1 : -1];

extern LisaObjectVertex *volatile g_lisaSceneVertices;       /* VA0050DD8C */
extern LisaScenePolygon *volatile g_lisaScenePolygon;        /* VA0050DDDC */
extern LisaSpatialObject *volatile g_lisaSceneActiveObject;  /* VA0050DD28 */
extern uint32_t *volatile g_lisaSceneCommandCursor;          /* VA004CDC84 */
extern uint32_t *volatile g_lisaSceneMipBinding;             /* VA004CDC28 */
extern volatile int32_t g_lisaScenePolygonsRemaining;           /* VA0050DD6C */
extern volatile int32_t g_lisaSceneSelectedMip; /* VA0050DD48 */
extern volatile int32_t g_lisaSceneSelectedDepth; /* VA0050DD1C */
extern LisaObjectVertex *volatile g_lisaSceneCachedVertices; /* VA004CDBE4 */
extern volatile uint32_t g_lisaSceneFirstVertexWord; /* VA004CDBC4 */
extern volatile uint32_t g_lisaSceneSecondVertexWord; /* VA004CDBC0 */
extern volatile uint32_t g_lisaSceneThirdVertexWord; /* VA0050DDA8 */
extern volatile int32_t g_lisaSceneBoundScratch; /* VA004CDC34 */
extern volatile int32_t g_lisaSceneSignedArea; /* VA0050DD3C */
extern volatile int32_t g_lisaScenePixelArea; /* VA004CDC5C */
extern volatile int32_t g_lisaSceneMaterial; /* VA0050DD24 */
extern volatile int32_t g_lisaSceneMeanDepth; /* VA004CDBF4 */
extern volatile int32_t g_lisaSceneThirdDepth; /* VA004CDBB0 */
extern volatile float g_lisaSceneDepthBlend; /* VA0050DD18 */
extern volatile uint32_t *volatile g_lisaSceneActivePacket; /* VA0050DDF8 */

#define LISA_SCENE_MIN(a, b) ((a) < (b) ? (a) : (b))
#define LISA_SCENE_MAX(a, b) ((a) > (b) ? (a) : (b))
#define LISA_SCENE_MAGNITUDE(a) ((a) < 0 ? (int32_t)(0u - (uint32_t)(a)) : (a))

/* Original binary32 depth interpolation operand at VA0047AEA0. */
const float g_lisaSceneDepthBlendStep = 0.004166666883975267f;

/* Scale the displacement from the mean after the renderer has published
 * its single-precision blend factor. Conversion truncates toward zero. */
static __inline int32_t Lisa_ScaleSceneDepthDelta(int32_t vertex_depth, int32_t mean)
{
    int32_t delta = LISA_SCENE_SUB(vertex_depth, mean);
    return (int32_t)((double)delta * g_lisaSceneDepthBlend);
}

/* @original Lisa_EmitTexturedPolygonBatch (IGN_WIN.EXE @ 0x0044BB90, original source unknown)
 * @fidelity EXACT
 */
void Lisa_EmitTexturedPolygonBatch(void)
{
    volatile LisaObjectVertex *v;
    volatile LisaScenePolygon *p;
    volatile uint32_t *packet, *cursor, *mip_base, *bucket_base, *next_cursor;
    uint32_t texture_offset, texture_value, previous;
    int32_t x0, y0, z0, x1, y1, z1, x2, y2, z2, cross, sum, screen_area, uv_area;
    int32_t material, depth, mean, mip, following;
    int32_t mode;
    int32_t blend_steps;
    volatile LisaSpatialObject *active_object;
    int32_t a, b, c, d, e, f, clip_right, clip_bottom, clip_top, clip_left, mask, next_count;
    uint32_t first_word, second_word, third_word;
    v = g_lisaSceneVertices;
    p = g_lisaScenePolygon;
    g_lisaSceneCachedVertices = (LisaObjectVertex *)(uintptr_t)v;
    /* Entry and visible continuation test the first vertex before bounds. */
batch_normal_setup:
    first_word = p->index[0];
    second_word = p->index[1];
    third_word = p->index[2];
    first_word *= 3u;
    second_word *= 3u;
    third_word *= 3u;
    g_lisaSceneSecondVertexWord = second_word;
    y0 = ((volatile int32_t *)v)[first_word + 1u];
    x0 = ((volatile int32_t *)v)[first_word];
    clip_right = g_lisaRasterClipRightBound;
    g_lisaSceneThirdVertexWord = third_word;
    clip_bottom = g_lisaRasterClipBottomBound;
    clip_top = g_lisaRasterClipTopBound;
    clip_left = g_lisaRasterClipLeftFixed;
    if ((int32_t)((uint32_t)LISA_SCENE_SUB(clip_right, x0) |
                             (uint32_t)LISA_SCENE_SUB(clip_bottom, y0) |
                             (uint32_t)LISA_SCENE_SUB(y0, clip_top) |
                             (uint32_t)LISA_SCENE_SUB(x0, clip_left)) >= 0) goto batch_visible;
batch_bounds:
    second_word = g_lisaSceneSecondVertexWord;
    x0 = ((volatile int32_t *)v)[first_word];
    x1 = ((volatile int32_t *)v)[second_word];
    third_word = g_lisaSceneThirdVertexWord;
    a = LISA_SCENE_MAX(x0, x1);
    g_lisaSceneBoundScratch = a;
    x2 = ((volatile int32_t *)v)[third_word];
    a = LISA_SCENE_MAX(a, x2);
    g_lisaSceneFirstVertexWord = first_word;
    if (a < g_lisaRasterClipLeftFixed)
        goto batch_culled_advance;
    else {
        a = LISA_SCENE_MIN(x0, x1);
        g_lisaSceneBoundScratch = a;
        if (a < x2)
            g_lisaSceneBoundScratch = a;
        else
            a = x2;
        clip_right = g_lisaRasterClipRightBound;
        g_lisaSceneFirstVertexWord = first_word;
        if (a > clip_right)
            goto batch_culled_advance;
        else {
            second_word = g_lisaSceneSecondVertexWord;
            y1 = ((volatile int32_t *)v)[second_word + 1u];
            y0 = ((volatile int32_t *)v)[first_word + 1u];
            third_word = g_lisaSceneThirdVertexWord;
            a = LISA_SCENE_MAX(y0, y1);
            g_lisaSceneBoundScratch = a;
            y2 = ((volatile int32_t *)v)[third_word + 1u];
            a = LISA_SCENE_MAX(a, y2);
            g_lisaSceneFirstVertexWord = first_word;
            if (a < g_lisaRasterClipTopBound)
                goto batch_culled_advance;
            else {
                a = LISA_SCENE_MIN(y0, y1);
                g_lisaSceneBoundScratch = a;
                if (a < y2)
                    g_lisaSceneBoundScratch = a;
                else
                    a = y2;
                clip_bottom = g_lisaRasterClipBottomBound;
                g_lisaSceneFirstVertexWord = first_word;
                if (a > clip_bottom)
                    goto batch_culled_advance;
            }
        }
    }
batch_visible:
    second_word = g_lisaSceneSecondVertexWord;
    third_word = g_lisaSceneThirdVertexWord;
    g_lisaSceneFirstVertexWord = first_word;
    y1 = ((volatile int32_t *)v)[second_word + 1u];
    x2 = ((volatile int32_t *)v)[third_word];
    second_word = g_lisaSceneSecondVertexWord;
    x1 = ((volatile int32_t *)v)[second_word];
    third_word = g_lisaSceneThirdVertexWord;
    y2 = ((volatile int32_t *)v)[third_word + 1u];
    y0 = ((volatile int32_t *)v)[first_word + 1u];
    x0 = ((volatile int32_t *)v)[first_word];
    mask = g_lisaSceneOrientationMask;
    cross = LISA_SCENE_ADD(LISA_SCENE_MUL(LISA_SCENE_SUB(y1 >> 4, y0 >> 4),
                                          LISA_SCENE_SUB(x2 >> 4, x1 >> 4)),
                           LISA_SCENE_MUL(LISA_SCENE_SUB(y2 >> 4, y1 >> 4),
                                          LISA_SCENE_SUB(x0 >> 4, x1 >> 4))) ^
            mask;
    third_word = g_lisaSceneThirdVertexWord;
    second_word = g_lisaSceneSecondVertexWord;
    g_lisaSceneSignedArea = cross;
    z1 = ((volatile int32_t *)v)[second_word + 2u];
    z2 = ((volatile int32_t *)v)[third_word + 2u];
    z0 = ((volatile int32_t *)v)[first_word + 2u];
    sum = LISA_SCENE_ADD(LISA_SCENE_ADD(z1, z2), z0);
    if (sum > 600 && cross > 0) {
        depth = sum >> 4;
        cursor = g_lisaSceneCommandCursor;
        mode = g_lisaSceneResetState;
        g_lisaSceneSelectedDepth = depth;
        packet = (volatile uint32_t *)(uintptr_t)cursor[0];
        if (mode == 1) {
            y0 = ((volatile int32_t *)v)[first_word + 1u];
            x0 = ((volatile int32_t *)v)[first_word];
            a = x0 >> 8;
            b = y0 >> 8;
            c = x1 >> 8;
            d = y1 >> 8;
            e = x2 >> 8;
            f = y2 >> 8;
            screen_area = LISA_SCENE_MUL(
                LISA_SCENE_ADD(
                    LISA_SCENE_ADD(
                        LISA_SCENE_MUL(LISA_SCENE_ADD(f, d), LISA_SCENE_SUB(e, c)),
                        LISA_SCENE_MUL(LISA_SCENE_ADD(b, d), LISA_SCENE_SUB(c, a))),
                    LISA_SCENE_MUL(LISA_SCENE_ADD(b, f), LISA_SCENE_SUB(a, e))),
                3);
            screen_area =
                (int32_t)(((uint32_t)(screen_area >> 1) ^ (uint32_t)(screen_area >> 31)) -
                          (uint32_t)(screen_area >> 31));
            g_lisaScenePixelArea = screen_area;
            f = p->uv[5] >> 8;
            b = p->uv[1] >> 8;
            e = p->uv[4] >> 8;
            a = p->uv[0] >> 8;
            c = p->uv[2] >> 8;
            d = p->uv[3] >> 8;
            uv_area = LISA_SCENE_MAGNITUDE(LISA_SCENE_ADD(
                LISA_SCENE_ADD(LISA_SCENE_MUL(LISA_SCENE_ADD(f, b), LISA_SCENE_SUB(a, e)),
                               LISA_SCENE_MUL(LISA_SCENE_ADD(f, d), LISA_SCENE_SUB(e, c))),
                LISA_SCENE_MUL(LISA_SCENE_ADD(d, b), LISA_SCENE_SUB(c, a))));
            screen_area = g_lisaScenePixelArea;
            g_lisaSceneSelectedMip = uv_area;
            if (uv_area >= screen_area) {
                screen_area = g_lisaScenePixelArea;
                g_lisaSceneSelectedMip = uv_area;
                g_lisaSceneSelectedMip = (LISA_SCENE_MUL(screen_area, 4) <= uv_area) - 4;
            } else {
                g_lisaSceneSelectedMip = -5;
            }
        } else {
            g_lisaSceneSelectedMip = -5;
        }
        active_object = g_lisaSceneActiveObject;
        depth = g_lisaSceneSelectedDepth;
        material = (int16_t)active_object->option_a;
        g_lisaSceneMaterial = material;
        if (depth <= 720 &&
            (material < 100 || material == 200 || (material >= 300 && material <= 302))) {
            depth = g_lisaSceneSelectedDepth;
            if (depth <= 480) {
                z0 = ((volatile int32_t *)v)[first_word + 2u];
                packet[4] = (uint32_t)z0;
                packet[7] = (uint32_t)z1;
                packet[10] = (uint32_t)z2;
            } else {
                mean = sum / 3;
                depth = g_lisaSceneSelectedDepth;
                g_lisaSceneMeanDepth = mean;
                mean = g_lisaSceneMeanDepth;
                z0 = ((volatile int32_t *)v)[first_word + 2u];
                blend_steps = LISA_SCENE_SUB(720, depth);
                g_lisaSceneDepthBlend = (float)((double)blend_steps * g_lisaSceneDepthBlendStep);
                a = Lisa_ScaleSceneDepthDelta(z0, mean);
                mean = g_lisaSceneMeanDepth;
                packet[4] = (uint32_t)LISA_SCENE_ADD(a, mean);
                a = Lisa_ScaleSceneDepthDelta(z1, mean);
                mean = g_lisaSceneMeanDepth;
                packet[7] = (uint32_t)LISA_SCENE_ADD(a, mean);
                g_lisaSceneThirdDepth = z2;
                a = Lisa_ScaleSceneDepthDelta(z2, mean);
                mean = g_lisaSceneMeanDepth;
                packet[10] = (uint32_t)LISA_SCENE_ADD(a, mean);
            }
            x0 = ((volatile int32_t *)v)[first_word];
            y0 = ((volatile int32_t *)v)[first_word + 1u];
            g_lisaSceneActivePacket = packet;
            packet[0] = 20;
            packet[2] = (uint32_t)x0;
            packet[3] = (uint32_t)y0;
            packet[5] = (uint32_t)x1;
            packet[6] = (uint32_t)y1;
            a = p->uv[0];
            packet[8] = (uint32_t)x2;
            b = p->uv[1];
            packet[9] = (uint32_t)y2;
            c = p->uv[2];
            packet[11] = (uint32_t)a;
            a = p->uv[3];
            packet[12] = (uint32_t)b;
            b = p->uv[4];
            packet[13] = (uint32_t)c;
            c = p->uv[5];
            packet[14] = (uint32_t)a;
            mip_base = g_lisaSceneMipBinding;
            texture_offset = p->texture_offset;
            packet[15] = (uint32_t)b;
            packet[16] = (uint32_t)c;
            mip = g_lisaSceneSelectedMip;
            cursor = g_lisaSceneCommandCursor;
            next_cursor = cursor + 2;
            texture_value = mip_base[mip];
            packet[1] = texture_value + texture_offset;
            cursor[2] = (uint32_t)(uintptr_t)(packet + 17);
        } else {
            x0 = ((volatile int32_t *)v)[first_word];
            y0 = ((volatile int32_t *)v)[first_word + 1u];
            g_lisaSceneActivePacket = packet;
            packet[0] = 17;
            packet[1] = (uint32_t)x0;
            packet[2] = (uint32_t)y0;
            packet[3] = (uint32_t)x1;
            mip_base = g_lisaSceneMipBinding;
            packet[4] = (uint32_t)y1;
            packet[5] = (uint32_t)x2;
            mip = g_lisaSceneSelectedMip;
            packet[6] = (uint32_t)y2;
            packet[7] = (uint32_t)(uintptr_t)p->uv;
            texture_value = mip_base[mip];
            texture_offset = p->texture_offset;
            cursor = g_lisaSceneCommandCursor;
            packet[8] = texture_value + texture_offset;
            next_cursor = cursor + 2;
            cursor[2] = (uint32_t)(uintptr_t)(packet + 9);
        }
        if (material >= 100) {
            depth = g_lisaSceneSelectedDepth;
            depth = LISA_SCENE_SUB(depth, material == 210 ? 84 : 92);
            g_lisaSceneSelectedDepth = depth;
            depth = g_lisaSceneSelectedDepth;
            if (depth < 0)
                g_lisaSceneSelectedDepth = 0;
        }
        depth = g_lisaSceneSelectedDepth;
        if (depth > 5999)
            g_lisaSceneSelectedDepth = 5999;
        bucket_base = (volatile uint32_t *)(void *)g_lisaDepthBuckets;
        depth = g_lisaSceneSelectedDepth;
        cursor = g_lisaSceneCommandCursor;
        g_lisaSceneCommandCursor = (uint32_t *)(uintptr_t)next_cursor;
        previous = bucket_base[depth];
        cursor[1] = previous;
        bucket_base[depth] = (uint32_t)(uintptr_t)cursor;
    }
    following = *(volatile int8_t *)(p + 1);
    p++;
    next_count = g_lisaScenePolygonsRemaining;
    g_lisaScenePolygon = (LisaScenePolygon *)(uintptr_t)p;
    next_count = LISA_SCENE_SUB(next_count, 1);
    g_lisaScenePolygonsRemaining = next_count;
    if (following != 17 || next_count <= 0) {
        next_count = g_lisaScenePolygonsRemaining;
        g_lisaScenePolygonsRemaining = LISA_SCENE_ADD(next_count, 1);
        return;
    }
    goto batch_normal_setup;

    /* A culled polygon resumes directly at the complete bounds checks. */
batch_culled_advance:
    following = *(volatile int8_t *)(p + 1);
    p++;
    next_count = g_lisaScenePolygonsRemaining;
    g_lisaScenePolygon = (LisaScenePolygon *)(uintptr_t)p;
    next_count = LISA_SCENE_SUB(next_count, 1);
    g_lisaScenePolygonsRemaining = next_count;
    if (following != 17 || next_count <= 0) {
        next_count = g_lisaScenePolygonsRemaining;
        g_lisaScenePolygonsRemaining = LISA_SCENE_ADD(next_count, 1);
        return;
    }
    first_word = p->index[0];
    second_word = p->index[1];
    third_word = p->index[2];
    first_word *= 3u;
    second_word *= 3u;
    third_word *= 3u;
    g_lisaSceneSecondVertexWord = second_word;
    g_lisaSceneThirdVertexWord = third_word;
    goto batch_bounds;
}

/* @original Lisa_EmitPolygon4B560 (IGN_WIN.EXE @ 0x0044B560, original source unknown)
 * @fidelity EXACT
 */
void Lisa_EmitPolygon4B560(void)
{
    g_lisaScenePolygonsRemaining = 1;
}

/* Keep the native point and line packet schedules and their ordered stores.
 * See windows_lisa_line_shaded_handlers.md for the complete region evidence.
 */
#pragma optimize("s", on)

/* @original Lisa_EmitPolygon4B5E0 (IGN_WIN.EXE @ 0x0044B5E0, original source unknown)
 * @fidelity EXACT
 */
__declspec(naked)
void Lisa_EmitPolygon4B5E0(void)
{
    __asm {
        push ebx
        mov edx, dword ptr [g_lisaScenePolygon]
        push esi
        mov ebx, dword ptr [g_lisaSceneVertices]
        push edi
        mov eax, dword ptr [edx + 4]
        push ebp
        lea eax, [eax + eax*2]
        mov edi, dword ptr [ebx + eax*4 + 8]
        cmp edi, 0xc8
        jle short point_advance_polygon
        mov esi, dword ptr [g_lisaSceneCommandCursor]
        mov ebp, dword ptr [edx]
        and ebp, 0xffff
        mov ecx, dword ptr [esi]
        mov dword ptr [ecx], ebp
        mov ebp, dword ptr [ebx + eax*4]
        mov eax, dword ptr [ebx + eax*4 + 4]
        mov dword ptr [ecx + 4], ebp
        mov ebx, dword ptr [edx + 8]
        mov ebp, dword ptr [g_lisaSceneActiveObject]
        lea edi, [edi + edi*2]
        mov dword ptr [ecx + 8], eax
        mov dword ptr [ecx + 0x14], 0
        cmp word ptr [ebp + 0x1e], 0x64
        mov dword ptr [ecx + 0x10], ebx
        jl short point_unbiased_depth
        sar edi, 4
        sub edi, 0x5c
        jns short point_publish_packet
        xor edi, edi
        jmp short point_publish_packet
point_unbiased_depth:
        sar edi, 4
point_publish_packet:
        lea ebx, [esi + 8]
        add ecx, 0x18
        cmp edi, 0x1770
        nop
        mov dword ptr [ebx], ecx
        jl short point_link_bucket
        mov edi, 0x176f
point_link_bucket:
        mov eax, dword ptr [g_lisaDepthBuckets]
        mov dword ptr [g_lisaSceneCommandCursor], ebx
        mov ecx, dword ptr [eax + edi*4]
        mov dword ptr [esi + 4], ecx
        mov dword ptr [eax + edi*4], esi
point_advance_polygon:
        add edx, 0xc
        pop ebp
        pop edi
        mov dword ptr [g_lisaScenePolygon], edx
        pop esi
        pop ebx
        ret
    }
}

/* VA0063B5F0 is loader-zeroed; the track asset loader supplies the table. */
extern void *volatile g_lisaActiveShadeTable;

/* @original Lisa_EmitPolygon4DBB0 (IGN_WIN.EXE @ 0x0044DBB0, original source unknown)
 * @fidelity EXACT
 */
__declspec(naked)
void Lisa_EmitPolygon4DBB0(void)
{
    __asm {
        push ebx
        mov edx, dword ptr [g_lisaScenePolygon]
        push esi
        mov ebx, dword ptr [g_lisaSceneVertices]
        push edi
        mov eax, dword ptr [edx + 4]
        push ebp
        lea eax, [eax + eax*2]
        mov edi, dword ptr [ebx + eax*4 + 8]
        cmp edi, 0xc8
        jle short shaded_point_advance_polygon
        mov esi, dword ptr [g_lisaSceneCommandCursor]
        mov ebp, dword ptr [ebx + eax*4]
        mov ecx, dword ptr [esi]
        mov eax, dword ptr [ebx + eax*4 + 4]
        mov ebx, dword ptr [edx + 8]
        mov dword ptr [ecx], 2
        mov dword ptr [ecx + 4], ebp
        mov ebp, dword ptr [g_lisaActiveShadeTable]
        lea edi, [edi + edi*2]
        mov dword ptr [ecx + 8], eax
        mov dword ptr [ecx + 0xc], ebx
        mov eax, dword ptr [g_lisaSceneActiveObject]
        mov dword ptr [ecx + 0x10], ebp
        cmp word ptr [eax + 0x1e], 0x64
        jl short shaded_point_unbiased_depth
        sar edi, 4
        sub edi, 0x5c
        jns short shaded_point_publish_packet
        xor edi, edi
        jmp short shaded_point_publish_packet
shaded_point_unbiased_depth:
        sar edi, 4
shaded_point_publish_packet:
        lea ebx, [esi + 8]
        add ecx, 0x14
        cmp edi, 0x1770
        nop
        mov dword ptr [ebx], ecx
        jl short shaded_point_link_bucket
        mov edi, 0x176f
shaded_point_link_bucket:
        mov eax, dword ptr [g_lisaDepthBuckets]
        mov dword ptr [g_lisaSceneCommandCursor], ebx
        mov ecx, dword ptr [eax + edi*4]
        mov dword ptr [esi + 4], ecx
        mov dword ptr [eax + edi*4], esi
shaded_point_advance_polygon:
        add edx, 0xc
        pop ebp
        pop edi
        mov dword ptr [g_lisaScenePolygon], edx
        pop esi
        pop ebx
        ret
    }
}

/* @original Lisa_EmitPolygon4B690 (IGN_WIN.EXE @ 0x0044B690, original source unknown)
 * @fidelity EXACT
 */
__declspec(naked)
void Lisa_EmitPolygon4B690(void)
{
    __asm {
        push ebx
        mov edx, dword ptr [g_lisaScenePolygon]
        push esi
        push edi
        push ebp
        mov eax, dword ptr [edx + 4]
        mov ecx, dword ptr [edx + 8]
        mov ebp, dword ptr [g_lisaSceneVertices]
        lea ebx, [eax + eax*2]
        nop
        lea esi, [ecx + ecx*2]
        nop
        mov eax, dword ptr [ebp + ebx*4 + 8]
        mov edi, dword ptr [ebp + esi*4 + 8]
        add eax, edi
        cmp eax, 0x190
        jle line_advance_polygon
        mov edi, dword ptr [g_lisaSceneCommandCursor]
        mov eax, dword ptr [edx]
        and eax, 0xffff
        mov ecx, dword ptr [edi]
        mov dword ptr [ecx], eax
        mov eax, dword ptr [ebp + ebx*4]
        mov dword ptr [ecx + 4], eax
        mov eax, dword ptr [ebp + ebx*4 + 4]
        mov dword ptr [ecx + 8], eax
        mov eax, dword ptr [ebp + esi*4]
        mov dword ptr [ecx + 0x20], 0
        mov dword ptr [ecx + 0x24], 0
        mov dword ptr [ecx + 0x10], eax
        mov eax, dword ptr [ebp + esi*4 + 4]
        mov ebx, dword ptr [ebp + ebx*4 + 8]
        mov dword ptr [ecx + 0x14], eax
        mov eax, dword ptr [edx + 0xc]
        mov dword ptr [ecx + 0x1c], eax
        mov eax, dword ptr [g_lisaSceneActiveObject]
        cmp word ptr [eax + 0x1e], 0x64
        mov eax, dword ptr [ebp + esi*4 + 8]
        lea esi, [ebx + eax*2]
        jl short line_unbiased_depth
        sar esi, 4
        sub esi, 0x5c
        jns short line_publish_packet
        xor esi, esi
        jmp short line_publish_packet
line_unbiased_depth:
        sar esi, 4
line_publish_packet:
        lea ebx, [edi + 8]
        add ecx, 0x28
        cmp esi, 0x1770
        nop
        mov dword ptr [ebx], ecx
        jl short line_link_bucket
        mov esi, 0x176f
line_link_bucket:
        mov eax, dword ptr [g_lisaDepthBuckets]
        mov dword ptr [g_lisaSceneCommandCursor], ebx
        mov ecx, dword ptr [eax + esi*4]
        mov dword ptr [edi + 4], ecx
        mov dword ptr [eax + esi*4], edi
line_advance_polygon:
        add edx, 0x10
        pop ebp
        pop edi
        mov dword ptr [g_lisaScenePolygon], edx
        pop esi
        pop ebx
        ret
    }
}

/* @original Lisa_EmitPolygon4D3A0 (IGN_WIN.EXE @ 0x0044D3A0, original source unknown)
 * @fidelity EXACT
 */
__declspec(naked)
void Lisa_EmitPolygon4D3A0(void)
{
    __asm {
        push ebx
        mov edx, dword ptr [g_lisaScenePolygon]
        push esi
        push edi
        push ebp
        mov eax, dword ptr [edx + 4]
        mov ecx, dword ptr [edx + 8]
        mov ebp, dword ptr [g_lisaSceneVertices]
        lea ebx, [eax + eax*2]
        nop
        lea esi, [ecx + ecx*2]
        nop
        mov eax, dword ptr [ebp + ebx*4 + 8]
        mov edi, dword ptr [ebp + esi*4 + 8]
        add eax, edi
        cmp eax, 0x190
        jle flat_line_advance_polygon
        mov edi, dword ptr [g_lisaSceneCommandCursor]
        mov eax, dword ptr [edx]
        and eax, 0xffff
        mov ecx, dword ptr [edi]
        mov dword ptr [ecx], eax
        mov eax, dword ptr [ebp + ebx*4]
        mov dword ptr [ecx + 4], eax
        mov eax, dword ptr [ebp + ebx*4 + 4]
        mov dword ptr [ecx + 8], eax
        mov eax, dword ptr [ebp + esi*4]
        mov dword ptr [ecx + 0x20], 0
        mov dword ptr [ecx + 0x10], eax
        mov eax, dword ptr [ebp + esi*4 + 4]
        mov ebx, dword ptr [ebp + ebx*4 + 8]
        mov dword ptr [ecx + 0x14], eax
        mov eax, dword ptr [edx + 0xc]
        mov dword ptr [ecx + 0x1c], eax
        mov eax, dword ptr [g_lisaSceneActiveObject]
        cmp word ptr [eax + 0x1e], 0x64
        mov eax, dword ptr [ebp + esi*4 + 8]
        lea esi, [ebx + eax*2]
        jl short flat_line_unbiased_depth
        sar esi, 4
        sub esi, 0x5c
        jns short flat_line_publish_packet
        xor esi, esi
        jmp short flat_line_publish_packet
flat_line_unbiased_depth:
        sar esi, 4
flat_line_publish_packet:
        lea ebx, [edi + 8]
        add ecx, 0x24
        cmp esi, 0x1770
        nop
        mov dword ptr [ebx], ecx
        jl short flat_line_link_bucket
        mov esi, 0x176f
flat_line_link_bucket:
        mov eax, dword ptr [g_lisaDepthBuckets]
        mov dword ptr [g_lisaSceneCommandCursor], ebx
        mov ecx, dword ptr [eax + esi*4]
        mov dword ptr [edi + 4], ecx
        mov dword ptr [eax + esi*4], edi
flat_line_advance_polygon:
        add edx, 0x10
        pop ebp
        pop edi
        mov dword ptr [g_lisaScenePolygon], edx
        pop esi
        pop ebx
        ret
    }
}

/* @original Lisa_EmitPolygon4D470 (IGN_WIN.EXE @ 0x0044D470, original source unknown)
 * @fidelity EXACT
 */
__declspec(naked)
void Lisa_EmitPolygon4D470(void)
{
    __asm {
        push ebx
        mov edx, dword ptr [g_lisaScenePolygon]
        push esi
        push edi
        push ebp
        mov eax, dword ptr [edx + 4]
        mov ebp, dword ptr [edx + 8]
        nop
        lea ecx, [ebp + ebp*2]
        mov ebp, dword ptr [g_lisaSceneVertices]
        lea ebx, [eax + eax*2]
        nop
        mov eax, dword ptr [ebp + ecx*4 + 8]
        mov esi, dword ptr [ebp + ebx*4 + 8]
        add eax, esi
        cmp eax, 0x190
        jle textured_line_advance_polygon
        mov edi, dword ptr [g_lisaSceneCommandCursor]
        mov eax, dword ptr [edx]
        and eax, 0xffff
        mov esi, dword ptr [edi]
        mov dword ptr [esi], eax
        mov eax, dword ptr [ebp + ebx*4]
        mov dword ptr [esi + 4], eax
        mov eax, dword ptr [ebp + ebx*4 + 4]
        mov dword ptr [esi + 8], eax
        mov eax, dword ptr [ebp + ecx*4]
        mov dword ptr [esi + 0x10], eax
        mov eax, dword ptr [ebp + ecx*4 + 4]
        mov dword ptr [esi + 0x14], eax
        mov eax, dword ptr [edx + 0x14]
        mov dword ptr [esi + 0x1c], eax
        mov eax, dword ptr [edx + 0xc]
        mov ecx, dword ptr [ebp + ecx*4 + 8]
        mov dword ptr [esi + 0x20], eax
        mov eax, dword ptr [edx + 0x10]
        mov dword ptr [esi + 0x24], eax
        mov eax, dword ptr [g_lisaSceneActiveObject]
        cmp word ptr [eax + 0x1e], 0x64
        mov eax, dword ptr [ebp + ebx*4 + 8]
        lea ebp, [eax + ecx*2]
        jl short textured_line_unbiased_depth
        sar ebp, 4
        sub ebp, 0x5c
        jns short textured_line_publish_packet
        xor ebp, ebp
        jmp short textured_line_publish_packet
textured_line_unbiased_depth:
        sar ebp, 4
textured_line_publish_packet:
        lea ebx, [edi + 8]
        add esi, 0x28
        cmp ebp, 0x1770
        nop
        mov dword ptr [ebx], esi
        jl short textured_line_link_bucket
        mov ebp, 0x176f
textured_line_link_bucket:
        mov eax, dword ptr [g_lisaDepthBuckets]
        mov dword ptr [g_lisaSceneCommandCursor], ebx
        mov ecx, dword ptr [eax + ebp*4]
        mov dword ptr [edi + 4], ecx
        mov dword ptr [eax + ebp*4], edi
textured_line_advance_polygon:
        add edx, 0x18
        pop ebp
        pop edi
        mov dword ptr [g_lisaScenePolygon], edx
        pop esi
        pop ebx
        ret
    }
}

#pragma optimize("", on)

/* Original output strides; untouched fields retain the prior packet bytes. */
typedef struct LisaIndexedTrianglePacket {
    uint32_t opcode;
    int32_t x0, y0;
    uint32_t untouched0;
    int32_t x1, y1;
    uint32_t untouched1;
    int32_t x2, y2;
    uint32_t untouched2, payload, zero;
} LisaIndexedTrianglePacket;
typedef struct LisaZeroedTrianglePacket {
    uint32_t opcode;
    int32_t x0, y0;
    uint32_t untouched0, zero0;
    int32_t x1, y1;
    uint32_t untouched1, zero1;
    int32_t x2, y2;
    uint32_t untouched2, zero2, payload;
} LisaZeroedTrianglePacket;
/* Borrowed native stack view; this type defines no storage. */
typedef struct LisaIndexedPolygonFrame {
    uint32_t saved_ebp, saved_edi, saved_esi, saved_ebx;
    int32_t x1, y1;
    uint32_t second_vertex_word, first_vertex_word;
    int32_t x_delta;
    uint32_t return_address;
} LisaIndexedPolygonFrame;
enum {
    LIP_X1=offsetof(LisaIndexedPolygonFrame,x1),
    LIP_Y1=offsetof(LisaIndexedPolygonFrame,y1),
    LIP_SECOND=offsetof(LisaIndexedPolygonFrame,second_vertex_word),
    LIP_FIRST=offsetof(LisaIndexedPolygonFrame,first_vertex_word),
    LIP_DELTA=offsetof(LisaIndexedPolygonFrame,x_delta),
    LIP_LOCALS=offsetof(LisaIndexedPolygonFrame,return_address)-LIP_X1,
    LIP_PACKET=sizeof(LisaIndexedTrianglePacket),
    LZP_PACKET=sizeof(LisaZeroedTrianglePacket)
};
typedef char LIPacketSize[(sizeof(LisaIndexedTrianglePacket) == 48) ? 1 : -1];
typedef char LIPacket_opcode[(offsetof(LisaIndexedTrianglePacket,opcode) == 0) ? 1 : -1];
typedef char LIPacket_x0[(offsetof(LisaIndexedTrianglePacket,x0) == 4) ? 1 : -1];
typedef char LIPacket_y0[(offsetof(LisaIndexedTrianglePacket,y0) == 8) ? 1 : -1];
typedef char LIPacket_untouched0[(offsetof(LisaIndexedTrianglePacket,untouched0) == 12) ? 1 : -1];
typedef char LIPacket_x1[(offsetof(LisaIndexedTrianglePacket,x1) == 16) ? 1 : -1];
typedef char LIPacket_y1[(offsetof(LisaIndexedTrianglePacket,y1) == 20) ? 1 : -1];
typedef char LIPacket_untouched1[(offsetof(LisaIndexedTrianglePacket,untouched1) == 24) ? 1 : -1];
typedef char LIPacket_x2[(offsetof(LisaIndexedTrianglePacket,x2) == 28) ? 1 : -1];
typedef char LIPacket_y2[(offsetof(LisaIndexedTrianglePacket,y2) == 32) ? 1 : -1];
typedef char LIPacket_untouched2[(offsetof(LisaIndexedTrianglePacket,untouched2) == 36) ? 1 : -1];
typedef char LIPacket_payload[(offsetof(LisaIndexedTrianglePacket,payload) == 40) ? 1 : -1];
typedef char LIPacket_zero[(offsetof(LisaIndexedTrianglePacket,zero) == 44) ? 1 : -1];
typedef char LZPacketSize[(sizeof(LisaZeroedTrianglePacket) == 56) ? 1 : -1];
typedef char LZPacket_opcode[(offsetof(LisaZeroedTrianglePacket,opcode) == 0) ? 1 : -1];
typedef char LZPacket_x0[(offsetof(LisaZeroedTrianglePacket,x0) == 4) ? 1 : -1];
typedef char LZPacket_y0[(offsetof(LisaZeroedTrianglePacket,y0) == 8) ? 1 : -1];
typedef char LZPacket_untouched0[(offsetof(LisaZeroedTrianglePacket,untouched0) == 12) ? 1 : -1];
typedef char LZPacket_zero0[(offsetof(LisaZeroedTrianglePacket,zero0) == 16) ? 1 : -1];
typedef char LZPacket_x1[(offsetof(LisaZeroedTrianglePacket,x1) == 20) ? 1 : -1];
typedef char LZPacket_y1[(offsetof(LisaZeroedTrianglePacket,y1) == 24) ? 1 : -1];
typedef char LZPacket_untouched1[(offsetof(LisaZeroedTrianglePacket,untouched1) == 28) ? 1 : -1];
typedef char LZPacket_zero1[(offsetof(LisaZeroedTrianglePacket,zero1) == 32) ? 1 : -1];
typedef char LZPacket_x2[(offsetof(LisaZeroedTrianglePacket,x2) == 36) ? 1 : -1];
typedef char LZPacket_y2[(offsetof(LisaZeroedTrianglePacket,y2) == 40) ? 1 : -1];
typedef char LZPacket_untouched2[(offsetof(LisaZeroedTrianglePacket,untouched2) == 44) ? 1 : -1];
typedef char LZPacket_zero2[(offsetof(LisaZeroedTrianglePacket,zero2) == 48) ? 1 : -1];
typedef char LZPacket_payload[(offsetof(LisaZeroedTrianglePacket,payload) == 52) ? 1 : -1];
typedef char LIFrameSize[(sizeof(LisaIndexedPolygonFrame) == 40) ? 1 : -1];
typedef char LIFrame_saved_ebp[(offsetof(LisaIndexedPolygonFrame,saved_ebp) == 0) ? 1 : -1];
typedef char LIFrame_saved_edi[(offsetof(LisaIndexedPolygonFrame,saved_edi) == 4) ? 1 : -1];
typedef char LIFrame_saved_esi[(offsetof(LisaIndexedPolygonFrame,saved_esi) == 8) ? 1 : -1];
typedef char LIFrame_saved_ebx[(offsetof(LisaIndexedPolygonFrame,saved_ebx) == 12) ? 1 : -1];
typedef char LIFrame_x1[(offsetof(LisaIndexedPolygonFrame,x1) == 16) ? 1 : -1];
typedef char LIFrame_y1[(offsetof(LisaIndexedPolygonFrame,y1) == 20) ? 1 : -1];
typedef char LIFrame_second_vertex_word[(offsetof(LisaIndexedPolygonFrame,second_vertex_word) == 24) ? 1 : -1];
typedef char LIFrame_first_vertex_word[(offsetof(LisaIndexedPolygonFrame,first_vertex_word) == 28) ? 1 : -1];
typedef char LIFrame_x_delta[(offsetof(LisaIndexedPolygonFrame,x_delta) == 32) ? 1 : -1];
typedef char LIFrame_return_address[(offsetof(LisaIndexedPolygonFrame,return_address) == 36) ? 1 : -1];
typedef char LIFrameLocals[(LIP_LOCALS == 20) ? 1 : -1];

/* @original Lisa_EmitPolygon4B770 (IGN_WIN.EXE @ 0x0044B770, original source unknown)
 * @fidelity EXACT
 * Native clip/winding/read/packet schedule after complete-owner C controls;
 * see docs/ghidra/windows_lisa_indexed_emitters_matching.md.
 */
__declspec(naked)
void Lisa_EmitPolygon4B770(void)
{
    __asm {
        sub esp, LIP_LOCALS
        push ebx
        push esi
        push edi
        push ebp
        mov ebp, dword ptr [g_lisaScenePolygon]
        mov eax, dword ptr [ebp + 4]
        lea ecx, [eax + eax*2]
        mov eax, dword ptr [ebp + 8]
        mov ebx, dword ptr [g_lisaSceneVertices]
        mov dword ptr [esp + LIP_FIRST], ecx
        lea ecx, [eax + eax*2]
        mov eax, dword ptr [ebp + 0xc]
        mov esi, dword ptr [esp + LIP_FIRST]
        mov dword ptr [esp + LIP_SECOND], ecx
        lea ecx, [eax + eax*2]
        mov ebp, dword ptr [esp + LIP_SECOND]
        mov edx, dword ptr [ebx + esi*4]
        mov eax, dword ptr [ebx + ebp*4]
        mov dword ptr [esp + LIP_X1], eax
        cmp eax, edx
        jg short indexed_x_max_pair
        mov eax, edx
indexed_x_max_pair:
        mov edi, dword ptr [ebx + ecx*4]
        cmp eax, edi
        jg short indexed_x_max
        mov eax, edi
indexed_x_max:
        mov esi, dword ptr [g_lisaRasterClipLeftFixed]
        cmp eax, esi
        jl indexed_bounds_reject
        mov eax, dword ptr [esp + LIP_X1]
        cmp eax, edx
        jl short indexed_x_min_pair
        mov eax, edx
indexed_x_min_pair:
        mov ebp, dword ptr [ebx + ecx*4]
        mov esi, ebp
        cmp eax, ebp
        jge short indexed_x_min
        mov esi, eax
indexed_x_min:
        mov eax, dword ptr [g_lisaRasterClipRightBound]
        cmp eax, esi
        jl indexed_bounds_reject
        mov ebp, dword ptr [esp + LIP_SECOND]
        mov esi, dword ptr [esp + LIP_FIRST]
        mov eax, dword ptr [ebx + ebp*4 + 4]
        mov dword ptr [esp + LIP_Y1], eax
        mov eax, dword ptr [ebx + esi*4 + 4]
        mov esi, dword ptr [esp + LIP_Y1]
        cmp esi, eax
        jg short indexed_y_max_pair
        mov esi, eax
indexed_y_max_pair:
        mov edi, dword ptr [ebx + ecx*4 + 4]
        cmp esi, edi
        jg short indexed_y_max
        mov esi, edi
indexed_y_max:
        mov edi, dword ptr [g_lisaRasterClipTopBound]
        cmp esi, edi
        jl indexed_bounds_reject
        mov esi, dword ptr [esp + LIP_Y1]
        cmp esi, eax
        jl short indexed_y_min_pair
        mov esi, eax
indexed_y_min_pair:
        mov ebp, dword ptr [ebx + ecx*4 + 4]
        mov edi, ebp
        cmp esi, ebp
        jge short indexed_y_min
        mov edi, esi
indexed_y_min:
        mov esi, dword ptr [g_lisaRasterClipBottomBound]
        cmp esi, edi
        jl indexed_bounds_reject
        mov edi, dword ptr [ebx + ecx*4 + 4]
        mov ebp, dword ptr [esp + LIP_Y1]
        sub edi, ebp
        mov esi, edx
        sub esi, dword ptr [esp + LIP_X1]
        mov ebp, dword ptr [ebx + ecx*4]
        imul edi, esi
        mov esi, dword ptr [esp + LIP_Y1]
        mov dword ptr [esp + LIP_DELTA], ebp
        sub esi, eax
        mov ebp, dword ptr [esp + LIP_X1]
        sub dword ptr [esp + LIP_DELTA], ebp
        mov ebp, dword ptr [g_lisaSceneOrientationMask]
        imul esi, dword ptr [esp + LIP_DELTA]
        add edi, esi
        mov esi, dword ptr [ebx + ecx*4 + 8]
        xor edi, ebp
        mov ebp, dword ptr [esp + LIP_SECOND]
        add esi, dword ptr [ebx + ebp*4 + 8]
        mov ebp, dword ptr [esp + LIP_FIRST]
        add esi, dword ptr [ebx + ebp*4 + 8]
        cmp esi, 0x258
        jle indexed_consume
        test edi, edi
        jle indexed_consume
        mov ebp, dword ptr [g_lisaSceneCommandCursor]
        mov edi, dword ptr [ebp]
        mov ebp, dword ptr [g_lisaScenePolygon]
        mov ebp, dword ptr [ebp]
        mov dword ptr [edi + 4], edx
        and ebp, 0xffff
        mov edx, dword ptr [esp + LIP_Y1]
        mov dword ptr [edi], ebp
        mov dword ptr [edi + 8], eax
        mov eax, dword ptr [esp + LIP_X1]
        mov ebp, dword ptr [ebx + ecx*4]
        mov dword ptr [edi + 0x10], eax
        mov dword ptr [edi + 0x14], edx
        mov eax, dword ptr [ebx + ecx*4 + 4]
        mov dword ptr [edi + 0x1c], ebp
        mov ecx, dword ptr [g_lisaScenePolygon]
        mov dword ptr [edi + 0x20], eax
        mov dword ptr [edi + 0x2c], 0
        mov edx, dword ptr [ecx + 0x10]
        mov eax, dword ptr [g_lisaSceneActiveObject]
        cmp word ptr [eax + 0x1e], 0x64
        mov dword ptr [edi + 0x28], edx
        jl short indexed_unbiased_depth
        sar esi, 4
        sub esi, 0x5c
        jns short indexed_publish
        xor esi, esi
        jmp short indexed_publish
indexed_unbiased_depth:
        sar esi, 4
indexed_publish:
        mov ebp, dword ptr [g_lisaSceneCommandCursor]
        add edi, LIP_PACKET
        cmp esi, 0x1770
        nop
        mov dword ptr [ebp + 8], edi
        lea edx, [ebp + 8]
        jl short indexed_upper_clamp
        mov esi, 0x176f
indexed_upper_clamp:
        mov eax, dword ptr [g_lisaDepthBuckets]
        mov ebp, dword ptr [g_lisaSceneCommandCursor]
        mov dword ptr [g_lisaSceneCommandCursor], edx
        mov ecx, dword ptr [eax + esi*4]
        mov dword ptr [ebp + 4], ecx
        mov dword ptr [eax + esi*4], ebp
indexed_consume:
        mov eax, dword ptr [g_lisaScenePolygon]
        pop ebp
        add eax, 0x14
        pop edi
        pop esi
        mov dword ptr [g_lisaScenePolygon], eax
        pop ebx
        add esp, LIP_LOCALS
        ret
indexed_bounds_reject:
        mov eax, dword ptr [g_lisaScenePolygon]
        pop ebp
        add eax, 0x14
        pop edi
        pop esi
        mov dword ptr [g_lisaScenePolygon], eax
        pop ebx
        add esp, LIP_LOCALS
        ret
    }
}

/* @original Lisa_EmitPolygon4B980 (IGN_WIN.EXE @ 0x0044B980, original source unknown)
 * @fidelity EXACT
 * Native clip/winding/read/packet schedule after complete-owner C controls;
 * see docs/ghidra/windows_lisa_indexed_emitters_matching.md.
 */
__declspec(naked)
void Lisa_EmitPolygon4B980(void)
{
    __asm {
        sub esp, LIP_LOCALS
        push ebx
        push esi
        push edi
        push ebp
        mov ebp, dword ptr [g_lisaScenePolygon]
        mov eax, dword ptr [ebp + 4]
        lea ecx, [eax + eax*2]
        mov eax, dword ptr [ebp + 8]
        mov ebx, dword ptr [g_lisaSceneVertices]
        mov dword ptr [esp + LIP_FIRST], ecx
        lea ecx, [eax + eax*2]
        mov eax, dword ptr [ebp + 0xc]
        mov esi, dword ptr [esp + LIP_FIRST]
        mov dword ptr [esp + LIP_SECOND], ecx
        lea ecx, [eax + eax*2]
        mov ebp, dword ptr [esp + LIP_SECOND]
        mov edx, dword ptr [ebx + esi*4]
        mov eax, dword ptr [ebx + ebp*4]
        mov dword ptr [esp + LIP_X1], eax
        cmp eax, edx
        jg short zeroed_x_max_pair
        mov eax, edx
zeroed_x_max_pair:
        mov edi, dword ptr [ebx + ecx*4]
        cmp eax, edi
        jg short zeroed_x_max
        mov eax, edi
zeroed_x_max:
        mov esi, dword ptr [g_lisaRasterClipLeftFixed]
        cmp eax, esi
        jl zeroed_bounds_reject
        mov eax, dword ptr [esp + LIP_X1]
        cmp eax, edx
        jl short zeroed_x_min_pair
        mov eax, edx
zeroed_x_min_pair:
        mov ebp, dword ptr [ebx + ecx*4]
        mov esi, ebp
        cmp eax, ebp
        jge short zeroed_x_min
        mov esi, eax
zeroed_x_min:
        mov eax, dword ptr [g_lisaRasterClipRightBound]
        cmp eax, esi
        jl zeroed_bounds_reject
        mov ebp, dword ptr [esp + LIP_SECOND]
        mov esi, dword ptr [esp + LIP_FIRST]
        mov eax, dword ptr [ebx + ebp*4 + 4]
        mov dword ptr [esp + LIP_Y1], eax
        mov eax, dword ptr [ebx + esi*4 + 4]
        mov esi, dword ptr [esp + LIP_Y1]
        cmp esi, eax
        jg short zeroed_y_max_pair
        mov esi, eax
zeroed_y_max_pair:
        mov edi, dword ptr [ebx + ecx*4 + 4]
        cmp esi, edi
        jg short zeroed_y_max
        mov esi, edi
zeroed_y_max:
        mov edi, dword ptr [g_lisaRasterClipTopBound]
        cmp esi, edi
        jl zeroed_bounds_reject
        mov esi, dword ptr [esp + LIP_Y1]
        cmp esi, eax
        jl short zeroed_y_min_pair
        mov esi, eax
zeroed_y_min_pair:
        mov ebp, dword ptr [ebx + ecx*4 + 4]
        mov edi, ebp
        cmp esi, ebp
        jge short zeroed_y_min
        mov edi, esi
zeroed_y_min:
        mov esi, dword ptr [g_lisaRasterClipBottomBound]
        cmp esi, edi
        jl zeroed_bounds_reject
        mov edi, dword ptr [ebx + ecx*4 + 4]
        mov ebp, dword ptr [esp + LIP_Y1]
        sub edi, ebp
        mov esi, edx
        sub esi, dword ptr [esp + LIP_X1]
        mov ebp, dword ptr [ebx + ecx*4]
        imul edi, esi
        mov esi, dword ptr [esp + LIP_Y1]
        mov dword ptr [esp + LIP_DELTA], ebp
        sub esi, eax
        mov ebp, dword ptr [esp + LIP_X1]
        sub dword ptr [esp + LIP_DELTA], ebp
        mov ebp, dword ptr [g_lisaSceneOrientationMask]
        imul esi, dword ptr [esp + LIP_DELTA]
        add edi, esi
        mov esi, dword ptr [ebx + ecx*4 + 8]
        xor edi, ebp
        mov ebp, dword ptr [esp + LIP_SECOND]
        add esi, dword ptr [ebx + ebp*4 + 8]
        mov ebp, dword ptr [esp + LIP_FIRST]
        add esi, dword ptr [ebx + ebp*4 + 8]
        cmp esi, 0x258
        jle zeroed_consume
        test edi, edi
        jle zeroed_consume
        mov ebp, dword ptr [g_lisaSceneCommandCursor]
        mov edi, dword ptr [ebp]
        mov ebp, dword ptr [g_lisaScenePolygon]
        mov ebp, dword ptr [ebp]
        mov dword ptr [edi + 4], edx
        and ebp, 0xffff
        mov edx, dword ptr [esp + LIP_Y1]
        mov dword ptr [edi], ebp
        mov dword ptr [edi + 8], eax
        mov eax, dword ptr [esp + LIP_X1]
        mov ebp, dword ptr [ebx + ecx*4]
        mov dword ptr [edi + 0x14], eax
        mov dword ptr [edi + 0x18], edx
        mov eax, dword ptr [ebx + ecx*4 + 4]
        mov dword ptr [edi + 0x24], ebp
        mov ecx, dword ptr [g_lisaScenePolygon]
        mov dword ptr [edi + 0x28], eax
        mov dword ptr [edi + 0x10], 0
        mov edx, dword ptr [ecx + 0x10]
        mov eax, dword ptr [g_lisaSceneActiveObject]
        mov dword ptr [edi + 0x20], 0
        mov dword ptr [edi + 0x30], 0
        cmp word ptr [eax + 0x1e], 0x64
        mov dword ptr [edi + 0x34], edx
        jl short zeroed_unbiased_depth
        sar esi, 4
        sub esi, 0x5c
        jns short zeroed_publish
        xor esi, esi
        jmp short zeroed_publish
zeroed_unbiased_depth:
        sar esi, 4
zeroed_publish:
        mov ebp, dword ptr [g_lisaSceneCommandCursor]
        add edi, LZP_PACKET
        cmp esi, 0x1770
        nop
        mov dword ptr [ebp + 8], edi
        lea edx, [ebp + 8]
        jl short zeroed_upper_clamp
        mov esi, 0x176f
zeroed_upper_clamp:
        mov eax, dword ptr [g_lisaDepthBuckets]
        mov ebp, dword ptr [g_lisaSceneCommandCursor]
        mov dword ptr [g_lisaSceneCommandCursor], edx
        mov ecx, dword ptr [eax + esi*4]
        mov dword ptr [ebp + 4], ecx
        mov dword ptr [eax + esi*4], ebp
zeroed_consume:
        mov eax, dword ptr [g_lisaScenePolygon]
        pop ebp
        add eax, 0x14
        pop edi
        pop esi
        mov dword ptr [g_lisaScenePolygon], eax
        pop ebx
        add esp, LIP_LOCALS
        ret
zeroed_bounds_reject:
        mov eax, dword ptr [g_lisaScenePolygon]
        pop ebp
        add eax, 0x14
        pop edi
        pop esi
        mov dword ptr [g_lisaScenePolygon], eax
        pop ebx
        add esp, LIP_LOCALS
        ret
    }
}

extern uint8_t * volatile g_pLisaShadeTable63C5F4;

/* Shared original binary64 operand at VA0047AEA8. */
const volatile double g_lisaBillboardDepthScale = 2.8;

/* Four native saves and one reserved DWORD, followed by the caller return. */
typedef struct LisaBillboardFrame {
    uint32_t saved_ebp, saved_edi, saved_esi, saved_ebx;
    int32_t depth;
    uint32_t return_address;
} LisaBillboardFrame;
typedef char LisaBillboardFrameSize[(sizeof(LisaBillboardFrame) == 24) ? 1 : -1];
typedef char LisaBillboardDepthOffset[(offsetof(LisaBillboardFrame, depth) == 16) ? 1 : -1];
typedef char LisaBillboardReturnOffset[(offsetof(LisaBillboardFrame, return_address) == 20) ? 1 : -1];
enum { BB_LOCAL=sizeof(int32_t), BB_DEPTH=offsetof(LisaBillboardFrame, depth),
    BB_CAMERA_SCALE_Y=offsetof(LisaCamera, projection_scale_y),
    BB_OBJECT_OPTION=offsetof(LisaSpatialObject, option_a),
    BB_POLYGON_BYTES=9*sizeof(uint32_t) };

/* @original Lisa_EmitPolygon4D0F0 (IGN_WIN.EXE @ 0x0044D0F0, original source unknown)
 * @fidelity EXACT
 * Native x87/ordered publication exception; see windows_lisa_billboard.md.
 */
#pragma optimize("s", on)
__declspec(naked)
void Lisa_EmitPolygon4D0F0(void)
{
    static const volatile float billboardSize = 4.0f;
    __asm {
        sub esp, BB_LOCAL
        push ebx
        push esi
        push edi
        mov esi, g_lisaScenePolygon
        push ebp
        mov ebp, g_lisaSceneVertices
        mov eax, [esi+4]
        lea ecx, [eax+eax*2]
        mov edx, [ebp+ecx*4+8]
        cmp edx, 200
        jle billboard_done
        mov edi, g_lisaSceneCommandCursor
        mov ebx, [edi]
        lea eax, [ebx+20]
        lea edx, [ebx+52]
        mov dword ptr [ebx], 7
        mov [ebx+4], eax
        mov eax, [ebp+ecx*4]
        mov [ebx+8], edx
        mov edx, [ebp+ecx*4+4]
        mov [ebx+12], eax
        mov eax, [esi+8]
        mov [ebx+16], edx
        add eax, [esi+16]
        cdq
        sub eax, edx
        mov edx, [esi+8]
        sar eax, 1
        sub eax, edx
        mov edx, [esi+20]
        mov [ebx+20], eax
        mov eax, [esi+12]
        add eax, edx
        cdq
        sub eax, edx
        mov edx, [esi+12]
        sar eax, 1
        mov [ebx+32], edx
        sub eax, edx
        mov edx, [esi+20]
        mov [ebx+24], eax
        mov [ebx+40], edx
        mov eax, [esi+8]
        mov ecx, [ebp+ecx*4+8]
        mov [ebx+28], eax
        mov [esp+BB_DEPTH], ecx
        fild dword ptr [esp+BB_DEPTH]
        fild dword ptr [esi+28]
        fld billboardSize
        fdiv st(0), st(2)
        mov eax, [esi+16]
        mov [ebx+36], eax
        xor ebp, ebp
        mov eax, g_lisaActiveShadeTable
        mov [ebx+48], eax
        fmul st(1), st(0)
        fxch st(1)
        call _ftol
        fild dword ptr [esi+32]
        mov [ebx+52], eax
        mov [ebx+56], ebp
        mov [ebx+60], ebp
        fmulp st(1), st(0)
        call _ftol
        fmul g_lisaBillboardDepthScale
        mov [ebx+64], eax
        call _ftol
        sar eax, 4
        mov ecx, g_lisaSceneMipBinding
        mov edx, [esi+24]
        /* Original scheduler NOP at 0044D1D5. */
        nop
        mov ecx, [ecx-20]
        add ecx, edx
        mov [ebx+44], ecx
        mov ecx, g_lisaSceneActiveObject
        cmp word ptr [ecx+BB_OBJECT_OPTION], 100
        jl billboard_publish
        sub eax, 92
        jns billboard_publish
        xor eax, eax
billboard_publish:
        lea ebp, [edi+8]
        add ebx, 68
        cmp eax, 6000
        /* Original scheduler NOP at 0044D1FD. */
        nop
        mov [ebp], ebx
        jl billboard_bucket
        mov eax, 5999
billboard_bucket:
        mov ecx, g_lisaDepthBuckets
        mov g_lisaSceneCommandCursor, ebp
        mov edx, [ecx+eax*4]
        mov [edi+4], edx
        mov [ecx+eax*4], edi
billboard_done:
        add esi, BB_POLYGON_BYTES
        pop ebp
        pop edi
        mov g_lisaScenePolygon, esi
        pop esi
        pop ebx
        add esp, BB_LOCAL
        ret
    }
}
#pragma optimize("", on)

/* @original Lisa_EmitPolygon4D230 (IGN_WIN.EXE @ 0x0044D230, original source unknown)
 * @fidelity EXACT
 * Native x87/ordered publication exception; see windows_lisa_billboard.md.
 */
#pragma optimize("s", on)
__declspec(naked)
void Lisa_EmitPolygon4D230(void)
{
    static const volatile float billboardWidth = 0.003952569328248501f;
    static const double billboardHeight = 0.004820206304829848;
    __asm {
        sub esp, BB_LOCAL
        push ebx
        push esi
        push edi
        mov esi, g_lisaScenePolygon
        push ebp
        mov ebp, g_lisaSceneVertices
        mov eax, [esi+4]
        lea ebx, [eax+eax*2]
        mov ecx, [ebp+ebx*4+8]
        cmp ecx, 200
        jle billboard_scaled_done
        mov edx, g_lisaSceneCommandCursor
        mov edi, [edx]
        lea ecx, [edi+20]
        lea eax, [edi+52]
        mov dword ptr [edi], 7
        mov [edi+4], ecx
        mov [edi+8], eax
        mov eax, [ebp+ebx*4]
        and eax, 0xffffff00
        mov edx, [esi+16]
        mov [edi+12], eax
        mov eax, [ebp+ebx*4+4]
        and eax, 0xffffff00
        mov [edi+16], eax
        mov eax, [esi+8]
        add eax, edx
        cdq
        sub eax, edx
        mov edx, [esi+8]
        sar eax, 1
        sub eax, edx
        mov [ecx], eax
        mov ecx, [esi+12]
        mov eax, [esi+20]
        add eax, ecx
        cdq
        sub eax, edx
        mov [edi+32], ecx
        sar eax, 1
        mov edx, [esi+8]
        sub eax, ecx
        mov [edi+28], edx
        mov ecx, [esi+16]
        mov edx, g_pLisaShadeTable63C5F4
        mov [edi+24], eax
        mov [edi+36], ecx
        fld billboardWidth
        fild dword ptr [esi+28]
        mov eax, [esi+20]
        mov ecx, g_lisaCamera
        mov [edi+40], eax
        mov [edi+48], edx
        fild dword ptr [ecx+BB_CAMERA_SCALE_Y]
        fmul st(2), st(0)
        fxch st(1)
        fmulp st(2), st(0)
        fxch st(1)
        call _ftol
        fmul billboardHeight
        fild dword ptr [esi+32]
        mov dword ptr [edi+56], 0
        mov dword ptr [edi+60], 0
        fmulp st(1), st(0)
        mov [edi+52], eax
        call _ftol
        fild dword ptr [ebp+ebx*4+8]
        mov [edi+64], eax
        fmul g_lisaBillboardDepthScale
        call _ftol
        sar eax, 4
        mov ecx, g_lisaSceneMipBinding
        mov ecx, [ecx-20]
        mov edx, [esi+24]
        mov ebx, g_lisaSceneActiveObject
        add ecx, edx
        cmp word ptr [ebx+BB_OBJECT_OPTION], 100
        mov [edi+44], ecx
        jl billboard_scaled_publish
        sub eax, 92
        jns billboard_scaled_publish
        xor eax, eax
billboard_scaled_publish:
        mov ebx, g_lisaSceneCommandCursor
        add edi, 68
        mov [ebx+8], edi
        add ebx, 8
        cmp eax, 6000
        jl billboard_scaled_bucket
        mov eax, 5999
billboard_scaled_bucket:
        mov ecx, g_lisaDepthBuckets
        mov edx, g_lisaSceneCommandCursor
        mov g_lisaSceneCommandCursor, ebx
        mov edi, [ecx+eax*4]
        mov [edx+4], edi
        mov [ecx+eax*4], edx
billboard_scaled_done:
        add esi, BB_POLYGON_BYTES
        pop ebp
        pop edi
        mov g_lisaScenePolygon, esi
        pop esi
        pop ebx
        add esp, BB_LOCAL
        ret
    }
}
#pragma optimize("", on)

/* Original polygon handlers not yet reconstructed remain explicit dependencies. */
void Lisa_EmitPolygon4C2E0(void);
/* Native packet and borrowed stack views; these types allocate no storage. */
typedef struct LisaBatchTrianglePacket {
    uint32_t opcode;
    int32_t x0, y0, x1, y1, x2, y2;
    const int32_t *uv;
    uint8_t *texture;
} LisaBatchTrianglePacket;
typedef struct LisaLookupTrianglePacket {
    LisaBatchTrianglePacket triangle;
    void *lookup;
} LisaLookupTrianglePacket;
typedef struct LisaExpandedTrianglePacket {
    uint32_t opcode;
    uint8_t *texture;
    int32_t x0, y0, z0, x1, y1, z1, x2, y2, z2;
    int32_t uv[6];
    void *lookup;
} LisaExpandedTrianglePacket;
typedef struct LisaDefaultBatchFrame {
    uint32_t saved_ebp, saved_edi, saved_esi, saved_ebx;
    int32_t x1, y1, x2, y2;
    uint32_t return_address;
} LisaDefaultBatchFrame;
typedef struct LisaMipBatchFrame {
    uint32_t saved_ebp, saved_edi, saved_esi, saved_ebx;
    int32_t scratch0, scratch1, scratch2, scratch3, scratch4, scratch5;
    uint32_t return_address;
} LisaMipBatchFrame;
typedef struct LisaDepthBlendFrame {
    uint32_t saved_ebp, saved_edi, saved_esi, saved_ebx;
    int32_t depth, third_word_or_delta, first_word_or_z0, x2, y2;
    int32_t mean, x0, y0, z2;
    uint32_t return_address;
    void *lookup;
    int32_t bias;
} LisaDepthBlendFrame;
enum {
    DB_X1=offsetof(LisaDefaultBatchFrame,x1), DB_Y1=offsetof(LisaDefaultBatchFrame,y1),
    DB_X2=offsetof(LisaDefaultBatchFrame,x2), DB_Y2=offsetof(LisaDefaultBatchFrame,y2),
    DB_LOCALS=offsetof(LisaDefaultBatchFrame,return_address)-DB_X1,
    MB_S0=offsetof(LisaMipBatchFrame,scratch0), MB_S1=offsetof(LisaMipBatchFrame,scratch1),
    MB_S2=offsetof(LisaMipBatchFrame,scratch2), MB_S3=offsetof(LisaMipBatchFrame,scratch3),
    MB_S4=offsetof(LisaMipBatchFrame,scratch4), MB_S5=offsetof(LisaMipBatchFrame,scratch5),
    MB_LOCALS=offsetof(LisaMipBatchFrame,return_address)-MB_S0,
    BL_DEPTH=offsetof(LisaDepthBlendFrame,depth),
    BL_WORK=offsetof(LisaDepthBlendFrame,third_word_or_delta),
    BL_FIRST=offsetof(LisaDepthBlendFrame,first_word_or_z0),
    BL_X2=offsetof(LisaDepthBlendFrame,x2), BL_Y2=offsetof(LisaDepthBlendFrame,y2),
    BL_MEAN=offsetof(LisaDepthBlendFrame,mean), BL_X0=offsetof(LisaDepthBlendFrame,x0),
    BL_Y0=offsetof(LisaDepthBlendFrame,y0), BL_Z2=offsetof(LisaDepthBlendFrame,z2),
    BL_LOOKUP=offsetof(LisaDepthBlendFrame,lookup), BL_BIAS=offsetof(LisaDepthBlendFrame,bias),
    BL_LOCALS=offsetof(LisaDepthBlendFrame,return_address)-BL_DEPTH,
    BATCH_POLYGON_BYTES=sizeof(LisaScenePolygon),
    BATCH_PACKET_BYTES=sizeof(LisaBatchTrianglePacket),
    LOOKUP_PACKET_BYTES=sizeof(LisaLookupTrianglePacket),
    EXPANDED_PACKET_BYTES=sizeof(LisaExpandedTrianglePacket)
};
typedef char LBTSize[(sizeof(LisaBatchTrianglePacket) == 36) ? 1 : -1];
typedef char LBT_opcode[(offsetof(LisaBatchTrianglePacket,opcode) == 0) ? 1 : -1];
typedef char LBT_x0[(offsetof(LisaBatchTrianglePacket,x0) == 4) ? 1 : -1];
typedef char LBT_y0[(offsetof(LisaBatchTrianglePacket,y0) == 8) ? 1 : -1];
typedef char LBT_x1[(offsetof(LisaBatchTrianglePacket,x1) == 12) ? 1 : -1];
typedef char LBT_y1[(offsetof(LisaBatchTrianglePacket,y1) == 16) ? 1 : -1];
typedef char LBT_x2[(offsetof(LisaBatchTrianglePacket,x2) == 20) ? 1 : -1];
typedef char LBT_y2[(offsetof(LisaBatchTrianglePacket,y2) == 24) ? 1 : -1];
typedef char LBT_uv[(offsetof(LisaBatchTrianglePacket,uv) == 28) ? 1 : -1];
typedef char LBT_texture[(offsetof(LisaBatchTrianglePacket,texture) == 32) ? 1 : -1];
typedef char LDBSize[(sizeof(LisaDefaultBatchFrame) == 36) ? 1 : -1];
typedef char LDB_saved_ebp[(offsetof(LisaDefaultBatchFrame,saved_ebp) == 0) ? 1 : -1];
typedef char LDB_saved_edi[(offsetof(LisaDefaultBatchFrame,saved_edi) == 4) ? 1 : -1];
typedef char LDB_saved_esi[(offsetof(LisaDefaultBatchFrame,saved_esi) == 8) ? 1 : -1];
typedef char LDB_saved_ebx[(offsetof(LisaDefaultBatchFrame,saved_ebx) == 12) ? 1 : -1];
typedef char LDB_x1[(offsetof(LisaDefaultBatchFrame,x1) == 16) ? 1 : -1];
typedef char LDB_y1[(offsetof(LisaDefaultBatchFrame,y1) == 20) ? 1 : -1];
typedef char LDB_x2[(offsetof(LisaDefaultBatchFrame,x2) == 24) ? 1 : -1];
typedef char LDB_y2[(offsetof(LisaDefaultBatchFrame,y2) == 28) ? 1 : -1];
typedef char LDB_return_address[(offsetof(LisaDefaultBatchFrame,return_address) == 32) ? 1 : -1];
typedef char LMBSize[(sizeof(LisaMipBatchFrame) == 44) ? 1 : -1];
typedef char LMB_saved_ebp[(offsetof(LisaMipBatchFrame,saved_ebp) == 0) ? 1 : -1];
typedef char LMB_saved_edi[(offsetof(LisaMipBatchFrame,saved_edi) == 4) ? 1 : -1];
typedef char LMB_saved_esi[(offsetof(LisaMipBatchFrame,saved_esi) == 8) ? 1 : -1];
typedef char LMB_saved_ebx[(offsetof(LisaMipBatchFrame,saved_ebx) == 12) ? 1 : -1];
typedef char LMB_scratch0[(offsetof(LisaMipBatchFrame,scratch0) == 16) ? 1 : -1];
typedef char LMB_scratch1[(offsetof(LisaMipBatchFrame,scratch1) == 20) ? 1 : -1];
typedef char LMB_scratch2[(offsetof(LisaMipBatchFrame,scratch2) == 24) ? 1 : -1];
typedef char LMB_scratch3[(offsetof(LisaMipBatchFrame,scratch3) == 28) ? 1 : -1];
typedef char LMB_scratch4[(offsetof(LisaMipBatchFrame,scratch4) == 32) ? 1 : -1];
typedef char LMB_scratch5[(offsetof(LisaMipBatchFrame,scratch5) == 36) ? 1 : -1];
typedef char LMB_return_address[(offsetof(LisaMipBatchFrame,return_address) == 40) ? 1 : -1];
typedef char LDFSize[(sizeof(LisaDepthBlendFrame) == 64) ? 1 : -1];
typedef char LDF_saved_ebp[(offsetof(LisaDepthBlendFrame,saved_ebp) == 0) ? 1 : -1];
typedef char LDF_saved_edi[(offsetof(LisaDepthBlendFrame,saved_edi) == 4) ? 1 : -1];
typedef char LDF_saved_esi[(offsetof(LisaDepthBlendFrame,saved_esi) == 8) ? 1 : -1];
typedef char LDF_saved_ebx[(offsetof(LisaDepthBlendFrame,saved_ebx) == 12) ? 1 : -1];
typedef char LDF_depth[(offsetof(LisaDepthBlendFrame,depth) == 16) ? 1 : -1];
typedef char LDF_third_word_or_delta[(offsetof(LisaDepthBlendFrame,third_word_or_delta) == 20) ? 1 : -1];
typedef char LDF_first_word_or_z0[(offsetof(LisaDepthBlendFrame,first_word_or_z0) == 24) ? 1 : -1];
typedef char LDF_x2[(offsetof(LisaDepthBlendFrame,x2) == 28) ? 1 : -1];
typedef char LDF_y2[(offsetof(LisaDepthBlendFrame,y2) == 32) ? 1 : -1];
typedef char LDF_mean[(offsetof(LisaDepthBlendFrame,mean) == 36) ? 1 : -1];
typedef char LDF_x0[(offsetof(LisaDepthBlendFrame,x0) == 40) ? 1 : -1];
typedef char LDF_y0[(offsetof(LisaDepthBlendFrame,y0) == 44) ? 1 : -1];
typedef char LDF_z2[(offsetof(LisaDepthBlendFrame,z2) == 48) ? 1 : -1];
typedef char LDF_return_address[(offsetof(LisaDepthBlendFrame,return_address) == 52) ? 1 : -1];
typedef char LDF_lookup[(offsetof(LisaDepthBlendFrame,lookup) == 56) ? 1 : -1];
typedef char LDF_bias[(offsetof(LisaDepthBlendFrame,bias) == 60) ? 1 : -1];
typedef char LLTSize[(sizeof(LisaLookupTrianglePacket) == 40) ? 1 : -1];
typedef char LLT_triangle[(offsetof(LisaLookupTrianglePacket,triangle) == 0) ? 1 : -1];
typedef char LLT_lookup[(offsetof(LisaLookupTrianglePacket,lookup) == 36) ? 1 : -1];
typedef char LETSize[(sizeof(LisaExpandedTrianglePacket) == 72) ? 1 : -1];
typedef char LET_opcode[(offsetof(LisaExpandedTrianglePacket,opcode) == 0) ? 1 : -1];
typedef char LET_texture[(offsetof(LisaExpandedTrianglePacket,texture) == 4) ? 1 : -1];
typedef char LET_x0[(offsetof(LisaExpandedTrianglePacket,x0) == 8) ? 1 : -1];
typedef char LET_y0[(offsetof(LisaExpandedTrianglePacket,y0) == 12) ? 1 : -1];
typedef char LET_z0[(offsetof(LisaExpandedTrianglePacket,z0) == 16) ? 1 : -1];
typedef char LET_x1[(offsetof(LisaExpandedTrianglePacket,x1) == 20) ? 1 : -1];
typedef char LET_y1[(offsetof(LisaExpandedTrianglePacket,y1) == 24) ? 1 : -1];
typedef char LET_z1[(offsetof(LisaExpandedTrianglePacket,z1) == 28) ? 1 : -1];
typedef char LET_x2[(offsetof(LisaExpandedTrianglePacket,x2) == 32) ? 1 : -1];
typedef char LET_y2[(offsetof(LisaExpandedTrianglePacket,y2) == 36) ? 1 : -1];
typedef char LET_z2[(offsetof(LisaExpandedTrianglePacket,z2) == 40) ? 1 : -1];
typedef char LET_uv[(offsetof(LisaExpandedTrianglePacket,uv) == 44) ? 1 : -1];
typedef char LET_lookup[(offsetof(LisaExpandedTrianglePacket,lookup) == 68) ? 1 : -1];
typedef char LET_UvSize[(sizeof(((LisaExpandedTrianglePacket *)0)->uv) == 24) ? 1 : -1];
typedef char DB_LOCALS_Check[(DB_LOCALS == 16) ? 1 : -1];
typedef char MB_LOCALS_Check[(MB_LOCALS == 24) ? 1 : -1];
typedef char BL_LOCALS_Check[(BL_LOCALS == 36) ? 1 : -1];
typedef char BATCH_POLYGON_BYTES_Check[(BATCH_POLYGON_BYTES == 44) ? 1 : -1];

/* @original Lisa_EmitPolygon4CB20 (IGN_WIN.EXE @ 0x0044CB20, original source unknown)
 * @fidelity EXACT
 * Native ordered batch/depth schedule; see windows_lisa_batch_native_matching.md.
 */
#pragma optimize("", on)
__declspec(naked)
void Lisa_EmitPolygon4CB20(void *lookup, int32_t bias)
{
    __asm {
        sub esp, BL_LOCALS
        push ebx
        push esi
        push edi
        mov esi, dword ptr [g_lisaScenePolygon]
        push ebp
        nop
        mov edx, dword ptr [esi + 8]
        mov eax, dword ptr [esi + 4]
        lea ebx, [edx + edx*2]
        lea ecx, [eax + eax*2]
        mov eax, dword ptr [esi + 0xc]
        mov dword ptr [esp + BL_FIRST], ecx
        mov ebp, dword ptr [g_lisaSceneVertices]
        nop
        lea ecx, [eax + eax*2]
        mov eax, dword ptr [esp + BL_FIRST]
        mov dword ptr [esp + BL_WORK], ecx
        mov ecx, dword ptr [ebp + eax*4]
        mov dword ptr [esp + BL_X0], ecx
        mov ecx, dword ptr [ebp + ebx*4]
        mov eax, dword ptr [esp + BL_X0]
        cmp ecx, eax
        jg short blend_triangle_x_pair_max
        mov ecx, eax
blend_triangle_x_pair_max:
        mov eax, dword ptr [esp + BL_WORK]
        mov edx, dword ptr [ebp + eax*4]
        mov dword ptr [esp + BL_X2], edx
        cmp ecx, edx
        jg short blend_triangle_x_max
        mov ecx, edx
blend_triangle_x_max:
        mov eax, dword ptr [g_lisaRasterClipLeftFixed]
        cmp ecx, eax
        jl blend_triangle_bounds_reject
        mov eax, dword ptr [ebp + ebx*4]
        mov ecx, dword ptr [esp + BL_X0]
        cmp eax, ecx
        jl short blend_triangle_x_pair_min
        mov eax, ecx
blend_triangle_x_pair_min:
        mov edx, dword ptr [esp + BL_X2]
        mov ecx, edx
        cmp eax, edx
        jge short blend_triangle_x_min
        mov ecx, eax
blend_triangle_x_min:
        mov eax, dword ptr [g_lisaRasterClipRightBound]
        cmp eax, ecx
        jl blend_triangle_bounds_reject
        mov eax, dword ptr [esp + BL_FIRST]
        mov ecx, dword ptr [ebp + eax*4 + 4]
        mov dword ptr [esp + BL_Y0], ecx
        mov ecx, dword ptr [ebp + ebx*4 + 4]
        mov eax, dword ptr [esp + BL_Y0]
        cmp ecx, eax
        jg short blend_triangle_y_pair_max
        mov ecx, eax
blend_triangle_y_pair_max:
        mov eax, dword ptr [esp + BL_WORK]
        mov edx, dword ptr [ebp + eax*4 + 4]
        mov dword ptr [esp + BL_Y2], edx
        cmp ecx, edx
        jg short blend_triangle_y_max
        mov ecx, edx
blend_triangle_y_max:
        mov eax, dword ptr [g_lisaRasterClipTopBound]
        cmp ecx, eax
        jl blend_triangle_bounds_reject
        mov eax, dword ptr [ebp + ebx*4 + 4]
        mov ecx, dword ptr [esp + BL_Y0]
        cmp eax, ecx
        jl short blend_triangle_y_pair_min
        mov eax, ecx
blend_triangle_y_pair_min:
        mov edx, dword ptr [esp + BL_Y2]
        mov ecx, edx
        cmp eax, edx
        jge short blend_triangle_y_min
        mov ecx, eax
blend_triangle_y_min:
        mov eax, dword ptr [g_lisaRasterClipBottomBound]
        cmp eax, ecx
        jl blend_triangle_bounds_reject
        mov edx, dword ptr [ebp + ebx*4 + 4]
        mov eax, dword ptr [ebp + ebx*4]
        sar edx, 4
        mov ecx, dword ptr [esp + BL_Y2]
        sar eax, 4
        mov edi, dword ptr [esp + BL_X0]
        sar ecx, 4
        sar edi, 4
        sub ecx, edx
        sub edi, eax
        imul ecx, edi
        mov edi, dword ptr [esp + BL_Y0]
        sar edi, 4
        sub edx, edi
        mov edi, dword ptr [esp + BL_X2]
        sar edi, 4
        sub edi, eax
        mov eax, dword ptr [g_lisaSceneOrientationMask]
        imul edx, edi
        add ecx, edx
        mov edi, dword ptr [esp + BL_FIRST]
        xor ecx, eax
        mov eax, dword ptr [esp + BL_WORK]
        mov edx, dword ptr [ebp + eax*4 + 8]
        mov eax, dword ptr [ebp + edi*4 + 8]
        mov dword ptr [esp + BL_Z2], edx
        mov dword ptr [esp + BL_FIRST], eax
        mov eax, dword ptr [ebp + ebx*4 + 8]
        add eax, edx
        add eax, dword ptr [esp + BL_FIRST]
        cmp eax, 0x258
        jle blend_triangle_consume
        test ecx, ecx
        jle blend_triangle_consume
        mov ecx, dword ptr [g_lisaSceneCommandCursor]
        mov edx, dword ptr [g_lisaSceneActiveObject]
        mov edi, dword ptr [ecx]
        mov ecx, eax
        sar ecx, 4
        mov dword ptr [esp + BL_DEPTH], ecx
        movsx ecx, word ptr [edx + 0x1e]
        mov edx, dword ptr [esp + BL_DEPTH]
        cmp edx, 0x2d0
        jg blend_triangle_direct
        cmp ecx, 0x64
        jl short blend_triangle_camera_test
        cmp ecx, 0xc8
        je short blend_triangle_camera_test
        cmp ecx, 0x12c
        jl blend_triangle_direct
        cmp ecx, 0x12e
        jg blend_triangle_direct
blend_triangle_camera_test:
        mov ecx, dword ptr [g_lisaCamera]
        mov edx, dword ptr [ecx + 0x58]
        test edx, edx
        je blend_triangle_direct
        mov ecx, dword ptr [esi]
        and ecx, 0xffff0000
        cmp ecx, 0x4d0000
        je blend_triangle_direct
        mov ecx, dword ptr [esp + BL_DEPTH]
        cmp ecx, 0x1e0
        jg short blend_triangle_interpolate
        mov edx, dword ptr [esp + BL_FIRST]
        mov eax, dword ptr [ebp + ebx*4 + 8]
        mov ecx, dword ptr [esp + BL_Z2]
        mov dword ptr [edi + 0x10], edx
        mov dword ptr [edi + 0x1c], eax
        mov dword ptr [edi + 0x28], ecx
        jmp blend_triangle_expanded
blend_triangle_interpolate:
        cdq
        mov ecx, 3
        idiv ecx
        mov ecx, dword ptr [esp + BL_DEPTH]
        mov dword ptr [esp + BL_MEAN], eax
        mov eax, 0x2d0
        mov edx, dword ptr [esp + BL_MEAN]
        sub eax, ecx
        mov dword ptr [esp + BL_WORK], eax
        mov eax, dword ptr [esp + BL_FIRST]
        fild dword ptr [esp + BL_WORK]
        sub eax, edx
        mov dword ptr [esp + BL_WORK], eax
        fmul dword ptr [g_lisaSceneDepthBlendStep]
        fild dword ptr [esp + BL_WORK]
        fmul st, st(1)
        call _ftol
        mov ecx, dword ptr [esp + BL_MEAN]
        add eax, ecx
        mov dword ptr [edi + 0x10], eax
        mov eax, dword ptr [ebp + ebx*4 + 8]
        sub eax, ecx
        mov dword ptr [esp + BL_WORK], eax
        fild dword ptr [esp + BL_WORK]
        fmul st, st(1)
        call _ftol
        mov ecx, dword ptr [esp + BL_MEAN]
        add eax, ecx
        mov dword ptr [edi + 0x1c], eax
        mov eax, dword ptr [esp + BL_Z2]
        sub eax, ecx
        mov dword ptr [esp + BL_WORK], eax
        fild dword ptr [esp + BL_WORK]
        fmulp st(1), st
        call _ftol
        add eax, dword ptr [esp + BL_MEAN]
        mov dword ptr [edi + 0x28], eax
blend_triangle_expanded:
        mov eax, dword ptr [esp + BL_X0]
        mov ecx, dword ptr [esp + BL_Y0]
        mov edx, dword ptr [ebp + ebx*4]
        mov dword ptr [edi], 0x15
        mov dword ptr [edi + 8], eax
        mov dword ptr [edi + 0xc], ecx
        mov eax, dword ptr [ebp + ebx*4 + 4]
        mov ecx, dword ptr [esp + BL_X2]
        mov dword ptr [edi + 0x14], edx
        mov dword ptr [edi + 0x18], eax
        mov edx, dword ptr [esp + BL_Y2]
        mov eax, dword ptr [esi + 0x10]
        mov dword ptr [edi + 0x20], ecx
        mov dword ptr [edi + 0x24], edx
        mov ecx, dword ptr [esi + 0x14]
        mov edx, dword ptr [esi + 0x18]
        mov dword ptr [edi + 0x2c], eax
        mov dword ptr [edi + 0x30], ecx
        mov eax, dword ptr [esi + 0x1c]
        mov ecx, dword ptr [esi + 0x20]
        mov dword ptr [edi + 0x34], edx
        mov dword ptr [edi + 0x38], eax
        mov edx, dword ptr [esi + 0x24]
        mov eax, dword ptr [esp + BL_LOOKUP]
        mov ebx, dword ptr [esi + 0x28]
        mov dword ptr [edi + 0x3c], ecx
        mov ecx, dword ptr [g_lisaSceneMipBinding]
        mov dword ptr [edi + 0x40], edx
        mov dword ptr [edi + 0x44], eax
        mov edx, dword ptr [g_lisaSceneCommandCursor]
        mov eax, dword ptr [ecx - 0x14]
        add edx, 8
        add eax, ebx
        mov dword ptr [edi + 4], eax
        add edi, EXPANDED_PACKET_BYTES
        jmp short blend_triangle_publish
blend_triangle_direct:
        mov eax, dword ptr [esp + BL_X0]
        mov ecx, dword ptr [esp + BL_Y0]
        mov edx, dword ptr [ebp + ebx*4]
        mov dword ptr [edi], 0x12
        mov dword ptr [edi + 4], eax
        mov dword ptr [edi + 8], ecx
        mov eax, dword ptr [ebp + ebx*4 + 4]
        mov ecx, dword ptr [esp + BL_X2]
        mov dword ptr [edi + 0xc], edx
        mov dword ptr [edi + 0x10], eax
        mov edx, dword ptr [esp + BL_Y2]
        lea eax, [esi + 0x10]
        mov dword ptr [edi + 0x14], ecx
        mov dword ptr [edi + 0x18], edx
        mov ecx, dword ptr [esp + BL_LOOKUP]
        mov edx, dword ptr [g_lisaSceneMipBinding]
        mov ebx, dword ptr [esi + 0x28]
        mov dword ptr [edi + 0x1c], eax
        mov dword ptr [edi + 0x24], ecx
        mov eax, dword ptr [edx - 0x14]
        add eax, ebx
        mov edx, dword ptr [g_lisaSceneCommandCursor]
        mov dword ptr [edi + 0x20], eax
        add edx, 8
        add edi, LOOKUP_PACKET_BYTES
blend_triangle_publish:
        mov eax, dword ptr [esp + BL_BIAS]
        mov ecx, dword ptr [esp + BL_DEPTH]
        sub ecx, eax
        mov ebx, dword ptr [g_lisaSceneActiveObject]
        mov dword ptr [edx], edi
        mov dword ptr [esp + BL_DEPTH], ecx
        cmp word ptr [ebx + 0x1e], 0x64
        jl short blend_triangle_clamp_low
        lea eax, [ecx - 0x5c]
        mov dword ptr [esp + BL_DEPTH], eax
blend_triangle_clamp_low:
        mov eax, dword ptr [esp + BL_DEPTH]
        test eax, eax
        jge short blend_triangle_clamp_high
        mov dword ptr [esp + BL_DEPTH], 0
blend_triangle_clamp_high:
        mov eax, dword ptr [esp + BL_DEPTH]
        cmp eax, 0x1770
        jl short blend_triangle_bucket
        mov dword ptr [esp + BL_DEPTH], 0x176f
blend_triangle_bucket:
        mov edi, dword ptr [g_lisaDepthBuckets]
        mov eax, dword ptr [esp + BL_DEPTH]
        mov ecx, dword ptr [g_lisaSceneCommandCursor]
        mov dword ptr [g_lisaSceneCommandCursor], edx
        mov ebx, dword ptr [edi + eax*4]
        mov dword ptr [ecx + 4], ebx
        mov dword ptr [edi + eax*4], ecx
blend_triangle_consume:
        add esi, BATCH_POLYGON_BYTES
        pop ebp
        pop edi
        mov dword ptr [g_lisaScenePolygon], esi
        pop esi
        pop ebx
        add esp, BL_LOCALS
        ret
blend_triangle_bounds_reject:
        add esi, BATCH_POLYGON_BYTES
        pop ebp
        pop edi
        mov dword ptr [g_lisaScenePolygon], esi
        pop esi
        pop ebx
        add esp, BL_LOCALS
        ret
    }
}

/* @original Lisa_EmitPolygon4CAA0 (IGN_WIN.EXE @ 0x0044CAA0, original source unknown)
 * @fidelity EXACT
 */
void Lisa_EmitPolygon4CAA0(void) { Lisa_EmitPolygon4CB20(g_pLisaTransparencyLUT, 0); }
/* @original Lisa_EmitPolygon4CAC0 (IGN_WIN.EXE @ 0x0044CAC0, original source unknown)
 * @fidelity EXACT
 */
void Lisa_EmitPolygon4CAC0(void) { Lisa_EmitPolygon4CB20(g_lisaActiveShadeTable, 0); }
/* @original Lisa_EmitPolygon4CAE0 (IGN_WIN.EXE @ 0x0044CAE0, original source unknown)
 * @fidelity EXACT
 */
void Lisa_EmitPolygon4CAE0(void) { Lisa_EmitPolygon4CB20(g_pLisaTransparencyLUT, 80); }
/* @original Lisa_EmitPolygon4CB00 (IGN_WIN.EXE @ 0x0044CB00, original source unknown)
 * @fidelity EXACT
 */
void Lisa_EmitPolygon4CB00(void) { Lisa_EmitPolygon4CB20(g_lisaActiveShadeTable, 80); }
void Lisa_EmitPolygon4CF00(void);
void Lisa_EmitPolygon4D550(void);
void Lisa_EmitPolygon4CAE0(void);
void Lisa_EmitPolygon4CB00(void);
void Lisa_EmitPolygon4C610(void);
void Lisa_EmitPolygon4DC60(void);
void Lisa_EmitPolygon4E1B0(void);
void Lisa_EmitPolygon4E900(void);

typedef void (*LisaScenePolygonHandler)(void);
/* VA0049C8E0:24 original relocated pointers; slots17/21 are writable. */
LisaScenePolygonHandler g_lisaScenePolygonDispatch[24] = {
    Lisa_EmitPolygon4B560, Lisa_EmitPolygon4B5E0, Lisa_EmitPolygon4DBB0,
    Lisa_EmitPolygon4B560, Lisa_EmitPolygon4B560, Lisa_EmitPolygon4B560,
    Lisa_EmitPolygon4B560, Lisa_EmitPolygon4D0F0, Lisa_EmitPolygon4D230,
    Lisa_EmitPolygon4B560, Lisa_EmitPolygon4B560, Lisa_EmitPolygon4D3A0,
    Lisa_EmitPolygon4B690, Lisa_EmitPolygon4D470, Lisa_EmitPolygon4B560,
    Lisa_EmitPolygon4B770, Lisa_EmitPolygon4B980, Lisa_EmitPolygon4C2E0,
    Lisa_EmitPolygon4CAA0, Lisa_EmitPolygon4CAC0, Lisa_EmitPolygon4CF00,
    Lisa_EmitPolygon4D550, Lisa_EmitPolygon4CAE0, Lisa_EmitPolygon4CB00
};
extern volatile int32_t g_lisaSceneDepthQuarter; /* VA0063B5E4 */
extern volatile int32_t g_lisaSceneDepthRemainder; /* VA0063C5F8 */

/* @original Lisa_SelectScenePolygonHandlers (IGN_WIN.EXE @ 0x0044B480, original source unknown)
 * @fidelity EXACT
 */
#pragma optimize("", on)
#pragma optimize("s", on)
__declspec(naked)
void Lisa_SelectScenePolygonHandlers(void)
{
    __asm {
        mov edx, dword ptr [g_lisaCamera]
        mov eax, dword ptr [edx + 0x88]
        mov ecx, eax
        sar ecx, 2
        inc ecx
        sub eax, ecx
        mov dword ptr [g_lisaSceneDepthQuarter], ecx
        mov ecx, dword ptr [g_lisaTextureExpansionMode]
        mov dword ptr [g_lisaSceneDepthRemainder], eax
        mov eax, dword ptr [edx + 0x58]
        test ecx, ecx
        jne short select_expanded_mode
        test eax, eax
        mov eax, dword ptr [g_lisaSceneResetState]
        jne short nonexpanded_batch_handler
        test eax, eax
        jne short nonexpanded_reset_handler
        mov dword ptr [g_lisaScenePolygonDispatch+17*4], offset Lisa_EmitPolygon4C2E0
        jmp short select_nonexpanded_slot21
    nonexpanded_reset_handler:
        mov dword ptr [g_lisaScenePolygonDispatch+17*4], offset Lisa_EmitPolygon4DC60
        jmp short select_nonexpanded_slot21
    nonexpanded_batch_handler:
        mov dword ptr [g_lisaScenePolygonDispatch+17*4], offset Lisa_EmitTexturedPolygonBatch
        test eax, eax
        je short select_nonexpanded_slot21
        mov dword ptr [g_lisaScenePolygonDispatch+17*4], offset Lisa_EmitPolygon4E1B0
    select_nonexpanded_slot21:
        test eax, eax
        jne short select_reset_slot21
        mov dword ptr [g_lisaScenePolygonDispatch+21*4], offset Lisa_EmitPolygon4D550
        xor eax, eax
        mov dword ptr [edx + 0x68], eax
        mov dword ptr [edx + 0x6c], eax
        ret
    select_reset_slot21:
        mov dword ptr [g_lisaScenePolygonDispatch+21*4], offset Lisa_EmitPolygon4E900
        xor eax, eax
        mov dword ptr [edx + 0x68], eax
        mov dword ptr [edx + 0x6c], eax
        ret
    select_expanded_mode:
        test eax, eax
        jne short expanded_batch_handler
        mov eax, dword ptr [g_lisaSceneResetState]
        test eax, eax
        jne short expanded_reset_handler
        mov dword ptr [g_lisaScenePolygonDispatch+17*4], offset Lisa_EmitPolygon4C2E0
        jmp short select_expanded_slot21
    expanded_reset_handler:
        mov dword ptr [g_lisaScenePolygonDispatch+17*4], offset Lisa_EmitPolygon4C610
        jmp short select_expanded_slot21
    expanded_batch_handler:
        mov dword ptr [g_lisaScenePolygonDispatch+17*4], offset Lisa_EmitTexturedPolygonBatch
    select_expanded_slot21:
        mov dword ptr [g_lisaScenePolygonDispatch+21*4], offset Lisa_EmitPolygon4D550
        xor eax, eax
        mov dword ptr [edx + 0x68], eax
        mov dword ptr [edx + 0x6c], eax
        ret
    }
}

/* @original Lisa_RenderVisibleSubmeshes (IGN_WIN.EXE @ 0x0044C1F0, original source unknown)
 * @fidelity EXACT
 */
#pragma optimize("", on)
#pragma optimize("s", on)
__declspec(naked)
int32_t Lisa_RenderVisibleSubmeshes(void)
{
    __asm {
        sub esp, 4
        push ebx
        push esi
        push edi
        push ebp
        xor ebx, ebx
        call Lisa_SelectScenePolygonHandlers
        mov eax, dword ptr [g_lisaDepthCommands]
        mov ecx, dword ptr [g_lisaRasterPacketStorage]
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [g_lisaCamera]
        mov dword ptr [g_lisaSceneCommandCursor], eax
        mov edx, dword ptr [ecx + 0x60]
        cmp edx, ebx
        jle publish_depth_count
        xor edi, edi
        xor esi, esi
    read_visible_submesh:
        mov eax, dword ptr [g_lisaVisibleObjects]
        mov edx, dword ptr [eax + esi]
        mov eax, dword ptr [g_lisaVisibleSubmeshes]
        add eax, edi
        mov dword ptr [g_lisaSceneActiveObject], edx
        mov edx, dword ptr [edx + 8]
        mov dword ptr [esp + 4*4], eax
        mov ecx, dword ptr [eax]
        mov eax, dword ptr [g_lisaTextureSheets]
        mov eax, dword ptr [eax + edx*4]
        mov edx, dword ptr [ecx]
        lea ebp, [edx + edx*2]
        mov edx, dword ptr [esp + 4*4]
        mov dword ptr [g_lisaSceneMipBinding], eax
        lea eax, [ecx + ebp*4 + 8]
        mov dword ptr [g_lisaScenePolygon], eax
        mov eax, dword ptr [edx + 4]
        mov dword ptr [g_lisaSceneVertices], eax
        mov eax, dword ptr [ecx + 4]
        mov dword ptr [g_lisaScenePolygonsRemaining], eax
        test eax, eax
        jle short advance_visible_index
    dispatch_polygon:
        mov eax, dword ptr [g_lisaScenePolygon]
        /* Polygon opcodes index the original table as signed bytes. */
        movsx ebp, byte ptr [eax]
        call dword ptr g_lisaScenePolygonDispatch[ebp*4]
        mov eax, dword ptr [g_lisaScenePolygonsRemaining]
        dec eax
        mov dword ptr [g_lisaScenePolygonsRemaining], eax
        test eax, eax
        jg short dispatch_polygon
    advance_visible_index:
        inc ebx
        mov ecx, dword ptr [g_lisaCamera]
        add edi, 8
        add esi, 4
        cmp dword ptr [ecx + 0x60], ebx
        jg read_visible_submesh
    publish_depth_count:
        mov eax, dword ptr [g_lisaSceneCommandCursor]
        mov ecx, dword ptr [g_lisaDepthCommands]
        sub eax, ecx
        cdq
        and edx, 7
        add eax, edx
        mov edx, dword ptr [g_lisaCamera]
        sar eax, 3
        pop ebp
        pop edi
        mov dword ptr [edx + 0x68], eax
        mov eax, dword ptr [g_lisaSceneCommandCursor]
        pop esi
        pop ebx
        nop
        mov dword ptr [eax], 0
        xor eax, eax
        add esp, 4
        ret
    }
}

extern volatile uint32_t g_lisaMemoryTouchChecksum; /* VA0050DD4C */

enum {
    SCENE_CLIP_LEFT = offsetof(MenuRasterContext, left),
    SCENE_CLIP_TOP = offsetof(MenuRasterContext, top),
    SCENE_CLIP_RIGHT = offsetof(MenuRasterContext, right),
    SCENE_CLIP_BOTTOM = offsetof(MenuRasterContext, bottom),
    SCENE_TOUCH_REGION_SIZE = sizeof(LisaMemoryTouchRegion),
    SCENE_TOUCH_SAMPLE_SPAN = offsetof(LisaMemoryTouchRegion, sample_span)
};

/* @original Lisa_RenderScene (IGN_WIN.EXE @ 0x004466D0, original source unknown)
 * @fidelity EXACT
 */
#pragma optimize("", on)
#pragma optimize("s", on)
__declspec(naked)
uint32_t *Lisa_RenderScene(void)
{
    __asm {
        push ebx
        mov eax, dword ptr [g_menuRasterContext+SCENE_CLIP_LEFT]
        shl eax, 8
        push esi
        push edi
        mov dword ptr [g_lisaRasterClipLeftFixed], eax
        push ebp
        mov eax, dword ptr [g_menuRasterContext+SCENE_CLIP_TOP]
        shl eax, 8
        mov dword ptr [g_lisaRasterClipTopBound], eax
        mov eax, dword ptr [g_menuRasterContext+SCENE_CLIP_RIGHT]
        inc eax
        shl eax, 8
        mov dword ptr [g_lisaRasterClipRightBound], eax
        mov eax, dword ptr [g_menuRasterContext+SCENE_CLIP_BOTTOM]
        inc eax
        shl eax, 8
        mov dword ptr [g_lisaRasterClipBottomBound], eax
        mov eax, dword ptr [g_lisaCamera]
        mov ecx, dword ptr [eax + 0x38]
        test ecx, ecx
        je short test_visibility_pass
        call Lisa_UpdateCameraOrientation
        mov eax, dword ptr [g_lisaCamera]
    test_visibility_pass:
        mov ecx, dword ptr [eax + 0x3c]
        test ecx, ecx
        je short test_transform_pass
        call Lisa_CollectVisibleObjects
        mov eax, dword ptr [g_lisaCamera]
    test_transform_pass:
        mov ecx, dword ptr [eax + 0x40]
        test ecx, ecx
        je short test_submesh_pass
        call Lisa_TransformVertices
        mov eax, dword ptr [g_lisaCamera]
    test_submesh_pass:
        mov ecx, dword ptr [eax + 0x50]
        test ecx, ecx
        je short test_depth_pass
        call Lisa_RenderVisibleSubmeshes
        mov eax, dword ptr [g_lisaCamera]
    test_depth_pass:
        xor edi, edi
        mov ecx, dword ptr [eax + 0x54]
        cmp ecx, edi
        je short test_memory_touch
        mov ecx, 5999
        mov ebx, dword ptr [g_lisaDepthBuckets]
        add ebx, 5999*4
        xor edx, edx
    read_depth_bucket:
        mov esi, dword ptr [ebx]
        test esi, esi
        je short clear_depth_bucket
        mov ebp, dword ptr [esi]
        mov eax, dword ptr [g_lisaDrawCommands]
        mov dword ptr [eax + edi*4], ebp
        inc edi
        mov eax, dword ptr [esi + 4]
        test eax, eax
        je short clear_depth_bucket
        mov eax, dword ptr [g_lisaDrawCommands]
        lea eax, [eax + edi*4]
    append_linked_packet:
        mov esi, dword ptr [esi + 4]
        add eax, 4
        inc edi
        mov ebp, dword ptr [esi]
        mov dword ptr [eax - 4], ebp
        mov ebp, dword ptr [esi + 4]
        test ebp, ebp
        jne short append_linked_packet
    clear_depth_bucket:
        mov dword ptr [ebx], edx
        sub ebx, 4
        dec ecx
        jns short read_depth_bucket
        mov eax, dword ptr [g_lisaDrawCommands]
        mov dword ptr [eax + edi*4], 0
    test_memory_touch:
        mov eax, dword ptr [g_lisaMemoryTouchIteration]
        test eax, eax
        je test_memory_touch_limit
        cmp eax, 0xa
        mov eax, dword ptr [g_lisaMemoryTouchWordCount]
        cdq
        jge short prepare_two_samples
        sub eax, edx
        sar eax, 1
        mov edi, eax
        test edi, edi
        jle advance_memory_touch
        mov esi, 40
    sample_forty_regions:
        call Crt_Random
        cdq
        idiv edi
        mov ebp, dword ptr g_lisaMemoryTouchRegions[edx*SCENE_TOUCH_REGION_SIZE]
        mov ebx, dword ptr g_lisaMemoryTouchRegions[edx*SCENE_TOUCH_REGION_SIZE+SCENE_TOUCH_SAMPLE_SPAN]
        call Crt_Random
        shl eax, 0xa
        cdq
        idiv ebx
        movsx ecx, byte ptr [edx + ebp]
        add dword ptr [g_lisaMemoryTouchChecksum], ecx
        call Crt_Random
        shl eax, 0xa
        cdq
        idiv ebx
        movsx ecx, byte ptr [edx + ebp]
        add dword ptr [g_lisaMemoryTouchChecksum], ecx
        call Crt_Random
        shl eax, 0xa
        cdq
        idiv ebx
        movsx ecx, byte ptr [edx + ebp]
        add dword ptr [g_lisaMemoryTouchChecksum], ecx
        dec esi
        jne short sample_forty_regions
        jmp short advance_memory_touch
    prepare_two_samples:
        sub eax, edx
        sar eax, 1
        mov esi, eax
        test esi, esi
        jle short advance_memory_touch
        mov edi, 2
    sample_two_regions:
        call Crt_Random
        cdq
        idiv esi
        mov ebp, dword ptr g_lisaMemoryTouchRegions[edx*SCENE_TOUCH_REGION_SIZE]
        mov ebx, dword ptr g_lisaMemoryTouchRegions[edx*SCENE_TOUCH_REGION_SIZE+SCENE_TOUCH_SAMPLE_SPAN]
        call Crt_Random
        shl eax, 0xa
        cdq
        idiv ebx
        movsx ecx, byte ptr [edx + ebp]
        add dword ptr [g_lisaMemoryTouchChecksum], ecx
        call Crt_Random
        shl eax, 0xa
        cdq
        idiv ebx
        movsx ecx, byte ptr [edx + ebp]
        add dword ptr [g_lisaMemoryTouchChecksum], ecx
        call Crt_Random
        shl eax, 0xa
        cdq
        idiv ebx
        movsx ecx, byte ptr [edx + ebp]
        add dword ptr [g_lisaMemoryTouchChecksum], ecx
        dec edi
        jne short sample_two_regions
    advance_memory_touch:
        inc dword ptr [g_lisaMemoryTouchIteration]
    test_memory_touch_limit:
        mov eax, dword ptr [g_lisaMemoryTouchIteration]
        cmp eax, 100
        jne short return_draw_commands
        mov dword ptr [g_lisaMemoryTouchIteration], 0
    return_draw_commands:
        mov eax, dword ptr [g_lisaDrawCommands]
        pop ebp
        pop edi
        pop esi
        pop ebx
        ret
    }
}

/* Original mutable visibility tables at VAs499FA0 and49A058. */
volatile int32_t g_lisaVisibilityRowTemplate[46] = {
95, -10, -4, 8, -10, 12, -13, 14, -15, 16, -17, 18,
-18, 18, -19, 20, -20, 19, -19, 19, -19, 19, -19, 19,
-19, 19, -19, 19, -19, 19, -18, 17, -17, 16, -15, 14,
-13, 12, -11, 10, -8, 2, -5000, -5000, -5000, 0
};
volatile int32_t g_lisaVisibilityOffsets[2592] = {
0, 8, 1, 8, 2, 7, 4, 7, 5, 6, 6, 5,
7, 4, 7, 2, 8, 1, 8, 0, 8, -1, 7, -2,
7, -4, 6, -5, 5, -6, 4, -7, 2, -7, 1, -8,
0, -8, -1, -8, -2, -7, -4, -7, -5, -6, -6, -5,
-7, -4, -7, -2, -8, -1, -8, 0, -8, 1, -7, 2,
-7, 4, -6, 5, -5, 6, -4, 7, -2, 7, -1, 8,
0, 8, 1, 8, 2, 7, 4, 7, 5, 6, 6, 5,
7, 4, 7, 2, 8, 1, 8, 0, 8, -1, 7, -2,
7, -4, 6, -5, 5, -6, 4, -7, 2, -7, 1, -8,
0, -8, -1, -8, -2, -7, -4, -7, -5, -6, -6, -5,
-7, -4, -7, -2, -8, -1, -8, 0, -8, 1, -7, 2,
-7, 4, -6, 5, -5, 6, -4, 7, -2, 7, -1, 8,
0, 7, 1, 7, 2, 7, 3, 6, 5, 6, 6, 5,
6, 3, 7, 2, 7, 1, 7, 0, 7, -1, 7, -2,
6, -3, 6, -5, 5, -6, 3, -6, 2, -7, 1, -7,
0, -7, -1, -7, -2, -7, -3, -6, -5, -6, -6, -5,
-6, -3, -7, -2, -7, -1, -7, 0, -7, 1, -7, 2,
-6, 3, -6, 5, -5, 6, -3, 6, -2, 7, -1, 7,
0, 7, 1, 7, 2, 6, 3, 6, 4, 5, 5, 4,
6, 3, 6, 2, 7, 1, 7, 0, 7, -1, 6, -2,
6, -3, 5, -4, 4, -5, 3, -6, 2, -6, 1, -7,
0, -7, -1, -7, -2, -6, -3, -6, -4, -5, -5, -4,
-6, -3, -6, -2, -7, -1, -7, 0, -7, 1, -6, 2,
-6, 3, -5, 4, -4, 5, -3, 6, -2, 6, -1, 7,
0, 6, 1, 6, 2, 6, 3, 5, 4, 4, 4, 4,
5, 3, 6, 2, 6, 1, 6, 0, 6, -1, 6, -2,
5, -3, 4, -4, 4, -4, 3, -5, 2, -6, 1, -6,
0, -6, -1, -6, -2, -6, -3, -5, -4, -4, -4, -4,
-5, -3, -6, -2, -6, -1, -6, 0, -6, 1, -6, 2,
-5, 3, -4, 4, -4, 4, -3, 5, -2, 6, -1, 6,
0, 5, 0, 5, 1, 5, 2, 4, 3, 4, 4, 3,
4, 2, 5, 1, 5, 0, 5, 0, 5, 0, 5, -1,
4, -2, 4, -3, 3, -4, 2, -4, 1, -5, 0, -5,
0, -5, 0, -5, -1, -5, -2, -4, -3, -4, -4, -3,
-4, -2, -5, -1, -5, 0, -5, 0, -5, 0, -5, 1,
-4, 2, -4, 3, -3, 4, -2, 4, -1, 5, 0, 5,
0, 4, 0, 4, 1, 3, 2, 3, 2, 3, 3, 2,
3, 2, 3, 1, 4, 0, 4, 0, 4, 0, 3, -1,
3, -2, 3, -2, 2, -3, 2, -3, 1, -3, 0, -4,
0, -4, 0, -4, -1, -3, -2, -3, -2, -3, -3, -2,
-3, -2, -3, -1, -4, 0, -4, 0, -4, 0, -3, 1,
-3, 2, -3, 2, -2, 3, -2, 3, -1, 3, 0, 4,
0, 2, 0, 2, 0, 2, 1, 2, 1, 2, 2, 1,
2, 1, 2, 0, 2, 0, 2, 0, 2, 0, 2, 0,
2, -1, 2, -1, 1, -2, 1, -2, 0, -2, 0, -2,
0, -2, 0, -2, 0, -2, -1, -2, -1, -2, -2, -1,
-2, -1, -2, 0, -2, 0, -2, 0, -2, 0, -2, 0,
-2, 1, -2, 1, -1, 2, -1, 2, 0, 2, 0, 2,
0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 1, 0,
1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0,
1, 0, 1, 0, 0, -1, 0, -1, 0, -1, 0, -1,
0, -1, 0, -1, 0, -1, 0, -1, 0, -1, -1, 0,
-1, 0, -1, 0, -1, 0, -1, 0, -1, 0, -1, 0,
-1, 0, -1, 0, 0, 1, 0, 1, 0, 1, 0, 1,
0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
0, -1, 0, -1, 0, -1, 0, -1, 0, -1, -1, 0,
-1, 0, -1, 0, -1, 0, -1, 0, -1, 0, -1, 0,
-1, 0, -1, 0, 0, 1, 0, 1, 0, 1, 0, 1,
0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 1, 0,
1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0,
1, 0, 1, 0, 0, -1, 0, -1, 0, -1, 0, -1,
0, -2, 0, -2, 0, -2, -1, -2, -1, -2, -2, -1,
-2, -1, -2, 0, -2, 0, -2, 0, -2, 0, -2, 0,
-2, 1, -2, 1, -1, 2, -1, 2, 0, 2, 0, 2,
0, 2, 0, 2, 0, 2, 1, 2, 1, 2, 2, 1,
2, 1, 2, 0, 2, 0, 2, 0, 2, 0, 2, 0,
2, -1, 2, -1, 1, -2, 1, -2, 0, -2, 0, -2,
0, -4, 0, -4, -1, -3, -2, -3, -2, -3, -3, -2,
-3, -2, -3, -1, -4, 0, -4, 0, -4, 0, -3, 1,
-3, 2, -3, 2, -2, 3, -2, 3, -1, 3, 0, 4,
0, 4, 0, 4, 1, 3, 2, 3, 2, 3, 3, 2,
3, 2, 3, 1, 4, 0, 4, 0, 4, 0, 3, -1,
3, -2, 3, -2, 2, -3, 2, -3, 1, -3, 0, -4,
0, -5, 0, -5, -1, -5, -2, -4, -3, -4, -4, -3,
-4, -2, -5, -1, -5, 0, -5, 0, -5, 0, -5, 1,
-4, 2, -4, 3, -3, 4, -2, 4, -1, 5, 0, 5,
0, 5, 0, 5, 1, 5, 2, 4, 3, 4, 4, 3,
4, 2, 5, 1, 5, 0, 5, 0, 5, 0, 5, -1,
4, -2, 4, -3, 3, -4, 2, -4, 1, -5, 0, -5,
0, -6, -1, -6, -2, -6, -3, -5, -4, -4, -4, -4,
-5, -3, -6, -2, -6, -1, -6, 0, -6, 1, -6, 2,
-5, 3, -4, 4, -4, 4, -3, 5, -2, 6, -1, 6,
0, 6, 1, 6, 2, 6, 3, 5, 4, 4, 4, 4,
5, 3, 6, 2, 6, 1, 6, 0, 6, -1, 6, -2,
5, -3, 4, -4, 4, -4, 3, -5, 2, -6, 1, -6,
0, -7, -1, -7, -2, -6, -3, -6, -4, -5, -5, -4,
-6, -3, -6, -2, -7, -1, -7, 0, -7, 1, -6, 2,
-6, 3, -5, 4, -4, 5, -3, 6, -2, 6, -1, 7,
0, 7, 1, 7, 2, 6, 3, 6, 4, 5, 5, 4,
6, 3, 6, 2, 7, 1, 7, 0, 7, -1, 6, -2,
6, -3, 5, -4, 4, -5, 3, -6, 2, -6, 1, -7,
0, -7, -1, -7, -2, -7, -3, -6, -5, -6, -6, -5,
-6, -3, -7, -2, -7, -1, -7, 0, -7, 1, -7, 2,
-6, 3, -6, 5, -5, 6, -3, 6, -2, 7, -1, 7,
0, 7, 1, 7, 2, 7, 3, 6, 5, 6, 6, 5,
6, 3, 7, 2, 7, 1, 7, 0, 7, -1, 7, -2,
6, -3, 6, -5, 5, -6, 3, -6, 2, -7, 1, -7,
0, -8, -1, -8, -2, -7, -4, -7, -5, -6, -6, -5,
-7, -4, -7, -2, -8, -1, -8, 0, -8, 1, -7, 2,
-7, 4, -6, 5, -5, 6, -4, 7, -2, 7, -1, 8,
0, 8, 1, 8, 2, 7, 4, 7, 5, 6, 6, 5,
7, 4, 7, 2, 8, 1, 8, 0, 8, -1, 7, -2,
7, -4, 6, -5, 5, -6, 4, -7, 2, -7, 1, -8,
0, -8, -1, -8, -2, -7, -4, -7, -5, -6, -6, -5,
-7, -4, -7, -2, -8, -1, -8, 0, -8, 1, -7, 2,
-7, 4, -6, 5, -5, 6, -4, 7, -2, 7, -1, 8,
0, 8, 1, 8, 2, 7, 4, 7, 5, 6, 6, 5,
7, 4, 7, 2, 8, 1, 8, 0, 8, -1, 7, -2,
7, -4, 6, -5, 5, -6, 4, -7, 2, -7, 1, -8,
0, -8, -1, -8, -2, -7, -4, -7, -5, -6, -6, -5,
-7, -4, -7, -2, -8, -1, -8, 0, -8, 1, -7, 2,
-7, 4, -6, 5, -5, 6, -4, 7, -2, 7, -1, 8,
0, 8, 1, 8, 2, 7, 4, 7, 5, 6, 6, 5,
7, 4, 7, 2, 8, 1, 8, 0, 8, -1, 7, -2,
7, -4, 6, -5, 5, -6, 4, -7, 2, -7, 1, -8,
0, -7, -1, -7, -2, -7, -3, -6, -5, -6, -6, -5,
-6, -3, -7, -2, -7, -1, -7, 0, -7, 1, -7, 2,
-6, 3, -6, 5, -5, 6, -3, 6, -2, 7, -1, 7,
0, 7, 1, 7, 2, 7, 3, 6, 5, 6, 6, 5,
6, 3, 7, 2, 7, 1, 7, 0, 7, -1, 7, -2,
6, -3, 6, -5, 5, -6, 3, -6, 2, -7, 1, -7,
0, -7, -1, -7, -2, -6, -3, -6, -4, -5, -5, -4,
-6, -3, -6, -2, -7, -1, -7, 0, -7, 1, -6, 2,
-6, 3, -5, 4, -4, 5, -3, 6, -2, 6, -1, 7,
0, 7, 1, 7, 2, 6, 3, 6, 4, 5, 5, 4,
6, 3, 6, 2, 7, 1, 7, 0, 7, -1, 6, -2,
6, -3, 5, -4, 4, -5, 3, -6, 2, -6, 1, -7,
0, -6, -1, -6, -2, -6, -3, -5, -4, -4, -4, -4,
-5, -3, -6, -2, -6, -1, -6, 0, -6, 1, -6, 2,
-5, 3, -4, 4, -4, 4, -3, 5, -2, 6, -1, 6,
0, 6, 1, 6, 2, 6, 3, 5, 4, 4, 4, 4,
5, 3, 6, 2, 6, 1, 6, 0, 6, -1, 6, -2,
5, -3, 4, -4, 4, -4, 3, -5, 2, -6, 1, -6,
0, -5, 0, -5, -1, -5, -2, -4, -3, -4, -4, -3,
-4, -2, -5, -1, -5, 0, -5, 0, -5, 0, -5, 1,
-4, 2, -4, 3, -3, 4, -2, 4, -1, 5, 0, 5,
0, 5, 0, 5, 1, 5, 2, 4, 3, 4, 4, 3,
4, 2, 5, 1, 5, 0, 5, 0, 5, 0, 5, -1,
4, -2, 4, -3, 3, -4, 2, -4, 1, -5, 0, -5,
0, -4, 0, -4, -1, -3, -2, -3, -2, -3, -3, -2,
-3, -2, -3, -1, -4, 0, -4, 0, -4, 0, -3, 1,
-3, 2, -3, 2, -2, 3, -2, 3, -1, 3, 0, 4,
0, 4, 0, 4, 1, 3, 2, 3, 2, 3, 3, 2,
3, 2, 3, 1, 4, 0, 4, 0, 4, 0, 3, -1,
3, -2, 3, -2, 2, -3, 2, -3, 1, -3, 0, -4,
0, -2, 0, -2, 0, -2, -1, -2, -1, -2, -2, -1,
-2, -1, -2, 0, -2, 0, -2, 0, -2, 0, -2, 0,
-2, 1, -2, 1, -1, 2, -1, 2, 0, 2, 0, 2,
0, 2, 0, 2, 0, 2, 1, 2, 1, 2, 2, 1,
2, 1, 2, 0, 2, 0, 2, 0, 2, 0, 2, 0,
2, -1, 2, -1, 1, -2, 1, -2, 0, -2, 0, -2,
0, -1, 0, -1, 0, -1, 0, -1, 0, -1, -1, 0,
-1, 0, -1, 0, -1, 0, -1, 0, -1, 0, -1, 0,
-1, 0, -1, 0, 0, 1, 0, 1, 0, 1, 0, 1,
0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 1, 0,
1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0,
1, 0, 1, 0, 0, -1, 0, -1, 0, -1, 0, -1,
0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 1, 0,
1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0,
1, 0, 1, 0, 0, -1, 0, -1, 0, -1, 0, -1,
0, -1, 0, -1, 0, -1, 0, -1, 0, -1, -1, 0,
-1, 0, -1, 0, -1, 0, -1, 0, -1, 0, -1, 0,
-1, 0, -1, 0, 0, 1, 0, 1, 0, 1, 0, 1,
0, 2, 0, 2, 0, 2, 1, 2, 1, 2, 2, 1,
2, 1, 2, 0, 2, 0, 2, 0, 2, 0, 2, 0,
2, -1, 2, -1, 1, -2, 1, -2, 0, -2, 0, -2,
0, -2, 0, -2, 0, -2, -1, -2, -1, -2, -2, -1,
-2, -1, -2, 0, -2, 0, -2, 0, -2, 0, -2, 0,
-2, 1, -2, 1, -1, 2, -1, 2, 0, 2, 0, 2,
0, 4, 0, 4, 1, 3, 2, 3, 2, 3, 3, 2,
3, 2, 3, 1, 4, 0, 4, 0, 4, 0, 3, -1,
3, -2, 3, -2, 2, -3, 2, -3, 1, -3, 0, -4,
0, -4, 0, -4, -1, -3, -2, -3, -2, -3, -3, -2,
-3, -2, -3, -1, -4, 0, -4, 0, -4, 0, -3, 1,
-3, 2, -3, 2, -2, 3, -2, 3, -1, 3, 0, 4,
0, 5, 0, 5, 1, 5, 2, 4, 3, 4, 4, 3,
4, 2, 5, 1, 5, 0, 5, 0, 5, 0, 5, -1,
4, -2, 4, -3, 3, -4, 2, -4, 1, -5, 0, -5,
0, -5, 0, -5, -1, -5, -2, -4, -3, -4, -4, -3,
-4, -2, -5, -1, -5, 0, -5, 0, -5, 0, -5, 1,
-4, 2, -4, 3, -3, 4, -2, 4, -1, 5, 0, 5,
0, 6, 1, 6, 2, 6, 3, 5, 4, 4, 4, 4,
5, 3, 6, 2, 6, 1, 6, 0, 6, -1, 6, -2,
5, -3, 4, -4, 4, -4, 3, -5, 2, -6, 1, -6,
0, -6, -1, -6, -2, -6, -3, -5, -4, -4, -4, -4,
-5, -3, -6, -2, -6, -1, -6, 0, -6, 1, -6, 2,
-5, 3, -4, 4, -4, 4, -3, 5, -2, 6, -1, 6,
0, 7, 1, 7, 2, 6, 3, 6, 4, 5, 5, 4,
6, 3, 6, 2, 7, 1, 7, 0, 7, -1, 6, -2,
6, -3, 5, -4, 4, -5, 3, -6, 2, -6, 1, -7,
0, -7, -1, -7, -2, -6, -3, -6, -4, -5, -5, -4,
-6, -3, -6, -2, -7, -1, -7, 0, -7, 1, -6, 2,
-6, 3, -5, 4, -4, 5, -3, 6, -2, 6, -1, 7,
0, 7, 1, 7, 2, 7, 3, 6, 5, 6, 6, 5,
6, 3, 7, 2, 7, 1, 7, 0, 7, -1, 7, -2,
6, -3, 6, -5, 5, -6, 3, -6, 2, -7, 1, -7,
0, -7, -1, -7, -2, -7, -3, -6, -5, -6, -6, -5,
-6, -3, -7, -2, -7, -1, -7, 0, -7, 1, -7, 2,
-6, 3, -6, 5, -5, 6, -3, 6, -2, 7, -1, 7,
0, 8, 1, 8, 2, 7, 4, 7, 5, 6, 6, 5,
7, 4, 7, 2, 8, 1, 8, 0, 8, -1, 7, -2,
7, -4, 6, -5, 5, -6, 4, -7, 2, -7, 1, -8,
0, -8, -1, -8, -2, -7, -4, -7, -5, -6, -6, -5,
-7, -4, -7, -2, -8, -1, -8, 0, -8, 1, -7, 2,
-7, 4, -6, 5, -5, 6, -4, 7, -2, 7, -1, 8
};

/* Original visibility-region filter at VA63C5D8. */
extern volatile int32_t g_lisaVisibilityRegion;

/* @original Lisa_BuildVisibilityMatrix (IGN_WIN.EXE @ 0x0044B340, original source unknown)
 * @fidelity EXACT
 * Native late save/output argument and three binary64 x87 spill exception.
 * See windows_lisa_camera_schedule.md; every conversion uses real ftol.
 */
__declspec(naked)
void Lisa_BuildVisibilityMatrix(volatile int32_t *matrix)
{
    static const double fixed_scale = 16384.0;
    static const double negative_fixed_scale = -16384.0;
    __asm {
        sub esp,MX_LOCAL
        mov eax,g_lisaCamera
        fld qword ptr [eax+MX_ROT_X]
        fmul g_lisaSceneAngleScale
        push esi
        fld st(0)
        fcos
        fld qword ptr [eax+MX_ROT_Y]
        fmul g_lisaSceneAngleScale
        fld st(0)
        fcos
        fxch st(3)
        fsin
        fld qword ptr [eax+MX_ROT_Z]
        fmul g_lisaSceneAngleScale
        fxch st(2)
        fsin
        fld st(2)
        fcos
        fstp qword ptr [esp+MX_ROLL]
        fxch st(2)
        fsin
        fld st(1)
        fmul st(0),st(3)
        fld qword ptr [esp+MX_ROLL]
        fmul st(0),st(6)
        fxch st(1)
        fstp qword ptr [esp+MX_PITCH_YAW]
        fld qword ptr [esp+MX_PITCH_YAW]
        fmul st(0),st(2)
        fsubp st(1),st(0)
        fmul fixed_scale
        call _ftol
        mov esi,[esp+MX_OUTPUT]
        mov [esi],eax
        fld st(3)
        fmul st(0),st(1)
        fmul negative_fixed_scale
        call _ftol
        mov [esi+MX_WORD],eax
        fld st(1)
        fmul st(0),st(5)
        fld qword ptr [esp+MX_ROLL]
        fmul st(0),st(4)
        fxch st(1)
        fstp qword ptr [esp+MX_PITCH_SINE]
        fld qword ptr [esp+MX_PITCH_SINE]
        fmul st(0),st(2)
        faddp st(1),st(0)
        fmul fixed_scale
        call _ftol
        mov [esi+2*MX_WORD],eax
        fld st(4)
        fmul st(0),st(1)
        fld qword ptr [esp+MX_ROLL]
        fmul qword ptr [esp+MX_PITCH_YAW]
        faddp st(1),st(0)
        fmul fixed_scale
        call _ftol
        mov [esi+3*MX_WORD],eax
        fld qword ptr [esp+MX_ROLL]
        fmul st(0),st(4)
        fmul fixed_scale
        call _ftol
        mov [esi+4*MX_WORD],eax
        fld st(2)
        fmulp st(1),st(0)
        fld qword ptr [esp+MX_ROLL]
        fmul qword ptr [esp+MX_PITCH_SINE]
        fsubp st(1),st(0)
        fmul fixed_scale
        call _ftol
        mov [esi+5*MX_WORD],eax
        fld st(2)
        fmul st(0),st(2)
        fmul negative_fixed_scale
        call _ftol
        fmul fixed_scale
        mov [esi+6*MX_WORD],eax
        call _ftol
        fxch st(2)
        fmulp st(1),st(0)
        mov [esi+7*MX_WORD],eax
        fmul fixed_scale
        call _ftol
        fstp st(0)
        mov [esi+8*MX_WORD],eax
        pop esi
        add esp,MX_LOCAL
        ret
    }
}

#include "lisa_orthographic_cull.h"

/* @original Lisa_CollectVisibleObjects (IGN_WIN.EXE @ 0x00448E70, original source unknown)
 * @fidelity EXACT
 */
#pragma optimize("", on)
#pragma optimize("s", on)
__declspec(naked)
int32_t Lisa_CollectVisibleObjects(void)
{
    __asm {
        sub esp, 0x64
        push ebx
        push esi
        push edi
        mov esi, dword ptr [g_lisaCamera]
        push ebp
        mov dword ptr [esi + 0x60], 0
        mov eax, dword ptr [esi + 0xa4]
        test eax, eax
        je collect_from_visibility_template
        fld qword ptr [esi + 0x20]
        fmul qword ptr [g_lisaCullNumeric+8]
        cdq
        mov ecx, 3
        idiv ecx
        mov dword ptr [esp + 0x14], eax
        mov eax, dword ptr [esi + 0xa4]
        fild dword ptr [esp + 0x14]
        fld st(1)
        fcos
        cdq
        sub eax, edx
        sar eax, 1
        mov edi, eax
        fmul st(0), st(1)
        call _ftol
        fld qword ptr [esi + 0x10]
        mov ebx, eax
        call _ftol
        cdq
        and edx, 0xff
        fxch st(1)
        fsin
        add eax, edx
        sar eax, 8
        add ebx, eax
        sub ebx, edi
        imul ebx, dword ptr [g_lisaGridColumns]
        fmulp st(1), st(0)
        call _ftol
        fld qword ptr [esi]
        add ebx, eax
        call _ftol
        cdq
        and edx, 0xff
        add eax, edx
        sar eax, 8
        add ebx, eax
        mov eax, dword ptr [g_lisaGridCells]
        sub ebx, edi
        mov edi, dword ptr [g_lisaVisibilityRegion]
        test edi, edi
        nop
        lea ecx, [eax + ebx*4]
        mov eax, dword ptr [esi + 0xa4]
        jne loc_143
        test eax, eax
        jle project_collected_objects
        mov eax, dword ptr [g_lisaGridColumns]
        mov edx, dword ptr [esi + 0xa4]
        sub eax, edx
        mov dword ptr [esp + 0x10], edx
        shl eax, 2
        mov edx, dword ptr [g_lisaVisibleObjects]
        mov dword ptr [esp + 0x14], eax
    loc_0db:
        mov eax, dword ptr [esi + 0xa4]
        test eax, eax
        jle short loc_12d
        mov edi, eax
        xor ebp, ebp
    loc_0e9:
        mov eax, dword ptr [ecx]
        test eax, eax
        je short loc_127
        mov ebx, dword ptr [eax]
        cmp ebx, eax
        jne short loc_127
        mov ebx, dword ptr [esi + 0x60]
        inc ebx
        cmp dword ptr [eax + 0x26], ebp
        mov dword ptr [esi + 0x60], ebx
        nop
        mov dword ptr [edx + ebx*4 - 4], eax
        je short loc_127
        lea ebx, [edx + ebx*4]
        mov dword ptr [esp + 0x18], ecx
    loc_10d:
        mov eax, dword ptr [eax + 0x26]
        cmp dword ptr [eax], eax
        jne short loc_11c
        mov dword ptr [ebx], eax
        add ebx, 4
        inc dword ptr [esi + 0x60]
    loc_11c:
        mov ecx, dword ptr [eax + 0x26]
        test ecx, ecx
        jne short loc_10d
        mov ecx, dword ptr [esp + 0x18]
    loc_127:
        add ecx, 4
        dec edi
        jne short loc_0e9
    loc_12d:
        mov eax, dword ptr [esp + 0x14]
        mov ebx, dword ptr [esp + 0x10]
        add ecx, eax
        dec ebx
        mov dword ptr [esp + 0x10], ebx
        jne short loc_0db
        jmp project_collected_objects
    loc_143:
        test eax, eax
        jle project_collected_objects
        mov eax, dword ptr [g_lisaGridColumns]
        mov edx, dword ptr [esi + 0xa4]
        sub eax, edx
        mov dword ptr [esp + 0x18], edx
        shl eax, 2
        mov edx, dword ptr [g_lisaVisibleObjects]
        mov dword ptr [esp + 0x14], eax
    loc_169:
        mov eax, dword ptr [esi + 0xa4]
        test eax, eax
        jle short loc_1e0
        mov dword ptr [esp + 0x10], eax
    loc_177:
        mov ebx, dword ptr [ecx]
        test ebx, ebx
        je short loc_1d2
        mov eax, dword ptr [ebx]
        cmp eax, ebx
        jne short loc_1d2
        mov ax, word ptr [ebx + 0x24]
        test ax, ax
        je short loc_193
        movsx eax, ax
        cmp eax, edi
        jne short loc_19f
    loc_193:
        mov eax, dword ptr [esi + 0x60]
        inc eax
        mov dword ptr [esi + 0x60], eax
        nop
        mov dword ptr [edx + eax*4 - 4], ebx
    loc_19f:
        mov eax, dword ptr [ebx + 0x26]
        test eax, eax
        je short loc_1d2
        mov eax, dword ptr [esi + 0x60]
        lea eax, [edx + eax*4]
    loc_1ac:
        mov ebx, dword ptr [ebx + 0x26]
        cmp dword ptr [ebx], ebx
        jne short loc_1cb
        mov bp, word ptr [ebx + 0x24]
        test bp, bp
        je short loc_1c3
        movsx ebp, bp
        cmp ebp, edi
        jne short loc_1cb
    loc_1c3:
        mov dword ptr [eax], ebx
        add eax, 4
        inc dword ptr [esi + 0x60]
    loc_1cb:
        mov ebp, dword ptr [ebx + 0x26]
        test ebp, ebp
        jne short loc_1ac
    loc_1d2:
        add ecx, 4
        mov eax, dword ptr [esp + 0x10]
        dec eax
        mov dword ptr [esp + 0x10], eax
        jne short loc_177
    loc_1e0:
        mov eax, dword ptr [esp + 0x14]
        mov ebx, dword ptr [esp + 0x18]
        add ecx, eax
        dec ebx
        mov dword ptr [esp + 0x18], ebx
        jne loc_169
        jmp project_collected_objects
    collect_from_visibility_template:
        fld qword ptr [esi + 0x18]
        fmul qword ptr [g_lisaCullNumeric]
        call _ftol
        fld qword ptr [esi + 0x20]
        fmul qword ptr [g_lisaCullNumeric]
        shl eax, 2
        lea edi, [eax + eax*8]
        call _ftol
        fld qword ptr [esi + 0x10]
        add edi, eax
        call _ftol
        cdq
        shl edi, 3
        and edx, 0xff
        add eax, edx
        fld qword ptr [esi]
        sar eax, 8
        mov ebx, dword ptr g_lisaVisibilityOffsets[edi+4]
        add ebx, eax
        mov eax, dword ptr [g_lisaVisibilityRowTemplate+4]
        add ebx, eax
        imul ebx, dword ptr [g_lisaGridColumns]
        call _ftol
        cdq
        and edx, 0xff
        mov ecx, dword ptr [g_lisaVisibilityRowTemplate+8]
        add eax, edx
        sar eax, 8
        mov dword ptr [esp + 0x10], 3
        add ebx, eax
        mov eax, dword ptr g_lisaVisibilityOffsets[edi]
        add ebx, eax
        mov edi, dword ptr [g_lisaVisibilityRegion]
        add ebx, ecx
        mov eax, dword ptr [g_lisaGridCells]
        test edi, edi
        nop
        lea ecx, [eax + ebx*4]
        mov eax, dword ptr [g_lisaVisibilityRowTemplate+12]
        jne loc_33a
        cmp eax, 0xffffec78
        je project_collected_objects
        mov edx, dword ptr [g_lisaVisibleObjects]
    loc_2a5:
        mov eax, dword ptr [esp + 0x10]
        mov edi, dword ptr g_lisaVisibilityRowTemplate[eax*4]
        test edi, edi
        jle short loc_2fd
        xor ebx, ebx
    loc_2b6:
        mov ebp, dword ptr [ecx + 4]
        add ecx, 4
        test ebp, ebp
        je short loc_2fa
        mov eax, dword ptr [ebp]
        cmp eax, ebp
        jne short loc_2fa
        mov eax, dword ptr [esi + 0x60]
        inc eax
        cmp dword ptr [ebp + 0x26], ebx
        mov dword ptr [esi + 0x60], eax
        nop
        mov dword ptr [edx + eax*4 - 4], ebp
        je short loc_2fa
        lea eax, [edx + eax*4]
        mov dword ptr [esp + 0x18], ecx
    loc_2df:
        mov ebp, dword ptr [ebp + 0x26]
        cmp dword ptr [ebp], ebp
        jne short loc_2ef
        mov dword ptr [eax], ebp
        add eax, 4
        inc dword ptr [esi + 0x60]
    loc_2ef:
        mov ecx, dword ptr [ebp + 0x26]
        test ecx, ecx
        jne short loc_2df
        mov ecx, dword ptr [esp + 0x18]
    loc_2fa:
        dec edi
        jne short loc_2b6
    loc_2fd:
        mov eax, dword ptr [esp + 0x10]
        mov ebx, dword ptr [g_lisaGridColumns]
        inc eax
        mov dword ptr [esp + 0x10], eax
        mov ebp, dword ptr [esp + 0x10]
        mov eax, dword ptr g_lisaVisibilityRowTemplate[eax*4]
        add eax, ebx
        inc ebp
        mov dword ptr [esp + 0x10], ebp
        nop
        mov edi, dword ptr g_lisaVisibilityRowTemplate[ebp*4]
        lea ecx, [ecx + eax*4]
        cmp edi, 0xffffec78
        jne loc_2a5
        jmp project_collected_objects
    loc_33a:
        cmp eax, 0xffffec78
        je project_collected_objects
        mov edx, dword ptr [g_lisaVisibleObjects]
    loc_34b:
        mov eax, dword ptr [esp + 0x10]
        mov eax, dword ptr g_lisaVisibilityRowTemplate[eax*4]
        test eax, eax
        jle short loc_3c8
        mov dword ptr [esp + 0x14], eax
    loc_35e:
        mov ebx, dword ptr [ecx + 4]
        add ecx, 4
        test ebx, ebx
        je short loc_3bd
        mov eax, dword ptr [ebx]
        cmp eax, ebx
        jne short loc_3bd
        mov ax, word ptr [ebx + 0x24]
        test ax, ax
        je short loc_37e
        movsx eax, ax
        cmp eax, edi
        jne short loc_38a
    loc_37e:
        mov eax, dword ptr [esi + 0x60]
        inc eax
        mov dword ptr [esi + 0x60], eax
        nop
        mov dword ptr [edx + eax*4 - 4], ebx
    loc_38a:
        mov eax, dword ptr [ebx + 0x26]
        test eax, eax
        je short loc_3bd
        mov eax, dword ptr [esi + 0x60]
        lea eax, [edx + eax*4]
    loc_397:
        mov ebx, dword ptr [ebx + 0x26]
        cmp dword ptr [ebx], ebx
        jne short loc_3b6
        mov bp, word ptr [ebx + 0x24]
        test bp, bp
        je short loc_3ae
        movsx ebp, bp
        cmp ebp, edi
        jne short loc_3b6
    loc_3ae:
        mov dword ptr [eax], ebx
        add eax, 4
        inc dword ptr [esi + 0x60]
    loc_3b6:
        mov ebp, dword ptr [ebx + 0x26]
        test ebp, ebp
        jne short loc_397
    loc_3bd:
        mov eax, dword ptr [esp + 0x14]
        dec eax
        mov dword ptr [esp + 0x14], eax
        jne short loc_35e
    loc_3c8:
        mov eax, dword ptr [esp + 0x10]
        mov ebx, dword ptr [g_lisaGridColumns]
        inc eax
        mov dword ptr [esp + 0x10], eax
        mov ebp, dword ptr [esp + 0x10]
        mov eax, dword ptr g_lisaVisibilityRowTemplate[eax*4]
        add eax, ebx
        inc ebp
        mov dword ptr [esp + 0x10], ebp
        nop
        mov ebx, dword ptr g_lisaVisibilityRowTemplate[ebp*4]
        lea ecx, [ecx + eax*4]
        cmp ebx, 0xffffec78
        jne loc_34b
    project_collected_objects:
        mov eax, dword ptr [esi + 0x80]
        mov ecx, dword ptr [esi + 0x88]
        mov edx, dword ptr [esi + 0x9c]
        mov dword ptr [esp + 0x1c], ecx
        neg eax
        mov dword ptr [esp + 0x34], eax
        mov dword ptr [esp + 0x10], edx
        mov eax, dword ptr [esi + 0x84]
        neg eax
        mov dword ptr [esp + 0x38], eax
        mov eax, dword ptr [esi + 0xa0]
        mov dword ptr [esp + 0x44], eax
        mov eax, dword ptr [g_lisaRasterClipLeftFixed]
        sar eax, 8
        mov dword ptr [esp + 0x18], eax
        mov eax, dword ptr [g_lisaRasterClipRightBound]
        sar eax, 8
        mov dword ptr [esp + 0x40], eax
        mov eax, dword ptr [g_lisaRasterClipTopBound]
        sar eax, 8
        lea ecx, [esp + 0x50]
        mov dword ptr [esp + 0x48], eax
        push ecx
        mov eax, dword ptr [g_lisaRasterClipBottomBound]
        sar eax, 8
        mov dword ptr [esp + 0x50], eax
        call Lisa_BuildVisibilityMatrix
        add esp, 4
        mov esi, dword ptr [g_lisaCamera]
        mov ecx, dword ptr [esi + 0x60]
        mov dword ptr [esi + 0x64], ecx
        test ecx, ecx
        mov dword ptr [esi + 0x60], 0
        jle finish_collection
        mov eax, dword ptr [g_lisaVisibleObjects]
        mov dword ptr [esp + 0x3c], ecx
        mov dword ptr [esp + 0x2c], eax
        mov dword ptr [esp + 0x30], eax
    project_next_object:
        mov eax, dword ptr [esp + 0x30]
        mov edi, dword ptr [eax]
        fild dword ptr [edi + 0xc]
        fsub qword ptr [esi]
        call _ftol
        fild dword ptr [edi + 0x10]
        mov dword ptr [esp + 0x24], eax
        fsub qword ptr [esi + 8]
        call _ftol
        fild dword ptr [edi + 0x14]
        mov dword ptr [esp + 0x20], eax
        fsub qword ptr [esi + 0x10]
        call _ftol
        mov ecx, eax
        mov dword ptr [esp + 0x14], eax
        movsx edx, word ptr [edi + 0x22]
        mov eax, dword ptr [esp + 0x20]
        mov dword ptr [esp + 0x28], edx
        imul ecx, dword ptr [esp + 0x70]
        imul eax, dword ptr [esp + 0x6c]
        add ecx, eax
        mov eax, dword ptr [esp + 0x24]
        imul eax, dword ptr [esp + 0x68]
        add ecx, eax
        sar ecx, 0xf
        add ecx, dword ptr [esp + 0x1c]
        mov eax, ecx
        add eax, edx
        js advance_projected_object
        mov eax, dword ptr [esp + 0x1c]
        cmp ecx, eax
        jge short loc_511
        mov ecx, eax
    loc_511:
        mov eax, dword ptr [esp + 0x14]
        mov edx, dword ptr [esp + 0x20]
        mov ebx, dword ptr [esp + 0x10]
        mov ebp, 2
        imul eax, dword ptr [esp + 0x58]
        imul edx, dword ptr [esp + 0x54]
        add eax, edx
        mov edx, dword ptr [esp + 0x24]
        imul edx, dword ptr [esp + 0x50]
        add eax, edx
        sar eax, 0xf
        imul eax, dword ptr [esp + 0x34]
        cdq
        idiv ecx
        add ebx, eax
        mov eax, dword ptr [esp + 0x34]
        imul eax, dword ptr [esp + 0x28]
        cdq
        idiv ecx
        sub ebp, eax
        mov edx, dword ptr [esp + 0x18]
        lea eax, [ebp + ebx]
        cmp eax, edx
        jge short loc_56a
        sub ebx, ebp
        mov eax, dword ptr [esp + 0x40]
        cmp ebx, eax
        jg short advance_projected_object
    loc_56a:
        mov eax, dword ptr [esp + 0x14]
        mov edx, dword ptr [esp + 0x20]
        mov ebx, dword ptr [esp + 0x44]
        mov ebp, 2
        imul eax, dword ptr [esp + 0x64]
        imul edx, dword ptr [esp + 0x60]
        add eax, edx
        mov edx, dword ptr [esp + 0x24]
        imul edx, dword ptr [esp + 0x5c]
        add eax, edx
        sar eax, 0xf
        imul eax, dword ptr [esp + 0x38]
        cdq
        idiv ecx
        add ebx, eax
        mov eax, dword ptr [esp + 0x38]
        imul eax, dword ptr [esp + 0x28]
        cdq
        idiv ecx
        sub ebp, eax
        mov ecx, dword ptr [esp + 0x48]
        lea eax, [ebx + ebp]
        cmp eax, ecx
        jle short advance_projected_object
        sub ebx, ebp
        mov eax, dword ptr [esp + 0x4c]
        cmp ebx, eax
        jge short advance_projected_object
        mov eax, dword ptr [esp + 0x2c]
        mov ecx, dword ptr [esi + 0x60]
        add eax, 4
        inc ecx
        mov dword ptr [esp + 0x2c], eax
        mov dword ptr [esi + 0x60], ecx
        mov dword ptr [eax - 4], edi
    advance_projected_object:
        mov eax, dword ptr [esp + 0x30]
        mov ecx, dword ptr [esp + 0x3c]
        add eax, 4
        dec ecx
        mov dword ptr [esp + 0x30], eax
        mov dword ptr [esp + 0x3c], ecx
        jne project_next_object
    finish_collection:
        xor eax, eax
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, 0x64
        ret
    }
}

extern volatile int32_t g_lisaCullLeft;
extern volatile int32_t g_lisaCullRight;
extern volatile int32_t g_lisaCullTop;
extern volatile int32_t g_lisaCullBottom;
extern volatile int32_t g_lisaCullScaleX;
extern volatile int32_t g_lisaCullScaleY;
volatile int32_t g_lisaCullClipDirty = 1;
extern volatile float g_lisaCullNormals[5][3];
/* @original Lisa_CullObjects (IGN_WIN.EXE @ 0x00449470, original source unknown) */
#pragma optimize("", on)
#pragma optimize("s", on)
__declspec(naked)
int32_t Lisa_CullObjects(void)
{
    __asm {
        sub esp, 0x70
        push ebx
        push esi
        push edi
        mov ebx, dword ptr [g_lisaCamera]
        push ebp
        mov eax, dword ptr [ebx + 0xa4]
        mov dword ptr [esp + 0x18], eax
        test eax, eax
        mov ebx, dword ptr [g_lisaCamera]
        je collect_from_visibility_template
        mov dword ptr [ebx + 0x60], 0
        add ebx, 0x60
        mov ecx, dword ptr [g_lisaCamera]
        mov dword ptr [esp + 0x14], ebx
        add ecx, 0x20
        mov ebx, 3
        cdq
        fld qword ptr [ecx]
        fmul qword ptr [g_lisaCullNumeric+8]
        idiv ebx
        mov dword ptr [esp + 0x28], ecx
        mov dword ptr [esp + 0x30], eax
        fild dword ptr [esp + 0x30]
        mov eax, dword ptr [esp + 0x18]
        mov ecx, dword ptr [g_lisaCamera]
        fld st(1)
        fcos
        add ecx, 0x10
        cdq
        mov dword ptr [esp + 0x2c], ecx
        sub eax, edx
        sar eax, 1
        mov edi, eax
        fmul st(0), st(1)
        call _ftol
        mov esi, eax
        mov ecx, dword ptr [esp + 0x2c]
        fld qword ptr [ecx]
        call _ftol
        cdq
        and edx, 0xff
        fxch st(1)
        fsin
        add eax, edx
        sar eax, 8
        add esi, eax
        sub esi, edi
        imul esi, dword ptr [g_lisaGridColumns]
        fmulp st(1), st(0)
        call _ftol
        add esi, eax
        mov ebx, dword ptr [g_lisaCamera]
        fld qword ptr [ebx]
        call _ftol
        cdq
        and edx, 0xff
        add eax, edx
        mov edx, dword ptr [g_lisaVisibilityRegion]
        sar eax, 8
        add esi, eax
        mov eax, dword ptr [g_lisaGridCells]
        sub esi, edi
        test edx, edx
        lea ecx, [eax + esi*4]
        mov eax, dword ptr [esp + 0x18]
        jne loc_182
        test eax, eax
        jle loc_4b9
        mov ebx, dword ptr [esp + 0x18]
        mov dword ptr [esp + 0x1c], eax
        mov eax, dword ptr [g_lisaGridColumns]
        mov edx, dword ptr [esp + 0x1c]
        sub eax, edx
        mov esi, dword ptr [g_lisaVisibleObjects]
        shl eax, 2
        mov dword ptr [esp + 0x20], ebx
        mov dword ptr [esp + 0x10], eax
        mov dword ptr [esp + 0x18], ebx
    loc_113:
        mov eax, dword ptr [esp + 0x1c]
        test eax, eax
        jle short loc_16c
        mov eax, dword ptr [esp + 0x20]
        xor edx, edx
    loc_121:
        mov ebp, dword ptr [ecx]
        test ebp, ebp
        je short loc_166
        mov ebx, dword ptr [ebp]
        cmp ebx, ebp
        jne short loc_166
        mov ebx, dword ptr [esp + 0x14]
        mov edi, dword ptr [ebx]
        mov dword ptr [esi + edi*4], ebp
        inc edi
        mov dword ptr [ebx], edi
        mov ebx, dword ptr [ebp + 0x26]
        test ebx, ebx
        je short loc_166
        lea edi, [esi + edi*4]
        mov dword ptr [esp + 0x30], eax
    loc_148:
        mov ebp, dword ptr [ebp + 0x26]
        cmp dword ptr [ebp], ebp
        jne short loc_15b
        mov ebx, dword ptr [esp + 0x14]
        mov dword ptr [edi], ebp
        add edi, 4
        inc dword ptr [ebx]
    loc_15b:
        mov eax, dword ptr [ebp + 0x26]
        test eax, eax
        jne short loc_148
        mov eax, dword ptr [esp + 0x30]
    loc_166:
        add ecx, 4
        dec eax
        jne short loc_121
    loc_16c:
        mov eax, dword ptr [esp + 0x10]
        mov edx, dword ptr [esp + 0x18]
        add ecx, eax
        dec edx
        mov dword ptr [esp + 0x18], edx
        jne short loc_113
        jmp check_cached_frustum
    loc_182:
        test eax, eax
        jle loc_4b1
        mov dword ptr [esp + 0x10], eax
        mov eax, dword ptr [g_lisaGridColumns]
        mov ebx, dword ptr [esp + 0x10]
        mov esi, dword ptr [g_lisaVisibleObjects]
        sub eax, ebx
        shl eax, 2
        mov dword ptr [esp + 0x30], eax
        mov ebp, dword ptr [esp + 0x18]
        mov dword ptr [esp + 0x20], ebp
        mov dword ptr [esp + 0x18], ebp
    loc_1b2:
        mov eax, dword ptr [esp + 0x10]
        test eax, eax
        jle loc_241
        mov eax, dword ptr [esp + 0x20]
        xor edi, edi
        mov dword ptr [esp + 0x1c], eax
    loc_1c8:
        mov ebp, dword ptr [ecx]
        test ebp, ebp
        je short loc_233
        mov eax, dword ptr [ebp]
        cmp eax, ebp
        jne short loc_233
        mov ax, word ptr [ebp + 0x24]
        test ax, ax
        je short loc_1e5
        movsx eax, ax
        cmp eax, edx
        jne short loc_1f1
    loc_1e5:
        mov ebx, dword ptr [esp + 0x14]
        mov eax, dword ptr [ebx]
        mov dword ptr [esi + eax*4], ebp
        inc eax
        mov dword ptr [ebx], eax
    loc_1f1:
        mov eax, dword ptr [ebp + 0x26]
        test eax, eax
        je short loc_233
        mov ebx, dword ptr [esp + 0x14]
        mov dword ptr [esp + 0x24], ecx
        mov eax, dword ptr [ebx]
        lea eax, [esi + eax*4]
    loc_205:
        mov ebp, dword ptr [ebp + 0x26]
        cmp dword ptr [ebp], ebp
        jne short loc_228
        mov bx, word ptr [ebp + 0x24]
        test bx, bx
        je short loc_21d
        movsx ebx, bx
        cmp ebx, edx
        jne short loc_228
    loc_21d:
        mov ebx, dword ptr [esp + 0x14]
        mov dword ptr [eax], ebp
        add eax, 4
        inc dword ptr [ebx]
    loc_228:
        mov ecx, dword ptr [ebp + 0x26]
        test ecx, ecx
        jne short loc_205
        mov ecx, dword ptr [esp + 0x24]
    loc_233:
        add ecx, 4
        mov eax, dword ptr [esp + 0x1c]
        dec eax
        mov dword ptr [esp + 0x1c], eax
        jne short loc_1c8
    loc_241:
        mov eax, dword ptr [esp + 0x30]
        mov ebx, dword ptr [esp + 0x18]
        add ecx, eax
        dec ebx
        mov dword ptr [esp + 0x18], ebx
        jne loc_1b2
        jmp check_cached_frustum
    collect_from_visibility_template:
        mov dword ptr [ebx + 0x60], 0
        add ebx, 0x60
        mov ecx, dword ptr [g_lisaCamera]
        mov dword ptr [esp + 0x14], ebx
        add ecx, 0x20
        mov ebx, dword ptr [g_lisaCamera]
        mov dword ptr [esp + 0x28], ecx
        fld qword ptr [ebx + 0x18]
        fmul qword ptr [g_lisaCullNumeric]
        call _ftol
        shl eax, 2
        mov ecx, dword ptr [esp + 0x28]
        fld qword ptr [ecx]
        fmul qword ptr [g_lisaCullNumeric]
        lea esi, [eax + eax*8]
        call _ftol
        add esi, eax
        mov ebx, dword ptr [g_lisaCamera]
        shl esi, 3
        add ebx, 0x10
        mov dword ptr [esp + 0x2c], ebx
        fld qword ptr [ebx]
        call _ftol
        cdq
        and edx, 0xff
        mov edi, dword ptr g_lisaVisibilityOffsets[esi+4]
        add eax, edx
        mov ebx, dword ptr [g_lisaCamera]
        sar eax, 8
        fld qword ptr [ebx]
        add edi, eax
        mov eax, dword ptr [g_lisaVisibilityRowTemplate+4]
        add edi, eax
        imul edi, dword ptr [g_lisaGridColumns]
        call _ftol
        cdq
        and edx, 0xff
        mov ecx, dword ptr [g_lisaVisibilityRowTemplate+8]
        add eax, edx
        sar eax, 8
        add edi, eax
        mov edx, dword ptr [g_lisaVisibilityRegion]
        add edi, dword ptr g_lisaVisibilityOffsets[esi]
        mov eax, dword ptr [g_lisaGridCells]
        add edi, ecx
        test edx, edx
        mov dword ptr [esp + 0x10], 3
        lea ecx, [eax + edi*4]
        mov eax, dword ptr [g_lisaVisibilityRowTemplate+12]
        jne loc_3d3
        mov esi, dword ptr [g_lisaVisibleObjects]
        cmp eax, 0xffffec78
        je check_cached_frustum
    loc_339:
        mov eax, dword ptr [esp + 0x10]
        mov edi, dword ptr g_lisaVisibilityRowTemplate[eax*4]
        test edi, edi
        jle short loc_396
        xor edx, edx
    loc_34a:
        mov ebp, dword ptr [ecx + 4]
        add ecx, 4
        test ebp, ebp
        je short loc_393
        mov eax, dword ptr [ebp]
        cmp eax, ebp
        jne short loc_393
        mov ebx, dword ptr [esp + 0x14]
        mov eax, dword ptr [ebx]
        mov dword ptr [esi + eax*4], ebp
        inc eax
        mov dword ptr [ebx], eax
        mov ebx, dword ptr [ebp + 0x26]
        test ebx, ebx
        je short loc_393
        lea eax, [esi + eax*4]
        mov dword ptr [esp + 0x24], ecx
    loc_375:
        mov ebp, dword ptr [ebp + 0x26]
        cmp dword ptr [ebp], ebp
        jne short loc_388
        mov ebx, dword ptr [esp + 0x14]
        mov dword ptr [eax], ebp
        add eax, 4
        inc dword ptr [ebx]
    loc_388:
        mov ecx, dword ptr [ebp + 0x26]
        test ecx, ecx
        jne short loc_375
        mov ecx, dword ptr [esp + 0x24]
    loc_393:
        dec edi
        jne short loc_34a
    loc_396:
        mov eax, dword ptr [esp + 0x10]
        mov edx, dword ptr [g_lisaGridColumns]
        inc eax
        mov dword ptr [esp + 0x10], eax
        mov ebx, dword ptr [esp + 0x10]
        mov eax, dword ptr g_lisaVisibilityRowTemplate[eax*4]
        add eax, edx
        inc ebx
        mov dword ptr [esp + 0x10], ebx
        nop
        mov ebp, dword ptr g_lisaVisibilityRowTemplate[ebx*4]
        lea ecx, [ecx + eax*4]
        cmp ebp, 0xffffec78
        jne loc_339
        jmp check_cached_frustum
    loc_3d3:
        mov esi, dword ptr [g_lisaVisibleObjects]
        cmp eax, 0xffffec78
        je check_cached_frustum
    loc_3e4:
        mov eax, dword ptr [esp + 0x10]
        mov eax, dword ptr g_lisaVisibilityRowTemplate[eax*4]
        test eax, eax
        jle loc_477
        xor edi, edi
        mov dword ptr [esp + 0x30], eax
    loc_3fd:
        mov ebp, dword ptr [ecx + 4]
        add ecx, 4
        test ebp, ebp
        je short loc_46c
        mov eax, dword ptr [ebp]
        cmp eax, ebp
        jne short loc_46c
        mov ax, word ptr [ebp + 0x24]
        test ax, ax
        je short loc_41e
        movsx eax, ax
        cmp eax, edx
        jne short loc_42a
    loc_41e:
        mov ebx, dword ptr [esp + 0x14]
        mov eax, dword ptr [ebx]
        mov dword ptr [esi + eax*4], ebp
        inc eax
        mov dword ptr [ebx], eax
    loc_42a:
        mov eax, dword ptr [ebp + 0x26]
        test eax, eax
        je short loc_46c
        mov ebx, dword ptr [esp + 0x14]
        mov dword ptr [esp + 0x24], ecx
        mov eax, dword ptr [ebx]
        lea eax, [esi + eax*4]
    loc_43e:
        mov ebp, dword ptr [ebp + 0x26]
        cmp dword ptr [ebp], ebp
        jne short loc_461
        mov bx, word ptr [ebp + 0x24]
        test bx, bx
        je short loc_456
        movsx ebx, bx
        cmp ebx, edx
        jne short loc_461
    loc_456:
        mov ebx, dword ptr [esp + 0x14]
        mov dword ptr [eax], ebp
        add eax, 4
        inc dword ptr [ebx]
    loc_461:
        mov ecx, dword ptr [ebp + 0x26]
        test ecx, ecx
        jne short loc_43e
        mov ecx, dword ptr [esp + 0x24]
    loc_46c:
        mov eax, dword ptr [esp + 0x30]
        dec eax
        mov dword ptr [esp + 0x30], eax
        jne short loc_3fd
    loc_477:
        mov eax, dword ptr [esp + 0x10]
        mov ebx, dword ptr [g_lisaGridColumns]
        inc eax
        mov dword ptr [esp + 0x10], eax
        mov ebp, dword ptr [esp + 0x10]
        mov eax, dword ptr g_lisaVisibilityRowTemplate[eax*4]
        add eax, ebx
        inc ebp
        mov dword ptr [esp + 0x10], ebp
        nop
        mov edi, dword ptr g_lisaVisibilityRowTemplate[ebp*4]
        lea ecx, [ecx + eax*4]
        cmp edi, 0xffffec78
        jne loc_3e4
        jmp short check_cached_frustum
    loc_4b1:
        mov esi, dword ptr [g_lisaVisibleObjects]
        jmp short check_cached_frustum
    loc_4b9:
        mov esi, dword ptr [g_lisaVisibleObjects]
    check_cached_frustum:
        mov ebx, dword ptr [g_lisaCamera]
        mov ebp, dword ptr [g_lisaRasterClipLeftFixed]
        mov edi, ebp
        mov ecx, dword ptr [g_lisaCullLeft]
        mov edx, dword ptr [ebx + 0x9c]
        mov eax, edx
        shl eax, 8
        sub edi, eax
        cmp ecx, edi
        jne short rebuild_clip_normals
        mov ebx, dword ptr [g_lisaRasterClipRightBound]
        mov ecx, dword ptr [g_lisaCullRight]
        sub ebx, eax
        cmp ebx, ecx
        jne short rebuild_clip_normals
        mov ebx, dword ptr [g_lisaCamera]
        mov ecx, dword ptr [ebx + 0xa0]
        mov ebx, dword ptr [g_lisaRasterClipTopBound]
        shl ecx, 8
        sub ebx, ecx
        cmp ebx, dword ptr [g_lisaCullTop]
        jne short rebuild_clip_normals
        mov ebx, dword ptr [g_lisaRasterClipBottomBound]
        sub ebx, ecx
        mov ecx, dword ptr [g_lisaCullBottom]
        cmp ebx, ecx
        jne short rebuild_clip_normals
        mov ecx, dword ptr [g_lisaCullScaleX]
        mov ebx, dword ptr [g_lisaCamera]
        cmp dword ptr [ebx + 0x80], ecx
        jne short rebuild_clip_normals
        mov ecx, dword ptr [g_lisaCullScaleY]
        cmp dword ptr [ebx + 0x84], ecx
        jne short rebuild_clip_normals
        mov ecx, dword ptr [g_lisaCullClipDirty]
        cmp ecx, 1
        jne build_camera_matrix
    rebuild_clip_normals:
        xor ecx, ecx
        mov ebx, dword ptr [g_lisaCamera]
        mov dword ptr [g_lisaCullClipDirty], ecx
        mov dword ptr [g_lisaCullLeft], edi
        mov edi, dword ptr [g_lisaRasterClipRightBound]
        sub edi, eax
        mov dword ptr [g_lisaCullRight], edi
        mov edi, dword ptr [ebx + 0xa0]
        mov eax, edi
        mov ebx, dword ptr [g_lisaRasterClipTopBound]
        shl eax, 8
        sub ebx, eax
        mov dword ptr [g_lisaCullTop], ebx
        mov ebx, dword ptr [g_lisaRasterClipBottomBound]
        sub ebx, eax
        mov dword ptr [g_lisaCullBottom], ebx
        mov ebx, dword ptr [g_lisaCamera]
        mov eax, dword ptr [ebx + 0x80]
        mov ebx, dword ptr [ebx + 0x84]
        mov dword ptr [g_lisaCullScaleX], eax
        mov dword ptr [g_lisaCullScaleY], ebx
        fild dword ptr [g_lisaCullScaleX]
        mov eax, 0xffffffff
        sub eax, edx
        fmul qword ptr [g_lisaCullNumeric+16]
        shl eax, 8
        add eax, ebp
        mov dword ptr [esp + 0x30], eax
        mov eax, 1
        fild dword ptr [esp + 0x30]
        sub eax, edx
        mov edx, dword ptr [g_lisaRasterClipRightBound]
        shl eax, 8
        fmul qword ptr [g_lisaCullNumeric+24]
        fild dword ptr [g_lisaCullScaleY]
        fxch st(1)
        fdiv st(0), st(2)
        add eax, edx
        mov dword ptr [esp + 0x30], eax
        mov eax, 0xffffffff
        sub eax, edi
        mov ebp, dword ptr [g_lisaRasterClipTopBound]
        shl eax, 8
        add eax, ebp
        fxch st(1)
        fmul qword ptr [g_lisaCullNumeric+16]
        fild dword ptr [esp + 0x30]
        mov dword ptr [esp + 0x30], eax
        mov eax, 1
        sub eax, edi
        mov edx, dword ptr [g_lisaRasterClipBottomBound]
        fmul qword ptr [g_lisaCullNumeric+24]
        shl eax, 8
        add eax, edx
        fdiv st(0), st(3)
        fild dword ptr [esp + 0x30]
        mov dword ptr [esp + 0x30], eax
        fmul qword ptr [g_lisaCullNumeric+24]
        fild dword ptr [esp + 0x30]
        fxch st(1)
        fdiv st(0), st(3)
        mov eax, 0x447a0000
        fxch st(1)
        fmul qword ptr [g_lisaCullNumeric+24]
        fld st(4)
        fxch st(1)
        fdiv st(0), st(4)
        fxch st(1)
        fstp dword ptr [esp + 0x30]
        fld st(1)
        fstp dword ptr [esp + 0x34]
        mov dword ptr [esp + 0x38], eax
        fld st(2)
        fstp dword ptr [esp + 0x3c]
        fxch st(1)
        fstp dword ptr [esp + 0x40]
        mov dword ptr [esp + 0x44], eax
        fxch st(1)
        fstp dword ptr [esp + 0x48]
        fld st(0)
        xor edx, edx
        fstp dword ptr [esp + 0x4c]
        fxch st(3)
        fstp st(0)
        mov dword ptr [esp + 0x50], eax
        fstp st(0)
        fstp dword ptr [esp + 0x54]
        fstp dword ptr [esp + 0x58]
        mov dword ptr [esp + 0x5c], eax
        jmp short calculate_clip_normal
    loc_6af:
        fstp dword ptr g_lisaCullNormals[edx-4]
    calculate_clip_normal:
        inc ecx
        add edx, 0xc
        mov eax, ecx
        and eax, 3
        lea eax, [eax + eax*2]
        shl eax, 2
        cmp edx, 0x30
        fld dword ptr [esp + eax + 0x38]
        fmul dword ptr [esp + edx + 0x28]
        fld dword ptr [esp + eax + 0x34]
        fmul dword ptr [esp + edx + 0x2c]
        fld dword ptr [esp + eax + 0x30]
        fmul dword ptr [esp + edx + 0x2c]
        fxch st(1)
        fsubp st(2), st(0)
        fld dword ptr [esp + eax + 0x38]
        fmul dword ptr [esp + edx + 0x24]
        fld dword ptr [esp + eax + 0x34]
        fmul dword ptr [esp + edx + 0x24]
        fxch st(3)
        fstp dword ptr g_lisaCullNormals[edx-12]
        fsubp st(1), st(0)
        fld dword ptr [esp + eax + 0x30]
        fmul dword ptr [esp + edx + 0x28]
        fxch st(1)
        fstp dword ptr g_lisaCullNormals[edx-8]
        fsubp st(1), st(0)
        fstp dword ptr g_lisaCullNormals[edx-4]
        fld dword ptr g_lisaCullNormals[edx-4]
        fmul dword ptr g_lisaCullNormals[edx-4]
        fld dword ptr g_lisaCullNormals[edx-8]
        fmul dword ptr g_lisaCullNormals[edx-8]
        fld dword ptr g_lisaCullNormals[edx-12]
        fmul dword ptr g_lisaCullNormals[edx-12]
        fxch st(1)
        faddp st(2), st(0)
        fld dword ptr g_lisaCullNormals[edx-12]
        fxch st(1)
        faddp st(2), st(0)
        fxch st(1)
        fsqrt
        fdiv st(1), st(0)
        fxch st(1)
        fmul dword ptr [g_lisaCullNumeric+36]
        fstp dword ptr g_lisaCullNormals[edx-12]
        fld dword ptr g_lisaCullNormals[edx-8]
        fdiv st(0), st(1)
        fmul dword ptr [g_lisaCullNumeric+36]
        fstp dword ptr g_lisaCullNormals[edx-8]
        fdivr dword ptr g_lisaCullNormals[edx-4]
        fmul dword ptr [g_lisaCullNumeric+36]
        jl loc_6af
        fstp dword ptr g_lisaCullNormals[edx-4]
    build_camera_matrix:
        mov ebx, dword ptr [g_lisaCamera]
        mov eax, dword ptr [esp + 0x28]
        fld qword ptr [ebx + 0x18]
        fmul qword ptr [g_lisaCullNumeric+8]
        fld st(0)
        fcos
        fld qword ptr [eax]
        fmul qword ptr [g_lisaCullNumeric+8]
        fld st(0)
        fcos
        fxch st(3)
        fsin
        fld qword ptr [ebx + 0x28]
        fmul qword ptr [g_lisaCullNumeric+8]
        fxch st(2)
        fsin
        fld st(2)
        fcos
        fstp dword ptr [esp + 0x30]
        fxch st(2)
        fsin
        fld st(1)
        fmul st(0), st(3)
        fld dword ptr [esp + 0x30]
        fmul st(0), st(6)
        fxch st(1)
        fstp dword ptr [esp + 0x10]
        fld dword ptr [esp + 0x10]
        fmul st(0), st(2)
        faddp st(1), st(0)
        fstp dword ptr [g_lisaSceneCameraMatrix]
        mov ecx, dword ptr [esp + 0x10]
        fld dword ptr [esp + 0x30]
        fmul dword ptr [esp + 0x10]
        fld st(5)
        fmul st(0), st(2)
        fsubp st(1), st(0)
        fld st(4)
        fmul st(0), st(2)
        fxch st(1)
        fstp dword ptr [g_lisaSceneCameraMatrix+4]
        mov dword ptr [g_lisaSceneCameraMatrix+8], ecx
        fstp dword ptr [g_lisaSceneCameraMatrix+12]
        fld dword ptr [esp + 0x30]
        fmul st(0), st(4)
        fld st(2)
        fxch st(3)
        fmul st(0), st(6)
        fxch st(3)
        fchs
        fxch st(1)
        fstp dword ptr [g_lisaSceneCameraMatrix+16]
        fstp dword ptr [g_lisaSceneCameraMatrix+20]
        fld st(0)
        fmul st(0), st(2)
        fld dword ptr [esp + 0x30]
        fmul st(0), st(4)
        fxch st(4)
        fmul st(0), st(2)
        fxch st(4)
        fsubp st(1), st(0)
        fstp dword ptr [g_lisaSceneCameraMatrix+24]
        fld dword ptr [esp + 0x30]
        fmul st(0), st(2)
        xor eax, eax
        mov dword ptr [g_lisaCullNormals+48], eax
        mov dword ptr [g_lisaCullNormals+52], eax
        faddp st(3), st(0)
        lea ebx, [esp + 0x30]
        mov edi, offset g_lisaCullNormals+8
        fstp st(0)
        fstp st(0)
        fstp dword ptr [g_lisaSceneCameraMatrix+28]
        fmul st(0), st(1)
        fxch st(1)
        fstp st(0)
        mov dword ptr [g_lisaCullNormals+56], eax
        fstp dword ptr [g_lisaSceneCameraMatrix+32]
    rotate_clip_normal:
        fld dword ptr [edi]
        fmul dword ptr [esp + 0x10]
        fld dword ptr [edi - 4]
        fmul dword ptr [g_lisaSceneCameraMatrix+4]
        fld dword ptr [edi - 8]
        fmul dword ptr [g_lisaSceneCameraMatrix]
        fxch st(1)
        faddp st(2), st(0)
        add ebx, 0x10
        add edi, 0xc
        faddp st(1), st(0)
        call _ftol
        fld dword ptr [edi - 0xc]
        fld dword ptr [edi - 0x10]
        fld dword ptr [edi - 0x14]
        mov dword ptr [ebx - 0x10], eax
        fmul dword ptr [g_lisaSceneCameraMatrix+12]
        fxch st(1)
        fmul dword ptr [g_lisaSceneCameraMatrix+16]
        fxch st(2)
        fmul dword ptr [g_lisaSceneCameraMatrix+20]
        faddp st(2), st(0)
        faddp st(1), st(0)
        call _ftol
        fld dword ptr [edi - 0x10]
        fld dword ptr [edi - 0xc]
        mov dword ptr [ebx - 0xc], eax
        fmul dword ptr [g_lisaSceneCameraMatrix+32]
        fxch st(1)
        fmul dword ptr [g_lisaSceneCameraMatrix+28]
        fld dword ptr [edi - 0x14]
        fmul dword ptr [g_lisaSceneCameraMatrix+24]
        fxch st(2)
        faddp st(1), st(0)
        faddp st(1), st(0)
        call _ftol
        mov dword ptr [ebx - 8], eax
        cmp edi, offset g_lisaCullNormals+68
        jb rotate_clip_normal
        fild dword ptr [esp + 0x70]
        mov ebx, dword ptr [g_lisaCamera]
        fsubr qword ptr [ebx]
        call _ftol
        fild dword ptr [esp + 0x74]
        mov ebx, dword ptr [g_lisaCamera]
        mov dword ptr [esp + 0x1c], eax
        fsubr qword ptr [ebx + 8]
        call _ftol
        fild dword ptr [esp + 0x78]
        mov edi, eax
        mov ecx, dword ptr [esp + 0x2c]
        fsubr qword ptr [ecx]
        call _ftol
        mov ebx, dword ptr [esp + 0x14]
        mov ecx, dword ptr [g_lisaCamera]
        mov edx, dword ptr [ebx]
        mov dword ptr [ecx + 0x64], edx
        mov dword ptr [ebx], 0
        lea ebx, [esp + 0x3c]
    translate_clip_plane:
        mov ecx, dword ptr [ebx - 4]
        mov ebp, dword ptr [ebx - 8]
        imul ecx, eax
        imul ebp, edi
        add ecx, ebp
        mov ebp, dword ptr [ebx - 0xc]
        add ebx, 0x10
        imul ebp, dword ptr [esp + 0x1c]
        add ecx, ebp
        lea ebp, [esp + 0x7c]
        neg ecx
        mov dword ptr [ebx - 0x10], ecx
        cmp ebx, ebp
        jb short translate_clip_plane
        test edx, edx
        jle short finish_culling
        mov dword ptr [esp + 0x1c], esi
        mov dword ptr [esp + 0x10], edx
    test_next_object:
        mov edi, dword ptr [esi]
        xor edx, edx
        movsx ecx, word ptr [edi + 0x22]
        shl ecx, 0x12
        lea ebx, [esp + 0x38]
    test_clip_plane:
        mov ebp, dword ptr [ebx - 4]
        mov eax, dword ptr [ebx - 8]
        imul ebp, dword ptr [edi + 0x10]
        imul eax, dword ptr [edi + 0xc]
        add ebp, eax
        mov eax, dword ptr [ebx]
        imul eax, dword ptr [edi + 0x14]
        add ebp, eax
        mov eax, dword ptr [ebx + 4]
        add ebp, eax
        add ebp, ecx
        or edx, ebp
        jl short accept_visible_object
        add ebx, 0x10
        lea eax, [esp + 0x78]
        cmp ebx, eax
        jb short test_clip_plane
    accept_visible_object:
        test edx, edx
        jle short advance_candidate
        mov eax, dword ptr [esp + 0x1c]
        mov ebx, dword ptr [esp + 0x14]
        add eax, 4
        mov dword ptr [esp + 0x1c], eax
        mov dword ptr [eax - 4], edi
        inc dword ptr [ebx]
    advance_candidate:
        add esi, 4
        mov eax, dword ptr [esp + 0x10]
        dec eax
        mov dword ptr [esp + 0x10], eax
        jne short test_next_object
    finish_culling:
        xor eax, eax
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, 0x70
        ret
    }
}

/* @original Lisa_TransformObjectVerticesPanorama (IGN_WIN.EXE @ 0x0044AE20, original source unknown)
 * @fidelity EXACT
 * Native x87 and integer schedule. See windows_lisa_scene_pipeline.md.
 */
__declspec(naked)
int32_t Lisa_TransformObjectVerticesPanorama(int32_t x, int32_t y, int32_t z,
                                     volatile LisaSpatialObject *object,
                                     const volatile LisaObjectMesh *mesh)
{
    __asm {
        sub esp, 0x5c
        push ebx
        push esi
        mov esi, dword ptr [esp + 0x70]
        push edi
        push ebp
        mov edi, dword ptr [g_lisaSceneTranslationMatrix+8]
        mov eax, dword ptr [g_lisaSceneTranslationMatrix+4]
        mov edx, dword ptr [esp + 0x74]
        imul edi, esi
        imul eax, edx
        add edi, eax
        mov ecx, dword ptr [esp + 0x70]
        mov eax, dword ptr [g_lisaSceneTranslationMatrix]
        mov ebx, dword ptr [g_lisaSceneOriginX]
        imul eax, ecx
        add edi, eax
        mov eax, dword ptr [g_lisaSceneTranslationMatrix+16]
        sub edi, ebx
        mov dword ptr [esp + 0x60], edi
        mov edi, dword ptr [g_lisaSceneTranslationMatrix+20]
        imul eax, edx
        imul edi, esi
        add edi, eax
        mov ebx, dword ptr [g_lisaSceneOriginY]
        mov eax, dword ptr [g_lisaSceneTranslationMatrix+12]
        imul eax, ecx
        add edi, eax
        mov eax, dword ptr [g_lisaSceneTranslationMatrix+28]
        sub edi, ebx
        mov dword ptr [esp + 0x64], edi
        mov edi, dword ptr [g_lisaSceneTranslationMatrix+32]
        imul eax, edx
        imul edi, esi
        add edi, eax
        mov eax, dword ptr [g_lisaSceneTranslationMatrix+24]
        imul eax, ecx
        add edi, eax
        mov ecx, dword ptr [g_lisaSceneOriginZ]
        sub edi, ecx
        mov ecx, dword ptr [esp + 0x7c]
        mov si, word ptr [ecx + 0x1a]
        mov dword ptr [esp + 0x68], edi
        mov di, word ptr [ecx + 0x18]
        mov bx, word ptr [ecx + 0x1c]
        mov ax, di
        or ax, si
        or ax, bx
        movsx edx, ax
        cmp edx, 0xe10
        jbe object_panorama_load_angles
        test di, di
        jge short object_panorama_wrap_negative_yaw
        mov ax, 0xe0f
        sub ax, di
        mov bp, 0xe10
        sub dx, dx
        div bp
        imul ax, bp
        add ax, di
        mov word ptr [ecx + 0x18], ax
object_panorama_wrap_negative_yaw:
        test si, si
        jge short object_panorama_wrap_negative_roll
        mov ax, 0xe0f
        sub ax, si
        mov di, 0xe10
        sub dx, dx
        div di
        imul ax, di
        add ax, si
        mov word ptr [ecx + 0x1a], ax
object_panorama_wrap_negative_roll:
        test bx, bx
        jge short object_panorama_wrap_pitch_upper
        mov ax, 0xe0f
        sub ax, bx
        mov si, 0xe10
        sub dx, dx
        div si
        imul ax, si
        add ax, bx
        mov word ptr [ecx + 0x1c], ax
object_panorama_wrap_pitch_upper:
        mov si, word ptr [ecx + 0x18]
        cmp si, 0xe10
        jle short object_panorama_wrap_yaw_upper
        mov di, 0xe10
        lea eax, [esi - 1]
        sub dx, dx
        div di
        imul ax, ax, 0xf1f0
        add ax, si
        mov word ptr [ecx + 0x18], ax
object_panorama_wrap_yaw_upper:
        mov si, word ptr [ecx + 0x1a]
        cmp si, 0xe10
        jle short object_panorama_wrap_roll_upper
        mov di, 0xe10
        lea eax, [esi - 1]
        sub dx, dx
        div di
        imul ax, ax, 0xf1f0
        add ax, si
        mov word ptr [ecx + 0x1a], ax
object_panorama_wrap_roll_upper:
        mov si, word ptr [ecx + 0x1c]
        cmp si, 0xe10
        jle short object_panorama_load_angles
        mov di, 0xe10
        lea eax, [esi - 1]
        sub dx, dx
        div di
        imul ax, ax, 0xf1f0
        add ax, si
        mov word ptr [ecx + 0x1c], ax
object_panorama_load_angles:
        movsx eax, word ptr [ecx + 0x18]
        movsx ebx, word ptr [ecx + 0x1a]
        lea edx, [eax*4]
        mov edi, dword ptr [g_lisaCosineBacking]
        mov eax, edi
        lea esi, [ebx*4]
        movsx ecx, word ptr [ecx + 0x1c]
        sub eax, edx
        nop
        lea ebx, [ecx*4]
        mov ecx, dword ptr [g_lisaSineBacking]
        fld dword ptr [eax + 0x5460]
        mov eax, edi
        sub eax, esi
        fld dword ptr [eax + 0x5460]
        fld dword ptr [ebx + edi + 0x1c20]
        mov eax, ecx
        sub eax, edx
        fld dword ptr [eax + 0x5460]
        mov eax, ecx
        mov ecx, dword ptr [ebx + ecx + 0x1c20]
        sub eax, esi
        mov dword ptr [esp + 0x10], ecx
        fld dword ptr [eax + 0x5460]
        fld st(1)
        fmul st(0), st(1)
        fld st(4)
        fmul st(0), st(4)
        fxch st(1)
        fstp dword ptr [esp + 0x3c]
        fld dword ptr [esp + 0x10]
        fmul dword ptr [esp + 0x3c]
        faddp st(1), st(0)
        fld dword ptr [esp + 0x3c]
        fmul st(0), st(4)
        fxch st(1)
        fstp dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x10]
        fmul st(0), st(5)
        fsubp st(1), st(0)
        fld st(5)
        fmul st(0), st(2)
        fxch st(1)
        fstp dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x20]
        fld dword ptr [esp + 0x10]
        fmul st(0), st(5)
        fld st(5)
        fmul st(0), st(4)
        fxch st(1)
        fchs
        fxch st(1)
        fchs
        fxch st(1)
        fstp dword ptr [esp + 0x24]
        fstp dword ptr [esp + 0x28]
        fld st(1)
        fmul st(0), st(4)
        fld st(1)
        fmul st(0), st(4)
        fxch st(1)
        fst dword ptr [esp + 0x3c]
        fmul dword ptr [esp + 0x10]
        fxch st(2)
        fmul dword ptr [esp + 0x10]
        fxch st(1)
        fsubp st(2), st(0)
        fxch st(5)
        fmul st(0), st(4)
        fld dword ptr [esp + 0x3c]
        fmul st(0), st(4)
        fxch st(2)
        fstp dword ptr [esp + 0x30]
        fxch st(1)
        faddp st(5), st(0)
        fxch st(4)
        fstp dword ptr [esp + 0x34]
        fxch st(3)
        fstp dword ptr [esp + 0x38]
        fld dword ptr [esp + 0x30]
        fmul dword ptr [g_lisaSceneCameraMatrix+8]
        fld dword ptr [esp + 0x24]
        fmul dword ptr [g_lisaSceneCameraMatrix+4]
        fld dword ptr [esp + 0x18]
        fmul dword ptr [g_lisaSceneCameraMatrix]
        fxch st(1)
        faddp st(2), st(0)
        faddp st(1), st(0)
        call _ftol
        mov dword ptr [esp + 0x3c], eax
        fld dword ptr [esp + 0x34]
        fmul dword ptr [g_lisaSceneCameraMatrix+8]
        fld dword ptr [esp + 0x28]
        fmul dword ptr [g_lisaSceneCameraMatrix+4]
        fld dword ptr [esp + 0x1c]
        fmul dword ptr [g_lisaSceneCameraMatrix]
        fxch st(1)
        faddp st(2), st(0)
        faddp st(1), st(0)
        call _ftol
        mov dword ptr [esp + 0x40], eax
        fld dword ptr [esp + 0x38]
        fmul dword ptr [g_lisaSceneCameraMatrix+8]
        fld dword ptr [esp + 0x20]
        fmul dword ptr [g_lisaSceneCameraMatrix]
        fld dword ptr [g_lisaSceneCameraMatrix+4]
        fmul st(0), st(5)
        fxch st(1)
        faddp st(2), st(0)
        faddp st(1), st(0)
        call _ftol
        mov dword ptr [esp + 0x44], eax
        fld dword ptr [esp + 0x30]
        fmul dword ptr [g_lisaSceneCameraMatrix+20]
        fld dword ptr [esp + 0x24]
        fmul dword ptr [g_lisaSceneCameraMatrix+16]
        fld dword ptr [esp + 0x18]
        fmul dword ptr [g_lisaSceneCameraMatrix+12]
        fxch st(1)
        faddp st(2), st(0)
        faddp st(1), st(0)
        call _ftol
        mov dword ptr [esp + 0x48], eax
        fld dword ptr [esp + 0x34]
        fmul dword ptr [g_lisaSceneCameraMatrix+20]
        fld dword ptr [esp + 0x1c]
        fmul dword ptr [g_lisaSceneCameraMatrix+12]
        fld dword ptr [esp + 0x28]
        fmul dword ptr [g_lisaSceneCameraMatrix+16]
        fxch st(1)
        faddp st(2), st(0)
        faddp st(1), st(0)
        call _ftol
        mov dword ptr [esp + 0x4c], eax
        fld dword ptr [esp + 0x38]
        fmul dword ptr [g_lisaSceneCameraMatrix+20]
        fld dword ptr [esp + 0x20]
        fmul dword ptr [g_lisaSceneCameraMatrix+12]
        fld dword ptr [g_lisaSceneCameraMatrix+16]
        fmul st(0), st(5)
        fxch st(1)
        faddp st(2), st(0)
        faddp st(1), st(0)
        call _ftol
        mov dword ptr [esp + 0x50], eax
        fld dword ptr [esp + 0x24]
        fmul dword ptr [g_lisaSceneCameraMatrix+28]
        fld dword ptr [esp + 0x30]
        fmul dword ptr [g_lisaSceneCameraMatrix+32]
        fld dword ptr [esp + 0x18]
        fmul dword ptr [g_lisaSceneCameraMatrix+24]
        fxch st(1)
        faddp st(2), st(0)
        faddp st(1), st(0)
        call _ftol
        mov dword ptr [esp + 0x54], eax
        fld dword ptr [esp + 0x1c]
        fmul dword ptr [g_lisaSceneCameraMatrix+24]
        fld dword ptr [esp + 0x34]
        fmul dword ptr [g_lisaSceneCameraMatrix+32]
        fld dword ptr [esp + 0x28]
        fmul dword ptr [g_lisaSceneCameraMatrix+28]
        fxch st(1)
        faddp st(2), st(0)
        faddp st(1), st(0)
        call _ftol
        mov dword ptr [esp + 0x58], eax
        fld dword ptr [esp + 0x20]
        fmul dword ptr [g_lisaSceneCameraMatrix+24]
        fld dword ptr [esp + 0x38]
        fmul dword ptr [g_lisaSceneCameraMatrix+32]
        fld dword ptr [g_lisaSceneCameraMatrix+28]
        fmul st(0), st(5)
        fxch st(1)
        faddp st(2), st(0)
        faddp st(1), st(0)
        call _ftol
        fstp st(0)
        fstp st(0)
        fstp st(0)
        mov ecx, 2
        mov edx, dword ptr [esp + 0x80]
        mov dword ptr [esp + 0x5c], eax
        mov eax, dword ptr [edx]
        mov dword ptr [esp + 0x14], eax
        test eax, eax
        jle object_panorama_return_result
        mov ebx, dword ptr [g_lisaCamera]
        mov eax, dword ptr [g_lisaVertexStorage]
        mov ebp, dword ptr [esp + 0x14]
        mov edi, dword ptr [ebx + 0x5c]
        lea edx, [edi + edi*2]
        add edi, ebp
        mov dword ptr [ebx + 0x5c], edi
        nop
        lea esi, [eax + edx*4]
object_panorama_transform_vertex:
        mov eax, dword ptr [esp + 0x80]
        inc ecx
        inc ecx
        mov edx, dword ptr [eax + ecx*4 - 8]
        mov ebx, dword ptr [eax + ecx*4 - 4]
        inc ecx
        mov edi, ebx
        mov ebp, dword ptr [eax + ecx*4 - 4]
        mov eax, ebp
        mov dword ptr [esp + 0x10], ebp
        imul edi, dword ptr [esp + 0x40]
        imul eax, dword ptr [esp + 0x44]
        add edi, eax
        mov eax, edx
        imul ebp, dword ptr [esp + 0x50]
        imul eax, dword ptr [esp + 0x3c]
        add edi, eax
        mov eax, dword ptr [esp + 0x60]
        add eax, edi
        mov edi, ebx
        imul edi, dword ptr [esp + 0x4c]
        add ebp, edi
        mov edi, edx
        imul ebx, dword ptr [esp + 0x58]
        imul edi, dword ptr [esp + 0x48]
        add ebp, edi
        mov edi, dword ptr [esp + 0x64]
        add edi, ebp
        mov ebp, dword ptr [esp + 0x10]
        imul edx, dword ptr [esp + 0x54]
        imul ebp, dword ptr [esp + 0x5c]
        add ebx, ebp
        mov ebp, dword ptr [g_lisaSceneProjectionDepth]
        add ebx, edx
        mov edx, dword ptr [esp + 0x68]
        add ebx, edx
        sar ebx, 0x10
        add ebx, ebp
        cmp ebp, ebx
        jle short object_panorama_project_vertex
        mov ebx, ebp
object_panorama_project_vertex:
        cdq
        idiv ebx
        mov edx, dword ptr [g_lisaSceneScreenX]
        add esi, 0xc
        mov ebp, dword ptr [esp + 0x14]
        lea eax, [edx + eax*4]
        mov dword ptr [esi - 0xc], eax
        mov eax, edi
        cdq
        idiv ebx
        dec ebp
        mov dword ptr [esi - 4], ebx
        mov ebx, dword ptr [g_lisaSceneScreenY]
        mov dword ptr [esp + 0x14], ebp
        lea edx, [ebx + eax*4]
        mov dword ptr [esi - 8], edx
        jne object_panorama_transform_vertex
object_panorama_return_result:
        xor eax, eax
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, 0x5c
        ret
    }
}

/* @original Lisa_TransformVerticesPanorama (IGN_WIN.EXE @ 0x0044A3D0, original source unknown)
 * @fidelity EXACT
 * Native x87 and integer schedule. See windows_lisa_scene_pipeline.md.
 */
__declspec(naked)
int32_t Lisa_TransformVerticesPanorama(void)
{
    __asm {
        sub esp, 0x34
        mov edx, dword ptr [g_lisaCamera]
        push ebx
        mov eax, dword ptr [edx + 0x88]
        shl eax, 2
        push esi
        push edi
        xor esi, esi
        push ebp
        mov dword ptr [edx + 0x5c], esi
        mov dword ptr [g_lisaSceneProjectionDepth], eax
        mov eax, dword ptr [edx + 0x9c]
        fld qword ptr [edx + 0x18]
        fmul qword ptr [g_lisaSceneAngleScale]
        shl eax, 8
        mov dword ptr [g_lisaSceneScreenX], eax
        mov eax, dword ptr [edx + 0xa0]
        fld st(0)
        fcos
        shl eax, 8
        mov dword ptr [g_lisaSceneScreenY], eax
        fld qword ptr [edx + 0x20]
        fmul qword ptr [g_lisaSceneAngleScale]
        fld st(0)
        fcos
        fxch st(3)
        fsin
        fld qword ptr [edx + 0x28]
        fmul qword ptr [g_lisaSceneAngleScale]
        fxch st(2)
        fsin
        fld st(2)
        fcos
        mov eax, dword ptr [edx + 0x80]
        neg eax
        mov dword ptr [esp + 0x10], eax
        fild dword ptr [esp + 0x10]
        fxch st(4)
        fsin
        fxch st(4)
        fmul qword ptr [edx + 0x30]
        fxch st(1)
        fstp dword ptr [esp + 0x14]
        fmul qword ptr [g_lisaSceneScale256]
        mov eax, dword ptr [edx + 0x84]
        neg eax
        mov dword ptr [esp + 0x10], eax
        fstp dword ptr [esp + 0x18]
        fild dword ptr [esp + 0x10]
        fld st(2)
        fmul st(0), st(2)
        fxch st(1)
        fmul qword ptr [g_lisaSceneScale256]
        fxch st(1)
        fstp dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x14]
        fmul st(0), st(5)
        fld dword ptr [esp + 0x10]
        fmul st(0), st(4)
        fsubp st(1), st(0)
        fld dword ptr [esp + 0x18]
        fmul st(0), st(5)
        fxch st(1)
        fmul dword ptr [esp + 0x18]
        fxch st(1)
        fmul st(0), st(4)
        fchs
        fxch st(1)
        fstp dword ptr [g_lisaSceneCameraMatrix]
        fstp dword ptr [g_lisaSceneCameraMatrix+4]
        fld st(1)
        fmul st(0), st(5)
        fld dword ptr [esp + 0x14]
        fmul st(0), st(2)
        fxch st(1)
        fstp dword ptr [esp + 0x20]
        fld dword ptr [esp + 0x20]
        fmul st(0), st(4)
        faddp st(1), st(0)
        fld st(5)
        fmul st(0), st(4)
        fxch st(1)
        fmul dword ptr [esp + 0x18]
        fstp dword ptr [g_lisaSceneCameraMatrix+8]
        fld dword ptr [esp + 0x14]
        fmul dword ptr [esp + 0x10]
        faddp st(1), st(0)
        fld dword ptr [esp + 0x1c]
        fmul st(0), st(5)
        fxch st(1)
        fmul dword ptr [esp + 0x1c]
        fxch st(1)
        fmul dword ptr [esp + 0x14]
        fxch st(1)
        fstp dword ptr [g_lisaSceneCameraMatrix+12]
        fstp dword ptr [g_lisaSceneCameraMatrix+16]
        fld st(0)
        fmulp st(3), st(0)
        fld dword ptr [esp + 0x14]
        fmul dword ptr [esp + 0x20]
        fld st(4)
        fmul st(0), st(2)
        fxch st(1)
        fsubp st(4), st(0)
        fxch st(2)
        fmul qword ptr [g_lisaSceneScale262144]
        fxch st(2)
        fchs
        fmul qword ptr [g_lisaSceneScale262144]
        fxch st(2)
        fstp dword ptr [g_lisaSceneCameraMatrix+28]
        fxch st(1)
        fstp dword ptr [g_lisaSceneCameraMatrix+24]
        fxch st(1)
        fmul dword ptr [esp + 0x1c]
        fld dword ptr [g_lisaSceneCameraMatrix]
        fxch st(1)
        fstp dword ptr [g_lisaSceneCameraMatrix+20]
        fxch st(3)
        fmulp st(2), st(0)
        fxch st(1)
        fmul qword ptr [g_lisaSceneScale262144]
        fstp dword ptr [g_lisaSceneCameraMatrix+32]
        fxch st(1)
        call _ftol
        fld dword ptr [g_lisaSceneCameraMatrix+4]
        mov dword ptr [g_lisaSceneTranslationMatrix], eax
        call _ftol
        fld dword ptr [g_lisaSceneCameraMatrix+8]
        mov dword ptr [g_lisaSceneTranslationMatrix+4], eax
        call _ftol
        mov dword ptr [g_lisaSceneTranslationMatrix+8], eax
        fld dword ptr [g_lisaSceneCameraMatrix+12]
        call _ftol
        mov dword ptr [g_lisaSceneTranslationMatrix+12], eax
        fld dword ptr [g_lisaSceneCameraMatrix+16]
        call _ftol
        mov dword ptr [g_lisaSceneTranslationMatrix+16], eax
        fld dword ptr [g_lisaSceneCameraMatrix+20]
        call _ftol
        mov dword ptr [g_lisaSceneTranslationMatrix+20], eax
        fld dword ptr [g_lisaSceneCameraMatrix+24]
        call _ftol
        mov dword ptr [g_lisaSceneTranslationMatrix+24], eax
        fld dword ptr [g_lisaSceneCameraMatrix+28]
        call _ftol
        mov dword ptr [g_lisaSceneTranslationMatrix+28], eax
        fld dword ptr [g_lisaSceneCameraMatrix+32]
        call _ftol
        mov edx, dword ptr [g_lisaCamera]
        mov dword ptr [g_lisaSceneTranslationMatrix+32], eax
        fld qword ptr [edx]
        call _ftol
        mov edx, dword ptr [g_lisaCamera]
        mov dword ptr [esp + 0x20], eax
        fild dword ptr [esp + 0x20]
        fsubr qword ptr [edx]
        fmul qword ptr [g_lisaSceneScale4096]
        call _ftol
        mov edi, eax
        mov edx, dword ptr [g_lisaCamera]
        fld qword ptr [edx + 8]
        call _ftol
        mov edx, dword ptr [g_lisaCamera]
        mov dword ptr [esp + 0x18], eax
        fild dword ptr [esp + 0x18]
        fsubr qword ptr [edx + 8]
        fmul qword ptr [g_lisaSceneScale4096]
        call _ftol
        mov ebx, eax
        mov edx, dword ptr [g_lisaCamera]
        fld qword ptr [edx + 0x10]
        call _ftol
        mov edx, dword ptr [g_lisaCamera]
        mov dword ptr [esp + 0x1c], eax
        fild dword ptr [esp + 0x1c]
        fsubr qword ptr [edx + 0x10]
        fmul qword ptr [g_lisaSceneScale4096]
        call _ftol
        mov ecx, eax
        mov edx, dword ptr [g_lisaSceneTranslationMatrix+8]
        mov eax, dword ptr [g_lisaSceneTranslationMatrix+4]
        imul edx, ecx
        imul eax, ebx
        add edx, eax
        mov eax, dword ptr [g_lisaSceneTranslationMatrix]
        imul eax, edi
        add eax, edx
        cdq
        and edx, 0xfff
        add eax, edx
        mov edx, dword ptr [g_lisaSceneTranslationMatrix+20]
        sar eax, 0xc
        mov dword ptr [g_lisaSceneOriginX], eax
        mov eax, dword ptr [g_lisaSceneTranslationMatrix+16]
        imul edx, ecx
        imul eax, ebx
        add edx, eax
        mov eax, dword ptr [g_lisaSceneTranslationMatrix+12]
        imul eax, edi
        add eax, edx
        cdq
        and edx, 0xfff
        add eax, edx
        mov edx, dword ptr [g_lisaSceneTranslationMatrix+32]
        sar eax, 0xc
        mov dword ptr [g_lisaSceneOriginY], eax
        mov eax, dword ptr [g_lisaSceneTranslationMatrix+28]
        imul edx, ecx
        imul eax, ebx
        add edx, eax
        mov eax, dword ptr [g_lisaSceneTranslationMatrix+24]
        imul eax, edi
        add eax, edx
        mov dword ptr [esp + 0x38], esi
        cdq
        and edx, 0xfff
        fstp st(0)
        add eax, edx
        mov edx, dword ptr [g_lisaCamera]
        sar eax, 0xc
        mov dword ptr [g_lisaSceneOriginZ], eax
        mov ecx, dword ptr [edx + 0x60]
        cmp ecx, esi
        jle camera_panorama_return_result
        mov dword ptr [esp + 0x28], esi
        mov dword ptr [esp + 0x34], esi
camera_panorama_visit_object:
        mov ecx, dword ptr [g_lisaVisibleObjects]
        mov eax, dword ptr [esp + 0x34]
        mov edx, dword ptr [g_lisaVisibleSubmeshes]
        nop
        mov edi, dword ptr [ecx + eax]
        mov eax, dword ptr [esp + 0x28]
        mov ecx, dword ptr [g_lisaCamera]
        mov esi, dword ptr [edi + 4]
        mov dword ptr [edx + eax], esi
        mov ebx, dword ptr [ecx + 0x5c]
        lea edx, [ebx + ebx*2]
        mov eax, dword ptr [g_lisaVertexStorage]
        mov ebp, dword ptr [esp + 0x20]
        lea ecx, [eax + edx*4]
        mov edx, dword ptr [g_lisaVisibleSubmeshes]
        mov eax, dword ptr [esp + 0x28]
        mov dword ptr [edx + eax + 4], ecx
        mov eax, dword ptr [edi + 0xc]
        sub eax, ebp
        mov edx, dword ptr [esp + 0x18]
        mov dword ptr [esp + 0x14], eax
        mov eax, dword ptr [edi + 0x10]
        sub eax, edx
        mov edx, dword ptr [esp + 0x1c]
        mov dword ptr [esp + 0x3c], eax
        mov eax, dword ptr [edi + 0x14]
        sub eax, edx
        mov dword ptr [esp + 0x40], eax
        mov ax, word ptr [edi + 0x18]
        or ax, word ptr [edi + 0x1a]
        or ax, word ptr [edi + 0x1c]
        je short camera_panorama_project_object
        mov eax, dword ptr [esp + 0x40]
        push esi
        mov ecx, dword ptr [esp + 0x40]
        push edi
        mov edx, dword ptr [esp + 0x1c]
        push eax
        push ecx
        push edx
        call Lisa_TransformObjectVerticesPanorama
        add esp, 0x14
        jmp camera_panorama_next_object
camera_panorama_project_object:
        mov edi, 2
        mov eax, dword ptr [esi]
        mov dword ptr [esp + 0x24], eax
        test eax, eax
        jle camera_panorama_next_object
        add ebx, eax
        mov edx, dword ptr [g_lisaCamera]
        mov dword ptr [edx + 0x5c], ebx
camera_panorama_transform_vertex:
        mov ebx, dword ptr [esi + edi*4 + 4]
        mov eax, dword ptr [esp + 0x14]
        add eax, dword ptr [esi + edi*4]
        inc edi
        mov edx, dword ptr [esp + 0x3c]
        inc edi
        sub edx, ebx
        inc edi
        mov ebx, dword ptr [g_lisaSceneTranslationMatrix+4]
        mov ebp, dword ptr [g_lisaSceneOriginX]
        mov dword ptr [esp + 0x30], eax
        mov eax, dword ptr [esp + 0x40]
        add eax, dword ptr [esi + edi*4 - 4]
        mov dword ptr [esp + 0x2c], eax
        mov eax, dword ptr [g_lisaSceneTranslationMatrix+8]
        imul ebx, edx
        imul eax, dword ptr [esp + 0x2c]
        add eax, ebx
        mov ebx, dword ptr [g_lisaSceneTranslationMatrix]
        imul ebx, dword ptr [esp + 0x30]
        add eax, ebx
        mov ebx, dword ptr [g_lisaSceneTranslationMatrix+20]
        sub eax, ebp
        mov ebp, dword ptr [g_lisaSceneTranslationMatrix+16]
        imul ebx, dword ptr [esp + 0x2c]
        imul ebp, edx
        add ebx, ebp
        mov ebp, dword ptr [g_lisaSceneTranslationMatrix+12]
        imul ebp, dword ptr [esp + 0x30]
        add ebx, ebp
        mov ebp, dword ptr [g_lisaSceneOriginY]
        sub ebx, ebp
        mov ebp, dword ptr [g_lisaSceneTranslationMatrix+28]
        imul ebp, edx
        mov edx, dword ptr [g_lisaSceneTranslationMatrix+24]
        mov dword ptr [esp + 0x10], ebx
        mov ebx, dword ptr [g_lisaSceneTranslationMatrix+32]
        imul edx, dword ptr [esp + 0x30]
        imul ebx, dword ptr [esp + 0x2c]
        add ebx, ebp
        mov ebp, dword ptr [g_lisaSceneProjectionDepth]
        add ebx, edx
        mov edx, dword ptr [g_lisaSceneOriginZ]
        sub ebx, edx
        sar ebx, 0x10
        add ebx, ebp
        cmp ebx, ebp
        jge short camera_panorama_project_vertex
        mov ebx, ebp
camera_panorama_project_vertex:
        cdq
        idiv ebx
        mov edx, dword ptr [g_lisaSceneScreenX]
        add ecx, 0xc
        mov ebp, dword ptr [esp + 0x24]
        lea eax, [edx + eax*4]
        mov dword ptr [ecx - 0xc], eax
        mov eax, dword ptr [esp + 0x10]
        cdq
        idiv ebx
        dec ebp
        mov dword ptr [ecx - 4], ebx
        mov ebx, dword ptr [g_lisaSceneScreenY]
        mov dword ptr [esp + 0x24], ebp
        lea edx, [ebx + eax*4]
        mov dword ptr [ecx - 8], edx
        jne camera_panorama_transform_vertex
camera_panorama_next_object:
        mov eax, dword ptr [esp + 0x28]
        mov ecx, dword ptr [esp + 0x34]
        add eax, 8
        add ecx, 4
        mov edx, dword ptr [esp + 0x38]
        mov dword ptr [esp + 0x28], eax
        inc edx
        mov dword ptr [esp + 0x34], ecx
        mov ecx, dword ptr [g_lisaCamera]
        mov dword ptr [esp + 0x38], edx
        cmp dword ptr [ecx + 0x60], edx
        jg camera_panorama_visit_object
camera_panorama_return_result:
        xor eax, eax
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, 0x34
        ret
    }
}

/* The opcode-0x14 input emits the original nine-word opcode-0x13 packet. */
typedef struct LisaShadowTrianglePacket {
    uint32_t opcode;
    int32_t x0, y0, x1, y1, x2, y2;
    uint32_t payload;
    void *shade;
} LisaShadowTrianglePacket;
typedef char Lisa_ShadowPacketSize[(sizeof(LisaShadowTrianglePacket) == 36) ? 1 : -1];
typedef char Lisa_ShadowOpcodeOffset[(offsetof(LisaShadowTrianglePacket, opcode) == 0) ? 1 : -1];
typedef char Lisa_ShadowX0Offset[(offsetof(LisaShadowTrianglePacket, x0) == 4) ? 1 : -1];
typedef char Lisa_ShadowY0Offset[(offsetof(LisaShadowTrianglePacket, y0) == 8) ? 1 : -1];
typedef char Lisa_ShadowX1Offset[(offsetof(LisaShadowTrianglePacket, x1) == 12) ? 1 : -1];
typedef char Lisa_ShadowY1Offset[(offsetof(LisaShadowTrianglePacket, y1) == 16) ? 1 : -1];
typedef char Lisa_ShadowX2Offset[(offsetof(LisaShadowTrianglePacket, x2) == 20) ? 1 : -1];
typedef char Lisa_ShadowY2Offset[(offsetof(LisaShadowTrianglePacket, y2) == 24) ? 1 : -1];
typedef char Lisa_ShadowPayloadOffset[(offsetof(LisaShadowTrianglePacket, payload) == 28) ? 1 : -1];
typedef char Lisa_ShadowShadeOffset[(offsetof(LisaShadowTrianglePacket, shade) == 32) ? 1 : -1];

/* @original Lisa_EmitPolygon4CF00 (IGN_WIN.EXE @ 0x0044CF00, original source unknown)
 * @fidelity EXACT
 * Opcode0x14 emits a36-byte opcode0x13 shadow triangle; every exit consumes
 * one20-byte polygon. Native read/write and rejection order after complete-owner
 * C diagnostics: docs/ghidra/windows_lisa_shadow_emitter_matching.md.
 */
__declspec(naked)
void Lisa_EmitPolygon4CF00(void)
{
    __asm {
        sub esp, 0xc
        mov eax, dword ptr [g_lisaScenePolygon]
        push ebx
        mov ecx, dword ptr [eax + 4]
        push esi
        push edi
        push ebp
        lea esi, [ecx + ecx*2]
        mov ecx, dword ptr [eax + 8]
        mov ebp, dword ptr [g_lisaSceneVertices]
        mov ebx, dword ptr [ebp + esi*4]
        lea edi, [ecx + ecx*2]
        mov ecx, dword ptr [eax + 0xc]
        mov dword ptr [esp + 0x14], esi
        nop
        lea eax, [ecx + ecx*2]
        mov ecx, dword ptr [ebp + edi*4]
        cmp ecx, ebx
        jg short shadow_x_maximum_pair
        mov ecx, ebx
shadow_x_maximum_pair:
        mov edx, dword ptr [ebp + eax*4]
        cmp edx, ecx
        jl short shadow_x_maximum
        mov ecx, edx
shadow_x_maximum:
        mov edx, dword ptr [g_lisaRasterClipLeftFixed]
        cmp ecx, edx
        jl shadow_bounds_reject
        mov ecx, dword ptr [ebp + edi*4]
        cmp ecx, ebx
        jl short shadow_x_minimum_pair
        mov ecx, ebx
shadow_x_minimum_pair:
        mov edx, dword ptr [ebp + eax*4]
        cmp edx, ecx
        jle short shadow_x_minimum
        mov edx, ecx
shadow_x_minimum:
        mov ecx, dword ptr [g_lisaRasterClipRightBound]
        cmp ecx, edx
        jl shadow_bounds_reject
        mov esi, dword ptr [esp + 0x14]
        mov edx, dword ptr [ebp + edi*4 + 4]
        mov ecx, dword ptr [ebp + esi*4 + 4]
        mov dword ptr [esp + 0x10], ecx
        cmp edx, ecx
        jg short shadow_y_maximum_pair
        mov edx, ecx
shadow_y_maximum_pair:
        mov ecx, dword ptr [ebp + eax*4 + 4]
        cmp ecx, edx
        jl short shadow_y_maximum
        mov edx, ecx
shadow_y_maximum:
        mov ecx, dword ptr [g_lisaRasterClipTopBound]
        cmp edx, ecx
        jl shadow_bounds_reject
        mov esi, dword ptr [ebp + edi*4 + 4]
        mov ecx, dword ptr [esp + 0x10]
        cmp esi, ecx
        jl short shadow_y_minimum_pair
        mov esi, ecx
shadow_y_minimum_pair:
        mov edx, dword ptr [ebp + eax*4 + 4]
        cmp edx, esi
        jle short shadow_y_minimum
        mov edx, esi
shadow_y_minimum:
        mov ecx, dword ptr [g_lisaRasterClipBottomBound]
        cmp ecx, edx
        jl shadow_bounds_reject
        /* Keep the original wrapped low-word products and live vertex reloads. */
        mov edx, dword ptr [ebp + edi*4 + 4]
        mov ecx, dword ptr [esp + 0x10]
        sub edx, ecx
        mov esi, dword ptr [ebp + edi*4]
        mov ecx, dword ptr [ebp + eax*4]
        mov dword ptr [esp + 0x18], ebx
        sub ecx, esi
        mov esi, dword ptr [ebp + edi*4 + 4]
        imul edx, ecx
        mov ecx, dword ptr [ebp + eax*4 + 4]
        sub ecx, esi
        mov esi, dword ptr [ebp + edi*4]
        sub dword ptr [esp + 0x18], esi
        mov esi, dword ptr [g_lisaSceneOrientationMask]
        imul ecx, dword ptr [esp + 0x18]
        add edx, ecx
        mov ecx, dword ptr [ebp + eax*4 + 8]
        xor edx, esi
        mov esi, dword ptr [ebp + edi*4 + 8]
        add ecx, esi
        mov esi, dword ptr [esp + 0x14]
        add ecx, dword ptr [ebp + esi*4 + 8]
        cmp ecx, 600
        jle shadow_consume_polygon
        test edx, edx
        jle shadow_consume_polygon
        mov esi, dword ptr [g_lisaSceneCommandCursor]
        mov edx, dword ptr [esi]
        mov esi, dword ptr [ebp + edi*4]
        mov edi, dword ptr [ebp + edi*4 + 4]
        nop
        mov dword ptr [edx + 4], ebx
        mov dword ptr [edx], 0x13
        mov ebx, dword ptr [esp + 0x10]
        mov dword ptr [edx + 0xc], esi
        mov dword ptr [edx + 8], ebx
        mov dword ptr [edx + 0x10], edi
        mov ebx, dword ptr [ebp + eax*4]
        mov eax, dword ptr [ebp + eax*4 + 4]
        mov ebp, dword ptr [g_lisaScenePolygon]
        mov dword ptr [edx + 0x14], ebx
        mov dword ptr [edx + 0x18], eax
        mov eax, dword ptr [g_lisaActiveShadeTable]
        mov ebx, dword ptr [ebp + 0x10]
        mov dword ptr [edx + 0x20], eax
        mov ebp, dword ptr [g_lisaSceneActiveObject]
        mov dword ptr [edx + 0x1c], ebx
        cmp word ptr [ebp + 0x1e], 100
        jl short shadow_unbiased_depth
        sar ecx, 4
        sub ecx, 76
        jns short shadow_publish_packet
        xor ecx, ecx
        jmp short shadow_publish_packet
shadow_unbiased_depth:
        sar ecx, 4
shadow_publish_packet:
        mov edi, dword ptr [g_lisaSceneCommandCursor]
        add edx, 36
        mov dword ptr [edi + 8], edx
        add edi, 8
        cmp ecx, 6000
        jl short shadow_depth_bucket
        mov ecx, 5999
shadow_depth_bucket:
        mov eax, dword ptr [g_lisaDepthBuckets]
        mov esi, dword ptr [g_lisaSceneCommandCursor]
        mov dword ptr [g_lisaSceneCommandCursor], edi
        mov edx, dword ptr [eax + ecx*4]
        mov dword ptr [esi + 4], edx
        mov dword ptr [eax + ecx*4], esi
shadow_consume_polygon:
        mov eax, dword ptr [g_lisaScenePolygon]
        pop ebp
        add eax, 20
        pop edi
        pop esi
        mov dword ptr [g_lisaScenePolygon], eax
        pop ebx
        add esp, 0xc
        ret
shadow_bounds_reject:
        mov eax, dword ptr [g_lisaScenePolygon]
        pop ebp
        add eax, 20
        pop edi
        pop esi
        mov dword ptr [g_lisaScenePolygon], eax
        pop ebx
        add esp, 0xc
        ret
    }
}

/* Live DWORD scratch published by the original default opcode-17 batch. */
extern LisaObjectVertex *volatile g_lisaDefaultCachedVertices; /* VA004CDC1C */
extern volatile uint32_t g_lisaDefaultSecondVertexWord;           /* VA0050DD94 */
extern volatile uint32_t g_lisaDefaultThirdVertexWord;            /* VA004CDBE0 */
extern volatile int32_t g_lisaDefaultBoundOrArea;                 /* VA0050DD90 */
extern volatile uint32_t g_lisaDefaultFirstVertexWord;            /* VA004CDBD8 */
extern volatile uint32_t *volatile g_lisaDefaultActivePacket;  /* VA0050DD78 */
extern volatile int32_t g_lisaDefaultDepth;                       /* VA0050DDB4 */

/* @original Lisa_EmitPolygon4C2E0 (IGN_WIN.EXE @ 0x0044C2E0, original source unknown)
 * @fidelity EXACT
 * Native ordered batch/depth schedule; see windows_lisa_batch_native_matching.md.
 */
#pragma optimize("", on)
__declspec(naked)
void Lisa_EmitPolygon4C2E0(void)
{
    __asm {
        sub esp, DB_LOCALS
        mov edx, dword ptr [g_lisaSceneVertices]
        mov ecx, dword ptr [g_lisaScenePolygon]
        mov dword ptr [g_lisaDefaultCachedVertices], edx
        push ebx
        push esi
        push edi
        push ebp
default_batch_begin:
        mov eax, dword ptr [ecx + 4]
        mov ebx, dword ptr [ecx + 8]
        lea esi, [eax + eax*2]
        lea edi, [ebx + ebx*2]
        mov eax, dword ptr [ecx + 0xc]
        mov dword ptr [g_lisaDefaultSecondVertexWord], edi
        mov edi, dword ptr [edx + esi*4 + 4]
        mov ebp, dword ptr [g_lisaRasterClipRightBound]
        lea ebx, [eax + eax*2]
        mov eax, dword ptr [edx + esi*4]
        sub ebp, eax
        mov dword ptr [g_lisaDefaultThirdVertexWord], ebx
        mov ebx, dword ptr [g_lisaRasterClipBottomBound]
        sub ebx, edi
        or ebx, ebp
        mov ebp, dword ptr [g_lisaRasterClipTopBound]
        sub edi, ebp
        mov ebp, dword ptr [g_lisaRasterClipLeftFixed]
        or ebx, edi
        sub eax, ebp
        or ebx, eax
        jge default_batch_winding
default_batch_bounds:
        mov edi, dword ptr [g_lisaDefaultSecondVertexWord]
        mov eax, dword ptr [edx + esi*4]
        mov edi, dword ptr [edx + edi*4]
        cmp edi, eax
        mov ebp, edi
        jg short default_batch_x_pair_max
        mov ebp, eax
default_batch_x_pair_max:
        mov ebx, dword ptr [g_lisaDefaultThirdVertexWord]
        mov dword ptr [g_lisaDefaultBoundOrArea], ebp
        mov ebx, dword ptr [edx + ebx*4]
        cmp ebp, ebx
        jg short default_batch_x_max
        mov ebp, ebx
default_batch_x_max:
        mov dword ptr [g_lisaDefaultFirstVertexWord], esi
        cmp ebp, dword ptr [g_lisaRasterClipLeftFixed]
        jl default_batch_reject
        cmp edi, eax
        jl short default_batch_x_pair_min
        mov edi, eax
default_batch_x_pair_min:
        mov dword ptr [g_lisaDefaultBoundOrArea], edi
        cmp edi, ebx
        jl short default_batch_x_min_saved
        mov edi, ebx
        jmp short default_batch_x_min
default_batch_x_min_saved:
        mov dword ptr [g_lisaDefaultBoundOrArea], edi
default_batch_x_min:
        mov eax, dword ptr [g_lisaRasterClipRightBound]
        mov dword ptr [g_lisaDefaultFirstVertexWord], esi
        cmp eax, edi
        jl short default_batch_reject
        mov edi, dword ptr [g_lisaDefaultSecondVertexWord]
        mov eax, dword ptr [edx + esi*4 + 4]
        mov edi, dword ptr [edx + edi*4 + 4]
        cmp edi, eax
        mov ebp, edi
        jg short default_batch_y_pair_max
        mov ebp, eax
default_batch_y_pair_max:
        mov ebx, dword ptr [g_lisaDefaultThirdVertexWord]
        mov dword ptr [g_lisaDefaultBoundOrArea], ebp
        mov ebx, dword ptr [edx + ebx*4 + 4]
        cmp ebp, ebx
        jg short default_batch_y_max
        mov ebp, ebx
default_batch_y_max:
        mov dword ptr [g_lisaDefaultFirstVertexWord], esi
        cmp ebp, dword ptr [g_lisaRasterClipTopBound]
        jl short default_batch_reject
        cmp edi, eax
        jl short default_batch_y_pair_min
        mov edi, eax
default_batch_y_pair_min:
        mov dword ptr [g_lisaDefaultBoundOrArea], edi
        cmp edi, ebx
        jl short default_batch_y_min_saved
        mov edi, ebx
        jmp short default_batch_y_min
default_batch_y_min_saved:
        mov dword ptr [g_lisaDefaultBoundOrArea], edi
default_batch_y_min:
        mov eax, dword ptr [g_lisaRasterClipBottomBound]
        mov dword ptr [g_lisaDefaultFirstVertexWord], esi
        cmp eax, edi
        jge short default_batch_winding
default_batch_reject:
        mov bl, byte ptr [ecx + BATCH_POLYGON_BYTES]
        add ecx, BATCH_POLYGON_BYTES
        mov eax, dword ptr [g_lisaScenePolygonsRemaining]
        mov dword ptr [g_lisaScenePolygon], ecx
        dec eax
        cmp bl, 0x11
        mov dword ptr [g_lisaScenePolygonsRemaining], eax
        jne default_batch_rejected_return
        test eax, eax
        jle default_batch_rejected_return
        mov eax, dword ptr [ecx + 4]
        mov ebx, dword ptr [ecx + 8]
        lea esi, [eax + eax*2]
        lea edi, [ebx + ebx*2]
        mov eax, dword ptr [ecx + 0xc]
        mov dword ptr [g_lisaDefaultSecondVertexWord], edi
        lea ebx, [eax + eax*2]
        mov dword ptr [g_lisaDefaultThirdVertexWord], ebx
        jmp default_batch_bounds
default_batch_winding:
        mov edi, dword ptr [g_lisaDefaultSecondVertexWord]
        mov ebx, dword ptr [g_lisaDefaultThirdVertexWord]
        mov dword ptr [g_lisaDefaultFirstVertexWord], esi
        nop
        mov ebp, dword ptr [edx + ebx*4]
        mov eax, dword ptr [edx + edi*4 + 4]
        mov ebx, dword ptr [edx + edi*4]
        mov dword ptr [esp + DB_Y1], eax
        sar eax, 4
        mov edi, ebx
        mov dword ptr [esp + DB_X1], ebx
        mov ebx, dword ptr [g_lisaDefaultThirdVertexWord]
        sar edi, 4
        mov dword ptr [esp + DB_X2], ebp
        mov ebp, dword ptr [edx + ebx*4 + 4]
        mov ebx, dword ptr [edx + esi*4 + 4]
        sar ebx, 4
        mov dword ptr [esp + DB_Y2], ebp
        mov ebp, eax
        sub ebp, ebx
        mov ebx, dword ptr [esp + DB_X2]
        sar ebx, 4
        sub ebx, edi
        imul ebp, ebx
        mov ebx, dword ptr [esp + DB_Y2]
        sar ebx, 4
        sub ebx, eax
        mov eax, dword ptr [edx + esi*4]
        sar eax, 4
        sub eax, edi
        mov edi, dword ptr [g_lisaDefaultSecondVertexWord]
        imul ebx, eax
        add ebp, ebx
        mov eax, dword ptr [g_lisaSceneOrientationMask]
        xor ebp, eax
        mov edi, dword ptr [edx + edi*4 + 8]
        mov ebx, dword ptr [g_lisaDefaultThirdVertexWord]
        mov dword ptr [g_lisaDefaultBoundOrArea], ebp
        add edi, dword ptr [edx + ebx*4 + 8]
        mov eax, dword ptr [edx + esi*4 + 8]
        add edi, eax
        cmp edi, 0x258
        jle default_batch_next
        test ebp, ebp
        jle default_batch_next
        sar edi, 4
        mov eax, dword ptr [g_lisaSceneCommandCursor]
        mov ebx, dword ptr [edx + esi*4 + 4]
        nop
        mov ebp, dword ptr [eax]
        mov eax, dword ptr [edx + esi*4]
        mov esi, dword ptr [esp + DB_X1]
        mov dword ptr [g_lisaDefaultActivePacket], ebp
        mov dword ptr [ebp], 0x11
        mov dword ptr [ebp + 4], eax
        mov eax, dword ptr [esp + DB_Y1]
        mov dword ptr [ebp + 8], ebx
        mov ebx, dword ptr [esp + DB_X2]
        mov dword ptr [ebp + 0xc], esi
        mov esi, dword ptr [esp + DB_Y2]
        mov dword ptr [ebp + 0x10], eax
        lea eax, [ecx + 0x10]
        mov dword ptr [ebp + 0x14], ebx
        mov ebx, dword ptr [g_lisaSceneMipBinding]
        mov dword ptr [ebp + 0x18], esi
        mov esi, dword ptr [g_lisaSceneCommandCursor]
        mov dword ptr [ebp + 0x1c], eax
        mov eax, dword ptr [ebx - 0x14]
        add esi, 8
        mov ebx, dword ptr [ecx + 0x28]
        add ebp, BATCH_PACKET_BYTES
        add eax, ebx
        mov dword ptr [esi], ebp
        mov dword ptr [ebp - 4], eax
        mov eax, dword ptr [g_lisaSceneActiveObject]
        mov ax, word ptr [eax + 0x1e]
        cmp ax, 0x64
        jl short default_batch_clamp_high
        cmp ax, 0xd2
        jne short default_batch_bias92
        sub edi, 0x54
        jmp short default_batch_clamp_low
default_batch_bias92:
        sub edi, 0x5c
default_batch_clamp_low:
        mov dword ptr [g_lisaDefaultDepth], edi
        test edi, edi
        jge short default_batch_clamp_high
        xor edi, edi
default_batch_clamp_high:
        mov dword ptr [g_lisaDefaultDepth], edi
        cmp edi, 0x1770
        jl short default_batch_bucket
        mov edi, 0x176f
default_batch_bucket:
        mov ebx, dword ptr [g_lisaDepthBuckets]
        mov eax, dword ptr [g_lisaSceneCommandCursor]
        mov dword ptr [g_lisaDefaultDepth], edi
        mov dword ptr [g_lisaSceneCommandCursor], esi
        mov ebp, dword ptr [ebx + edi*4]
        mov dword ptr [eax + 4], ebp
        mov dword ptr [ebx + edi*4], eax
default_batch_next:
        mov bl, byte ptr [ecx + BATCH_POLYGON_BYTES]
        add ecx, BATCH_POLYGON_BYTES
        mov eax, dword ptr [g_lisaScenePolygonsRemaining]
        mov dword ptr [g_lisaScenePolygon], ecx
        dec eax
        cmp bl, 0x11
        mov dword ptr [g_lisaScenePolygonsRemaining], eax
        jne short default_batch_return
        test eax, eax
        jg default_batch_begin
default_batch_return:
        mov eax, dword ptr [g_lisaScenePolygonsRemaining]
        pop ebp
        inc eax
        pop edi
        pop esi
        mov dword ptr [g_lisaScenePolygonsRemaining], eax
        pop ebx
        add esp, DB_LOCALS
        ret
default_batch_rejected_return:
        mov eax, dword ptr [g_lisaScenePolygonsRemaining]
        pop ebp
        inc eax
        pop edi
        pop esi
        mov dword ptr [g_lisaScenePolygonsRemaining], eax
        pop ebx
        add esp, DB_LOCALS
        ret
    }
}
#pragma optimize("", on)

/* Independent original scratch cells for the expansion/reset opcode17 batch. */
extern LisaObjectVertex *volatile g_lisaMipBatchCachedVertices; /* VA004CDD0C */
extern volatile uint32_t g_lisaMipBatchSecondVertexWord;           /* VA004CDBD4 */
extern volatile uint32_t g_lisaMipBatchThirdVertexWord;            /* VA004CDC48 */
extern volatile int32_t g_lisaMipBatchBoundOrArea;                 /* VA004CDC94 */
extern volatile uint32_t g_lisaMipBatchFirstVertexWord;            /* VA004CDC8C */
extern volatile int32_t g_lisaMipBatchScreenArea;                  /* VA0050DDBC */
extern volatile int32_t g_lisaMipBatchUvOrSelectedMip;             /* VA0050DD30 */
extern volatile uint32_t *volatile g_lisaMipBatchActivePacket;  /* VA0050DDB0 */
extern volatile int32_t g_lisaMipBatchDepth;                       /* VA004CDBC8 */

/* @original Lisa_EmitPolygon4C610 (IGN_WIN.EXE @ 0x0044C610, original source unknown)
 * @fidelity EXACT
 * Native ordered batch/depth schedule; see windows_lisa_batch_native_matching.md.
 */
#pragma optimize("", on)
#pragma optimize("s", on)
__declspec(naked)
void Lisa_EmitPolygon4C610(void)
{
    __asm {
        sub esp, MB_LOCALS
        mov ecx, dword ptr [g_lisaScenePolygon]
        push ebx
        push esi
        push edi
        mov esi, dword ptr [g_lisaSceneVertices]
        push ebp
        mov dword ptr [g_lisaMipBatchCachedVertices], esi
mip_batch_begin:
        mov eax, dword ptr [ecx + 4]
        mov ebx, dword ptr [ecx + 8]
        mov ebp, dword ptr [ecx + 0xc]
        nop
        lea edx, [eax + eax*2]
        lea eax, [ebx + ebx*2]
        lea ebx, [ebp + ebp*2]
        mov dword ptr [g_lisaMipBatchSecondVertexWord], eax
        mov edi, dword ptr [esi + edx*4 + 4]
        mov eax, dword ptr [esi + edx*4]
        mov ebp, dword ptr [g_lisaRasterClipRightBound]
        mov dword ptr [g_lisaMipBatchThirdVertexWord], ebx
        mov ebx, dword ptr [g_lisaRasterClipBottomBound]
        sub ebp, eax
        sub ebx, edi
        or ebx, ebp
        mov ebp, dword ptr [g_lisaRasterClipTopBound]
        sub edi, ebp
        mov ebp, dword ptr [g_lisaRasterClipLeftFixed]
        or ebx, edi
        sub eax, ebp
        or ebx, eax
        jge mip_batch_winding
mip_batch_bounds:
        mov edi, dword ptr [esi + edx*4]
        mov eax, dword ptr [g_lisaMipBatchSecondVertexWord]
        mov ebp, edi
        mov eax, dword ptr [esi + eax*4]
        cmp ebp, eax
        jg short mip_batch_x_pair_max
        mov ebp, eax
mip_batch_x_pair_max:
        mov ebx, dword ptr [g_lisaMipBatchThirdVertexWord]
        mov dword ptr [g_lisaMipBatchBoundOrArea], ebp
        mov ebx, dword ptr [esi + ebx*4]
        cmp ebp, ebx
        jg short mip_batch_x_max
        mov ebp, ebx
mip_batch_x_max:
        mov dword ptr [g_lisaMipBatchFirstVertexWord], edx
        cmp ebp, dword ptr [g_lisaRasterClipLeftFixed]
        jl mip_batch_reject
        cmp edi, eax
        jl short mip_batch_x_pair_min
        mov edi, eax
mip_batch_x_pair_min:
        mov dword ptr [g_lisaMipBatchBoundOrArea], edi
        cmp edi, ebx
        jl short mip_batch_x_min_saved
        mov edi, ebx
        jmp short mip_batch_x_min
mip_batch_x_min_saved:
        mov dword ptr [g_lisaMipBatchBoundOrArea], edi
mip_batch_x_min:
        mov eax, dword ptr [g_lisaRasterClipRightBound]
        mov dword ptr [g_lisaMipBatchFirstVertexWord], edx
        cmp eax, edi
        jl short mip_batch_reject
        mov eax, dword ptr [g_lisaMipBatchSecondVertexWord]
        mov edi, dword ptr [esi + eax*4 + 4]
        mov eax, dword ptr [esi + edx*4 + 4]
        cmp edi, eax
        mov ebp, edi
        jg short mip_batch_y_pair_max
        mov ebp, eax
mip_batch_y_pair_max:
        mov ebx, dword ptr [g_lisaMipBatchThirdVertexWord]
        mov dword ptr [g_lisaMipBatchBoundOrArea], ebp
        mov ebx, dword ptr [esi + ebx*4 + 4]
        cmp ebp, ebx
        jg short mip_batch_y_max
        mov ebp, ebx
mip_batch_y_max:
        mov dword ptr [g_lisaMipBatchFirstVertexWord], edx
        cmp ebp, dword ptr [g_lisaRasterClipTopBound]
        jl short mip_batch_reject
        cmp edi, eax
        jl short mip_batch_y_pair_min
        mov edi, eax
mip_batch_y_pair_min:
        mov dword ptr [g_lisaMipBatchBoundOrArea], edi
        cmp edi, ebx
        jl short mip_batch_y_min_saved
        mov edi, ebx
        jmp short mip_batch_y_min
mip_batch_y_min_saved:
        mov dword ptr [g_lisaMipBatchBoundOrArea], edi
mip_batch_y_min:
        mov eax, dword ptr [g_lisaRasterClipBottomBound]
        mov dword ptr [g_lisaMipBatchFirstVertexWord], edx
        cmp eax, edi
        jge short mip_batch_winding
mip_batch_reject:
        mov dl, byte ptr [ecx + BATCH_POLYGON_BYTES]
        add ecx, BATCH_POLYGON_BYTES
        mov eax, dword ptr [g_lisaScenePolygonsRemaining]
        mov dword ptr [g_lisaScenePolygon], ecx
        dec eax
        cmp dl, 0x11
        mov dword ptr [g_lisaScenePolygonsRemaining], eax
        jne mip_batch_rejected_return
        test eax, eax
        jle mip_batch_rejected_return
        mov eax, dword ptr [ecx + 4]
        mov ebx, dword ptr [ecx + 8]
        mov ebp, dword ptr [ecx + 0xc]
        nop
        lea edx, [eax + eax*2]
        lea eax, [ebx + ebx*2]
        lea ebx, [ebp + ebp*2]
        mov dword ptr [g_lisaMipBatchSecondVertexWord], eax
        mov dword ptr [g_lisaMipBatchThirdVertexWord], ebx
        jmp mip_batch_bounds
mip_batch_winding:
        mov eax, dword ptr [g_lisaMipBatchSecondVertexWord]
        mov dword ptr [g_lisaMipBatchFirstVertexWord], edx
        mov ebx, dword ptr [esi + eax*4 + 4]
        mov edi, ebx
        mov dword ptr [esp + MB_S0], ebx
        sar edi, 4
        mov ebx, dword ptr [g_lisaMipBatchThirdVertexWord]
        mov eax, dword ptr [esi + ebx*4]
        mov ebx, dword ptr [g_lisaMipBatchSecondVertexWord]
        mov dword ptr [esp + MB_S3], eax
        nop
        mov ebp, dword ptr [esi + ebx*4]
        mov ebx, dword ptr [g_lisaMipBatchThirdVertexWord]
        mov eax, ebp
        sar eax, 4
        mov dword ptr [esp + MB_S1], eax
        mov eax, dword ptr [esi + ebx*4 + 4]
        mov ebx, dword ptr [esi + edx*4 + 4]
        mov dword ptr [esp + MB_S2], eax
        sar ebx, 4
        mov eax, edi
        sub eax, ebx
        mov ebx, dword ptr [esp + MB_S3]
        sar ebx, 4
        sub ebx, dword ptr [esp + MB_S1]
        imul eax, ebx
        mov ebx, dword ptr [esp + MB_S2]
        sar ebx, 4
        sub ebx, edi
        mov edi, dword ptr [esi + edx*4]
        sar edi, 4
        sub edi, dword ptr [esp + MB_S1]
        imul ebx, edi
        add eax, ebx
        mov ebx, dword ptr [g_lisaSceneOrientationMask]
        xor eax, ebx
        mov ebx, dword ptr [g_lisaMipBatchSecondVertexWord]
        mov dword ptr [g_lisaMipBatchBoundOrArea], eax
        mov eax, dword ptr [g_lisaMipBatchThirdVertexWord]
        mov edi, dword ptr [esi + eax*4 + 8]
        mov eax, dword ptr [esi + edx*4 + 8]
        add edi, eax
        mov eax, dword ptr [esi + ebx*4 + 8]
        add edi, eax
        cmp edi, 0x258
        jle mip_batch_next
        mov eax, dword ptr [g_lisaMipBatchBoundOrArea]
        test eax, eax
        jle mip_batch_next
        sar edi, 4
        mov eax, dword ptr [g_lisaSceneCommandCursor]
        mov ebx, dword ptr [eax]
        mov eax, dword ptr [esi + edx*4]
        mov dword ptr [ebx], 0x11
        mov dword ptr [ebx + 4], eax
        mov eax, dword ptr [esi + edx*4 + 4]
        mov dword ptr [ebx + 0xc], ebp
        mov dword ptr [ebx + 8], eax
        mov eax, dword ptr [esp + MB_S0]
        mov dword ptr [ebx + 0x10], eax
        mov eax, dword ptr [esp + MB_S3]
        mov dword ptr [ebx + 0x14], eax
        mov eax, dword ptr [esp + MB_S2]
        mov dword ptr [ebx + 0x18], eax
        lea eax, [ecx + 0x10]
        mov dword ptr [ebx + 0x1c], eax
        mov eax, dword ptr [esp + MB_S2]
        sar eax, 8
        mov dword ptr [esp + MB_S1], eax
        mov eax, dword ptr [esi + edx*4 + 4]
        sar eax, 8
        mov dword ptr [esp + MB_S4], eax
        mov eax, dword ptr [esi + edx*4]
        sar eax, 8
        mov dword ptr [esp + MB_S5], eax
        mov eax, dword ptr [esp + MB_S3]
        sar eax, 8
        mov edx, dword ptr [esp + MB_S1]
        sar ebp, 8
        mov dword ptr [esp + MB_S2], eax
        mov eax, dword ptr [esp + MB_S0]
        sar eax, 8
        mov dword ptr [esp + MB_S3], eax
        add eax, edx
        mov edx, dword ptr [esp + MB_S2]
        sub edx, ebp
        imul eax, edx
        mov edx, dword ptr [esp + MB_S1]
        mov dword ptr [esp + MB_S0], edx
        mov edx, dword ptr [esp + MB_S4]
        add dword ptr [esp + MB_S0], edx
        mov edx, dword ptr [esp + MB_S5]
        mov dword ptr [esp + MB_S1], edx
        mov edx, dword ptr [esp + MB_S2]
        sub dword ptr [esp + MB_S1], edx
        mov edx, dword ptr [esp + MB_S0]
        imul edx, dword ptr [esp + MB_S1]
        add eax, edx
        sub ebp, dword ptr [esp + MB_S5]
        mov dword ptr [esp + MB_S0], edx
        mov edx, dword ptr [esp + MB_S3]
        add edx, dword ptr [esp + MB_S4]
        imul edx, ebp
        add eax, edx
        lea eax, [eax + eax*2]
        sar eax, 1
        cdq
        xor eax, edx
        sub eax, edx
        mov dword ptr [g_lisaMipBatchScreenArea], eax
        mov eax, dword ptr [ecx + 0x24]
        sar eax, 8
        mov dword ptr [esp + MB_S1], eax
        mov eax, dword ptr [ecx + 0x14]
        sar eax, 8
        mov edx, dword ptr [ecx + 0x20]
        sar edx, 8
        mov dword ptr [esp + MB_S2], eax
        mov eax, dword ptr [ecx + 0x10]
        sar eax, 8
        mov dword ptr [esp + MB_S5], eax
        mov eax, dword ptr [ecx + 0x1c]
        sar eax, 8
        mov ebp, dword ptr [esp + MB_S2]
        mov dword ptr [esp + MB_S3], eax
        mov eax, dword ptr [ecx + 0x18]
        sar eax, 8
        mov dword ptr [esp + MB_S4], eax
        mov eax, dword ptr [esp + MB_S1]
        add ebp, eax
        mov eax, dword ptr [esp + MB_S5]
        sub eax, edx
        imul ebp, eax
        mov eax, dword ptr [esp + MB_S3]
        add eax, dword ptr [esp + MB_S1]
        mov dword ptr [esp + MB_S1], eax
        mov eax, dword ptr [esp + MB_S4]
        sub edx, eax
        mov eax, dword ptr [esp + MB_S1]
        imul eax, edx
        add ebp, eax
        mov edx, dword ptr [esp + MB_S3]
        mov dword ptr [esp + MB_S1], eax
        mov eax, dword ptr [esp + MB_S2]
        add eax, edx
        mov edx, dword ptr [esp + MB_S4]
        sub edx, dword ptr [esp + MB_S5]
        imul eax, edx
        add eax, ebp
        cdq
        xor eax, edx
        sub eax, edx
        mov edx, dword ptr [g_lisaMipBatchScreenArea]
        mov dword ptr [g_lisaMipBatchUvOrSelectedMip], eax
        cmp edx, eax
        mov edx, 0xfffffffb
        jg short mip_batch_finish_selection
        mov ebp, dword ptr [g_lisaMipBatchScreenArea]
        xor edx, edx
        shl ebp, 2
        mov dword ptr [g_lisaMipBatchUvOrSelectedMip], eax
        cmp ebp, eax
        setle dl
        sub edx, 4
mip_batch_finish_selection:
        mov eax, dword ptr [g_lisaSceneMipBinding]
        mov ebp, dword ptr [ecx + 0x28]
        mov dword ptr [g_lisaMipBatchActivePacket], ebx
        mov dword ptr [g_lisaMipBatchUvOrSelectedMip], edx
        mov eax, dword ptr [eax + edx*4]
        add ebx, BATCH_PACKET_BYTES
        add eax, ebp
        mov edx, dword ptr [g_lisaSceneCommandCursor]
        add edx, 8
        mov dword ptr [ebx - 4], eax
        mov eax, dword ptr [g_lisaSceneActiveObject]
        mov ax, word ptr [eax + 0x1e]
        mov dword ptr [edx], ebx
        cmp ax, 0x64
        jl short mip_batch_clamp_high
        cmp ax, 0xd2
        jne short mip_batch_bias92
        sub edi, 0x54
        jmp short mip_batch_clamp_low
mip_batch_bias92:
        sub edi, 0x5c
mip_batch_clamp_low:
        mov dword ptr [g_lisaMipBatchDepth], edi
        test edi, edi
        jge short mip_batch_clamp_high
        xor edi, edi
mip_batch_clamp_high:
        mov dword ptr [g_lisaMipBatchDepth], edi
        cmp edi, 0x1770
        jl short mip_batch_bucket
        mov edi, 0x176f
mip_batch_bucket:
        mov ebx, dword ptr [g_lisaDepthBuckets]
        mov eax, dword ptr [g_lisaSceneCommandCursor]
        mov dword ptr [g_lisaMipBatchDepth], edi
        mov dword ptr [g_lisaSceneCommandCursor], edx
        mov ebp, dword ptr [ebx + edi*4]
        mov dword ptr [eax + 4], ebp
        mov dword ptr [ebx + edi*4], eax
mip_batch_next:
        mov dl, byte ptr [ecx + BATCH_POLYGON_BYTES]
        add ecx, BATCH_POLYGON_BYTES
        mov eax, dword ptr [g_lisaScenePolygonsRemaining]
        mov dword ptr [g_lisaScenePolygon], ecx
        dec eax
        cmp dl, 0x11
        mov dword ptr [g_lisaScenePolygonsRemaining], eax
        jne short mip_batch_return
        test eax, eax
        jg mip_batch_begin
mip_batch_return:
        mov eax, dword ptr [g_lisaScenePolygonsRemaining]
        pop ebp
        inc eax
        pop edi
        pop esi
        mov dword ptr [g_lisaScenePolygonsRemaining], eax
        pop ebx
        add esp, MB_LOCALS
        ret
mip_batch_rejected_return:
        mov eax, dword ptr [g_lisaScenePolygonsRemaining]
        pop ebp
        inc eax
        pop edi
        pop esi
        mov dword ptr [g_lisaScenePolygonsRemaining], eax
        pop ebx
        add esp, MB_LOCALS
        ret
    }
}
#pragma optimize("", on)

/* Independent live scratch for the reset-state four-level mip batch. */
extern LisaObjectVertex *volatile g_lisaAdaptiveBatchCachedVertices; /* VA0050DDE4 */
extern volatile uint32_t g_lisaAdaptiveBatchSecondVertexWord;           /* VA004CDC40 */
extern volatile uint32_t g_lisaAdaptiveBatchThirdVertexWord;            /* VA0050DD34 */
extern volatile int32_t g_lisaAdaptiveBatchBoundOrArea;                 /* VA0050DD40 */
extern volatile uint32_t g_lisaAdaptiveBatchFirstVertexWord;            /* VA004CDC30 */
extern volatile int32_t g_lisaAdaptiveBatchScreenArea;                  /* VA0050DD70 */
extern volatile int32_t g_lisaAdaptiveBatchUvOrSelectedMip;             /* VA0050DDA0 */
extern volatile uint32_t *volatile g_lisaAdaptiveBatchActivePacket;  /* VA0050DDD0 */
extern volatile int32_t g_lisaAdaptiveBatchDepth;                       /* VA004CDC2C */
extern volatile int32_t g_lisaAdaptiveBatchQuantizedU;                  /* VA0050DD80 */
extern volatile int32_t g_lisaAdaptiveBatchQuantizedV;                  /* VA0050DE08 */

/* Frame offsets after the four register saves. The scratch slots are
 * reused between clipping, mip selection and packet publication. */
enum {
    OPCODE17_LOCAL = 0x2c,
    OPCODE17_SCRATCH_0 = 0x10,
    OPCODE17_SCRATCH_1 = 0x14,
    OPCODE17_SCRATCH_2 = 0x18,
    OPCODE17_SCRATCH_3 = 0x1c,
    OPCODE17_SCRATCH_4 = 0x20,
    OPCODE17_SCRATCH_5 = 0x24,
    OPCODE17_SCRATCH_6 = 0x28,
    OPCODE17_SCRATCH_7 = 0x2c,
    OPCODE17_SCRATCH_8 = 0x30,
    OPCODE17_SCRATCH_9 = 0x34,
    OPCODE17_SCRATCH_10 = 0x38,
};

/* @original Lisa_EmitPolygon4DC60 (IGN_WIN.EXE @ 0x0044DC60, original source unknown)
 * @fidelity EXACT
 * Complete opcode17 batch with four mip choices and the quantized opcode22 path.
 * Native register schedule. See windows_lisa_adaptive_batch_emitter.md.
 */
#pragma optimize("s", on)
__declspec(naked)
void Lisa_EmitPolygon4DC60(void)
{
    __asm {
        sub esp, OPCODE17_LOCAL
        mov ecx, dword ptr [g_lisaScenePolygon]
        push ebx
        push esi
        push edi
        mov esi, dword ptr [g_lisaSceneVertices]
        push ebp
        mov dword ptr [g_lisaAdaptiveBatchCachedVertices], esi
opcode17_polygon:
        mov eax, dword ptr [ecx + 4]
        mov edx, dword ptr [ecx + 8]
        mov ebx, dword ptr [ecx + 0xc]
        nop
        lea ebp, [eax + eax*2]
        lea eax, [edx + edx*2]
        lea edi, [ebx + ebx*2]
        mov dword ptr [g_lisaAdaptiveBatchSecondVertexWord], eax
        mov edx, dword ptr [esi + ebp*4 + 4]
        mov eax, dword ptr [esi + ebp*4]
        mov ebx, dword ptr [g_lisaRasterClipRightBound]
        mov dword ptr [g_lisaAdaptiveBatchThirdVertexWord], edi
        mov edi, dword ptr [g_lisaRasterClipBottomBound]
        sub ebx, eax
        sub edi, edx
        or edi, ebx
        sub edx, dword ptr [g_lisaRasterClipTopBound]
        or edi, edx
        sub eax, dword ptr [g_lisaRasterClipLeftFixed]
        or edi, eax
        jge opcode17_area_and_depth
opcode17_clip_bounds:
        mov edx, dword ptr [esi + ebp*4]
        mov eax, dword ptr [g_lisaAdaptiveBatchSecondVertexWord]
        mov ebx, edx
        mov eax, dword ptr [esi + eax*4]
        cmp ebx, eax
        jg short opcode17_max_x_third
        mov ebx, eax
opcode17_max_x_third:
        mov edi, dword ptr [g_lisaAdaptiveBatchThirdVertexWord]
        mov dword ptr [g_lisaAdaptiveBatchBoundOrArea], ebx
        mov edi, dword ptr [esi + edi*4]
        cmp ebx, edi
        jg short opcode17_test_left
        mov ebx, edi
opcode17_test_left:
        mov dword ptr [g_lisaAdaptiveBatchFirstVertexWord], ebp
        cmp ebx, dword ptr [g_lisaRasterClipLeftFixed]
        jl opcode17_skip_polygon
        cmp edx, eax
        jl short opcode17_min_x_third
        mov edx, eax
opcode17_min_x_third:
        mov dword ptr [g_lisaAdaptiveBatchBoundOrArea], edx
        cmp edx, edi
        jl short opcode17_publish_min_x
        mov edx, edi
        jmp short opcode17_test_right
opcode17_publish_min_x:
        mov dword ptr [g_lisaAdaptiveBatchBoundOrArea], edx
opcode17_test_right:
        mov eax, dword ptr [g_lisaRasterClipRightBound]
        mov dword ptr [g_lisaAdaptiveBatchFirstVertexWord], ebp
        cmp eax, edx
        jl short opcode17_skip_polygon
        mov edx, dword ptr [esi + ebp*4 + 4]
        mov eax, dword ptr [g_lisaAdaptiveBatchSecondVertexWord]
        mov ebx, edx
        mov eax, dword ptr [esi + eax*4 + 4]
        cmp ebx, eax
        jg short opcode17_min_y_third
        mov ebx, eax
opcode17_min_y_third:
        mov edi, dword ptr [g_lisaAdaptiveBatchThirdVertexWord]
        mov dword ptr [g_lisaAdaptiveBatchBoundOrArea], ebx
        mov edi, dword ptr [esi + edi*4 + 4]
        cmp ebx, edi
        jg short opcode17_test_top
        mov ebx, edi
opcode17_test_top:
        mov dword ptr [g_lisaAdaptiveBatchFirstVertexWord], ebp
        cmp ebx, dword ptr [g_lisaRasterClipTopBound]
        jl short opcode17_skip_polygon
        cmp edx, eax
        jl short opcode17_max_y_third
        mov edx, eax
opcode17_max_y_third:
        mov dword ptr [g_lisaAdaptiveBatchBoundOrArea], edx
        cmp edx, edi
        jl short opcode17_publish_max_y
        mov edx, edi
        jmp short opcode17_test_bottom
opcode17_publish_max_y:
        mov dword ptr [g_lisaAdaptiveBatchBoundOrArea], edx
opcode17_test_bottom:
        mov eax, dword ptr [g_lisaRasterClipBottomBound]
        mov dword ptr [g_lisaAdaptiveBatchFirstVertexWord], ebp
        cmp eax, edx
        jge short opcode17_area_and_depth
opcode17_skip_polygon:
        mov dl, byte ptr [ecx + 0x2c]
        add ecx, 0x2c
        mov eax, dword ptr [g_lisaScenePolygonsRemaining]
        mov dword ptr [g_lisaScenePolygon], ecx
        dec eax
        cmp dl, 0x11
        mov dword ptr [g_lisaScenePolygonsRemaining], eax
        jne opcode17_finish_skipped_batch
        test eax, eax
        jle opcode17_finish_skipped_batch
        mov eax, dword ptr [ecx + 4]
        mov edx, dword ptr [ecx + 8]
        mov ebx, dword ptr [ecx + 0xc]
        nop
        lea ebp, [eax + eax*2]
        lea eax, [edx + edx*2]
        lea edi, [ebx + ebx*2]
        mov dword ptr [g_lisaAdaptiveBatchSecondVertexWord], eax
        mov dword ptr [g_lisaAdaptiveBatchThirdVertexWord], edi
        jmp opcode17_clip_bounds
opcode17_area_and_depth:
        mov eax, dword ptr [g_lisaAdaptiveBatchSecondVertexWord]
        mov edi, dword ptr [g_lisaAdaptiveBatchThirdVertexWord]
        mov ebx, dword ptr [g_lisaAdaptiveBatchSecondVertexWord]
        mov dword ptr [g_lisaAdaptiveBatchFirstVertexWord], ebp
        mov edx, dword ptr [esi + eax*4 + 4]
        mov eax, dword ptr [esi + edi*4]
        mov edi, dword ptr [esi + ebx*4]
        mov dword ptr [esp+OPCODE17_SCRATCH_8], edx
        sar edx, 4
        mov ebx, edi
        mov dword ptr [esp+OPCODE17_SCRATCH_7], edi
        mov edi, dword ptr [g_lisaAdaptiveBatchThirdVertexWord]
        sar ebx, 4
        mov dword ptr [esp+OPCODE17_SCRATCH_9], eax
        mov eax, dword ptr [esi + edi*4 + 4]
        mov edi, dword ptr [esi + ebp*4 + 4]
        sar edi, 4
        mov dword ptr [esp+OPCODE17_SCRATCH_10], eax
        mov eax, edx
        sub eax, edi
        mov edi, dword ptr [esp+OPCODE17_SCRATCH_9]
        sar edi, 4
        sub edi, ebx
        imul eax, edi
        mov edi, dword ptr [esp+OPCODE17_SCRATCH_10]
        sar edi, 4
        sub edi, edx
        mov edx, dword ptr [esi + ebp*4]
        sar edx, 4
        sub edx, ebx
        mov ebx, dword ptr [esi + ebp*4 + 8]
        imul edi, edx
        add eax, edi
        mov edx, dword ptr [g_lisaSceneOrientationMask]
        xor eax, edx
        mov edi, dword ptr [g_lisaAdaptiveBatchThirdVertexWord]
        mov edx, dword ptr [g_lisaAdaptiveBatchSecondVertexWord]
        mov dword ptr [g_lisaAdaptiveBatchBoundOrArea], eax
        add ebx, dword ptr [esi + edi*4 + 8]
        mov eax, dword ptr [esi + edx*4 + 8]
        add ebx, eax
        cmp ebx, 0x258
        jle opcode17_next_polygon
        mov eax, dword ptr [g_lisaAdaptiveBatchBoundOrArea]
        test eax, eax
        jle opcode17_next_polygon
        sar ebx, 4
        mov eax, dword ptr [g_lisaSceneCommandCursor]
        mov edi, dword ptr [eax]
        mov eax, dword ptr [esp+OPCODE17_SCRATCH_10]
        sar eax, 8
        mov dword ptr [esp+OPCODE17_SCRATCH_1], eax
        mov eax, dword ptr [esp+OPCODE17_SCRATCH_8]
        sar eax, 8
        mov dword ptr [esp+OPCODE17_SCRATCH_5], eax
        mov eax, dword ptr [esp+OPCODE17_SCRATCH_9]
        sar eax, 8
        mov dword ptr [esp+OPCODE17_SCRATCH_4], eax
        mov eax, dword ptr [esp+OPCODE17_SCRATCH_7]
        sar eax, 8
        mov dword ptr [esp+OPCODE17_SCRATCH_3], eax
        mov eax, dword ptr [esi + ebp*4 + 4]
        sar eax, 8
        mov edx, dword ptr [esp+OPCODE17_SCRATCH_1]
        mov dword ptr [esp+OPCODE17_SCRATCH_6], eax
        mov eax, dword ptr [esi + ebp*4]
        sar eax, 8
        mov dword ptr [esp+OPCODE17_SCRATCH_2], eax
        mov eax, dword ptr [esp+OPCODE17_SCRATCH_6]
        add eax, edx
        mov edx, dword ptr [esp+OPCODE17_SCRATCH_2]
        mov dword ptr [esp+OPCODE17_SCRATCH_0], edx
        mov edx, dword ptr [esp+OPCODE17_SCRATCH_4]
        sub dword ptr [esp+OPCODE17_SCRATCH_0], edx
        mov edx, dword ptr [esp+OPCODE17_SCRATCH_5]
        imul eax, dword ptr [esp+OPCODE17_SCRATCH_0]
        add edx, dword ptr [esp+OPCODE17_SCRATCH_1]
        mov dword ptr [esp+OPCODE17_SCRATCH_1], edx
        mov edx, dword ptr [esp+OPCODE17_SCRATCH_4]
        mov dword ptr [esp+OPCODE17_SCRATCH_0], edx
        mov edx, dword ptr [esp+OPCODE17_SCRATCH_3]
        sub dword ptr [esp+OPCODE17_SCRATCH_0], edx
        mov edx, dword ptr [esp+OPCODE17_SCRATCH_1]
        imul edx, dword ptr [esp+OPCODE17_SCRATCH_0]
        add eax, edx
        mov dword ptr [esp+OPCODE17_SCRATCH_1], edx
        mov edx, dword ptr [esp+OPCODE17_SCRATCH_5]
        mov dword ptr [esp+OPCODE17_SCRATCH_1], edx
        mov edx, dword ptr [esp+OPCODE17_SCRATCH_6]
        add dword ptr [esp+OPCODE17_SCRATCH_1], edx
        mov edx, dword ptr [esp+OPCODE17_SCRATCH_3]
        mov dword ptr [esp+OPCODE17_SCRATCH_0], edx
        mov edx, dword ptr [esp+OPCODE17_SCRATCH_2]
        sub dword ptr [esp+OPCODE17_SCRATCH_0], edx
        mov edx, dword ptr [esp+OPCODE17_SCRATCH_1]
        imul edx, dword ptr [esp+OPCODE17_SCRATCH_0]
        add eax, edx
        mov dword ptr [esp+OPCODE17_SCRATCH_1], edx
        lea eax, [eax + eax*2]
        sar eax, 1
        cdq
        xor eax, edx
        sub eax, edx
        mov dword ptr [g_lisaAdaptiveBatchScreenArea], eax
        mov eax, dword ptr [ecx + 0x24]
        sar eax, 8
        mov dword ptr [esp+OPCODE17_SCRATCH_0], eax
        mov eax, dword ptr [ecx + 0x14]
        mov edx, dword ptr [ecx + 0x20]
        sar eax, 8
        sar edx, 8
        mov dword ptr [esp+OPCODE17_SCRATCH_4], eax
        mov eax, dword ptr [ecx + 0x10]
        sar eax, 8
        mov dword ptr [esp+OPCODE17_SCRATCH_6], eax
        mov eax, dword ptr [ecx + 0x1c]
        sar eax, 8
        mov dword ptr [esp+OPCODE17_SCRATCH_1], eax
        mov eax, dword ptr [ecx + 0x18]
        sar eax, 8
        mov dword ptr [esp+OPCODE17_SCRATCH_5], eax
        mov eax, dword ptr [esp+OPCODE17_SCRATCH_4]
        add eax, dword ptr [esp+OPCODE17_SCRATCH_0]
        mov dword ptr [esp+OPCODE17_SCRATCH_2], eax
        mov eax, dword ptr [esp+OPCODE17_SCRATCH_6]
        mov dword ptr [esp+OPCODE17_SCRATCH_3], eax
        sub eax, edx
        mov dword ptr [esp+OPCODE17_SCRATCH_3], eax
        mov eax, dword ptr [esp+OPCODE17_SCRATCH_2]
        imul eax, dword ptr [esp+OPCODE17_SCRATCH_3]
        mov dword ptr [esp+OPCODE17_SCRATCH_2], eax
        mov eax, dword ptr [esp+OPCODE17_SCRATCH_1]
        add eax, dword ptr [esp+OPCODE17_SCRATCH_0]
        mov dword ptr [esp+OPCODE17_SCRATCH_0], eax
        mov eax, dword ptr [esp+OPCODE17_SCRATCH_5]
        sub edx, eax
        mov eax, dword ptr [esp+OPCODE17_SCRATCH_0]
        imul eax, edx
        mov edx, dword ptr [esp+OPCODE17_SCRATCH_2]
        mov dword ptr [esp+OPCODE17_SCRATCH_0], eax
        add edx, eax
        mov eax, dword ptr [esp+OPCODE17_SCRATCH_4]
        mov dword ptr [esp+OPCODE17_SCRATCH_2], edx
        mov edx, dword ptr [esp+OPCODE17_SCRATCH_1]
        add edx, eax
        mov eax, dword ptr [esp+OPCODE17_SCRATCH_5]
        sub eax, dword ptr [esp+OPCODE17_SCRATCH_6]
        imul edx, eax
        mov eax, dword ptr [esp+OPCODE17_SCRATCH_2]
        add eax, edx
        cdq
        xor eax, edx
        sub eax, edx
        mov edx, dword ptr [g_lisaAdaptiveBatchScreenArea]
        mov dword ptr [g_lisaAdaptiveBatchUvOrSelectedMip], eax
        cmp edx, eax
        jle short opcode17_choose_mip
        mov edx, 0xfffffffb
        jmp short opcode17_write_packet
opcode17_choose_mip:
        mov edx, dword ptr [g_lisaAdaptiveBatchScreenArea]
        mov dword ptr [g_lisaAdaptiveBatchUvOrSelectedMip], eax
        shl edx, 2
        cmp edx, eax
        mov edx, 0xfffffffc
        jg short opcode17_write_packet
        mov edx, dword ptr [g_lisaAdaptiveBatchScreenArea]
        mov dword ptr [g_lisaAdaptiveBatchUvOrSelectedMip], eax
        mov dword ptr [esp+OPCODE17_SCRATCH_0], edx
        shl edx, 4
        mov dword ptr [esp+OPCODE17_SCRATCH_0], edx
        xor edx, edx
        cmp dword ptr [esp+OPCODE17_SCRATCH_0], eax
        setle dl
        sub edx, 3
opcode17_write_packet:
        mov eax, dword ptr [esi + ebp*4]
        mov ebp, dword ptr [esi + ebp*4 + 4]
        mov dword ptr [edi + 4], eax
        mov dword ptr [edi + 8], ebp
        mov eax, dword ptr [esp+OPCODE17_SCRATCH_7]
        mov ebp, dword ptr [esp+OPCODE17_SCRATCH_8]
        mov dword ptr [edi + 0xc], eax
        mov dword ptr [edi + 0x10], ebp
        mov eax, dword ptr [esp+OPCODE17_SCRATCH_9]
        mov ebp, dword ptr [esp+OPCODE17_SCRATCH_10]
        mov dword ptr [edi + 0x14], eax
        mov dword ptr [edi + 0x18], ebp
        lea eax, [ecx + 0x10]
        cmp edx, -5
        mov dword ptr [edi + 0x1c], eax
        jne short opcode17_use_bound_mip
        mov ebp, dword ptr [g_lisaSceneMipBinding]
        mov dword ptr [g_lisaAdaptiveBatchUvOrSelectedMip], edx
        mov eax, dword ptr [ebp]
        cmp dword ptr [ebp - 0x14], eax
        je short opcode17_use_bound_mip
        mov eax, dword ptr [ecx + 0x10]
        mov ebp, dword ptr [ecx + 0x14]
        sar eax, 0xe
        mov edx, dword ptr [ecx + 0x28]
        sar ebp, 0xe
        mov dword ptr [edi], 0x16
        mov dword ptr [g_lisaAdaptiveBatchQuantizedU], eax
        mov dword ptr [g_lisaAdaptiveBatchQuantizedV], ebp
        shl ebp, 0xe
        shl eax, 4
        add edx, ebp
        shl edx, 2
        mov ebp, dword ptr [g_lisaSceneMipBinding]
        add edx, dword ptr [eax + ebp]
        mov dword ptr [edi + 0x20], edx
        jmp short opcode17_publish_packet
opcode17_use_bound_mip:
        mov ebp, dword ptr [g_lisaSceneMipBinding]
        mov dword ptr [g_lisaAdaptiveBatchUvOrSelectedMip], edx
        mov dword ptr [edi], 0x11
        nop
        mov eax, dword ptr [ebp + edx*4]
        mov edx, dword ptr [ecx + 0x28]
        add eax, edx
        mov dword ptr [edi + 0x20], eax
opcode17_publish_packet:
        mov edx, dword ptr [g_lisaSceneCommandCursor]
        mov eax, dword ptr [g_lisaSceneActiveObject]
        mov ax, word ptr [eax + 0x1e]
        add edx, 8
        mov dword ptr [g_lisaAdaptiveBatchActivePacket], edi
        add edi, 0x24
        cmp ax, 0x64
        mov dword ptr [edx], edi
        jl short opcode17_clamp_depth_floor
        cmp ax, 0xd2
        jne short opcode17_subtract_depth_bias
        sub ebx, 0x54
        jmp short opcode17_save_biased_depth
opcode17_subtract_depth_bias:
        sub ebx, 0x5c
opcode17_save_biased_depth:
        mov dword ptr [g_lisaAdaptiveBatchDepth], ebx
        test ebx, ebx
        jge short opcode17_clamp_depth_floor
        xor ebx, ebx
opcode17_clamp_depth_floor:
        mov dword ptr [g_lisaAdaptiveBatchDepth], ebx
        cmp ebx, 0x1770
        jl short opcode17_link_depth_bucket
        mov ebx, 0x176f
opcode17_link_depth_bucket:
        mov edi, dword ptr [g_lisaDepthBuckets]
        mov eax, dword ptr [g_lisaSceneCommandCursor]
        mov dword ptr [g_lisaAdaptiveBatchDepth], ebx
        mov dword ptr [g_lisaSceneCommandCursor], edx
        mov ebp, dword ptr [edi + ebx*4]
        mov dword ptr [eax + 4], ebp
        mov dword ptr [edi + ebx*4], eax
opcode17_next_polygon:
        mov dl, byte ptr [ecx + 0x2c]
        add ecx, 0x2c
        mov eax, dword ptr [g_lisaScenePolygonsRemaining]
        mov dword ptr [g_lisaScenePolygon], ecx
        dec eax
        cmp dl, 0x11
        mov dword ptr [g_lisaScenePolygonsRemaining], eax
        jne short opcode17_finish_batch
        test eax, eax
        jg opcode17_polygon
opcode17_finish_batch:
        mov eax, dword ptr [g_lisaScenePolygonsRemaining]
        pop ebp
        inc eax
        pop edi
        pop esi
        mov dword ptr [g_lisaScenePolygonsRemaining], eax
        pop ebx
        add esp, OPCODE17_LOCAL
        ret
opcode17_finish_skipped_batch:
        mov eax, dword ptr [g_lisaScenePolygonsRemaining]
        pop ebp
        inc eax
        pop edi
        pop esi
        mov dword ptr [g_lisaScenePolygonsRemaining], eax
        pop ebx
        add esp, OPCODE17_LOCAL
        ret
    }
}

#pragma optimize("", on)

/* Independent live scratch for the default opcode21 batch. */
extern LisaObjectVertex *volatile g_lisaOp21BatchCachedVertices; /* VA004CDC3C */
extern volatile int32_t g_lisaOp21BatchSecondVertexWord; /* VA0050DD9C */
extern volatile int32_t g_lisaOp21BatchThirdVertexWord; /* VA004CDC88 */
extern volatile int32_t g_lisaOp21BatchBoundScratch; /* VA004CDC4C */
extern volatile int32_t g_lisaOp21BatchFirstVertexWord; /* VA004CDD10 */
extern volatile int32_t g_lisaOp21BatchBoundOrArea; /* VA0050DDCC */
extern volatile int32_t g_lisaOp21BatchDepth; /* VA004CDC44 */
extern volatile int32_t g_lisaOp21BatchScreenArea; /* VA0050DD84 */
extern volatile int32_t g_lisaOp21BatchUvOrSelectedMip; /* VA0050DDAC */
extern volatile int32_t g_lisaOp21BatchMaterial; /* VA004CDC98 */
extern volatile uint32_t *volatile g_lisaOp21BatchActivePacket; /* VA0050DDF0 */
extern volatile int32_t g_lisaOp21BatchMeanDepth; /* VA0050DD64 */
extern volatile float g_lisaOp21BatchDepthBlend; /* VA0050DDE8 */
extern volatile int32_t g_lisaOp21BatchThirdDepth; /* VA0050DD20 */

/* Frame offsets after the four register saves. The scratch slots are
 * reused between clipping, mip selection and packet publication. */
enum {
    OPCODE21_LOCAL = 0x34,
    OPCODE21_SCRATCH_0 = 0x10,
    OPCODE21_SCRATCH_2 = 0x18,
    OPCODE21_SCRATCH_3 = 0x1c,
    OPCODE21_SCRATCH_4 = 0x20,
    OPCODE21_SCRATCH_5 = 0x24,
    OPCODE21_SCRATCH_6 = 0x28,
    OPCODE21_SCRATCH_7 = 0x2c,
    OPCODE21_SCRATCH_8 = 0x30,
    OPCODE21_SCRATCH_9 = 0x34,
    OPCODE21_DEPTH_SUM = 0x38,
    OPCODE21_Z1 = 0x3c,
    OPCODE21_Z2 = 0x40,
};

/* @original Lisa_EmitPolygon4D550 (IGN_WIN.EXE @ 0x0044D550, original source unknown)
 * @fidelity EXACT
 * Complete opcode21 batch with affine/perspective packets and depth blending.
 * Native register schedule. See windows_lisa_opcode21_batch_emitter.md.
 */
#pragma optimize("s", on)
__declspec(naked)
void Lisa_EmitPolygon4D550(void)
{
    __asm {
        sub esp, OPCODE21_LOCAL
        push ebx
        push esi
        push edi
        mov ebx, dword ptr [g_lisaSceneVertices]
        push ebp
        mov edi, dword ptr [g_lisaScenePolygon]
        mov dword ptr [g_lisaOp21BatchCachedVertices], ebx
opcode21_polygon:
        mov eax, dword ptr [edi + 4]
        mov ecx, dword ptr [edi + 8]
        mov esi, dword ptr [edi + 0xc]
        nop
        lea ebp, [eax + eax*2]
        lea eax, [ecx + ecx*2]
        lea edx, [esi + esi*2]
        mov dword ptr [g_lisaOp21BatchSecondVertexWord], eax
        mov ecx, dword ptr [ebx + ebp*4 + 4]
        mov eax, dword ptr [ebx + ebp*4]
        mov esi, dword ptr [g_lisaRasterClipRightBound]
        mov dword ptr [g_lisaOp21BatchThirdVertexWord], edx
        mov edx, dword ptr [g_lisaRasterClipBottomBound]
        sub esi, eax
        sub edx, ecx
        or edx, esi
        sub ecx, dword ptr [g_lisaRasterClipTopBound]
        or edx, ecx
        sub eax, dword ptr [g_lisaRasterClipLeftFixed]
        or edx, eax
        jge opcode21_area_and_depth
opcode21_clip_bounds:
        mov ecx, dword ptr [ebx + ebp*4]
        mov eax, dword ptr [g_lisaOp21BatchSecondVertexWord]
        mov esi, dword ptr [ebx + eax*4]
        mov eax, ecx
        cmp eax, esi
        jg short opcode21_max_x_third
        mov eax, esi
opcode21_max_x_third:
        mov edx, dword ptr [g_lisaOp21BatchThirdVertexWord]
        mov dword ptr [g_lisaOp21BatchBoundScratch], eax
        mov edx, dword ptr [ebx + edx*4]
        cmp eax, edx
        jg short opcode21_test_left
        mov eax, edx
opcode21_test_left:
        mov dword ptr [g_lisaOp21BatchFirstVertexWord], ebp
        cmp eax, dword ptr [g_lisaRasterClipLeftFixed]
        jl opcode21_skip_polygon
        cmp ecx, esi
        jl short opcode21_min_x_third
        mov ecx, esi
opcode21_min_x_third:
        mov dword ptr [g_lisaOp21BatchBoundScratch], ecx
        cmp ecx, edx
        jl short opcode21_publish_min_x
        mov ecx, edx
        jmp short opcode21_test_right
opcode21_publish_min_x:
        mov dword ptr [g_lisaOp21BatchBoundScratch], ecx
opcode21_test_right:
        mov eax, dword ptr [g_lisaRasterClipRightBound]
        mov dword ptr [g_lisaOp21BatchFirstVertexWord], ebp
        cmp eax, ecx
        jl short opcode21_skip_polygon
        mov ecx, dword ptr [ebx + ebp*4 + 4]
        mov eax, dword ptr [g_lisaOp21BatchSecondVertexWord]
        mov esi, ecx
        mov eax, dword ptr [ebx + eax*4 + 4]
        cmp esi, eax
        jg short opcode21_min_y_third
        mov esi, eax
opcode21_min_y_third:
        mov edx, dword ptr [g_lisaOp21BatchThirdVertexWord]
        mov dword ptr [g_lisaOp21BatchBoundScratch], esi
        mov edx, dword ptr [ebx + edx*4 + 4]
        cmp esi, edx
        jg short opcode21_test_top
        mov esi, edx
opcode21_test_top:
        mov dword ptr [g_lisaOp21BatchFirstVertexWord], ebp
        cmp esi, dword ptr [g_lisaRasterClipTopBound]
        jl short opcode21_skip_polygon
        cmp ecx, eax
        jl short opcode21_max_y_third
        mov ecx, eax
opcode21_max_y_third:
        mov dword ptr [g_lisaOp21BatchBoundScratch], ecx
        cmp ecx, edx
        jl short opcode21_publish_max_y
        mov ecx, edx
        jmp short opcode21_test_bottom
opcode21_publish_max_y:
        mov dword ptr [g_lisaOp21BatchBoundScratch], ecx
opcode21_test_bottom:
        mov eax, dword ptr [g_lisaRasterClipBottomBound]
        mov dword ptr [g_lisaOp21BatchFirstVertexWord], ebp
        cmp eax, ecx
        jge short opcode21_area_and_depth
opcode21_skip_polygon:
        mov al, byte ptr [edi + 0x2c]
        add edi, 0x2c
        mov dword ptr [g_lisaScenePolygon], edi
        cmp al, 0x15
        jne opcode21_finish_batch
        mov eax, dword ptr [g_lisaScenePolygonsRemaining]
        cmp eax, 3
        jl opcode21_finish_batch
        dec eax
        mov ecx, dword ptr [edi + 4]
        mov esi, dword ptr [edi + 0xc]
        mov dword ptr [g_lisaScenePolygonsRemaining], eax
        lea ebp, [ecx + ecx*2]
        mov eax, dword ptr [edi + 8]
        lea edx, [esi + esi*2]
        mov dword ptr [g_lisaOp21BatchThirdVertexWord], edx
        lea ecx, [eax + eax*2]
        mov dword ptr [g_lisaOp21BatchSecondVertexWord], ecx
        jmp opcode21_clip_bounds
opcode21_area_and_depth:
        mov eax, dword ptr [g_lisaOp21BatchSecondVertexWord]
        mov edx, dword ptr [g_lisaOp21BatchThirdVertexWord]
        mov esi, dword ptr [g_lisaOp21BatchSecondVertexWord]
        mov dword ptr [g_lisaOp21BatchFirstVertexWord], ebp
        mov ecx, dword ptr [ebx + eax*4 + 4]
        mov eax, dword ptr [ebx + edx*4]
        mov edx, dword ptr [ebx + esi*4]
        mov dword ptr [esp+OPCODE21_SCRATCH_7], ecx
        sar ecx, 4
        mov esi, edx
        mov dword ptr [esp+OPCODE21_SCRATCH_6], edx
        mov edx, dword ptr [g_lisaOp21BatchThirdVertexWord]
        sar esi, 4
        mov dword ptr [esp+OPCODE21_SCRATCH_8], eax
        mov eax, dword ptr [ebx + edx*4 + 4]
        mov edx, dword ptr [ebx + ebp*4 + 4]
        sar edx, 4
        mov dword ptr [esp+OPCODE21_SCRATCH_9], eax
        mov eax, ecx
        sub eax, edx
        mov edx, dword ptr [esp+OPCODE21_SCRATCH_8]
        sar edx, 4
        sub edx, esi
        imul eax, edx
        mov edx, dword ptr [esp+OPCODE21_SCRATCH_9]
        sar edx, 4
        sub edx, ecx
        mov ecx, dword ptr [ebx + ebp*4]
        sar ecx, 4
        sub ecx, esi
        imul edx, ecx
        add eax, edx
        mov ecx, dword ptr [g_lisaSceneOrientationMask]
        xor eax, ecx
        mov edx, dword ptr [g_lisaOp21BatchThirdVertexWord]
        mov ecx, dword ptr [g_lisaOp21BatchSecondVertexWord]
        mov dword ptr [g_lisaOp21BatchBoundOrArea], eax
        mov eax, dword ptr [ebx + edx*4 + 8]
        mov dword ptr [esp+OPCODE21_Z2], eax
        mov edx, dword ptr [ebx + ecx*4 + 8]
        mov eax, dword ptr [esp+OPCODE21_Z2]
        mov dword ptr [esp+OPCODE21_Z1], edx
        add eax, edx
        add eax, dword ptr [ebx + ebp*4 + 8]
        mov dword ptr [esp+OPCODE21_DEPTH_SUM], eax
        cmp eax, 0x258
        jle opcode21_next_polygon
        mov eax, dword ptr [g_lisaOp21BatchBoundOrArea]
        test eax, eax
        jle opcode21_next_polygon
        mov edx, dword ptr [g_lisaSceneCommandCursor]
        mov eax, dword ptr [esp+OPCODE21_DEPTH_SUM]
        sar eax, 4
        mov ecx, dword ptr [g_lisaSceneResetState]
        mov esi, dword ptr [edx]
        mov dword ptr [g_lisaOp21BatchDepth], eax
        cmp ecx, 1
        jne opcode21_select_base_mip
        mov eax, dword ptr [esp+OPCODE21_SCRATCH_9]
        mov ecx, dword ptr [ebx + ebp*4]
        sar eax, 8
        sar ecx, 8
        mov dword ptr [esp+OPCODE21_SCRATCH_3], eax
        mov eax, dword ptr [ebx + ebp*4 + 4]
        sar eax, 8
        mov dword ptr [esp+OPCODE21_SCRATCH_0], eax
        mov eax, dword ptr [esp+OPCODE21_SCRATCH_8]
        sar eax, 8
        mov dword ptr [esp+OPCODE21_SCRATCH_4], eax
        mov eax, dword ptr [esp+OPCODE21_SCRATCH_7]
        sar eax, 8
        mov edx, dword ptr [esp+OPCODE21_SCRATCH_0]
        mov dword ptr [esp+OPCODE21_SCRATCH_2], eax
        mov eax, dword ptr [esp+OPCODE21_SCRATCH_6]
        sar eax, 8
        mov dword ptr [esp+OPCODE21_SCRATCH_5], eax
        mov eax, dword ptr [esp+OPCODE21_SCRATCH_2]
        add eax, edx
        mov edx, dword ptr [esp+OPCODE21_SCRATCH_5]
        sub edx, ecx
        imul eax, edx
        mov edx, dword ptr [esp+OPCODE21_SCRATCH_3]
        add edx, dword ptr [esp+OPCODE21_SCRATCH_0]
        mov dword ptr [esp+OPCODE21_SCRATCH_0], edx
        mov edx, dword ptr [esp+OPCODE21_SCRATCH_4]
        sub ecx, edx
        mov edx, dword ptr [esp+OPCODE21_SCRATCH_0]
        imul edx, ecx
        add eax, edx
        mov ecx, dword ptr [esp+OPCODE21_SCRATCH_2]
        mov dword ptr [esp+OPCODE21_SCRATCH_0], edx
        mov edx, dword ptr [esp+OPCODE21_SCRATCH_3]
        add ecx, edx
        mov edx, dword ptr [esp+OPCODE21_SCRATCH_4]
        sub edx, dword ptr [esp+OPCODE21_SCRATCH_5]
        imul ecx, edx
        add eax, ecx
        lea eax, [eax + eax*2]
        sar eax, 1
        cdq
        xor eax, edx
        sub eax, edx
        mov dword ptr [g_lisaOp21BatchScreenArea], eax
        mov eax, dword ptr [edi + 0x24]
        sar eax, 8
        mov dword ptr [esp+OPCODE21_SCRATCH_0], eax
        mov eax, dword ptr [edi + 0x14]
        sar eax, 8
        mov ecx, dword ptr [edi + 0x20]
        sar ecx, 8
        mov dword ptr [esp+OPCODE21_SCRATCH_3], eax
        mov eax, dword ptr [edi + 0x10]
        sar eax, 8
        mov dword ptr [esp+OPCODE21_SCRATCH_5], eax
        mov eax, dword ptr [edi + 0x1c]
        sar eax, 8
        mov dword ptr [esp+OPCODE21_SCRATCH_2], eax
        mov eax, dword ptr [edi + 0x18]
        sar eax, 8
        mov edx, dword ptr [esp+OPCODE21_SCRATCH_3]
        mov dword ptr [esp+OPCODE21_SCRATCH_4], eax
        add edx, dword ptr [esp+OPCODE21_SCRATCH_0]
        mov eax, dword ptr [esp+OPCODE21_SCRATCH_5]
        sub eax, ecx
        imul edx, eax
        mov eax, dword ptr [esp+OPCODE21_SCRATCH_2]
        add eax, dword ptr [esp+OPCODE21_SCRATCH_0]
        mov dword ptr [esp+OPCODE21_SCRATCH_0], eax
        mov eax, dword ptr [esp+OPCODE21_SCRATCH_4]
        sub ecx, eax
        mov eax, dword ptr [esp+OPCODE21_SCRATCH_0]
        imul eax, ecx
        add edx, eax
        mov ecx, dword ptr [esp+OPCODE21_SCRATCH_3]
        mov dword ptr [esp+OPCODE21_SCRATCH_0], eax
        mov eax, dword ptr [esp+OPCODE21_SCRATCH_2]
        add eax, ecx
        mov ecx, dword ptr [esp+OPCODE21_SCRATCH_4]
        sub ecx, dword ptr [esp+OPCODE21_SCRATCH_5]
        imul eax, ecx
        add eax, edx
        mov ecx, dword ptr [g_lisaOp21BatchScreenArea]
        cdq
        xor eax, edx
        sub eax, edx
        mov dword ptr [g_lisaOp21BatchUvOrSelectedMip], eax
        cmp ecx, eax
        jg short opcode21_select_base_mip
        mov edx, dword ptr [g_lisaOp21BatchScreenArea]
        xor ecx, ecx
        shl edx, 2
        mov dword ptr [g_lisaOp21BatchUvOrSelectedMip], eax
        cmp edx, eax
        setle cl
        sub ecx, 4
        mov dword ptr [g_lisaOp21BatchUvOrSelectedMip], ecx
        jmp short opcode21_check_material_mode
opcode21_select_base_mip:
        mov dword ptr [g_lisaOp21BatchUvOrSelectedMip], 0xfffffffb
opcode21_check_material_mode:
        mov eax, dword ptr [g_lisaCamera]
        mov ecx, dword ptr [eax + 0x58]
        test ecx, ecx
        je opcode21_write_affine_packet
        mov eax, dword ptr [g_lisaSceneActiveObject]
        mov ecx, dword ptr [g_lisaOp21BatchDepth]
        movsx eax, word ptr [eax + 0x1e]
        mov dword ptr [g_lisaOp21BatchMaterial], eax
        cmp ecx, 0x2d0
        jg opcode21_write_affine_packet
        cmp eax, 0x64
        jl short opcode21_test_perspective_range
        cmp eax, 0xc8
        je short opcode21_test_perspective_range
        cmp eax, 0x12c
        jl opcode21_write_affine_packet
        cmp eax, 0x12e
        jg opcode21_write_affine_packet
opcode21_test_perspective_range:
        mov eax, dword ptr [g_lisaOp21BatchDepth]
        cmp eax, 0x1e0
        jg short opcode21_blend_depth
        mov ecx, dword ptr [ebx + ebp*4 + 8]
        mov eax, dword ptr [esp+OPCODE21_Z1]
        mov edx, dword ptr [esp+OPCODE21_Z2]
        mov dword ptr [esi + 0x10], ecx
        mov dword ptr [esi + 0x1c], eax
        mov dword ptr [esi + 0x28], edx
        jmp opcode21_write_perspective_packet
opcode21_blend_depth:
        mov ecx, 3
        mov eax, dword ptr [esp+OPCODE21_DEPTH_SUM]
        cdq
        idiv ecx
        mov ecx, dword ptr [g_lisaOp21BatchDepth]
        mov dword ptr [g_lisaOp21BatchMeanDepth], eax
        mov eax, 0x2d0
        mov edx, dword ptr [g_lisaOp21BatchMeanDepth]
        sub eax, ecx
        mov dword ptr [esp+OPCODE21_SCRATCH_0], eax
        mov eax, dword ptr [ebx + ebp*4 + 8]
        fild dword ptr [esp+OPCODE21_SCRATCH_0]
        sub eax, edx
        mov dword ptr [esp+OPCODE21_SCRATCH_0], eax
        fmul dword ptr [g_lisaSceneDepthBlendStep]
        fild dword ptr [esp+OPCODE21_SCRATCH_0]
        fxch st(1)
        fstp dword ptr [g_lisaOp21BatchDepthBlend]
        fmul dword ptr [g_lisaOp21BatchDepthBlend]
        call _ftol
        mov ecx, dword ptr [g_lisaOp21BatchMeanDepth]
        add eax, ecx
        mov dword ptr [esi + 0x10], eax
        mov eax, dword ptr [esp+OPCODE21_Z1]
        sub eax, ecx
        mov dword ptr [esp+OPCODE21_SCRATCH_0], eax
        fild dword ptr [esp+OPCODE21_SCRATCH_0]
        fmul dword ptr [g_lisaOp21BatchDepthBlend]
        call _ftol
        mov ecx, dword ptr [g_lisaOp21BatchMeanDepth]
        add eax, ecx
        mov dword ptr [esi + 0x1c], eax
        mov eax, dword ptr [esp+OPCODE21_Z2]
        mov dword ptr [g_lisaOp21BatchThirdDepth], eax
        sub eax, ecx
        mov dword ptr [esp+OPCODE21_SCRATCH_0], eax
        fild dword ptr [esp+OPCODE21_SCRATCH_0]
        fmul dword ptr [g_lisaOp21BatchDepthBlend]
        call _ftol
        add eax, dword ptr [g_lisaOp21BatchMeanDepth]
        mov dword ptr [esi + 0x28], eax
opcode21_write_perspective_packet:
        mov eax, dword ptr [ebx + ebp*4]
        mov ecx, dword ptr [ebx + ebp*4 + 4]
        mov edx, dword ptr [esp+OPCODE21_SCRATCH_6]
        mov dword ptr [g_lisaOp21BatchActivePacket], esi
        mov dword ptr [esi], 0x14
        mov dword ptr [esi + 8], eax
        mov eax, dword ptr [esp+OPCODE21_SCRATCH_7]
        mov dword ptr [esi + 0xc], ecx
        mov ecx, dword ptr [esp+OPCODE21_SCRATCH_8]
        mov dword ptr [esi + 0x14], edx
        mov edx, dword ptr [esp+OPCODE21_SCRATCH_9]
        mov dword ptr [esi + 0x18], eax
        mov eax, dword ptr [edi + 0x10]
        mov dword ptr [esi + 0x20], ecx
        mov ecx, dword ptr [edi + 0x14]
        mov dword ptr [esi + 0x24], edx
        mov edx, dword ptr [edi + 0x18]
        mov dword ptr [esi + 0x2c], eax
        mov eax, dword ptr [edi + 0x1c]
        mov dword ptr [esi + 0x30], ecx
        mov ecx, dword ptr [edi + 0x20]
        mov dword ptr [esi + 0x34], edx
        mov edx, dword ptr [edi + 0x24]
        mov dword ptr [esi + 0x38], eax
        mov dword ptr [esi + 0x3c], ecx
        mov dword ptr [esi + 0x40], edx
        mov ecx, dword ptr [g_lisaOp21BatchUvOrSelectedMip]
        add esi, 0x44
        mov eax, dword ptr [g_lisaSceneMipBinding]
        mov ebp, dword ptr [edi + 0x28]
        mov eax, dword ptr [eax + ecx*4]
        mov ecx, dword ptr [g_lisaSceneCommandCursor]
        add eax, ebp
        add ecx, 8
        mov dword ptr [esi - 0x40], eax
        jmp short opcode21_publish_depth_bucket
opcode21_write_affine_packet:
        mov eax, dword ptr [ebx + ebp*4]
        mov ecx, dword ptr [ebx + ebp*4 + 4]
        mov edx, dword ptr [esp+OPCODE21_SCRATCH_6]
        mov dword ptr [g_lisaOp21BatchActivePacket], esi
        mov dword ptr [esi], 0x11
        mov dword ptr [esi + 4], eax
        mov eax, dword ptr [esp+OPCODE21_SCRATCH_7]
        mov dword ptr [esi + 8], ecx
        mov ecx, dword ptr [esp+OPCODE21_SCRATCH_8]
        mov dword ptr [esi + 0xc], edx
        mov edx, dword ptr [esp+OPCODE21_SCRATCH_9]
        mov ebp, dword ptr [g_lisaSceneMipBinding]
        mov dword ptr [esi + 0x10], eax
        mov dword ptr [esi + 0x14], ecx
        lea eax, [edi + 0x10]
        mov ecx, dword ptr [g_lisaOp21BatchUvOrSelectedMip]
        mov dword ptr [esi + 0x18], edx
        mov dword ptr [esi + 0x1c], eax
        mov eax, dword ptr [ebp + ecx*4]
        add esi, 0x24
        add eax, dword ptr [edi + 0x28]
        mov ecx, dword ptr [g_lisaSceneCommandCursor]
        add ecx, 8
        mov dword ptr [esi - 4], eax
opcode21_publish_depth_bucket:
        mov eax, dword ptr [g_lisaOp21BatchDepth]
        mov edx, dword ptr [g_lisaSceneActiveObject]
        sub eax, 0x50
        mov dword ptr [ecx], esi
        mov dword ptr [g_lisaOp21BatchDepth], eax
        mov ax, word ptr [edx + 0x1e]
        cmp ax, 0x64
        jl short opcode21_read_biased_depth
        cmp ax, 0xd2
        mov eax, dword ptr [g_lisaOp21BatchDepth]
        jne short opcode21_subtract_depth_bias
        sub eax, 0x54
        jmp short opcode21_save_biased_depth
opcode21_subtract_depth_bias:
        sub eax, 0x5c
opcode21_save_biased_depth:
        mov dword ptr [g_lisaOp21BatchDepth], eax
opcode21_read_biased_depth:
        mov eax, dword ptr [g_lisaOp21BatchDepth]
        test eax, eax
        jge short opcode21_limit_depth
        mov dword ptr [g_lisaOp21BatchDepth], 0
opcode21_limit_depth:
        mov eax, dword ptr [g_lisaOp21BatchDepth]
        cmp eax, 0x1770
        jl short opcode21_link_depth_bucket
        mov dword ptr [g_lisaOp21BatchDepth], 0x176f
opcode21_link_depth_bucket:
        mov esi, dword ptr [g_lisaDepthBuckets]
        mov eax, dword ptr [g_lisaOp21BatchDepth]
        mov edx, dword ptr [g_lisaSceneCommandCursor]
        mov dword ptr [g_lisaSceneCommandCursor], ecx
        mov ebp, dword ptr [esi + eax*4]
        mov dword ptr [edx + 4], ebp
        mov dword ptr [esi + eax*4], edx
opcode21_next_polygon:
        mov al, byte ptr [edi + 0x2c]
        add edi, 0x2c
        mov dword ptr [g_lisaScenePolygon], edi
        cmp al, 0x15
        jne short opcode21_finish_batch
        mov eax, dword ptr [g_lisaScenePolygonsRemaining]
        cmp eax, 3
        jl short opcode21_finish_batch
        dec eax
        mov dword ptr [g_lisaScenePolygonsRemaining], eax
        jmp opcode21_polygon
opcode21_finish_batch:
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, OPCODE21_LOCAL
        ret
    }
}

#pragma optimize("", on)

/* Independent live scratch for the adaptive perspective opcode17 batch. */
extern LisaObjectVertex *volatile g_lisaAdaptivePerspectiveCachedVertices; /* VA004CDBEC */
extern volatile int32_t g_lisaAdaptivePerspectiveSecondVertexWord; /* VA004CDBB4 */
extern volatile int32_t g_lisaAdaptivePerspectiveThirdVertexWord; /* VA0050DE00 */
extern volatile int32_t g_lisaAdaptivePerspectiveBoundScratch; /* VA004CDC54 */
extern volatile int32_t g_lisaAdaptivePerspectiveFirstVertexWord; /* VA0050DD7C */
extern volatile int32_t g_lisaAdaptivePerspectiveBoundOrArea; /* VA0050DDD8 */
extern volatile int32_t g_lisaAdaptivePerspectiveDepth; /* VA0050DD58 */
extern volatile int32_t g_lisaAdaptivePerspectiveScreenArea; /* VA0050DD50 */
extern volatile int32_t g_lisaAdaptivePerspectiveUvOrSelectedMip; /* VA004CDBA8 */
extern volatile int32_t g_lisaAdaptivePerspectiveMaterial; /* VA0050DD74 */
extern volatile uint32_t *volatile g_lisaAdaptivePerspectiveActivePacket; /* VA0050DDC0 */
extern volatile int32_t g_lisaAdaptivePerspectiveMeanDepth; /* VA004CDBD0 */
extern volatile float g_lisaAdaptivePerspectiveDepthBlend; /* VA0050DD44 */
extern volatile int32_t g_lisaAdaptivePerspectiveThirdDepth; /* VA004CDC90 */
extern volatile int32_t g_lisaAdaptivePerspectiveQuantizedU; /* VA0050DD38 */
extern volatile int32_t g_lisaAdaptivePerspectiveQuantizedV; /* VA0050DDEC */

/* Offsets after EBX, ESI, EDI and EBP have been saved. Scratch words are
 * reused across area, mip selection and packet emission. */
enum {
    AP_LOCAL = 0x34,
    AP_SCRATCH_0 = 0x10,
    AP_SCRATCH_1 = 0x14,
    AP_SCRATCH_2 = 0x18,
    AP_SCRATCH_3 = 0x1c,
    AP_SCRATCH_4 = 0x20,
    AP_SCRATCH_5 = 0x24,
    AP_X1 = 0x28,
    AP_X2 = 0x2c,
    AP_Y0_SHIFTED = 0x30,
    AP_X0 = 0x34,
    AP_DEPTH_SUM = 0x38,
    AP_Z1 = 0x3c,
    AP_Z2 = 0x40,
};

/* @original Lisa_EmitPolygon4E1B0 (IGN_WIN.EXE @ 0x0044E1B0, original source unknown)
 * @fidelity EXACT
 * Complete adaptive opcode17 batch, including quantized perspective UVs.
 * Native register and x87 schedule. See windows_lisa_adaptive_perspective_emitter.md.
 */
#pragma optimize("s", on)
__declspec(naked)
void Lisa_EmitPolygon4E1B0(void)
{
    __asm {
        sub esp, AP_LOCAL
        push ebx
        push esi
        push edi
        mov ebx, dword ptr [g_lisaSceneVertices]
        push ebp
        mov edi, dword ptr [g_lisaScenePolygon]
        mov dword ptr [g_lisaAdaptivePerspectiveCachedVertices], ebx
adaptive17_polygon:
        mov eax, dword ptr [edi + 4]
        mov ecx, dword ptr [edi + 8]
        mov esi, dword ptr [edi + 0xc]
        nop
        lea ebp, [eax + eax*2]
        lea eax, [ecx + ecx*2]
        lea edx, [esi + esi*2]
        mov dword ptr [g_lisaAdaptivePerspectiveSecondVertexWord], eax
        mov ecx, dword ptr [ebx + ebp*4 + 4]
        mov eax, dword ptr [ebx + ebp*4]
        mov esi, dword ptr [g_lisaRasterClipRightBound]
        mov dword ptr [g_lisaAdaptivePerspectiveThirdVertexWord], edx
        mov edx, dword ptr [g_lisaRasterClipBottomBound]
        sub esi, eax
        sub edx, ecx
        or edx, esi
        sub ecx, dword ptr [g_lisaRasterClipTopBound]
        or edx, ecx
        sub eax, dword ptr [g_lisaRasterClipLeftFixed]
        or edx, eax
        jge adaptive17_area_and_depth
adaptive17_clip_bounds:
        mov eax, dword ptr [g_lisaAdaptivePerspectiveSecondVertexWord]
        mov ecx, dword ptr [ebx + ebp*4]
        mov eax, dword ptr [ebx + eax*4]
        cmp eax, ecx
        mov esi, eax
        jg short adaptive17_max_x_third
        mov esi, ecx
adaptive17_max_x_third:
        mov edx, dword ptr [g_lisaAdaptivePerspectiveThirdVertexWord]
        mov dword ptr [g_lisaAdaptivePerspectiveBoundScratch], esi
        mov edx, dword ptr [ebx + edx*4]
        cmp esi, edx
        jg short adaptive17_test_left
        mov esi, edx
adaptive17_test_left:
        mov dword ptr [g_lisaAdaptivePerspectiveFirstVertexWord], ebp
        cmp esi, dword ptr [g_lisaRasterClipLeftFixed]
        jl adaptive17_skip_polygon
        cmp eax, ecx
        jl short adaptive17_min_x_third
        mov eax, ecx
adaptive17_min_x_third:
        mov dword ptr [g_lisaAdaptivePerspectiveBoundScratch], eax
        cmp eax, edx
        jl short adaptive17_publish_min_x
        mov eax, edx
        jmp short adaptive17_test_right
adaptive17_publish_min_x:
        mov dword ptr [g_lisaAdaptivePerspectiveBoundScratch], eax
adaptive17_test_right:
        mov ecx, dword ptr [g_lisaRasterClipRightBound]
        mov dword ptr [g_lisaAdaptivePerspectiveFirstVertexWord], ebp
        cmp ecx, eax
        jl short adaptive17_skip_polygon
        mov eax, dword ptr [g_lisaAdaptivePerspectiveSecondVertexWord]
        mov esi, dword ptr [ebx + eax*4 + 4]
        mov eax, dword ptr [ebx + ebp*4 + 4]
        cmp esi, eax
        mov ecx, esi
        jg short adaptive17_min_y_third
        mov ecx, eax
adaptive17_min_y_third:
        mov edx, dword ptr [g_lisaAdaptivePerspectiveThirdVertexWord]
        mov dword ptr [g_lisaAdaptivePerspectiveBoundScratch], ecx
        mov edx, dword ptr [ebx + edx*4 + 4]
        cmp ecx, edx
        jg short adaptive17_test_top
        mov ecx, edx
adaptive17_test_top:
        mov dword ptr [g_lisaAdaptivePerspectiveFirstVertexWord], ebp
        cmp ecx, dword ptr [g_lisaRasterClipTopBound]
        jl short adaptive17_skip_polygon
        cmp esi, eax
        jl short adaptive17_max_y_third
        mov esi, eax
adaptive17_max_y_third:
        mov dword ptr [g_lisaAdaptivePerspectiveBoundScratch], esi
        cmp esi, edx
        jl short adaptive17_publish_max_y
        mov esi, edx
        jmp short adaptive17_test_bottom
adaptive17_publish_max_y:
        mov dword ptr [g_lisaAdaptivePerspectiveBoundScratch], esi
adaptive17_test_bottom:
        mov eax, dword ptr [g_lisaRasterClipBottomBound]
        mov dword ptr [g_lisaAdaptivePerspectiveFirstVertexWord], ebp
        cmp eax, esi
        jge short adaptive17_area_and_depth
adaptive17_skip_polygon:
        mov cl, byte ptr [edi + 0x2c]
        add edi, 0x2c
        mov eax, dword ptr [g_lisaScenePolygonsRemaining]
        mov dword ptr [g_lisaScenePolygon], edi
        dec eax
        cmp cl, 0x11
        mov dword ptr [g_lisaScenePolygonsRemaining], eax
        jne adaptive17_finish_skipped_batch
        test eax, eax
        jle adaptive17_finish_skipped_batch
        mov eax, dword ptr [edi + 4]
        mov ecx, dword ptr [edi + 8]
        mov esi, dword ptr [edi + 0xc]
        nop
        lea ebp, [eax + eax*2]
        lea eax, [ecx + ecx*2]
        lea edx, [esi + esi*2]
        mov dword ptr [g_lisaAdaptivePerspectiveSecondVertexWord], eax
        mov dword ptr [g_lisaAdaptivePerspectiveThirdVertexWord], edx
        jmp adaptive17_clip_bounds
adaptive17_area_and_depth:
        mov edx, dword ptr [g_lisaAdaptivePerspectiveThirdVertexWord]
        mov ecx, dword ptr [g_lisaAdaptivePerspectiveSecondVertexWord]
        mov dword ptr [g_lisaAdaptivePerspectiveFirstVertexWord], ebp
        nop
        mov eax, dword ptr [ebx + edx*4 + 4]
        mov edx, dword ptr [ebx + ecx*4 + 4]
        mov esi, edx
        mov dword ptr [esp+AP_X0], eax
        sar esi, 4
        mov eax, dword ptr [ebx + ecx*4]
        mov dword ptr [esp+AP_X2], edx
        mov dword ptr [esp+AP_X1], eax
        sar eax, 4
        mov edx, dword ptr [g_lisaAdaptivePerspectiveThirdVertexWord]
        mov ecx, dword ptr [ebx + edx*4]
        mov edx, dword ptr [ebx + ebp*4]
        sar edx, 4
        mov dword ptr [esp+AP_Y0_SHIFTED], ecx
        mov ecx, dword ptr [esp+AP_X0]
        sub edx, eax
        sar ecx, 4
        sub ecx, esi
        imul ecx, edx
        mov edx, dword ptr [ebx + ebp*4 + 4]
        sar edx, 4
        sub esi, edx
        mov edx, dword ptr [esp+AP_Y0_SHIFTED]
        sar edx, 4
        sub edx, eax
        mov eax, dword ptr [g_lisaSceneOrientationMask]
        imul esi, edx
        add ecx, esi
        mov edx, dword ptr [g_lisaAdaptivePerspectiveSecondVertexWord]
        xor ecx, eax
        mov esi, dword ptr [g_lisaAdaptivePerspectiveThirdVertexWord]
        mov eax, dword ptr [ebx + edx*4 + 8]
        mov dword ptr [g_lisaAdaptivePerspectiveBoundOrArea], ecx
        mov edx, dword ptr [ebx + esi*4 + 8]
        mov dword ptr [esp+AP_Z1], eax
        mov dword ptr [esp+AP_Z2], edx
        add eax, dword ptr [ebx + ebp*4 + 8]
        add eax, dword ptr [esp+AP_Z2]
        mov dword ptr [esp+AP_DEPTH_SUM], eax
        cmp eax, 0x258
        jle adaptive17_next_polygon
        test ecx, ecx
        jle adaptive17_next_polygon
        sar eax, 4
        mov ecx, dword ptr [g_lisaSceneCommandCursor]
        mov edx, dword ptr [g_lisaSceneResetState]
        mov dword ptr [g_lisaAdaptivePerspectiveDepth], eax
        mov esi, dword ptr [ecx]
        cmp edx, 1
        jne adaptive17_use_base_mip
        mov eax, dword ptr [esp+AP_X2]
        sar eax, 8
        mov dword ptr [esp+AP_SCRATCH_3], eax
        mov eax, dword ptr [ebx + ebp*4 + 4]
        sar eax, 8
        mov dword ptr [esp+AP_SCRATCH_0], eax
        mov eax, dword ptr [esp+AP_X1]
        sar eax, 8
        mov dword ptr [esp+AP_SCRATCH_5], eax
        mov eax, dword ptr [ebx + ebp*4]
        sar eax, 8
        mov ecx, dword ptr [esp+AP_Y0_SHIFTED]
        sar ecx, 8
        mov dword ptr [esp+AP_SCRATCH_2], eax
        mov eax, dword ptr [esp+AP_X0]
        sar eax, 8
        mov dword ptr [esp+AP_SCRATCH_4], eax
        mov eax, dword ptr [esp+AP_SCRATCH_0]
        add eax, dword ptr [esp+AP_SCRATCH_4]
        mov edx, dword ptr [esp+AP_SCRATCH_2]
        sub edx, ecx
        imul eax, edx
        mov edx, dword ptr [esp+AP_SCRATCH_0]
        add edx, dword ptr [esp+AP_SCRATCH_3]
        mov dword ptr [esp+AP_SCRATCH_1], edx
        mov edx, dword ptr [esp+AP_SCRATCH_5]
        mov dword ptr [esp+AP_SCRATCH_0], edx
        mov edx, dword ptr [esp+AP_SCRATCH_2]
        sub dword ptr [esp+AP_SCRATCH_0], edx
        mov edx, dword ptr [esp+AP_SCRATCH_1]
        imul edx, dword ptr [esp+AP_SCRATCH_0]
        add eax, edx
        sub ecx, dword ptr [esp+AP_SCRATCH_5]
        mov dword ptr [esp+AP_SCRATCH_1], edx
        mov edx, dword ptr [esp+AP_SCRATCH_3]
        add edx, dword ptr [esp+AP_SCRATCH_4]
        imul edx, ecx
        add eax, edx
        lea eax, [eax + eax*2]
        sar eax, 1
        cdq
        xor eax, edx
        sub eax, edx
        mov dword ptr [g_lisaAdaptivePerspectiveScreenArea], eax
        mov eax, dword ptr [edi + 0x24]
        sar eax, 8
        mov dword ptr [esp+AP_SCRATCH_0], eax
        mov eax, dword ptr [edi + 0x14]
        sar eax, 8
        mov ecx, dword ptr [edi + 0x20]
        sar ecx, 8
        mov dword ptr [esp+AP_SCRATCH_3], eax
        mov eax, dword ptr [edi + 0x10]
        sar eax, 8
        mov dword ptr [esp+AP_SCRATCH_5], eax
        mov eax, dword ptr [edi + 0x1c]
        sar eax, 8
        mov dword ptr [esp+AP_SCRATCH_2], eax
        mov eax, dword ptr [edi + 0x18]
        sar eax, 8
        mov edx, dword ptr [esp+AP_SCRATCH_0]
        mov dword ptr [esp+AP_SCRATCH_4], eax
        add edx, dword ptr [esp+AP_SCRATCH_3]
        mov eax, dword ptr [esp+AP_SCRATCH_5]
        sub eax, ecx
        sub ecx, dword ptr [esp+AP_SCRATCH_4]
        imul edx, eax
        mov eax, dword ptr [esp+AP_SCRATCH_0]
        add eax, dword ptr [esp+AP_SCRATCH_2]
        imul eax, ecx
        add edx, eax
        mov ecx, dword ptr [esp+AP_SCRATCH_3]
        mov eax, dword ptr [esp+AP_SCRATCH_2]
        add eax, ecx
        mov ecx, dword ptr [esp+AP_SCRATCH_4]
        sub ecx, dword ptr [esp+AP_SCRATCH_5]
        imul eax, ecx
        add eax, edx
        mov ecx, dword ptr [g_lisaAdaptivePerspectiveScreenArea]
        cdq
        xor eax, edx
        sub eax, edx
        mov dword ptr [g_lisaAdaptivePerspectiveUvOrSelectedMip], eax
        cmp ecx, eax
        jle short adaptive17_choose_mip
        mov dword ptr [g_lisaAdaptivePerspectiveUvOrSelectedMip], 0xfffffffb
        jmp short adaptive17_check_material
adaptive17_choose_mip:
        mov ecx, dword ptr [g_lisaAdaptivePerspectiveScreenArea]
        mov dword ptr [g_lisaAdaptivePerspectiveUvOrSelectedMip], eax
        shl ecx, 2
        cmp ecx, eax
        jg short adaptive17_use_base_mip
        mov edx, dword ptr [g_lisaAdaptivePerspectiveScreenArea]
        xor ecx, ecx
        shl edx, 4
        mov dword ptr [g_lisaAdaptivePerspectiveUvOrSelectedMip], eax
        cmp edx, eax
        setle cl
        sub ecx, 3
        mov dword ptr [g_lisaAdaptivePerspectiveUvOrSelectedMip], ecx
        jmp short adaptive17_check_material
adaptive17_use_base_mip:
        mov dword ptr [g_lisaAdaptivePerspectiveUvOrSelectedMip], 0xfffffffc
adaptive17_check_material:
        mov eax, dword ptr [g_lisaSceneActiveObject]
        mov ecx, dword ptr [g_lisaAdaptivePerspectiveDepth]
        mov ax, word ptr [eax + 0x1e]
        cmp ecx, 0x2d0
        mov word ptr [esp+AP_SCRATCH_2], ax
        movsx eax, ax
        mov dword ptr [g_lisaAdaptivePerspectiveMaterial], eax
        jg adaptive17_write_affine_packet
        cmp eax, 0x64
        jl short adaptive17_test_perspective_range
        cmp eax, 0xc8
        je short adaptive17_test_perspective_range
        cmp eax, 0x12c
        jl adaptive17_write_affine_packet
        cmp eax, 0x12e
        jg adaptive17_write_affine_packet
adaptive17_test_perspective_range:
        mov eax, dword ptr [g_lisaAdaptivePerspectiveDepth]
        cmp eax, 0x1e0
        jg short adaptive17_blend_depth
        mov eax, dword ptr [ebx + ebp*4 + 8]
        mov ecx, dword ptr [esp+AP_Z1]
        mov edx, dword ptr [esp+AP_Z2]
        mov dword ptr [esi + 0x10], eax
        mov dword ptr [esi + 0x1c], ecx
        mov dword ptr [esi + 0x28], edx
        jmp adaptive17_write_perspective_packet
adaptive17_blend_depth:
        mov ecx, 3
        mov eax, dword ptr [esp+AP_DEPTH_SUM]
        cdq
        idiv ecx
        mov ecx, dword ptr [g_lisaAdaptivePerspectiveDepth]
        mov dword ptr [g_lisaAdaptivePerspectiveMeanDepth], eax
        mov eax, 0x2d0
        mov edx, dword ptr [g_lisaAdaptivePerspectiveMeanDepth]
        sub eax, ecx
        mov dword ptr [esp+AP_SCRATCH_0], eax
        mov eax, dword ptr [ebx + ebp*4 + 8]
        fild dword ptr [esp+AP_SCRATCH_0]
        sub eax, edx
        mov dword ptr [esp+AP_SCRATCH_0], eax
        fmul dword ptr [g_lisaSceneDepthBlendStep]
        fild dword ptr [esp+AP_SCRATCH_0]
        fxch st(1)
        fstp dword ptr [g_lisaAdaptivePerspectiveDepthBlend]
        fmul dword ptr [g_lisaAdaptivePerspectiveDepthBlend]
        call _ftol
        mov ecx, dword ptr [g_lisaAdaptivePerspectiveMeanDepth]
        add eax, ecx
        mov dword ptr [esi + 0x10], eax
        mov eax, dword ptr [esp+AP_Z1]
        sub eax, ecx
        mov dword ptr [esp+AP_SCRATCH_0], eax
        fild dword ptr [esp+AP_SCRATCH_0]
        fmul dword ptr [g_lisaAdaptivePerspectiveDepthBlend]
        call _ftol
        mov ecx, dword ptr [g_lisaAdaptivePerspectiveMeanDepth]
        add eax, ecx
        mov dword ptr [esi + 0x1c], eax
        mov eax, dword ptr [esp+AP_Z2]
        mov dword ptr [g_lisaAdaptivePerspectiveThirdDepth], eax
        sub eax, ecx
        mov dword ptr [esp+AP_SCRATCH_0], eax
        fild dword ptr [esp+AP_SCRATCH_0]
        fmul dword ptr [g_lisaAdaptivePerspectiveDepthBlend]
        call _ftol
        add eax, dword ptr [g_lisaAdaptivePerspectiveMeanDepth]
        mov dword ptr [esi + 0x28], eax
adaptive17_write_perspective_packet:
        mov eax, dword ptr [ebx + ebp*4]
        mov ecx, dword ptr [ebx + ebp*4 + 4]
        mov edx, dword ptr [esp+AP_X1]
        mov dword ptr [esi], 0x14
        mov dword ptr [esi + 8], eax
        mov dword ptr [esi + 0xc], ecx
        mov eax, dword ptr [esp+AP_X2]
        mov ecx, dword ptr [esp+AP_Y0_SHIFTED]
        mov ebp, dword ptr [g_lisaAdaptivePerspectiveUvOrSelectedMip]
        mov dword ptr [esi + 0x14], edx
        mov edx, dword ptr [esp+AP_X0]
        mov dword ptr [esi + 0x18], eax
        mov dword ptr [esi + 0x20], ecx
        mov dword ptr [esi + 0x24], edx
        cmp ebp, -5
        jne adaptive17_write_unshifted_uv
        mov edx, dword ptr [g_lisaSceneMipBinding]
        mov eax, dword ptr [edx]
        mov ecx, dword ptr [edx - 0x14]
        cmp ecx, eax
        je adaptive17_write_unshifted_uv
        mov ecx, dword ptr [edi + 0x10]
        mov edx, dword ptr [edi + 0x14]
        mov eax, ecx
        and eax, 0x3fff
        shl eax, 2
        mov dword ptr [esi + 0x2c], eax
        mov eax, edx
        and eax, 0x3fff
        shl eax, 2
        mov dword ptr [esi + 0x30], eax
        mov eax, dword ptr [edi + 0x18]
        and eax, 0x3fff
        shl eax, 2
        mov dword ptr [esi + 0x34], eax
        mov eax, dword ptr [edi + 0x1c]
        and eax, 0x3fff
        shl eax, 2
        mov dword ptr [esi + 0x38], eax
        mov eax, dword ptr [edi + 0x20]
        and eax, 0x3fff
        shl eax, 2
        sar ecx, 0xe
        mov dword ptr [esi + 0x3c], eax
        sar edx, 0xe
        mov eax, dword ptr [edi + 0x24]
        and eax, 0x3fff
        mov dword ptr [g_lisaAdaptivePerspectiveQuantizedU], ecx
        shl eax, 2
        mov dword ptr [g_lisaAdaptivePerspectiveQuantizedV], edx
        shl edx, 0xe
        mov dword ptr [esi + 0x40], eax
        shl ecx, 4
        mov eax, dword ptr [edi + 0x28]
        add eax, edx
        mov edx, dword ptr [g_lisaSceneMipBinding]
        mov ebp, dword ptr [ecx + edx]
        lea eax, [ebp + eax*4]
        jmp short adaptive17_publish_perspective_packet
adaptive17_write_unshifted_uv:
        mov eax, dword ptr [edi + 0x10]
        mov ecx, dword ptr [edi + 0x14]
        mov edx, dword ptr [edi + 0x18]
        mov dword ptr [esi + 0x2c], eax
        mov eax, dword ptr [edi + 0x1c]
        mov dword ptr [esi + 0x30], ecx
        mov ecx, dword ptr [edi + 0x20]
        mov ebp, dword ptr [g_lisaSceneMipBinding]
        mov dword ptr [esi + 0x34], edx
        mov dword ptr [esi + 0x38], eax
        mov edx, dword ptr [edi + 0x24]
        mov eax, dword ptr [g_lisaAdaptivePerspectiveUvOrSelectedMip]
        mov dword ptr [esi + 0x3c], ecx
        mov dword ptr [esi + 0x40], edx
        mov eax, dword ptr [ebp + eax*4]
        mov ecx, dword ptr [edi + 0x28]
        add eax, ecx
adaptive17_publish_perspective_packet:
        mov edx, dword ptr [g_lisaSceneCommandCursor]
        mov dword ptr [esi + 4], eax
        add edx, 8
        mov dword ptr [g_lisaAdaptivePerspectiveActivePacket], esi
        add esi, 0x44
        jmp adaptive17_publish_depth_bucket
adaptive17_write_affine_packet:
        mov eax, dword ptr [ebx + ebp*4]
        mov ecx, dword ptr [ebx + ebp*4 + 4]
        mov edx, dword ptr [esp+AP_X1]
        mov dword ptr [esi + 4], eax
        mov eax, dword ptr [esp+AP_X2]
        mov dword ptr [esi + 8], ecx
        mov ecx, dword ptr [esp+AP_Y0_SHIFTED]
        mov dword ptr [esi + 0xc], edx
        mov edx, dword ptr [esp+AP_X0]
        mov ebp, dword ptr [g_lisaAdaptivePerspectiveUvOrSelectedMip]
        mov dword ptr [esi + 0x10], eax
        mov dword ptr [esi + 0x14], ecx
        lea eax, [edi + 0x10]
        mov dword ptr [esi + 0x18], edx
        mov dword ptr [esi + 0x1c], eax
        cmp ebp, -5
        jne short adaptive17_use_affine_mip
        mov edx, dword ptr [g_lisaSceneMipBinding]
        mov ecx, dword ptr [edx]
        mov ebp, dword ptr [edx - 0x14]
        cmp ebp, ecx
        je short adaptive17_use_affine_mip
        mov ecx, dword ptr [eax]
        mov dword ptr [esi], 0x16
        sar ecx, 0xe
        mov eax, dword ptr [edi + 0x14]
        sar eax, 0xe
        mov ebp, dword ptr [edi + 0x28]
        mov dword ptr [g_lisaAdaptivePerspectiveQuantizedU], ecx
        mov dword ptr [g_lisaAdaptivePerspectiveQuantizedV], eax
        shl eax, 0xe
        shl ecx, 4
        add ebp, eax
        mov eax, dword ptr [ecx + edx]
        lea ebp, [eax + ebp*4]
        mov dword ptr [esi + 0x20], ebp
        jmp short adaptive17_publish_affine_packet
adaptive17_use_affine_mip:
        mov edx, dword ptr [g_lisaSceneMipBinding]
        mov eax, dword ptr [g_lisaAdaptivePerspectiveUvOrSelectedMip]
        mov ecx, dword ptr [edi + 0x28]
        mov dword ptr [esi], 0x11
        mov eax, dword ptr [edx + eax*4]
        add eax, ecx
        mov dword ptr [esi + 0x20], eax
adaptive17_publish_affine_packet:
        mov edx, dword ptr [g_lisaSceneCommandCursor]
        mov dword ptr [g_lisaAdaptivePerspectiveActivePacket], esi
        add edx, 8
        add esi, 0x24
adaptive17_publish_depth_bucket:
        cmp word ptr [esp+AP_SCRATCH_2], 0x64
        mov dword ptr [edx], esi
        jl short adaptive17_limit_depth
        cmp word ptr [esp+AP_SCRATCH_2], 0xd2
        mov eax, dword ptr [g_lisaAdaptivePerspectiveDepth]
        jne short adaptive17_subtract_depth_bias
        sub eax, 0x54
        jmp short adaptive17_save_biased_depth
adaptive17_subtract_depth_bias:
        sub eax, 0x5c
adaptive17_save_biased_depth:
        mov dword ptr [g_lisaAdaptivePerspectiveDepth], eax
        mov eax, dword ptr [g_lisaAdaptivePerspectiveDepth]
        test eax, eax
        jge short adaptive17_limit_depth
        mov dword ptr [g_lisaAdaptivePerspectiveDepth], 0
adaptive17_limit_depth:
        mov eax, dword ptr [g_lisaAdaptivePerspectiveDepth]
        cmp eax, 0x1770
        jl short adaptive17_link_depth_bucket
        mov dword ptr [g_lisaAdaptivePerspectiveDepth], 0x176f
adaptive17_link_depth_bucket:
        mov esi, dword ptr [g_lisaDepthBuckets]
        mov eax, dword ptr [g_lisaAdaptivePerspectiveDepth]
        mov ecx, dword ptr [g_lisaSceneCommandCursor]
        mov dword ptr [g_lisaSceneCommandCursor], edx
        mov ebp, dword ptr [esi + eax*4]
        mov dword ptr [ecx + 4], ebp
        mov dword ptr [esi + eax*4], ecx
adaptive17_next_polygon:
        mov cl, byte ptr [edi + 0x2c]
        add edi, 0x2c
        mov eax, dword ptr [g_lisaScenePolygonsRemaining]
        mov dword ptr [g_lisaScenePolygon], edi
        dec eax
        cmp cl, 0x11
        mov dword ptr [g_lisaScenePolygonsRemaining], eax
        jne short adaptive17_finish_batch
        test eax, eax
        jg adaptive17_polygon
adaptive17_finish_batch:
        mov eax, dword ptr [g_lisaScenePolygonsRemaining]
        pop ebp
        inc eax
        pop edi
        pop esi
        mov dword ptr [g_lisaScenePolygonsRemaining], eax
        pop ebx
        add esp, AP_LOCAL
        ret
adaptive17_finish_skipped_batch:
        mov eax, dword ptr [g_lisaScenePolygonsRemaining]
        pop ebp
        inc eax
        pop edi
        pop esi
        mov dword ptr [g_lisaScenePolygonsRemaining], eax
        pop ebx
        add esp, AP_LOCAL
        ret
    }
}

#pragma optimize("", on)

/* Independent live scratch for the slot21 adaptive perspective batch. */
extern LisaObjectVertex *volatile g_lisaAdaptivePerspective21CachedVertices; /* VA004CDBCC */
extern volatile int32_t g_lisaAdaptivePerspective21SecondVertexWord; /* VA004CDCE0 */
extern volatile int32_t g_lisaAdaptivePerspective21ThirdVertexWord; /* VA0050DDC4 */
extern volatile int32_t g_lisaAdaptivePerspective21BoundScratch; /* VA004CDC9C */
extern volatile int32_t g_lisaAdaptivePerspective21FirstVertexWord; /* VA004CDC50 */
extern volatile int32_t g_lisaAdaptivePerspective21BoundOrArea; /* VA004CDBAC */
extern volatile int32_t g_lisaAdaptivePerspective21Depth; /* VA0050DDB8 */
extern volatile int32_t g_lisaAdaptivePerspective21ScreenArea; /* VA004CDC58 */
extern volatile int32_t g_lisaAdaptivePerspective21UvOrSelectedMip; /* VA004CDC38 */
extern volatile int32_t g_lisaAdaptivePerspective21Material; /* VA004CDCDC */
extern volatile uint32_t *volatile g_lisaAdaptivePerspective21ActivePacket; /* VA0050DDF4 */
extern volatile int32_t g_lisaAdaptivePerspective21MeanDepth; /* VA0050DD54 */
extern volatile float g_lisaAdaptivePerspective21DepthBlend; /* VA0050DD98 */
extern volatile int32_t g_lisaAdaptivePerspective21ThirdDepth; /* VA004CDBF0 */
extern volatile int32_t g_lisaAdaptivePerspective21QuantizedU; /* VA0050DD60 */
extern volatile int32_t g_lisaAdaptivePerspective21QuantizedV; /* VA004CDBDC */

/* @original Lisa_EmitPolygon4E900 (IGN_WIN.EXE @ 0x0044E900, original source unknown)
 * @fidelity EXACT
 * Slot21 adaptive perspective batch; the original continues on opcode17.
 * Native register and x87 schedule. See windows_lisa_adaptive_perspective_emitter.md.
 */
#pragma optimize("s", on)
__declspec(naked)
void Lisa_EmitPolygon4E900(void)
{
    __asm {
        sub esp, AP_LOCAL
        push ebx
        push esi
        push edi
        mov ebx, dword ptr [g_lisaSceneVertices]
        push ebp
        mov edi, dword ptr [g_lisaScenePolygon]
        mov dword ptr [g_lisaAdaptivePerspective21CachedVertices], ebx
adaptive21_polygon:
        mov eax, dword ptr [edi + 4]
        mov ecx, dword ptr [edi + 8]
        mov esi, dword ptr [edi + 0xc]
        nop
        lea ebp, [eax + eax*2]
        lea eax, [ecx + ecx*2]
        lea edx, [esi + esi*2]
        mov dword ptr [g_lisaAdaptivePerspective21SecondVertexWord], eax
        mov ecx, dword ptr [ebx + ebp*4 + 4]
        mov eax, dword ptr [ebx + ebp*4]
        mov esi, dword ptr [g_lisaRasterClipRightBound]
        mov dword ptr [g_lisaAdaptivePerspective21ThirdVertexWord], edx
        mov edx, dword ptr [g_lisaRasterClipBottomBound]
        sub esi, eax
        sub edx, ecx
        or edx, esi
        sub ecx, dword ptr [g_lisaRasterClipTopBound]
        or edx, ecx
        sub eax, dword ptr [g_lisaRasterClipLeftFixed]
        or edx, eax
        jge adaptive21_area_and_depth
adaptive21_clip_bounds:
        mov eax, dword ptr [g_lisaAdaptivePerspective21SecondVertexWord]
        mov ecx, dword ptr [ebx + ebp*4]
        mov eax, dword ptr [ebx + eax*4]
        cmp eax, ecx
        mov esi, eax
        jg short adaptive21_max_x_third
        mov esi, ecx
adaptive21_max_x_third:
        mov edx, dword ptr [g_lisaAdaptivePerspective21ThirdVertexWord]
        mov dword ptr [g_lisaAdaptivePerspective21BoundScratch], esi
        mov edx, dword ptr [ebx + edx*4]
        cmp esi, edx
        jg short adaptive21_test_left
        mov esi, edx
adaptive21_test_left:
        mov dword ptr [g_lisaAdaptivePerspective21FirstVertexWord], ebp
        cmp esi, dword ptr [g_lisaRasterClipLeftFixed]
        jl adaptive21_skip_polygon
        cmp eax, ecx
        jl short adaptive21_min_x_third
        mov eax, ecx
adaptive21_min_x_third:
        mov dword ptr [g_lisaAdaptivePerspective21BoundScratch], eax
        cmp eax, edx
        jl short adaptive21_publish_min_x
        mov eax, edx
        jmp short adaptive21_test_right
adaptive21_publish_min_x:
        mov dword ptr [g_lisaAdaptivePerspective21BoundScratch], eax
adaptive21_test_right:
        mov ecx, dword ptr [g_lisaRasterClipRightBound]
        mov dword ptr [g_lisaAdaptivePerspective21FirstVertexWord], ebp
        cmp ecx, eax
        jl short adaptive21_skip_polygon
        mov eax, dword ptr [g_lisaAdaptivePerspective21SecondVertexWord]
        mov ecx, dword ptr [ebx + eax*4 + 4]
        mov eax, dword ptr [ebx + ebp*4 + 4]
        cmp ecx, eax
        mov esi, ecx
        jg short adaptive21_min_y_third
        mov esi, eax
adaptive21_min_y_third:
        mov edx, dword ptr [g_lisaAdaptivePerspective21ThirdVertexWord]
        mov dword ptr [g_lisaAdaptivePerspective21BoundScratch], esi
        mov edx, dword ptr [ebx + edx*4 + 4]
        cmp esi, edx
        jg short adaptive21_test_top
        mov esi, edx
adaptive21_test_top:
        mov dword ptr [g_lisaAdaptivePerspective21FirstVertexWord], ebp
        cmp esi, dword ptr [g_lisaRasterClipTopBound]
        jl short adaptive21_skip_polygon
        cmp ecx, eax
        jl short adaptive21_max_y_third
        mov ecx, eax
adaptive21_max_y_third:
        mov dword ptr [g_lisaAdaptivePerspective21BoundScratch], ecx
        cmp ecx, edx
        jl short adaptive21_publish_max_y
        mov ecx, edx
        jmp short adaptive21_test_bottom
adaptive21_publish_max_y:
        mov dword ptr [g_lisaAdaptivePerspective21BoundScratch], ecx
adaptive21_test_bottom:
        mov eax, dword ptr [g_lisaRasterClipBottomBound]
        mov dword ptr [g_lisaAdaptivePerspective21FirstVertexWord], ebp
        cmp eax, ecx
        jge short adaptive21_area_and_depth
adaptive21_skip_polygon:
        mov cl, byte ptr [edi + 0x2c]
        add edi, 0x2c
        mov eax, dword ptr [g_lisaScenePolygonsRemaining]
        mov dword ptr [g_lisaScenePolygon], edi
        dec eax
        cmp cl, 0x11
        mov dword ptr [g_lisaScenePolygonsRemaining], eax
        jne adaptive21_finish_skipped_batch
        test eax, eax
        jle adaptive21_finish_skipped_batch
        mov eax, dword ptr [edi + 4]
        mov ecx, dword ptr [edi + 8]
        mov esi, dword ptr [edi + 0xc]
        nop
        lea ebp, [eax + eax*2]
        lea eax, [ecx + ecx*2]
        lea edx, [esi + esi*2]
        mov dword ptr [g_lisaAdaptivePerspective21SecondVertexWord], eax
        mov dword ptr [g_lisaAdaptivePerspective21ThirdVertexWord], edx
        jmp adaptive21_clip_bounds
adaptive21_area_and_depth:
        mov edx, dword ptr [g_lisaAdaptivePerspective21ThirdVertexWord]
        mov ecx, dword ptr [g_lisaAdaptivePerspective21SecondVertexWord]
        mov dword ptr [g_lisaAdaptivePerspective21FirstVertexWord], ebp
        nop
        mov eax, dword ptr [ebx + edx*4 + 4]
        mov edx, dword ptr [ebx + ecx*4 + 4]
        mov esi, edx
        mov dword ptr [esp+AP_X0], eax
        sar esi, 4
        mov eax, dword ptr [ebx + ecx*4]
        mov dword ptr [esp+AP_X2], edx
        mov dword ptr [esp+AP_X1], eax
        sar eax, 4
        mov edx, dword ptr [g_lisaAdaptivePerspective21ThirdVertexWord]
        mov ecx, dword ptr [ebx + edx*4]
        mov edx, dword ptr [ebx + ebp*4]
        sar edx, 4
        mov dword ptr [esp+AP_Y0_SHIFTED], ecx
        mov ecx, dword ptr [esp+AP_X0]
        sub edx, eax
        sar ecx, 4
        sub ecx, esi
        imul ecx, edx
        mov edx, dword ptr [ebx + ebp*4 + 4]
        sar edx, 4
        sub esi, edx
        mov edx, dword ptr [esp+AP_Y0_SHIFTED]
        sar edx, 4
        sub edx, eax
        mov eax, dword ptr [g_lisaSceneOrientationMask]
        imul esi, edx
        add ecx, esi
        mov edx, dword ptr [g_lisaAdaptivePerspective21SecondVertexWord]
        xor ecx, eax
        mov esi, dword ptr [g_lisaAdaptivePerspective21ThirdVertexWord]
        mov eax, dword ptr [ebx + edx*4 + 8]
        mov dword ptr [g_lisaAdaptivePerspective21BoundOrArea], ecx
        mov edx, dword ptr [ebx + esi*4 + 8]
        mov dword ptr [esp+AP_Z1], eax
        add eax, edx
        mov dword ptr [esp+AP_Z2], edx
        add eax, dword ptr [ebx + ebp*4 + 8]
        mov dword ptr [esp+AP_DEPTH_SUM], eax
        cmp eax, 0x258
        jle adaptive21_next_polygon
        test ecx, ecx
        jle adaptive21_next_polygon
        sar eax, 4
        mov ecx, dword ptr [g_lisaSceneCommandCursor]
        mov edx, dword ptr [g_lisaSceneResetState]
        mov dword ptr [g_lisaAdaptivePerspective21Depth], eax
        mov esi, dword ptr [ecx]
        cmp edx, 1
        jne adaptive21_use_base_mip
        mov eax, dword ptr [esp+AP_X2]
        mov ecx, dword ptr [esp+AP_X1]
        sar eax, 8
        sar ecx, 8
        mov dword ptr [esp+AP_SCRATCH_0], eax
        mov eax, dword ptr [ebx + ebp*4 + 4]
        sar eax, 8
        mov dword ptr [esp+AP_SCRATCH_1], eax
        mov eax, dword ptr [ebx + ebp*4]
        sar eax, 8
        mov dword ptr [esp+AP_SCRATCH_5], eax
        mov eax, dword ptr [esp+AP_X0]
        sar eax, 8
        mov edx, dword ptr [esp+AP_SCRATCH_0]
        mov dword ptr [esp+AP_SCRATCH_4], eax
        mov eax, dword ptr [esp+AP_Y0_SHIFTED]
        sar eax, 8
        mov dword ptr [esp+AP_SCRATCH_3], eax
        mov eax, dword ptr [esp+AP_SCRATCH_4]
        add eax, edx
        mov edx, dword ptr [esp+AP_SCRATCH_3]
        sub edx, ecx
        imul eax, edx
        mov edx, dword ptr [esp+AP_SCRATCH_1]
        add edx, dword ptr [esp+AP_SCRATCH_0]
        mov dword ptr [esp+AP_SCRATCH_0], edx
        mov edx, dword ptr [esp+AP_SCRATCH_5]
        sub ecx, edx
        mov edx, dword ptr [esp+AP_SCRATCH_0]
        imul edx, ecx
        add eax, edx
        mov ecx, dword ptr [esp+AP_SCRATCH_1]
        mov dword ptr [esp+AP_SCRATCH_0], edx
        mov edx, dword ptr [esp+AP_SCRATCH_4]
        add ecx, edx
        mov edx, dword ptr [esp+AP_SCRATCH_5]
        sub edx, dword ptr [esp+AP_SCRATCH_3]
        imul ecx, edx
        add eax, ecx
        lea eax, [eax + eax*2]
        sar eax, 1
        cdq
        xor eax, edx
        sub eax, edx
        mov dword ptr [g_lisaAdaptivePerspective21ScreenArea], eax
        mov eax, dword ptr [edi + 0x24]
        sar eax, 8
        mov dword ptr [esp+AP_SCRATCH_0], eax
        mov eax, dword ptr [edi + 0x14]
        sar eax, 8
        mov ecx, dword ptr [edi + 0x20]
        sar ecx, 8
        mov dword ptr [esp+AP_SCRATCH_4], eax
        mov eax, dword ptr [edi + 0x10]
        mov edx, dword ptr [edi + 0x18]
        sar eax, 8
        mov dword ptr [esp+AP_SCRATCH_5], eax
        mov eax, dword ptr [edi + 0x1c]
        sar eax, 8
        mov dword ptr [esp+AP_SCRATCH_1], eax
        sar edx, 8
        mov eax, dword ptr [esp+AP_SCRATCH_0]
        add eax, dword ptr [esp+AP_SCRATCH_4]
        mov dword ptr [esp+AP_SCRATCH_2], eax
        mov eax, dword ptr [esp+AP_SCRATCH_5]
        mov dword ptr [esp+AP_SCRATCH_3], eax
        sub eax, ecx
        sub ecx, edx
        mov dword ptr [esp+AP_SCRATCH_3], eax
        mov eax, dword ptr [esp+AP_SCRATCH_2]
        imul eax, dword ptr [esp+AP_SCRATCH_3]
        mov dword ptr [esp+AP_SCRATCH_2], eax
        mov eax, dword ptr [esp+AP_SCRATCH_0]
        add eax, dword ptr [esp+AP_SCRATCH_1]
        imul eax, ecx
        mov ecx, dword ptr [esp+AP_SCRATCH_2]
        add ecx, eax
        mov eax, dword ptr [esp+AP_SCRATCH_4]
        mov dword ptr [esp+AP_SCRATCH_2], ecx
        mov ecx, dword ptr [esp+AP_SCRATCH_1]
        add ecx, eax
        mov eax, dword ptr [esp+AP_SCRATCH_5]
        sub edx, eax
        mov eax, dword ptr [esp+AP_SCRATCH_2]
        imul ecx, edx
        add eax, ecx
        mov ecx, dword ptr [g_lisaAdaptivePerspective21ScreenArea]
        cdq
        xor eax, edx
        sub eax, edx
        mov dword ptr [g_lisaAdaptivePerspective21UvOrSelectedMip], eax
        cmp ecx, eax
        jle short adaptive21_choose_mip
        mov dword ptr [g_lisaAdaptivePerspective21UvOrSelectedMip], 0xfffffffb
        jmp short adaptive21_check_material
adaptive21_choose_mip:
        mov ecx, dword ptr [g_lisaAdaptivePerspective21ScreenArea]
        mov dword ptr [g_lisaAdaptivePerspective21UvOrSelectedMip], eax
        shl ecx, 2
        cmp ecx, eax
        jg short adaptive21_use_base_mip
        mov edx, dword ptr [g_lisaAdaptivePerspective21ScreenArea]
        xor ecx, ecx
        shl edx, 4
        mov dword ptr [g_lisaAdaptivePerspective21UvOrSelectedMip], eax
        cmp edx, eax
        setle cl
        sub ecx, 3
        mov dword ptr [g_lisaAdaptivePerspective21UvOrSelectedMip], ecx
        jmp short adaptive21_check_material
adaptive21_use_base_mip:
        mov dword ptr [g_lisaAdaptivePerspective21UvOrSelectedMip], 0xfffffffc
adaptive21_check_material:
        mov eax, dword ptr [g_lisaSceneActiveObject]
        mov ecx, dword ptr [g_lisaAdaptivePerspective21Depth]
        mov ax, word ptr [eax + 0x1e]
        cmp ecx, 0x2d0
        mov word ptr [esp+AP_SCRATCH_1], ax
        movsx eax, ax
        mov dword ptr [g_lisaAdaptivePerspective21Material], eax
        jg adaptive21_write_affine_packet
        cmp eax, 0x64
        jl short adaptive21_test_perspective_range
        cmp eax, 0xc8
        je short adaptive21_test_perspective_range
        cmp eax, 0x12c
        jl adaptive21_write_affine_packet
        cmp eax, 0x12e
        jg adaptive21_write_affine_packet
adaptive21_test_perspective_range:
        mov eax, dword ptr [g_lisaAdaptivePerspective21Depth]
        cmp eax, 0x1e0
        jg short adaptive21_blend_depth
        mov edx, dword ptr [ebx + ebp*4 + 8]
        mov eax, dword ptr [esp+AP_Z1]
        mov ecx, dword ptr [esp+AP_Z2]
        mov dword ptr [esi + 0x10], edx
        mov dword ptr [esi + 0x1c], eax
        mov dword ptr [esi + 0x28], ecx
        jmp adaptive21_write_perspective_packet
adaptive21_blend_depth:
        mov ecx, 3
        mov eax, dword ptr [esp+AP_DEPTH_SUM]
        cdq
        idiv ecx
        mov ecx, dword ptr [g_lisaAdaptivePerspective21Depth]
        mov dword ptr [g_lisaAdaptivePerspective21MeanDepth], eax
        mov eax, 0x2d0
        mov edx, dword ptr [g_lisaAdaptivePerspective21MeanDepth]
        sub eax, ecx
        mov dword ptr [esp+AP_SCRATCH_0], eax
        mov eax, dword ptr [ebx + ebp*4 + 8]
        fild dword ptr [esp+AP_SCRATCH_0]
        sub eax, edx
        mov dword ptr [esp+AP_SCRATCH_0], eax
        fmul dword ptr [g_lisaSceneDepthBlendStep]
        fild dword ptr [esp+AP_SCRATCH_0]
        fxch st(1)
        fstp dword ptr [g_lisaAdaptivePerspective21DepthBlend]
        fmul dword ptr [g_lisaAdaptivePerspective21DepthBlend]
        call _ftol
        mov ecx, dword ptr [g_lisaAdaptivePerspective21MeanDepth]
        add eax, ecx
        mov dword ptr [esi + 0x10], eax
        mov eax, dword ptr [esp+AP_Z1]
        sub eax, ecx
        mov dword ptr [esp+AP_SCRATCH_0], eax
        fild dword ptr [esp+AP_SCRATCH_0]
        fmul dword ptr [g_lisaAdaptivePerspective21DepthBlend]
        call _ftol
        mov ecx, dword ptr [g_lisaAdaptivePerspective21MeanDepth]
        add eax, ecx
        mov dword ptr [esi + 0x1c], eax
        mov eax, dword ptr [esp+AP_Z2]
        mov dword ptr [g_lisaAdaptivePerspective21ThirdDepth], eax
        sub eax, ecx
        mov dword ptr [esp+AP_SCRATCH_0], eax
        fild dword ptr [esp+AP_SCRATCH_0]
        fmul dword ptr [g_lisaAdaptivePerspective21DepthBlend]
        call _ftol
        add eax, dword ptr [g_lisaAdaptivePerspective21MeanDepth]
        mov dword ptr [esi + 0x28], eax
adaptive21_write_perspective_packet:
        mov eax, dword ptr [ebx + ebp*4]
        mov ecx, dword ptr [ebx + ebp*4 + 4]
        mov edx, dword ptr [esp+AP_X1]
        mov dword ptr [esi], 0x14
        mov dword ptr [esi + 8], eax
        mov dword ptr [esi + 0xc], ecx
        mov eax, dword ptr [esp+AP_X2]
        mov ecx, dword ptr [esp+AP_Y0_SHIFTED]
        mov ebp, dword ptr [g_lisaAdaptivePerspective21UvOrSelectedMip]
        mov dword ptr [esi + 0x14], edx
        mov edx, dword ptr [esp+AP_X0]
        mov dword ptr [esi + 0x18], eax
        mov dword ptr [esi + 0x20], ecx
        mov dword ptr [esi + 0x24], edx
        cmp ebp, -5
        jne adaptive21_write_unshifted_uv
        mov edx, dword ptr [g_lisaSceneMipBinding]
        mov eax, dword ptr [edx]
        mov ecx, dword ptr [edx - 0x14]
        cmp ecx, eax
        je adaptive21_write_unshifted_uv
        mov ecx, dword ptr [edi + 0x10]
        mov edx, dword ptr [edi + 0x14]
        mov eax, ecx
        and eax, 0x3fff
        shl eax, 2
        mov dword ptr [esi + 0x2c], eax
        mov eax, edx
        and eax, 0x3fff
        shl eax, 2
        mov dword ptr [esi + 0x30], eax
        mov eax, dword ptr [edi + 0x18]
        and eax, 0x3fff
        shl eax, 2
        mov dword ptr [esi + 0x34], eax
        mov eax, dword ptr [edi + 0x1c]
        and eax, 0x3fff
        shl eax, 2
        mov dword ptr [esi + 0x38], eax
        mov eax, dword ptr [edi + 0x20]
        and eax, 0x3fff
        shl eax, 2
        sar ecx, 0xe
        mov dword ptr [esi + 0x3c], eax
        sar edx, 0xe
        mov eax, dword ptr [edi + 0x24]
        and eax, 0x3fff
        mov dword ptr [g_lisaAdaptivePerspective21QuantizedU], ecx
        shl eax, 2
        mov dword ptr [g_lisaAdaptivePerspective21QuantizedV], edx
        shl edx, 0xe
        mov dword ptr [esi + 0x40], eax
        shl ecx, 4
        mov eax, dword ptr [edi + 0x28]
        add eax, edx
        mov edx, dword ptr [g_lisaSceneMipBinding]
        mov ebp, dword ptr [ecx + edx]
        lea eax, [ebp + eax*4]
        jmp short adaptive21_publish_perspective_packet
adaptive21_write_unshifted_uv:
        mov eax, dword ptr [edi + 0x10]
        mov ecx, dword ptr [edi + 0x14]
        mov edx, dword ptr [edi + 0x18]
        mov dword ptr [esi + 0x2c], eax
        mov eax, dword ptr [edi + 0x1c]
        mov dword ptr [esi + 0x30], ecx
        mov ecx, dword ptr [edi + 0x20]
        mov ebp, dword ptr [g_lisaSceneMipBinding]
        mov dword ptr [esi + 0x34], edx
        mov dword ptr [esi + 0x38], eax
        mov edx, dword ptr [edi + 0x24]
        mov eax, dword ptr [g_lisaAdaptivePerspective21UvOrSelectedMip]
        mov dword ptr [esi + 0x3c], ecx
        mov dword ptr [esi + 0x40], edx
        mov eax, dword ptr [ebp + eax*4]
        mov ecx, dword ptr [edi + 0x28]
        add eax, ecx
adaptive21_publish_perspective_packet:
        mov edx, dword ptr [g_lisaSceneCommandCursor]
        mov dword ptr [esi + 4], eax
        add edx, 8
        mov dword ptr [g_lisaAdaptivePerspective21ActivePacket], esi
        add esi, 0x44
        jmp adaptive21_publish_depth_bucket
adaptive21_write_affine_packet:
        mov eax, dword ptr [ebx + ebp*4]
        mov ecx, dword ptr [ebx + ebp*4 + 4]
        mov edx, dword ptr [esp+AP_X1]
        mov dword ptr [esi + 4], eax
        mov eax, dword ptr [esp+AP_X2]
        mov dword ptr [esi + 8], ecx
        mov ecx, dword ptr [esp+AP_Y0_SHIFTED]
        mov dword ptr [esi + 0xc], edx
        mov edx, dword ptr [esp+AP_X0]
        mov ebp, dword ptr [g_lisaAdaptivePerspective21UvOrSelectedMip]
        mov dword ptr [esi + 0x10], eax
        mov dword ptr [esi + 0x14], ecx
        lea eax, [edi + 0x10]
        mov dword ptr [esi + 0x18], edx
        mov dword ptr [esi + 0x1c], eax
        cmp ebp, -5
        jne short adaptive21_use_affine_mip
        mov edx, dword ptr [g_lisaSceneMipBinding]
        mov ecx, dword ptr [edx]
        mov ebp, dword ptr [edx - 0x14]
        cmp ebp, ecx
        je short adaptive21_use_affine_mip
        mov ecx, dword ptr [eax]
        mov dword ptr [esi], 0x16
        sar ecx, 0xe
        mov eax, dword ptr [edi + 0x14]
        sar eax, 0xe
        mov ebp, dword ptr [edi + 0x28]
        mov dword ptr [g_lisaAdaptivePerspective21QuantizedU], ecx
        mov dword ptr [g_lisaAdaptivePerspective21QuantizedV], eax
        shl eax, 0xe
        shl ecx, 4
        add ebp, eax
        mov eax, dword ptr [ecx + edx]
        lea ebp, [eax + ebp*4]
        mov dword ptr [esi + 0x20], ebp
        jmp short adaptive21_publish_affine_packet
adaptive21_use_affine_mip:
        mov edx, dword ptr [g_lisaSceneMipBinding]
        mov eax, dword ptr [g_lisaAdaptivePerspective21UvOrSelectedMip]
        mov ecx, dword ptr [edi + 0x28]
        mov dword ptr [esi], 0x11
        mov eax, dword ptr [edx + eax*4]
        add eax, ecx
        mov dword ptr [esi + 0x20], eax
adaptive21_publish_affine_packet:
        mov edx, dword ptr [g_lisaSceneCommandCursor]
        mov dword ptr [g_lisaAdaptivePerspective21ActivePacket], esi
        add edx, 8
        add esi, 0x24
adaptive21_publish_depth_bucket:
        mov eax, dword ptr [g_lisaAdaptivePerspective21Depth]
        mov dword ptr [edx], esi
        sub eax, 0x50
        cmp word ptr [esp+AP_SCRATCH_1], 0x64
        mov dword ptr [g_lisaAdaptivePerspective21Depth], eax
        jl short adaptive21_read_biased_depth
        cmp word ptr [esp+AP_SCRATCH_1], 0xd2
        jne short adaptive21_subtract_depth_bias
        sub eax, 0x54
        jmp short adaptive21_save_biased_depth
adaptive21_subtract_depth_bias:
        mov eax, dword ptr [g_lisaAdaptivePerspective21Depth]
        sub eax, 0x5c
adaptive21_save_biased_depth:
        mov dword ptr [g_lisaAdaptivePerspective21Depth], eax
adaptive21_read_biased_depth:
        mov eax, dword ptr [g_lisaAdaptivePerspective21Depth]
        test eax, eax
        jge short adaptive21_limit_depth
        mov dword ptr [g_lisaAdaptivePerspective21Depth], 0
adaptive21_limit_depth:
        mov eax, dword ptr [g_lisaAdaptivePerspective21Depth]
        cmp eax, 0x1770
        jl short adaptive21_link_depth_bucket
        mov dword ptr [g_lisaAdaptivePerspective21Depth], 0x176f
adaptive21_link_depth_bucket:
        mov eax, dword ptr [g_lisaDepthBuckets]
        mov esi, dword ptr [g_lisaAdaptivePerspective21Depth]
        mov ecx, dword ptr [g_lisaSceneCommandCursor]
        mov dword ptr [g_lisaSceneCommandCursor], edx
        mov ebp, dword ptr [eax + esi*4]
        mov dword ptr [ecx + 4], ebp
        mov dword ptr [eax + esi*4], ecx
adaptive21_next_polygon:
        mov cl, byte ptr [edi + 0x2c]
        add edi, 0x2c
        mov eax, dword ptr [g_lisaScenePolygonsRemaining]
        mov dword ptr [g_lisaScenePolygon], edi
        dec eax
        cmp cl, 0x11
        mov dword ptr [g_lisaScenePolygonsRemaining], eax
        jne short adaptive21_finish_batch
        test eax, eax
        jg adaptive21_polygon
adaptive21_finish_batch:
        mov eax, dword ptr [g_lisaScenePolygonsRemaining]
        pop ebp
        inc eax
        pop edi
        pop esi
        mov dword ptr [g_lisaScenePolygonsRemaining], eax
        pop ebx
        add esp, AP_LOCAL
        ret
adaptive21_finish_skipped_batch:
        mov eax, dword ptr [g_lisaScenePolygonsRemaining]
        pop ebp
        inc eax
        pop edi
        pop esi
        mov dword ptr [g_lisaScenePolygonsRemaining], eax
        pop ebx
        add esp, AP_LOCAL
        ret
    }
}

#pragma optimize("", on)

/* Keep new declarations after established definitions for VC4.2 symbol stability. */
#include "lisa_dynamic_object.h"

/* @original Lisa_SetDynamicObjectMesh (IGN_WIN.EXE @ 0x00447070) */
int32_t Lisa_SetDynamicObjectMesh(volatile LisaObjectDescriptor *descriptor,
    const volatile LisaObjectMesh *mesh, void *auxiliary, uint32_t option_a,
    uint32_t option_b, uint32_t radius, uint32_t option_c)
{
    volatile LisaSpatialObject *object = descriptor->object;

    object->option_a = (uint16_t)option_a;
    object->radius = (uint16_t)radius;
    object->mesh = (const LisaObjectMesh *)mesh;
    object->auxiliary = auxiliary;
    object->option_b = (uint16_t)option_b;
    object->option_c = (uint16_t)option_c;

    /* Replacement sums X and Z first. Creation sums X and Y first. */

    if ((uint16_t)radius == 0xffff) {
        int32_t remaining = mesh->vertex_count;
        int32_t maximum = -1000;
        const volatile LisaObjectVertex *vertex = mesh->vertices;

        for (; remaining > 0; --remaining, ++vertex) {
            int32_t x = vertex->x;
            int32_t y = vertex->y;
            int32_t z = vertex->z;
            uint32_t sum = LISA_MAGNITUDE(x) + LISA_MAGNITUDE(y) + LISA_MAGNITUDE(z);

            /* The signed comparison after wrapping can skip a large vertex. */
            if ((int32_t)sum > maximum) {
                double dx = vertex->x;
                double dz = vertex->z;
                double dy = vertex->y;
                int32_t length = (int32_t)sqrt((dx * dx + dz * dz) + dy * dy);
                if (length > maximum)
                    maximum = length;
            }
        }
        object->radius = (uint16_t)maximum;
    }
    return 0;
}

#undef LISA_MAGNITUDE

/* @original Lisa_ReturnDynamicObjectSlot (IGN_WIN.EXE @ 0x004471C0, original source unknown)
 * @fidelity EXACT
 * Unchecked slot push only: do not unlink, clear the descriptor or free memory.
 */
int32_t Lisa_ReturnDynamicObjectSlot(const volatile LisaObjectDescriptor *descriptor)
{
    LisaSpatialObject **cursor;
    cursor = (LisaSpatialObject **)((uint32_t)g_lisaNextFreeObjectSlot - 4U);
    g_lisaNextFreeObjectSlot = cursor;
    *cursor = descriptor->object;
    return 0;
}

const LisaCullNumeric g_lisaCullNumeric = {
    0.01, 0.0017453292519943333, -256.0, 1000.0, 1000.0f, 262144.0f
};

/* @original sub_00448C30 (IGN_WIN.EXE @ 0x00448C30, original source unknown)
 * @fidelity EXACT
 * Orthographic grid traversal without the later projection/clipping pass.
 * Native12-byte frame/ordered fault-state exception after complete-unit C trials.
 * Retain all four authenticated interior NOP instructions, not added padding.
 * See windows_lisa_orthographic_cull.md for producer and execution evidence.
 */
__declspec(naked)
int32_t sub_00448C30(void)
{
    enum {
        CULL_ROW_INDEX = offsetof(LisaCullFrame, template_index),
        CULL_CONTINUATION = offsetof(LisaCullFrame, continuation),
        CULL_REMAINING = offsetof(LisaCullFrame, remaining)
    };
    __asm {
        sub esp, 0xc
        push ebx
        push esi
        push edi
        mov esi, dword ptr [g_lisaCamera]
        push ebp
        fld qword ptr [esi + 0x18]
        fmul qword ptr [g_lisaCullNumeric.template_factor]
        mov dword ptr [esi + 0x60], 0
        call _ftol
        fld qword ptr [esi + 0x20]
        fmul qword ptr [g_lisaCullNumeric.template_factor]
        shl eax, 2
        lea edi, [eax + eax*8]
        call _ftol
        fld qword ptr [esi + 0x10]
        add edi, eax
        call _ftol
        cdq
        shl edi, 3
        and edx, 0xff
        add eax, edx
        fld qword ptr [esi]
        sar eax, 8
        mov ebx, dword ptr g_lisaVisibilityOffsets[edi + 4]
        add ebx, eax
        mov eax, dword ptr [g_lisaVisibilityRowTemplate + 4]
        add ebx, eax
        imul ebx, dword ptr [g_lisaGridColumns]
        call _ftol
        cdq
        and edx, 0xff
        mov ecx, dword ptr [g_lisaVisibilityRowTemplate + 8]
        add eax, edx
        sar eax, 8
        add ebx, eax
        mov edx, dword ptr [g_lisaVisibilityRegion]
        add ebx, dword ptr g_lisaVisibilityOffsets[edi]
        mov eax, dword ptr [g_lisaGridCells]
        add ebx, ecx
        test edx, edx
        mov dword ptr [esp + CULL_ROW_INDEX + 16], 3
        lea ecx, [eax + ebx*4]
        mov eax, dword ptr [g_lisaVisibilityRowTemplate + 12]
        jne filtered_rows
        cmp eax, 0xffffec78
        je publish_count
        mov edx, dword ptr [g_lisaVisibleObjects]
    unfiltered_row:
        mov eax, dword ptr [esp + CULL_ROW_INDEX + 16]
        mov eax, dword ptr g_lisaVisibilityRowTemplate[eax*4]
        test eax, eax
        jle next_unfiltered_row
        xor ebp, ebp
    unfiltered_cell:
        mov ebx, dword ptr [ecx + 4]
        add ecx, 4
        test ebx, ebx
        je next_unfiltered_cell
        mov edi, dword ptr [ebx]
        cmp edi, ebx
        jne next_unfiltered_cell
        mov edi, dword ptr [esi + 0x60]
        inc edi
        cmp dword ptr [ebx + 0x26], ebp
        mov dword ptr [esi + 0x60], edi
        /* Original interior instruction at VA00448D17. */
        nop
        mov dword ptr [edx + edi*4 - 4], ebx
        je next_unfiltered_cell
        lea edi, [edx + edi*4]
        mov dword ptr [esp + CULL_CONTINUATION + 16], eax
    unfiltered_child:
        mov ebx, dword ptr [ebx + 0x26]
        cmp dword ptr [ebx], ebx
        jne next_unfiltered_child
        mov dword ptr [edi], ebx
        add edi, 4
        inc dword ptr [esi + 0x60]
    next_unfiltered_child:
        mov eax, dword ptr [ebx + 0x26]
        test eax, eax
        jne unfiltered_child
        mov eax, dword ptr [esp + CULL_CONTINUATION + 16]
    next_unfiltered_cell:
        dec eax
        jne unfiltered_cell
    next_unfiltered_row:
        mov eax, dword ptr [esp + CULL_ROW_INDEX + 16]
        mov ebx, dword ptr [g_lisaGridColumns]
        inc eax
        mov dword ptr [esp + CULL_ROW_INDEX + 16], eax
        mov ebp, dword ptr [esp + CULL_ROW_INDEX + 16]
        mov eax, dword ptr g_lisaVisibilityRowTemplate[eax*4]
        add eax, ebx
        inc ebp
        mov dword ptr [esp + CULL_ROW_INDEX + 16], ebp
        /* Original interior instruction at VA00448D63. */
        nop
        mov edi, dword ptr g_lisaVisibilityRowTemplate[ebp*4]
        lea ecx, [ecx + eax*4]
        cmp edi, 0xffffec78
        jne unfiltered_row
        jmp publish_count
    filtered_rows:
        cmp eax, 0xffffec78
        je publish_count
        mov edx, dword ptr [g_lisaVisibleObjects]
    filtered_row:
        mov eax, dword ptr [esp + CULL_ROW_INDEX + 16]
        mov eax, dword ptr g_lisaVisibilityRowTemplate[eax*4]
        test eax, eax
        jle next_filtered_row
        xor ebx, ebx
        mov dword ptr [esp + CULL_REMAINING + 16], eax
    filtered_cell:
        mov edi, dword ptr [ecx + 4]
        add ecx, 4
        test edi, edi
        je next_filtered_cell
        mov eax, dword ptr [edi]
        cmp eax, edi
        jne next_filtered_cell
        mov ax, word ptr [edi + 0x24]
        test ax, ax
        je publish_filtered_head
        movsx eax, ax
        cmp eax, dword ptr [g_lisaVisibilityRegion]
        jne filtered_chain
    publish_filtered_head:
        mov eax, dword ptr [esi + 0x60]
        inc eax
        mov dword ptr [esi + 0x60], eax
        /* Original interior instruction at VA00448DD4. */
        nop
        mov dword ptr [edx + eax*4 - 4], edi
    filtered_chain:
        mov eax, dword ptr [edi + 0x26]
        test eax, eax
        je next_filtered_cell
        mov eax, dword ptr [esi + 0x60]
        mov dword ptr [esp + CULL_CONTINUATION + 16], ecx
        lea ebp, [edx + eax*4]
    filtered_child:
        mov edi, dword ptr [edi + 0x26]
        cmp dword ptr [edi], edi
        jne next_filtered_child
        mov ax, word ptr [edi + 0x24]
        test ax, ax
        je publish_filtered_child
        movsx eax, ax
        cmp eax, dword ptr [g_lisaVisibilityRegion]
        jne next_filtered_child
    publish_filtered_child:
        mov dword ptr [ebp], edi
        add ebp, 4
        inc dword ptr [esi + 0x60]
    next_filtered_child:
        mov ecx, dword ptr [edi + 0x26]
        test ecx, ecx
        jne filtered_child
        mov ecx, dword ptr [esp + CULL_CONTINUATION + 16]
    next_filtered_cell:
        mov eax, dword ptr [esp + CULL_REMAINING + 16]
        dec eax
        mov dword ptr [esp + CULL_REMAINING + 16], eax
        jne filtered_cell
    next_filtered_row:
        mov eax, dword ptr [esp + CULL_ROW_INDEX + 16]
        mov ebx, dword ptr [g_lisaGridColumns]
        inc eax
        mov dword ptr [esp + CULL_ROW_INDEX + 16], eax
        mov ebp, dword ptr [esp + CULL_ROW_INDEX + 16]
        mov eax, dword ptr g_lisaVisibilityRowTemplate[eax*4]
        add eax, ebx
        inc ebp
        mov dword ptr [esp + CULL_ROW_INDEX + 16], ebp
        /* Original interior instruction at VA00448E45. */
        nop
        mov edi, dword ptr g_lisaVisibilityRowTemplate[ebp*4]
        lea ecx, [ecx + eax*4]
        cmp edi, 0xffffec78
        jne filtered_row
    publish_count:
        mov eax, dword ptr [esi + 0x60]
        pop ebp
        pop edi
        mov dword ptr [esi + 0x64], eax
        xor eax, eax
        pop esi
        pop ebx
        add esp, 0xc
        ret
    }
}

/* Existing source views on authenticated canonical zero storage. */
typedef char Lisa_CleanupTouchViews[(sizeof(LisaMemoryTouchRegion)==8 &&
    offsetof(LisaMemoryTouchRegion,base)==0 &&
    offsetof(LisaMemoryTouchRegion,sample_span)==4 &&
    sizeof(g_lisaMemoryTouchRegions)==4000 &&
    sizeof(g_lisaMemoryTouchWordCount)==4 &&
    sizeof(g_lisaMemoryTouchIteration)==4) ? 1 : -1];

#include "lisa_utilities.h"

/* Borrowed native palette-search stack; no new runtime backing. */
typedef struct LisaPaletteSearchFrame {
    uint32_t saved_ebp, saved_edi, saved_esi, saved_ebx;
    uint32_t channel_home;
    int32_t minimum, index;
    void *return_address;
    const volatile int32_t *color;
    const volatile uint8_t *palette;
} LisaPaletteSearchFrame;
enum {
    PS_WORD=sizeof(uint32_t), PS_SAVES=4*sizeof(uint32_t),
    PS_HOME=offsetof(LisaPaletteSearchFrame,channel_home),
    PS_MINIMUM=offsetof(LisaPaletteSearchFrame,minimum),
    PS_INDEX=offsetof(LisaPaletteSearchFrame,index),
    PS_LOCAL=offsetof(LisaPaletteSearchFrame,return_address)-PS_SAVES,
    PS_COLOR=offsetof(LisaPaletteSearchFrame,color),
    PS_PALETTE=offsetof(LisaPaletteSearchFrame,palette),
    PS_STRIDE=3, PS_COLORS=256, PS_INITIAL_DISTANCE=0x7f000000
};
typedef char LisaPaletteSearchNativeLayout[(sizeof(LisaPaletteSearchFrame)==40 &&
    PS_WORD==4 && PS_SAVES==16 && PS_HOME==16 && PS_MINIMUM==20 &&
    PS_INDEX==24 && PS_LOCAL==12 && PS_COLOR==32 && PS_PALETTE==36 &&
    offsetof(LisaPaletteSearchFrame,saved_ebp)==0 &&
    offsetof(LisaPaletteSearchFrame,saved_edi)==4 &&
    offsetof(LisaPaletteSearchFrame,saved_esi)==8 &&
    offsetof(LisaPaletteSearchFrame,saved_ebx)==12 &&
    sizeof(((LisaTexturePaletteColor *)0)->channels)==PS_STRIDE) ? 1 : -1];

/* @original Lisa_FindNearestRGB24 (IGN_WIN.EXE @ 0x00448860, original source unknown)
 * Complete eight C forms change the register/frame/read schedule. Preserve the
 * borrowed initial return word, signed wrapped squared distances, early channel
 * rejection and first-index ties. See windows_lisa_utilities.md.
 */
__declspec(naked)
int32_t Lisa_FindNearestRGB24(const volatile int32_t *color,
    const volatile uint8_t *palette)
{
    __asm {
        sub esp, PS_LOCAL
        mov dword ptr [esp+PS_MINIMUM-PS_SAVES], PS_INITIAL_DISTANCE
        mov ecx, [esp+PS_COLOR-PS_SAVES]
        push ebx
        mov edx, [esp+PS_PALETTE-PS_SAVES+PS_WORD]
        push esi
        push edi
        xor esi, esi
        mov eax, [esp+PS_HOME-PS_WORD]
        push ebp
        mov [esp+PS_INDEX], esi
palette_search_entry:
        mov edi, [ecx]
        xor ebx, ebx
        mov bl, [edx+esi]
        mov ebp, [esp+PS_MINIMUM]
        sub edi, ebx
        imul edi, edi
        cmp edi, ebp
        jge palette_search_next
        mov ebp, [ecx+PS_WORD]
        mov bl, [edx+esi+1]
        mov dword ptr [esp+PS_HOME], 0
        mov byte ptr [esp+PS_HOME], bl
        mov ebx, [esp+PS_HOME]
        sub ebp, ebx
        mov ebx, [esp+PS_MINIMUM]
        imul ebp, ebp
        add edi, ebp
        cmp edi, ebx
        jge palette_search_next
        mov ebp, [ecx+2*PS_WORD]
        mov bl, [edx+esi+2]
        mov dword ptr [esp+PS_HOME], 0
        mov byte ptr [esp+PS_HOME], bl
        mov ebx, [esp+PS_HOME]
        sub ebp, ebx
        mov ebx, [esp+PS_MINIMUM]
        imul ebp, ebp
        add edi, ebp
        cmp edi, ebx
        jge palette_search_next
        mov eax, [esp+PS_INDEX]
        mov [esp+PS_MINIMUM], edi
palette_search_next:
        add esi, PS_STRIDE
        mov ebx, [esp+PS_INDEX]
        inc ebx
        mov [esp+PS_INDEX], ebx
        cmp ebx, PS_COLORS
        jl palette_search_entry
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, PS_LOCAL
        ret
    }
}

enum { MT_REGION_BYTES=sizeof(LisaMemoryTouchRegion),
    MT_SPAN=offsetof(LisaMemoryTouchRegion,sample_span) };
/* Size optimization selects the authenticated implicit-one SAR encoding. */
#pragma optimize("s",on)
/* @original Lisa_TouchRandomMemory (IGN_WIN.EXE @ 0x00448910, original source unknown)
 * Complete C forms retain a different address/register schedule. Keep the actual
 * CRT random stream, signed divide faults and each signed-byte checksum update.
 */
__declspec(naked)
void Lisa_TouchRandomMemory(int32_t iterations)
{
    __asm {
        push ebx
        mov eax, [g_lisaMemoryTouchWordCount]
        cdq
        push esi
        sub eax, edx
        sar eax, 1
        push edi
        push ebp
        mov esi, eax
        test esi, esi
        jle memory_touch_done
        mov edi, [esp+PS_SAVES+PS_WORD]
        test edi, edi
        jle memory_touch_done
memory_touch_iteration:
        call Crt_Random
        cdq
        idiv esi
        mov ebx, dword ptr g_lisaMemoryTouchRegions[edx*MT_REGION_BYTES]
        mov ebp, dword ptr g_lisaMemoryTouchRegions[edx*MT_REGION_BYTES+MT_SPAN]
        call Crt_Random
        shl eax, 10
        cdq
        idiv ebp
        movsx ecx, byte ptr [edx+ebx]
        add [g_lisaMemoryTouchChecksum], ecx
        call Crt_Random
        shl eax, 10
        cdq
        idiv ebp
        movsx ecx, byte ptr [edx+ebx]
        add [g_lisaMemoryTouchChecksum], ecx
        call Crt_Random
        shl eax, 10
        cdq
        idiv ebp
        movsx ecx, byte ptr [edx+ebx]
        add [g_lisaMemoryTouchChecksum], ecx
        dec edi
        jne memory_touch_iteration
memory_touch_done:
        pop ebp
        pop edi
        pop esi
        pop ebx
        ret
    }
}

#pragma optimize("",on)

/* @original sub_0044B330 (IGN_WIN.EXE @ 0x0044B330, original source unknown) */
int32_t sub_0044B330(void)
{
    return 0;
}

/* @original sub_0044B470 (IGN_WIN.EXE @ 0x0044B470, original source unknown) */
int32_t sub_0044B470(void)
{
    return 0;
}

/* @original Lisa_FlattenDepthBuckets (IGN_WIN.EXE @ 0x0044B570, original source unknown)
 * Output can overlap a node, a bucket or either global pointer cell. Keep the
 * original snapshots and accesses: test a link before publishing the packet,
 * then reload it because that publication may have changed the link.
 */
int32_t Lisa_FlattenDepthBuckets(void)
{
    LisaDepthCommand *volatile *buckets = g_lisaDepthBuckets;
    volatile uint32_t *output = g_lisaDrawCommands;
    uint32_t count = 0;
    int32_t bucket;

    for (bucket = 5999; bucket >= 0; --bucket) {
        volatile LisaDepthCommand *command = buckets[bucket];
        if (command != 0) {
            void *packet = command->packet;
            LisaDepthCommand *next = command->next;
            output[count++] = (uint32_t)packet;
            if (next != 0) {
                do {
                    command = command->next;
                    packet = command->packet;
                    output[count++] = (uint32_t)packet;
                    next = command->next;
                } while (next != 0);
            }
        }
        buckets[bucket] = 0;
    }
    output[count] = 0;
    return 0;
}
