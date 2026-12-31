/*
 * Self-contained Glide 2.x SDK types, constants, and imported API prototypes
 * matching the exact 34 glide2x.dll imports and struct layouts used by
 * Ignition 3Dfx Release 3 (Ign_3dfx.exe, 1998-12-29).
 */
#ifndef IGN3DFX_GLIDE2X_SDK_H
#define IGN3DFX_GLIDE2X_SDK_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef uint8_t  FxU8;
typedef int8_t   FxI8;
typedef uint16_t FxU16;
typedef int16_t  FxI16;
typedef uint32_t FxU32;
typedef int32_t  FxI32;
typedef int32_t  FxBool;
typedef float    FxFloat;

typedef FxU32 GrColor_t;
typedef FxU8  GrAlpha_t;
typedef FxI32 GrMipMapId_t;
typedef FxI32 GrChipID_t;
typedef FxI32 GrSstType;
typedef FxI32 GrScreenResolution_t;
typedef FxI32 GrScreenRefresh_t;
typedef FxI32 GrColorFormat_t;
typedef FxI32 GrOriginLocation_t;
typedef FxI32 GrBuffer_t;
typedef FxI32 GrDepthBufferMode_t;
typedef FxI32 GrCmpFnc_t;
typedef FxI32 GrCullMode_t;
typedef FxI32 GrChromakeyMode_t;
typedef FxI32 GrAlphaBlendFnc_t;
typedef FxI32 GrColorCombineFnc_t;
typedef FxI32 GrAlphaSource_t;
typedef FxI32 GrTextureCombineFnc_t;
typedef FxI32 GrTextureFormat_t;
typedef FxI32 GrTextureFilterMode_t;
typedef FxI32 GrTextureClampMode_t;
typedef FxI32 GrMipMapMode_t;
typedef FxI32 GrLOD_t;
typedef FxI32 GrAspectRatio_t;
typedef FxI32 GrTexTable_t;
typedef FxI32 GrLock_t;
typedef FxI32 GrLfbWriteMode_t;

#define FXFALSE 0
#define FXTRUE  1

#define GR_NULL_MIPMAP_HANDLE (-1)

#define GR_TMU0 0
#define GR_TMU1 1

/* Hardware SST types (0x45868a..0x4586b2) */
#define GR_SSTTYPE_VOODOO  0
#define GR_SSTTYPE_SST96   1
#define GR_SSTTYPE_AT3D    2
#define GR_SSTTYPE_Voodoo2 3

/* Display setup (0x4586bc..0x458709) */
#define GR_RESOLUTION_640x480 6
#define GR_REFRESH_60Hz       0
#define GR_COLORFORMAT_ARGB   0
#define GR_ORIGIN_UPPER_LEFT  0

#define GR_BUFFER_FRONTBUFFER 0
#define GR_BUFFER_BACKBUFFER  1

#define GR_DEPTHBUFFER_DISABLE 0
#define GR_CMP_ALWAYS          7
#define GR_CULL_DISABLE        0

#define GR_CHROMAKEY_DISABLE 0
#define GR_CHROMAKEY_ENABLE  1

/* Alpha blend functions (0x450750, 0x450b30, 0x450c90, 0x4510a0) */
#define GR_BLEND_ZERO                0
#define GR_BLEND_SRC_ALPHA           1
#define GR_BLEND_SRC_COLOR           2
#define GR_BLEND_DST_COLOR           2
#define GR_BLEND_DST_ALPHA           3
#define GR_BLEND_ONE                 4
#define GR_BLEND_ONE_MINUS_SRC_ALPHA 5
#define GR_BLEND_ONE_MINUS_SRC_COLOR 6
#define GR_BLEND_ONE_MINUS_DST_COLOR 6
#define GR_BLEND_ONE_MINUS_DST_ALPHA 7

/* Color / Alpha / Texture combine functions */
#define GR_COLORCOMBINE_ZERO          0
#define GR_COLORCOMBINE_CCRGB         1
#define GR_COLORCOMBINE_ITRGB         2
#define GR_COLORCOMBINE_DECAL_TEXTURE 4

#define GR_ALPHASOURCE_CC_ALPHA        0
#define GR_ALPHASOURCE_ITERATED_ALPHA  1

#define GR_TEXTURECOMBINE_ZERO  0
#define GR_TEXTURECOMBINE_DECAL 1

/* Texture format / filter / clamp / LOD / palette table (0x44fe70, 0x458c47) */
#define GR_TEXFMT_RGB_332 0
#define GR_TEXFMT_P_8     5

#define GR_TEXTABLE_NCC0    0
#define GR_TEXTABLE_NCC1    1
#define GR_TEXTABLE_PALETTE 2

#define GR_TEXTUREFILTER_POINT_SAMPLED 0
#define GR_TEXTUREFILTER_BILINEAR      1

#define GR_TEXTURECLAMP_WRAP  0
#define GR_TEXTURECLAMP_CLAMP 1

#define GR_MIPMAP_DISABLE 0
#define GR_LOD_256        0
#define GR_ASPECT_1x1     3

/* LFB lock/write modes (0x458a60, 0x404ef0, 0x4065a0) */
#define GR_LFB_READ_ONLY  0
#define GR_LFB_WRITE_ONLY 1
#define GR_LFBWRITEMODE_565 0

/*
 * Glide 2.x vertex layout (60 bytes / 0x3C), verified against 0x450b50..0x45308b:
 *   +0x00 x, +0x04 y, +0x08 z, +0x0C r, +0x10 g, +0x14 b,
 *   +0x18 ooz, +0x1C a, +0x20 oow,
 *   +0x24 tmuvtx[0].sow, +0x28 tmuvtx[0].tow, +0x2C tmuvtx[0].oow,
 *   +0x30 tmuvtx[1]
 */
typedef struct GrTmuVertex {
    FxFloat sow;
    FxFloat tow;
    FxFloat oow;
} GrTmuVertex;

typedef struct GrVertex {
    FxFloat x;
    FxFloat y;
    FxFloat z;
    FxFloat r;
    FxFloat g;
    FxFloat b;
    FxFloat ooz;
    FxFloat a;
    FxFloat oow;
    GrTmuVertex tmuvtx[2];
} GrVertex;

/* Verified against 0x458a60 (size = 0x14 = 20 bytes) */
typedef struct GrLfbInfo_t {
    FxI32 size;
    void *lfbPtr;
    FxU32 strideInBytes;
    GrLfbWriteMode_t writeMode;
    GrOriginLocation_t origin;
} GrLfbInfo_t;

typedef struct GuTexPalette {
    FxU32 data[256];
} GuTexPalette;

/* Verified against 0x458675..0x4586b2 (stack buffer size 0x94 = 148 bytes) */
typedef struct GrSstConfig {
    GrSstType type;
    FxI32 fbRam;
    FxI32 fbiRev;
    FxU32 reserved[8];
} GrSstConfig;

typedef struct GrHwConfiguration {
    FxI32 num_sst;
    GrSstConfig SSTs[3];
} GrHwConfiguration;

/* Verified against 0x406e8d..0x406f35 (stack buffer size 0x138 = 312 bytes) */
typedef struct GrState {
    FxU8 pad[312];
} GrState;

/* 34 glide2x.dll functions imported by Ign_3dfx.exe */
void grGlideInit(void);
void grGlideShutdown(void);
void grGlideGetState(GrState *state);
void grGlideSetState(const GrState *state);

FxBool grSstQueryHardware(GrHwConfiguration *hwconfig);
void grSstSelect(FxI32 which_sst);
FxBool grSstWinOpen(FxU32 hWnd,
                    GrScreenResolution_t screen_resolution,
                    GrScreenRefresh_t refresh_rate,
                    GrColorFormat_t color_format,
                    GrOriginLocation_t origin_location,
                    FxI32 nColBuffers,
                    FxI32 nAuxBuffers);
void grSstWinClose(void);
void grSstIdle(void);
FxBool grSstVRetraceOn(void);

void grRenderBuffer(GrBuffer_t buffer);
void grBufferClear(GrColor_t color, GrAlpha_t alpha, FxU16 depth);
void grBufferSwap(FxI32 swap_interval);
void grClipWindow(FxU32 minx, FxU32 miny, FxU32 maxx, FxU32 maxy);

void grDepthBufferMode(GrDepthBufferMode_t mode);
void grDepthMask(FxBool mask);
void grDepthBufferFunction(GrCmpFnc_t function);
void grCullMode(GrCullMode_t mode);

void grChromakeyMode(GrChromakeyMode_t mode);
void grChromakeyValue(GrColor_t value);
void grConstantColorValue(GrColor_t value);
void grAlphaBlendFunction(GrAlphaBlendFnc_t rgb_sf,
                          GrAlphaBlendFnc_t rgb_df,
                          GrAlphaBlendFnc_t alpha_sf,
                          GrAlphaBlendFnc_t alpha_df);

void guColorCombineFunction(GrColorCombineFnc_t fnc);
void guAlphaSource(GrAlphaSource_t mode);
void guTexCombineFunction(GrChipID_t tmu, GrTextureCombineFnc_t fnc);
void guTexSource(GrMipMapId_t id);

void grDrawPoint(const GrVertex *pt);
void guDrawTriangleWithClip(const GrVertex *va,
                            const GrVertex *vb,
                            const GrVertex *vc);

FxBool grLfbLock(GrLock_t type,
                 GrBuffer_t buffer,
                 GrLfbWriteMode_t writeMode,
                 GrOriginLocation_t origin,
                 FxBool pixelPipeline,
                 GrLfbInfo_t *info);
FxBool grLfbUnlock(GrLock_t type, GrBuffer_t buffer);

void grTexDownloadTable(GrChipID_t tmu, GrTexTable_t type, void *data);
void guTexMemReset(void);
GrMipMapId_t guTexAllocateMemory(GrChipID_t tmu,
                                 FxU8 odd_even_mask,
                                 FxI32 width,
                                 FxI32 height,
                                 GrTextureFormat_t fmt,
                                 GrMipMapMode_t mm_mode,
                                 GrLOD_t smallest_lod,
                                 GrLOD_t largest_lod,
                                 GrAspectRatio_t aspect,
                                 GrTextureClampMode_t s_clamp_mode,
                                 GrTextureClampMode_t t_clamp_mode,
                                 GrTextureFilterMode_t minfilter_mode,
                                 GrTextureFilterMode_t magfilter_mode,
                                 FxFloat lod_bias,
                                 FxBool trilinear);
void guTexDownloadMipMap(GrMipMapId_t mmid, const void *src, const void *nccTable);

#ifdef __cplusplus
}
#endif

#endif /* IGN3DFX_GLIDE2X_SDK_H */
