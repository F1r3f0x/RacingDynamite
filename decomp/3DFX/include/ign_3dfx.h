/*
 * Shared types, globals, tables, and function prototypes for the decompiled
 * Ignition 3Dfx Release 3 (Ign_3dfx.exe, 1998-12-29) subsystem.
 */
#ifndef IGN3DFX_IGN_3DFX_H
#define IGN3DFX_IGN_3DFX_H

#include "glide2x_sdk.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Internal Ignition track indices (0x4137c0, 0x4149f8..0x414fc4) */
enum Ign3dfxTrackId {
    IGN3DFX_TRACK_CANADA  = 0, /* MOOSEJAW */
    IGN3DFX_TRACK_USA     = 1, /* GOLDRUSH */
    IGN3DFX_TRACK_CARIB   = 2, /* SNAKEISL */
    IGN3DFX_TRACK_BRAZIL  = 3, /* LOSTRUIN */
    IGN3DFX_TRACK_AUSTRIA = 4, /* YODELPEA */
    IGN3DFX_TRACK_ICELAND = 5, /* CAPETHOR */
    IGN3DFX_TRACK_JAPAN   = 6, /* TOKYOBUL */
    IGN3DFX_TRACK_COUNT   = 7
};

/*
 * Material blend classes stored in the low byte of each uint16_t entry in
 * g_ign3dfx_race_track_blend, g_ign3dfx_race_sprite_blend,
 * g_ign3dfx_menu_track_blend, and g_ign3dfx_menu_sprite_blend.
 * The high byte (entry >> 8) holds the constant alpha value (0x00..0xFF).
 */
enum Ign3dfxBlendClass {
    IGN3DFX_CLASS_OPAQUE      = 1,
    IGN3DFX_CLASS_CUTOUT      = 2,
    IGN3DFX_CLASS_TRANSLUCENT = 3,
    IGN3DFX_CLASS_ADDITIVE    = 4,
    IGN3DFX_CLASS_DARKEN      = 5
};

/* Cached Glide alpha-blend state IDs stored at VA 0x004F25CC */
enum Ign3dfxBlendState {
    IGN3DFX_BLEND_OPAQUE      = 0,
    IGN3DFX_BLEND_ADDITIVE    = 1,
    IGN3DFX_BLEND_DARKEN      = 2,
    IGN3DFX_BLEND_TRANSLUCENT = 3
};

/* Hardware board classification stored at VA 0x0061EB20 */
enum Ign3dfxBoardKind {
    IGN3DFX_BOARD_VOODOO_RUSH = 0, /* SST96 (falls back to GR_TEXFMT_RGB_332) */
    IGN3DFX_BOARD_VOODOO1     = 1, /* Voodoo Graphics (GR_TEXFMT_P_8) */
    IGN3DFX_BOARD_VOODOO2     = 2  /* Voodoo2 (GR_TEXFMT_P_8) */
};

/*
 * Surface descriptor passed to Ign3dfx_BlitHudSpriteLfb / Ign3dfx_LockLfb /
 * Ign3dfx_UnlockLfb (0x458780..0x458b9b).
 */
typedef struct Ign3dfxSurface {
    int32_t  active;      /* +0x00 */
    int32_t  reserved04;  /* +0x04 */
    int32_t  locked;      /* +0x08 */
    int32_t  lock_mode;   /* +0x0C: 0=unlocked, 1=front/read, 2=noop, 3=back/write */
    void    *front_ptr;   /* +0x10 */
    void    *back_ptr;    /* +0x14 */
    int32_t  stride;      /* +0x18 (bytes or pixels depending on caller) */
    int32_t  width;       /* +0x1C */
    int32_t  height;      /* +0x20 */
} Ign3dfxSurface;

/*
 * Lisa3D render target / command list passed to Ign3dfx_DispatchPackets (0x44ff20).
 */
typedef struct Ign3dfxRenderContext {
    uint32_t **packet_list; /* +0x00: null-terminated array of packet pointers */
    int32_t    origin_x;    /* +0x04: viewport X offset (pixels, shifted << 8) */
    int32_t    origin_y;    /* +0x08: viewport Y offset (pixels, shifted << 8) */
    int32_t    reserved0c;  /* +0x0C */
    int32_t    clip_min_x;  /* +0x10 */
    int32_t    clip_min_y;  /* +0x14 */
    int32_t    clip_max_x;  /* +0x18 */
    int32_t    clip_max_y;  /* +0x1C */
} Ign3dfxRenderContext;

/*
 * Billboard quad descriptor passed to 0x451bb0 / 0x451f10 / 0x452270.
 */
typedef struct Ign3dfxBillboardDesc {
    int32_t half_u;  /* +0x00 (8.8 fixed) */
    int32_t half_v;  /* +0x04 (8.8 fixed) */
    int32_t u0;      /* +0x08 (8.8 fixed) */
    int32_t v0;      /* +0x0C (8.8 fixed) */
    int32_t u1;      /* +0x10 (8.8 fixed) */
    int32_t v1;      /* +0x14 (8.8 fixed) */
    int32_t tex_id;  /* +0x18 (Glide GrMipMapId_t 0..255) */
    int32_t alpha;   /* +0x1C (0x00..0xFF constant alpha) */
} Ign3dfxBillboardDesc;

typedef struct Ign3dfxBillboardScale {
    int32_t sx;      /* +0x00 */
    int32_t rsv04;   /* +0x04 */
    int32_t rsv08;   /* +0x08 */
    int32_t sy;      /* +0x0C */
} Ign3dfxBillboardScale;

/* -------------------------------------------------------------------------
 * Shared global state (annotated with Ign_3dfx.exe virtual addresses)
 * ------------------------------------------------------------------------- */
extern uint16_t g_ign3dfx_pal_rgb565[256];      /* VA 0x0061E520 */
extern uint32_t g_ign3dfx_pal_rgb888[256];      /* VA 0x0061E720 (0x00RRGGBB, GrTexTable) */
extern uint32_t g_ign3dfx_pal_rgba8888[256];    /* VA 0x0061E120 (0xRRGGBBFF) */
extern uint8_t  g_ign3dfx_pal_rgb332[256];      /* VA 0x0061E020 (Voodoo Rush LUT) */
extern uint8_t  g_ign3dfx_rush_scratch[65536];  /* VA 0x004E25C0 */
extern int32_t  g_ign3dfx_board_kind;           /* VA 0x0061EB20 */
extern int32_t  g_ign3dfx_glide_inited;         /* VA 0x004F68EC */
extern uint32_t g_ign3dfx_tmu_free_bytes;       /* VA 0x004A24FC */

extern int32_t  g_ign3dfx_screen_w;             /* VA 0x0048EB38 */
extern int32_t  g_ign3dfx_screen_h;             /* VA 0x0048EB3C */

extern int32_t  g_ign3dfx_clip_min_x_px;        /* VA 0x0061EB48 */
extern int32_t  g_ign3dfx_clip_min_y_px;        /* VA 0x0061EB44 */
extern int32_t  g_ign3dfx_clip_max_x_px;        /* VA 0x0061EB40 */
extern int32_t  g_ign3dfx_clip_max_y_px;        /* VA 0x0061EB3C */
extern int32_t  g_ign3dfx_clip_min_x_fp8;       /* VA 0x0061EB30 */
extern int32_t  g_ign3dfx_clip_min_y_fp8;       /* VA 0x0061EB4C */
extern int32_t  g_ign3dfx_clip_max_x_fp8;       /* VA 0x0061EB2C */
extern int32_t  g_ign3dfx_clip_max_y_fp8;       /* VA 0x0061EB38 */

/* Cached Glide state (VA 0x0048EA90..0x0048EAA0, 0x004F25CC) */
extern GrColorCombineFnc_t   g_ign3dfx_cur_color_combine; /* VA 0x0048EA90 */
extern GrTextureCombineFnc_t g_ign3dfx_cur_tex_combine;   /* VA 0x0048EA94 */
extern GrColor_t             g_ign3dfx_cur_const_color;   /* VA 0x0048EA98 */
extern GrMipMapId_t          g_ign3dfx_cur_tex_source;    /* VA 0x0048EA9C */
extern GrAlphaSource_t       g_ign3dfx_cur_alpha_source;  /* VA 0x0048EAA0 */
extern uint8_t               g_ign3dfx_cur_blend_state;   /* VA 0x004F25CC */

/* Exact .data blend classification tables (glide_materials.c) */
extern const uint16_t g_ign3dfx_race_sprite_blend[8][16];  /* VA 0x004843A8 */
extern const uint16_t g_ign3dfx_race_track_blend[7][256];  /* VA 0x004844A8 */
extern const uint16_t g_ign3dfx_menu_sprite_blend[8][16];  /* VA 0x0048ACD8 */
extern const uint16_t g_ign3dfx_menu_track_blend[256];     /* VA 0x0048ADD8 */

/* -------------------------------------------------------------------------
 * glide_display.c prototypes
 * ------------------------------------------------------------------------- */
int32_t Ign3dfx_InitDisplay(void);                                          /* 0x45863C..0x458719 */
int32_t Ign3dfx_ClearBothBuffers(void);                                     /* 0x458720 */
int32_t Ign3dfx_ShutdownDisplay(void);                                      /* 0x458770 */
int32_t Ign3dfx_BlitHudSpriteLfb(const uint8_t *src, int32_t src_pitch,
                                 int32_t src_x, int32_t src_y,
                                 int32_t width, int32_t height,
                                 Ign3dfxSurface *dst,
                                 int32_t dst_x, int32_t dst_y);             /* 0x458780 */
int32_t Ign3dfx_ClearSurfaceLfb(Ign3dfxSurface *surf);                      /* 0x458970 */
int32_t Ign3dfx_SwapBuffers(void);                                          /* 0x458A30 */
int32_t Ign3dfx_GetBytesPerPixel(void);                                     /* 0x458A50 */
int32_t Ign3dfx_LockLfb(Ign3dfxSurface *surf, int32_t mode);                /* 0x458A60 */
int32_t Ign3dfx_UnlockLfb(Ign3dfxSurface *surf);                            /* 0x458B50 */
int32_t Ign3dfx_SetPalette(const uint8_t *rgb768);                          /* 0x458BA0 */
void    Ign3dfx_PresentMenu320x200Lfb(const uint8_t *src_320x200);          /* 0x404EF0 */
void    Ign3dfx_WaitVRetrace(void);                                         /* 0x405E76 */
void    Ign3dfx_LockMenuLfb(void **out_ptr, uint32_t *out_stride_px);       /* 0x4065A0 */
void    Ign3dfx_UnlockMenuLfb(void);                                        /* 0x4065E0 */
void    Ign3dfx_ClearLoadingBuffers(void);                                  /* 0x40E960 */
void    Ign3dfx_LockScreenshotLfb(void **out_ptr, uint32_t *out_stride_px); /* 0x445160 */
void    Ign3dfx_LockOverlayLfb(void **prev_ptr, void **cur_ptr,
                               uint32_t *stride_bytes);                     /* 0x4549F0 */
void    Ign3dfx_UnlockOverlayLfb(void *prev_ptr, void **cur_ptr);           /* 0x454A40 */

/* -------------------------------------------------------------------------
 * glide_textures.c prototypes
 * ------------------------------------------------------------------------- */
void         Ign3dfx_ResetTextureMemory(void);                              /* 0x44A320 */
GrMipMapId_t Ign3dfx_UploadTexturePage256(const uint8_t *page_64k);         /* 0x44FE70 */
void         Ign3dfx_CopySubTile64x64(uint8_t *dst_tex, int32_t dst_tile,
                                      const uint8_t *src_tfx,
                                      int32_t src_tile);                    /* 0x409CE0 */
void         Ign3dfx_ApplyTrackTfxOverlays(int32_t track_id,
                                           uint8_t *track_tex_buf,
                                           const uint8_t *track_tfx_buf);   /* 0x4149F8 */
void         Ign3dfx_ApplyMenuCanadaTfxOverlays(uint8_t *canada_tex_buf,
                                                const uint8_t *canada_tfx); /* 0x409C03 */

/* -------------------------------------------------------------------------
 * glide_raster.c prototypes
 * ------------------------------------------------------------------------- */
void Ign3dfx_DispatchPackets(const Ign3dfxRenderContext *ctx);              /* 0x44FF20 */
void Ign3dfx_ClearBufferColor(GrColor_t color);                             /* 0x450610 */
void Ign3dfx_DrawPointOpaque(int32_t x_fp8, int32_t y_fp8,
                             GrColor_t color);                              /* 0x450630 */
void Ign3dfx_SnapVertexCoord(FxFloat *coord);                               /* 0x4506C0 */
void Ign3dfx_SetConstantColor(GrColor_t color);                             /* 0x4506F0 */
void Ign3dfx_SetColorCombine(GrColorCombineFnc_t fnc);                      /* 0x450710 */
void Ign3dfx_SetAlphaSource(GrAlphaSource_t src);                           /* 0x450730 */
void Ign3dfx_SetBlendTranslucent(void);                                     /* 0x450750 */
void Ign3dfx_DrawPointTranslucent(int32_t x_fp8, int32_t y_fp8,
                                  GrColor_t color);                         /* 0x450770 */
void Ign3dfx_DrawLineFlat(int32_t x0, int32_t y0, int32_t x1, int32_t y1,
                          GrColor_t color);                                 /* 0x450800 */
void Ign3dfx_DrawLineGradientAdditive(int32_t x0, int32_t y0,
                                      int32_t x1, int32_t y1,
                                      GrColor_t c0, GrColor_t c1);          /* 0x450940 */
void Ign3dfx_SetBlendAdditive(void);                                        /* 0x450B30 */
void Ign3dfx_DrawTriFlat(int32_t x0, int32_t y0, int32_t x1, int32_t y1,
                         int32_t x2, int32_t y2, GrColor_t color);          /* 0x450B50 */
void Ign3dfx_SetBlendOpaque(void);                                          /* 0x450C90 */
void Ign3dfx_DrawTriTranslucent(int32_t x0, int32_t y0,
                                int32_t x1, int32_t y1,
                                int32_t x2, int32_t y2, GrColor_t color);   /* 0x450CB0 */
void Ign3dfx_DrawTriAdditiveGhost(int32_t x0, int32_t y0,
                                  int32_t x1, int32_t y1,
                                  int32_t x2, int32_t y2, GrColor_t color); /* 0x450E00 */
void Ign3dfx_DrawTriDarkenShadow(int32_t x0, int32_t y0,
                                 int32_t x1, int32_t y1,
                                 int32_t x2, int32_t y2, GrColor_t color);  /* 0x450F50 */
void Ign3dfx_SetBlendDarken(void);                                          /* 0x4510A0 */
void Ign3dfx_DrawTriPerspOpaque(int32_t x0, int32_t y0, int32_t z0,
                                int32_t u0, int32_t v0,
                                int32_t x1, int32_t y1, int32_t z1,
                                int32_t u1, int32_t v1,
                                int32_t x2, int32_t y2, int32_t z2,
                                int32_t u2, int32_t v2,
                                GrMipMapId_t tex_id);                       /* 0x4510C0 */
void Ign3dfx_SetTexCombine(GrTextureCombineFnc_t fnc);                      /* 0x451340 */
void Ign3dfx_SetTexSource(GrMipMapId_t tex_id);                             /* 0x451360 */
void Ign3dfx_DrawTriPerspCutout(int32_t x0, int32_t y0, int32_t z0,
                                int32_t u0, int32_t v0,
                                int32_t x1, int32_t y1, int32_t z1,
                                int32_t u1, int32_t v1,
                                int32_t x2, int32_t y2, int32_t z2,
                                int32_t u2, int32_t v2,
                                GrMipMapId_t tex_id);                       /* 0x451380 */
void Ign3dfx_DrawTriPerspTranslucent(int32_t x0, int32_t y0, int32_t z0,
                                     int32_t u0, int32_t v0,
                                     int32_t x1, int32_t y1, int32_t z1,
                                     int32_t u1, int32_t v1,
                                     int32_t x2, int32_t y2, int32_t z2,
                                     int32_t u2, int32_t v2,
                                     GrMipMapId_t tex_id);                  /* 0x451630 */
void Ign3dfx_DrawTriPerspAdditive(int32_t x0, int32_t y0, int32_t z0,
                                  int32_t u0, int32_t v0,
                                  int32_t x1, int32_t y1, int32_t z1,
                                  int32_t u1, int32_t v1,
                                  int32_t x2, int32_t y2, int32_t z2,
                                  int32_t u2, int32_t v2,
                                  GrMipMapId_t tex_id);                     /* 0x4518F0 */
void Ign3dfx_DrawBillboardTranslucent(const Ign3dfxBillboardDesc *desc,
                                      const Ign3dfxBillboardScale *scale,
                                      int32_t cx_fp8, int32_t cy_fp8);      /* 0x451BB0 */
void Ign3dfx_DrawBillboardAdditive(const Ign3dfxBillboardDesc *desc,
                                   const Ign3dfxBillboardScale *scale,
                                   int32_t cx_fp8, int32_t cy_fp8);         /* 0x451F10 */
void Ign3dfx_DrawBillboardDarken(const Ign3dfxBillboardDesc *desc,
                                 const Ign3dfxBillboardScale *scale,
                                 int32_t cx_fp8, int32_t cy_fp8);           /* 0x452270 */
void Ign3dfx_DrawTriAffineOpaque(int32_t x0, int32_t y0, int32_t z0,
                                 int32_t u0, int32_t v0,
                                 int32_t x1, int32_t y1, int32_t z1,
                                 int32_t u1, int32_t v1,
                                 int32_t x2, int32_t y2, int32_t z2,
                                 int32_t u2, int32_t v2,
                                 GrMipMapId_t tex_id);                      /* 0x4525D0 */
void Ign3dfx_DrawTriAffineCutout(int32_t x0, int32_t y0, int32_t z0,
                                 int32_t u0, int32_t v0,
                                 int32_t x1, int32_t y1, int32_t z1,
                                 int32_t u1, int32_t v1,
                                 int32_t x2, int32_t y2, int32_t z2,
                                 int32_t u2, int32_t v2,
                                 GrMipMapId_t tex_id);                      /* 0x452860 */
void Ign3dfx_DrawTriAffineTranslucent(int32_t x0, int32_t y0, int32_t z0,
                                      int32_t u0, int32_t v0,
                                      int32_t x1, int32_t y1, int32_t z1,
                                      int32_t u1, int32_t v1,
                                      int32_t x2, int32_t y2, int32_t z2,
                                      int32_t u2, int32_t v2,
                                      GrMipMapId_t tex_id);                 /* 0x452B10 */
void Ign3dfx_DrawTriAffineAdditive(int32_t x0, int32_t y0, int32_t z0,
                                   int32_t u0, int32_t v0,
                                   int32_t x1, int32_t y1, int32_t z1,
                                   int32_t u1, int32_t v1,
                                   int32_t x2, int32_t y2, int32_t z2,
                                   int32_t u2, int32_t v2,
                                   GrMipMapId_t tex_id);                    /* 0x452DD0 */

/* -------------------------------------------------------------------------
 * glide_materials.c prototypes
 * ------------------------------------------------------------------------- */
int32_t  Ign3dfx_ClassifyTile64x64(int32_t u, int32_t v, int32_t page);     /* 0x417590 */
int32_t  Ign3dfx_ClassifyDivsprTile42x42(int32_t u, int32_t v,
                                         int32_t page);                     /* 0x42C000 */
uint32_t Ign3dfx_RemapTrackPolyOpcode(int32_t track_id, int32_t sheet_id,
                                      uint32_t orig_opcode,
                                      int32_t u0_fp8, int32_t v0_fp8,
                                      int32_t u1_fp8, int32_t v1_fp8,
                                      int32_t u2_fp8, int32_t v2_fp8,
                                      int32_t page_offset);                 /* 0x417246 */
void     Ign3dfx_ClassifyParticleBillboard(int32_t sheet_id,
                                           int32_t u_px, int32_t v_px,
                                           uint32_t *out_opcode,
                                           uint32_t *out_alpha);            /* 0x42BCE0, 0x42C0B5 */
void     Ign3dfx_ClassifyMenuPfmTriangle(int32_t page_index,
                                         int32_t u_fp8, int32_t v_fp8,
                                         uint32_t *out_opcode,
                                         uint32_t *out_alpha);              /* 0x4490E2 */
void     Ign3dfx_ClassifyMenuPfmQuad(int32_t sheet_index,
                                     int32_t u_fp8, int32_t v_fp8,
                                     uint32_t *out_opcode,
                                     uint32_t *out_alpha);                  /* 0x449296 */
void     Ign3dfx_RewriteGhostCarPolygons(uint32_t *dst_mesh,
                                         const uint32_t *src_mesh,
                                         int32_t vertex_count,
                                         int32_t poly_count);               /* 0x41C74F */
void     Ign3dfx_EmitSnowWeatherPacket(uint32_t *dst_packet,
                                       uint32_t vertex_index,
                                       int32_t proj_scale_x,
                                       int32_t proj_scale_y,
                                       int32_t bright_layer);               /* 0x4332A1, 0x433436 */

#ifdef __cplusplus
}
#endif

#endif /* IGN3DFX_IGN_3DFX_H */
