/*
 * Decompiled Glide 2.x state cache, Lisa3D packet dispatcher, and all 33
 * primitive rasterizers (0x0044FF20..0x0045308B) from Ignition 3Dfx Release 3
 * (Ign_3dfx.exe, 1998-12-29).
 */
#include "ign_3dfx.h"

#include <stdint.h>

/* Viewport clip globals (VA 0x0061EB2C..0x0061EB4C) */
int32_t g_ign3dfx_clip_min_x_px  = 0; /* VA 0x0061EB48 */
int32_t g_ign3dfx_clip_min_y_px  = 0; /* VA 0x0061EB44 */
int32_t g_ign3dfx_clip_max_x_px  = 0; /* VA 0x0061EB40 */
int32_t g_ign3dfx_clip_max_y_px  = 0; /* VA 0x0061EB3C */
int32_t g_ign3dfx_clip_min_x_fp8 = 0; /* VA 0x0061EB30 */
int32_t g_ign3dfx_clip_min_y_fp8 = 0; /* VA 0x0061EB4C */
int32_t g_ign3dfx_clip_max_x_fp8 = 0; /* VA 0x0061EB2C */
int32_t g_ign3dfx_clip_max_y_fp8 = 0; /* VA 0x0061EB38 */

/* Cached Glide state (VA 0x0048EA90..0x0048EAA0, 0x004F25CC) */
GrColorCombineFnc_t   g_ign3dfx_cur_color_combine = -1; /* VA 0x0048EA90 */
GrTextureCombineFnc_t g_ign3dfx_cur_tex_combine   = -1; /* VA 0x0048EA94 */
GrColor_t             g_ign3dfx_cur_const_color   = 0;  /* VA 0x0048EA98 */
GrMipMapId_t          g_ign3dfx_cur_tex_source    = -1; /* VA 0x0048EA9C */
GrAlphaSource_t       g_ign3dfx_cur_alpha_source  = -1; /* VA 0x0048EAA0 */
uint8_t               g_ign3dfx_cur_blend_state   = 0;  /* VA 0x004F25CC */

/* .rdata float constants verified from Ign_3dfx.exe */
static const FxFloat kSnapBias    = 786432.0f;    /* VA 0x0046A944 (3 << 18) */
static const FxFloat kInv256      = 0.00390625f;  /* VA 0x0046A948 (1 / 256) */
static const double  kOneDouble   = 1.0;          /* VA 0x0046A3E0 */
static const double  kScale256    = 256.0;        /* VA 0x0046A820 */

/* Helper matching MSVC signed division by 256 (cdq; and edx, 0xFF; add; sar 8) */
static int32_t div256_trunc(int32_t v) {
    return v / 256;
}

/*
 * @original Ign3dfx_DispatchPackets (Ign_3dfx.exe @ 0x0044FF20..0x00450538)
 * @counterpart Lisa_ExecutePackets (decomp/src/lisa3d.c)
 * @summary Sets the Glide clip window from ctx and walks ctx->packet_list,
 *          dispatching all 20 Glide packet opcodes (0x00..0x7C) to their
 *          respective hardware rasterizers.
 */
void Ign3dfx_DispatchPackets(const Ign3dfxRenderContext *ctx) {
    int32_t ox = ctx->origin_x << 8;
    int32_t oy = ctx->origin_y << 8;
    uint32_t **cursor;
    uint32_t *pkt;

    g_ign3dfx_clip_min_x_px  = ctx->clip_min_x;
    g_ign3dfx_clip_min_y_px  = ctx->clip_min_y;
    g_ign3dfx_clip_max_x_px  = ctx->clip_max_x;
    g_ign3dfx_clip_max_y_px  = ctx->clip_max_y;
    g_ign3dfx_clip_min_x_fp8 = ctx->clip_min_x << 8;
    g_ign3dfx_clip_min_y_fp8 = ctx->clip_min_y << 8;
    g_ign3dfx_clip_max_x_fp8 = ctx->clip_max_x << 8;
    g_ign3dfx_clip_max_y_fp8 = ctx->clip_max_y << 8;

    grClipWindow((FxU32)ctx->clip_min_x,
                 (FxU32)ctx->clip_min_y,
                 (FxU32)(ctx->clip_max_x + 1),
                 (FxU32)(ctx->clip_max_y + 1));

    cursor = ctx->packet_list;
    while ((pkt = *cursor) != NULL) {
        uint32_t opcode = pkt[0];
        const int32_t *args = (const int32_t *)(pkt + 1);
        ++cursor;

        switch (opcode) {
        case 0x00u: {
            uint8_t bg_idx = (uint8_t)(args[0] & 0xFF);
            Ign3dfx_ClearBufferColor(g_ign3dfx_pal_rgb888[bg_idx]);
            break;
        }
        case 0x01u: {
            uint8_t col_idx = (uint8_t)(args[2] & 0xFF);
            Ign3dfx_DrawPointOpaque(args[0] + ox, args[1] + oy,
                                    g_ign3dfx_pal_rgb888[col_idx]);
            break;
        }
        case 0x02u: {
            uint8_t idx = (uint8_t)(args[2] & 0xFF);
            const uint8_t *shd = (const uint8_t *)(uintptr_t)(uint32_t)args[3];
            uint8_t pal_idx = shd[((uint32_t)idx << 8) + idx];
            GrColor_t col = g_ign3dfx_pal_rgb888[pal_idx] - 0x80000000u; /* alpha 0x80 */
            Ign3dfx_DrawPointTranslucent(args[0], args[1], col);
            break;
        }
        case 0x07u: {
            const Ign3dfxBillboardDesc *desc =
                (const Ign3dfxBillboardDesc *)(uintptr_t)(uint32_t)args[0];
            const Ign3dfxBillboardScale *scale =
                (const Ign3dfxBillboardScale *)(uintptr_t)(uint32_t)args[1];
            Ign3dfx_DrawBillboardTranslucent(desc, scale, args[2] + ox, args[3] + oy);
            break;
        }
        case 0x0Bu: {
            uint8_t col_idx = (uint8_t)(args[4] & 0xFF);
            Ign3dfx_DrawLineFlat(args[0] + ox, args[1] + oy,
                                 args[2] + ox, args[3] + oy,
                                 (GrColor_t)col_idx);
            break;
        }
        case 0x0Du: {
            /* Additive blue-to-white gradient rain streak */
            Ign3dfx_DrawLineGradientAdditive(args[0] + ox, args[1] + oy,
                                             args[2] + ox, args[3] + oy,
                                             0x000000FFu, 0x00FFFFFFu);
            break;
        }
        case 0x0Fu: {
            uint8_t col_idx = (uint8_t)(args[6] & 0xFF);
            if (col_idx != 0u) {
                Ign3dfx_DrawTriFlat(args[0] + ox, args[1] + oy,
                                    args[2] + ox, args[3] + oy,
                                    args[4] + ox, args[5] + oy,
                                    g_ign3dfx_pal_rgb888[col_idx]);
            }
            break;
        }
        case 0x11u:
            Ign3dfx_DrawTriPerspOpaque(args[0] + ox, args[1] + oy, args[2], args[3], args[4],
                                       args[5] + ox, args[6] + oy, args[7], args[8], args[9],
                                       args[10] + ox, args[11] + oy, args[12], args[13], args[14],
                                       (GrMipMapId_t)args[15]);
            break;
        case 0x12u:
            Ign3dfx_DrawTriPerspCutout(args[0] + ox, args[1] + oy, args[2], args[3], args[4],
                                       args[5] + ox, args[6] + oy, args[7], args[8], args[9],
                                       args[10] + ox, args[11] + oy, args[12], args[13], args[14],
                                       (GrMipMapId_t)args[15]);
            break;
        case 0x13u:
            Ign3dfx_DrawTriPerspTranslucent(args[0] + ox, args[1] + oy, args[2], args[3], args[4],
                                            args[5] + ox, args[6] + oy, args[7], args[8], args[9],
                                            args[10] + ox, args[11] + oy, args[12], args[13], args[14],
                                            (GrMipMapId_t)args[15]);
            break;
        case 0x14u: {
            uint32_t shade = (uint32_t)(args[6] & 0xFF);
            if (shade == 0x26u) {
                shade = 0x20u;
            } else if (shade == 0x2Au) {
                shade = 0x22u;
            } else if (shade == 0x5Cu) {
                shade = 0x24u;
            } else if (shade < 0x20u || shade > 0x3Fu) {
                break;
            }
            {
                uint32_t pal_off = ((shade * 3u) - 0x60u) >> 2;
                GrColor_t col = g_ign3dfx_pal_rgb888[229u + pal_off] | 0x7F000000u;
                Ign3dfx_DrawTriTranslucent(args[0] + ox, args[1] + oy,
                                           args[2] + ox, args[3] + oy,
                                           args[4] + ox, args[5] + oy,
                                           col);
            }
            break;
        }
        case 0x18u:
            Ign3dfx_DrawTriPerspAdditive(args[0] + ox, args[1] + oy, args[2], args[3], args[4],
                                         args[5] + ox, args[6] + oy, args[7], args[8], args[9],
                                         args[10] + ox, args[11] + oy, args[12], args[13], args[14],
                                         (GrMipMapId_t)args[15]);
            break;
        case 0x1Au: {
            const Ign3dfxBillboardDesc *desc =
                (const Ign3dfxBillboardDesc *)(uintptr_t)(uint32_t)args[0];
            const Ign3dfxBillboardScale *scale =
                (const Ign3dfxBillboardScale *)(uintptr_t)(uint32_t)args[1];
            Ign3dfx_DrawBillboardAdditive(desc, scale, args[2] + ox, args[3] + oy);
            break;
        }
        case 0x1Bu: {
            const Ign3dfxBillboardDesc *desc =
                (const Ign3dfxBillboardDesc *)(uintptr_t)(uint32_t)args[0];
            const Ign3dfxBillboardScale *scale =
                (const Ign3dfxBillboardScale *)(uintptr_t)(uint32_t)args[1];
            Ign3dfx_DrawBillboardDarken(desc, scale, args[2] + ox, args[3] + oy);
            break;
        }
        case 0x1Cu: {
            uint32_t shade = (uint32_t)(args[6] & 0xFF);
            if (shade >= 0x20u && shade <= 0x3Fu) {
                uint32_t pal_off = ((shade * 3u) - 0x60u) >> 2;
                GrColor_t col = g_ign3dfx_pal_rgb888[229u + pal_off] | 0x7F000000u;
                Ign3dfx_DrawTriAdditiveGhost(args[0] + ox, args[1] + oy,
                                             args[2] + ox, args[3] + oy,
                                             args[4] + ox, args[5] + oy,
                                             col);
            }
            break;
        }
        case 0x1Du: {
            uint32_t shade = (uint32_t)(args[6] & 0xFF);
            GrColor_t col;
            if (shade >= 0x20u && shade <= 0x3Fu) {
                uint32_t k = 0x40u - shade;
                col = 0x3F000000u | (k << 18) | (k << 10) | (k << 2);
            } else if (shade == 0x5Cu) {
                col = 0x3F34281Eu;
            } else {
                break;
            }
            Ign3dfx_DrawTriDarkenShadow(args[0] + ox, args[1] + oy,
                                        args[2] + ox, args[3] + oy,
                                        args[4] + ox, args[5] + oy,
                                        col);
            break;
        }
        case 0x75u:
            Ign3dfx_DrawTriAffineOpaque(args[0] + ox, args[1] + oy, args[2], args[3], args[4],
                                        args[5] + ox, args[6] + oy, args[7], args[8], args[9],
                                        args[10] + ox, args[11] + oy, args[12], args[13], args[14],
                                        (GrMipMapId_t)args[15]);
            break;
        case 0x76u:
            Ign3dfx_DrawTriAffineCutout(args[0] + ox, args[1] + oy, args[2], args[3], args[4],
                                        args[5] + ox, args[6] + oy, args[7], args[8], args[9],
                                        args[10] + ox, args[11] + oy, args[12], args[13], args[14],
                                        (GrMipMapId_t)args[15]);
            break;
        case 0x77u:
            Ign3dfx_DrawTriAffineTranslucent(args[0] + ox, args[1] + oy, args[2], args[3], args[4],
                                             args[5] + ox, args[6] + oy, args[7], args[8], args[9],
                                             args[10] + ox, args[11] + oy, args[12], args[13], args[14],
                                             (GrMipMapId_t)args[15]);
            break;
        case 0x7Cu:
            Ign3dfx_DrawTriAffineAdditive(args[0] + ox, args[1] + oy, args[2], args[3], args[4],
                                          args[5] + ox, args[6] + oy, args[7], args[8], args[9],
                                          args[10] + ox, args[11] + oy, args[12], args[13], args[14],
                                          (GrMipMapId_t)args[15]);
            break;
        default:
            break;
        }
    }
}

/*
 * @original Ign3dfx_ClearBufferColor (Ign_3dfx.exe @ 0x00450610)
 * @counterpart 3Dfx-only
 * @summary Clears the active Glide color buffer to color (alpha 0xFF, depth 0xFFFF).
 */
void Ign3dfx_ClearBufferColor(GrColor_t color) {
    grBufferClear(color, 0xFFu, 0xFFFFu);
}

/*
 * @original Ign3dfx_SnapVertexCoord (Ign_3dfx.exe @ 0x004506C0)
 * @counterpart 3Dfx-only
 * @summary Classic Glide sub-pixel snap: (*coord + 786432.0f) - 786432.0f,
 *          rounding screen-space vertex coordinates to 1/16th pixel precision.
 */
void Ign3dfx_SnapVertexCoord(FxFloat *coord) {
    volatile FxFloat tmp = *coord + kSnapBias;
    *coord = tmp - kSnapBias;
}

/*
 * @original Ign3dfx_SetConstantColor (Ign_3dfx.exe @ 0x004506F0)
 * @counterpart 3Dfx-only
 * @summary Cached wrapper around grConstantColorValue().
 */
void Ign3dfx_SetConstantColor(GrColor_t color) {
    if (g_ign3dfx_cur_const_color != color) {
        grConstantColorValue(color);
    }
    g_ign3dfx_cur_const_color = color;
}

/*
 * @original Ign3dfx_SetColorCombine (Ign_3dfx.exe @ 0x00450710)
 * @counterpart 3Dfx-only
 * @summary Cached wrapper around guColorCombineFunction().
 */
void Ign3dfx_SetColorCombine(GrColorCombineFnc_t fnc) {
    if (g_ign3dfx_cur_color_combine != fnc) {
        guColorCombineFunction(fnc);
    }
    g_ign3dfx_cur_color_combine = fnc;
}

/*
 * @original Ign3dfx_SetAlphaSource (Ign_3dfx.exe @ 0x00450730)
 * @counterpart 3Dfx-only
 * @summary Cached wrapper around guAlphaSource().
 */
void Ign3dfx_SetAlphaSource(GrAlphaSource_t src) {
    if (g_ign3dfx_cur_alpha_source != src) {
        guAlphaSource(src);
    }
    g_ign3dfx_cur_alpha_source = src;
}

/*
 * @original Ign3dfx_SetBlendTranslucent (Ign_3dfx.exe @ 0x00450750)
 * @counterpart 3Dfx-only
 * @summary Blend mode 3: Src * Alpha + Dst * (1 - Alpha).
 */
void Ign3dfx_SetBlendTranslucent(void) {
    if (g_ign3dfx_cur_blend_state != IGN3DFX_BLEND_TRANSLUCENT) {
        grAlphaBlendFunction(GR_BLEND_SRC_ALPHA, GR_BLEND_ONE_MINUS_SRC_ALPHA,
                             GR_BLEND_ONE, GR_BLEND_ZERO);
    }
    g_ign3dfx_cur_blend_state = IGN3DFX_BLEND_TRANSLUCENT;
}

/*
 * @original Ign3dfx_SetBlendAdditive (Ign_3dfx.exe @ 0x00450B30)
 * @counterpart 3Dfx-only
 * @summary Blend mode 1: Dst + Src * Alpha (additive glow).
 */
void Ign3dfx_SetBlendAdditive(void) {
    if (g_ign3dfx_cur_blend_state != IGN3DFX_BLEND_ADDITIVE) {
        grAlphaBlendFunction(GR_BLEND_SRC_ALPHA, GR_BLEND_ONE,
                             GR_BLEND_ONE, GR_BLEND_ZERO);
    }
    g_ign3dfx_cur_blend_state = IGN3DFX_BLEND_ADDITIVE;
}

/*
 * @original Ign3dfx_SetBlendOpaque (Ign_3dfx.exe @ 0x00450C90)
 * @counterpart 3Dfx-only
 * @summary Blend mode 0: opaque overwrite (ONE, ZERO).
 */
void Ign3dfx_SetBlendOpaque(void) {
    if (g_ign3dfx_cur_blend_state != IGN3DFX_BLEND_OPAQUE) {
        grAlphaBlendFunction(GR_BLEND_ONE, GR_BLEND_ZERO,
                             GR_BLEND_ONE, GR_BLEND_ZERO);
    }
    g_ign3dfx_cur_blend_state = IGN3DFX_BLEND_OPAQUE;
}

/*
 * @original Ign3dfx_SetBlendDarken (Ign_3dfx.exe @ 0x004510A0)
 * @counterpart 3Dfx-only
 * @summary Blend mode 2: Dst * (1 - SrcColor) (multiplicative darkening smoke/shadows).
 */
void Ign3dfx_SetBlendDarken(void) {
    if (g_ign3dfx_cur_blend_state != IGN3DFX_BLEND_DARKEN) {
        grAlphaBlendFunction(GR_BLEND_ZERO, GR_BLEND_ONE_MINUS_SRC_COLOR,
                             GR_BLEND_ONE, GR_BLEND_ZERO);
    }
    g_ign3dfx_cur_blend_state = IGN3DFX_BLEND_DARKEN;
}

/*
 * @original Ign3dfx_SetTexCombine (Ign_3dfx.exe @ 0x00451340)
 * @counterpart 3Dfx-only
 * @summary Cached wrapper around guTexCombineFunction(GR_TMU0, fnc).
 */
void Ign3dfx_SetTexCombine(GrTextureCombineFnc_t fnc) {
    if (g_ign3dfx_cur_tex_combine != fnc) {
        guTexCombineFunction(GR_TMU0, fnc);
    }
    g_ign3dfx_cur_tex_combine = fnc;
}

/*
 * @original Ign3dfx_SetTexSource (Ign_3dfx.exe @ 0x00451360)
 * @counterpart 3Dfx-only
 * @summary Cached wrapper around guTexSource().
 */
void Ign3dfx_SetTexSource(GrMipMapId_t tex_id) {
    if (g_ign3dfx_cur_tex_source != tex_id) {
        guTexSource(tex_id);
    }
    g_ign3dfx_cur_tex_source = tex_id;
}

/*
 * @original Ign3dfx_DrawPointOpaque (Ign_3dfx.exe @ 0x00450630)
 * @counterpart Lisa_DrawPoint (decomp/src/lisa3d.c)
 * @summary Draws an opaque clipped point (opcode 0x01) via grDrawPoint.
 */
void Ign3dfx_DrawPointOpaque(int32_t x_fp8, int32_t y_fp8, GrColor_t color) {
    GrVertex pt;

    if (x_fp8 < g_ign3dfx_clip_min_x_fp8 || x_fp8 > g_ign3dfx_clip_max_x_fp8 ||
        y_fp8 < g_ign3dfx_clip_min_y_fp8 || y_fp8 > g_ign3dfx_clip_max_y_fp8) {
        return;
    }

    Ign3dfx_SetColorCombine(GR_COLORCOMBINE_CCRGB);
    Ign3dfx_SetAlphaSource(GR_ALPHASOURCE_CC_ALPHA);
    Ign3dfx_SetBlendTranslucent();
    Ign3dfx_SetConstantColor(color | 0xFF000000u);

    pt.x = (FxFloat)x_fp8;
    pt.y = (FxFloat)y_fp8;
    Ign3dfx_SnapVertexCoord(&pt.x);
    Ign3dfx_SnapVertexCoord(&pt.y);
    grDrawPoint(&pt);
}

/*
 * @original Ign3dfx_DrawPointTranslucent (Ign_3dfx.exe @ 0x00450770)
 * @counterpart Lisa_DrawShadedPoint (decomp/src/lisa3d.c)
 * @summary Draws a 50% translucent clipped point (opcode 0x02) via grDrawPoint.
 */
void Ign3dfx_DrawPointTranslucent(int32_t x_fp8, int32_t y_fp8, GrColor_t color) {
    GrVertex pt;

    if (x_fp8 < g_ign3dfx_clip_min_x_fp8 || x_fp8 > g_ign3dfx_clip_max_x_fp8 ||
        y_fp8 < g_ign3dfx_clip_min_y_fp8 || y_fp8 > g_ign3dfx_clip_max_y_fp8) {
        return;
    }

    Ign3dfx_SetColorCombine(GR_COLORCOMBINE_CCRGB);
    Ign3dfx_SetAlphaSource(GR_ALPHASOURCE_CC_ALPHA);
    Ign3dfx_SetBlendTranslucent();
    Ign3dfx_SetConstantColor(color);

    pt.x = (FxFloat)x_fp8;
    pt.y = (FxFloat)y_fp8;
    Ign3dfx_SnapVertexCoord(&pt.x);
    Ign3dfx_SnapVertexCoord(&pt.y);
    grDrawPoint(&pt);
}

/*
 * @original Ign3dfx_DrawLineFlat (Ign_3dfx.exe @ 0x00450800)
 * @counterpart Lisa_DrawLine (decomp/src/lisa3d.c)
 * @summary Configures flat-color line state and snaps both endpoints (opcode 0x0B).
 *          Note: Ign_3dfx.exe omits the final grDrawLine(&v0, &v1) call.
 */
void Ign3dfx_DrawLineFlat(int32_t x0, int32_t y0, int32_t x1, int32_t y1,
                          GrColor_t color) {
    GrVertex v0;
    GrVertex v1;

    if (x0 < g_ign3dfx_clip_min_x_fp8 || x0 > g_ign3dfx_clip_max_x_fp8 ||
        y0 < g_ign3dfx_clip_min_y_fp8 || y0 > g_ign3dfx_clip_max_y_fp8 ||
        x1 < g_ign3dfx_clip_min_x_fp8 || x1 > g_ign3dfx_clip_max_x_fp8 ||
        y1 < g_ign3dfx_clip_min_y_fp8 || y1 > g_ign3dfx_clip_max_y_fp8) {
        return;
    }

    Ign3dfx_SetColorCombine(GR_COLORCOMBINE_CCRGB);
    Ign3dfx_SetAlphaSource(GR_ALPHASOURCE_CC_ALPHA);
    Ign3dfx_SetBlendTranslucent();
    Ign3dfx_SetConstantColor(color | 0xFF000000u);

    v0.x = (FxFloat)div256_trunc(x0);
    v0.y = (FxFloat)div256_trunc(y0);
    Ign3dfx_SnapVertexCoord(&v0.x);
    Ign3dfx_SnapVertexCoord(&v0.y);

    v1.x = (FxFloat)div256_trunc(x1);
    v1.y = (FxFloat)div256_trunc(y1);
    Ign3dfx_SnapVertexCoord(&v1.x);
    Ign3dfx_SnapVertexCoord(&v1.y);
    /* grDrawLine(&v0, &v1) was commented out in Ign_3dfx.exe Release 3 */
}

/*
 * @original Ign3dfx_DrawLineGradientAdditive (Ign_3dfx.exe @ 0x00450940)
 * @counterpart Lisa_DrawRainLine (decomp/src/lisa3d.c)
 * @summary Configures additive iterated-RGB/alpha gradient rain line state
 *          (opcode 0x0D, alpha = 128.0f, blue 0x0000FF -> white 0xFFFFFF).
 *          Note: Ign_3dfx.exe omits the final grDrawLine(&v0, &v1) call.
 */
void Ign3dfx_DrawLineGradientAdditive(int32_t x0, int32_t y0,
                                      int32_t x1, int32_t y1,
                                      GrColor_t c0, GrColor_t c1) {
    GrVertex v0;
    GrVertex v1;

    if (x0 < g_ign3dfx_clip_min_x_fp8 || x0 > g_ign3dfx_clip_max_x_fp8 ||
        y0 < g_ign3dfx_clip_min_y_fp8 || y0 > g_ign3dfx_clip_max_y_fp8 ||
        x1 < g_ign3dfx_clip_min_x_fp8 || x1 > g_ign3dfx_clip_max_x_fp8 ||
        y1 < g_ign3dfx_clip_min_y_fp8 || y1 > g_ign3dfx_clip_max_y_fp8) {
        return;
    }

    Ign3dfx_SetColorCombine(GR_COLORCOMBINE_ITRGB);
    Ign3dfx_SetAlphaSource(GR_ALPHASOURCE_ITERATED_ALPHA);
    Ign3dfx_SetBlendAdditive();

    v0.a = 128.0f;
    v0.x = (FxFloat)div256_trunc(x0);
    v0.y = (FxFloat)div256_trunc(y0);
    v0.r = (FxFloat)((c0 >> 16) & 0xFFu);
    v0.g = (FxFloat)((c0 >> 8) & 0xFFu);
    v0.b = (FxFloat)(c0 & 0xFFu);
    Ign3dfx_SnapVertexCoord(&v0.x);
    Ign3dfx_SnapVertexCoord(&v0.y);

    v1.x = (FxFloat)div256_trunc(x1);
    v1.y = (FxFloat)div256_trunc(y1);
    v1.r = (FxFloat)((c1 >> 16) & 0xFFu);
    v1.g = (FxFloat)((c1 >> 8) & 0xFFu);
    v1.b = (FxFloat)(c1 & 0xFFu);
    v1.a = 128.0f;
    Ign3dfx_SnapVertexCoord(&v1.x);
    Ign3dfx_SnapVertexCoord(&v1.y);
    /* grDrawLine(&v0, &v1) was commented out in Ign_3dfx.exe Release 3 */
}

/*
 * @original Ign3dfx_DrawTriFlat (Ign_3dfx.exe @ 0x00450B50)
 * @counterpart Lisa_DrawFlatTriangle (decomp/src/lisa3d.c)
 * @summary Draws an opaque flat-colored triangle (opcode 0x0F).
 */
void Ign3dfx_DrawTriFlat(int32_t x0, int32_t y0, int32_t x1, int32_t y1,
                         int32_t x2, int32_t y2, GrColor_t color) {
    GrVertex v0, v1, v2;

    Ign3dfx_SetColorCombine(GR_COLORCOMBINE_CCRGB);
    Ign3dfx_SetBlendOpaque();
    Ign3dfx_SetConstantColor(color);

    v0.x = (FxFloat)div256_trunc(x0);
    v0.y = (FxFloat)div256_trunc(y0);
    Ign3dfx_SnapVertexCoord(&v0.x);
    Ign3dfx_SnapVertexCoord(&v0.y);

    v1.x = (FxFloat)div256_trunc(x1);
    v1.y = (FxFloat)div256_trunc(y1);
    Ign3dfx_SnapVertexCoord(&v1.x);
    Ign3dfx_SnapVertexCoord(&v1.y);

    v2.x = (FxFloat)div256_trunc(x2);
    v2.y = (FxFloat)div256_trunc(y2);
    Ign3dfx_SnapVertexCoord(&v2.x);
    Ign3dfx_SnapVertexCoord(&v2.y);

    guDrawTriangleWithClip(&v0, &v1, &v2);
}

/*
 * @original Ign3dfx_DrawTriTranslucent (Ign_3dfx.exe @ 0x00450CB0)
 * @counterpart Lisa_DrawShadowTriangle (decomp/src/lisa3d.c)
 * @summary Draws a 50% alpha-blended untextured triangle (opcode 0x14).
 */
void Ign3dfx_DrawTriTranslucent(int32_t x0, int32_t y0,
                                int32_t x1, int32_t y1,
                                int32_t x2, int32_t y2, GrColor_t color) {
    GrVertex v0, v1, v2;

    Ign3dfx_SetColorCombine(GR_COLORCOMBINE_CCRGB);
    Ign3dfx_SetBlendTranslucent();
    Ign3dfx_SetAlphaSource(GR_ALPHASOURCE_CC_ALPHA);
    Ign3dfx_SetConstantColor(color);

    v0.x = (FxFloat)div256_trunc(x0);
    v0.y = (FxFloat)div256_trunc(y0);
    Ign3dfx_SnapVertexCoord(&v0.x);
    Ign3dfx_SnapVertexCoord(&v0.y);

    v1.x = (FxFloat)div256_trunc(x1);
    v1.y = (FxFloat)div256_trunc(y1);
    Ign3dfx_SnapVertexCoord(&v1.x);
    Ign3dfx_SnapVertexCoord(&v1.y);

    v2.x = (FxFloat)div256_trunc(x2);
    v2.y = (FxFloat)div256_trunc(y2);
    Ign3dfx_SnapVertexCoord(&v2.x);
    Ign3dfx_SnapVertexCoord(&v2.y);

    guDrawTriangleWithClip(&v0, &v1, &v2);
}

/*
 * @original Ign3dfx_DrawTriAdditiveGhost (Ign_3dfx.exe @ 0x00450E00)
 * @counterpart 3Dfx-only (Time-Trial glowing ghost car, opcode 0x1C)
 * @summary Draws a 50% additive-blended untextured triangle (SRC_ALPHA, ONE).
 */
void Ign3dfx_DrawTriAdditiveGhost(int32_t x0, int32_t y0,
                                  int32_t x1, int32_t y1,
                                  int32_t x2, int32_t y2, GrColor_t color) {
    GrVertex v0, v1, v2;

    Ign3dfx_SetColorCombine(GR_COLORCOMBINE_CCRGB);
    Ign3dfx_SetBlendAdditive();
    Ign3dfx_SetAlphaSource(GR_ALPHASOURCE_CC_ALPHA);
    Ign3dfx_SetConstantColor(color);

    v0.x = (FxFloat)div256_trunc(x0);
    v0.y = (FxFloat)div256_trunc(y0);
    Ign3dfx_SnapVertexCoord(&v0.x);
    Ign3dfx_SnapVertexCoord(&v0.y);

    v1.x = (FxFloat)div256_trunc(x1);
    v1.y = (FxFloat)div256_trunc(y1);
    Ign3dfx_SnapVertexCoord(&v1.x);
    Ign3dfx_SnapVertexCoord(&v1.y);

    v2.x = (FxFloat)div256_trunc(x2);
    v2.y = (FxFloat)div256_trunc(y2);
    Ign3dfx_SnapVertexCoord(&v2.x);
    Ign3dfx_SnapVertexCoord(&v2.y);

    guDrawTriangleWithClip(&v0, &v1, &v2);
}

/*
 * @original Ign3dfx_DrawTriDarkenShadow (Ign_3dfx.exe @ 0x00450F50)
 * @counterpart 3Dfx-only (multiplicative darkening shadow/skidmark, opcode 0x1D)
 * @summary Draws a multiplicative-darkening untextured triangle
 *          (ZERO, ONE_MINUS_SRC_COLOR -> Dst * (1 - SrcColor)).
 */
void Ign3dfx_DrawTriDarkenShadow(int32_t x0, int32_t y0,
                                 int32_t x1, int32_t y1,
                                 int32_t x2, int32_t y2, GrColor_t color) {
    GrVertex v0, v1, v2;

    Ign3dfx_SetColorCombine(GR_COLORCOMBINE_CCRGB);
    Ign3dfx_SetBlendDarken();
    Ign3dfx_SetAlphaSource(GR_ALPHASOURCE_CC_ALPHA);
    Ign3dfx_SetConstantColor(color);

    v0.x = (FxFloat)div256_trunc(x0);
    v0.y = (FxFloat)div256_trunc(y0);
    Ign3dfx_SnapVertexCoord(&v0.x);
    Ign3dfx_SnapVertexCoord(&v0.y);

    v1.x = (FxFloat)div256_trunc(x1);
    v1.y = (FxFloat)div256_trunc(y1);
    Ign3dfx_SnapVertexCoord(&v1.x);
    Ign3dfx_SnapVertexCoord(&v1.y);

    v2.x = (FxFloat)div256_trunc(x2);
    v2.y = (FxFloat)div256_trunc(y2);
    Ign3dfx_SnapVertexCoord(&v2.x);
    Ign3dfx_SnapVertexCoord(&v2.y);

    guDrawTriangleWithClip(&v0, &v1, &v2);
}

/* Shared helper for perspective-correct textured vertex setup (0x4510C0..0x451BA2) */
static void setup_persp_vert(GrVertex *dst, int32_t x, int32_t y, int32_t z,
                             int32_t u, int32_t v) {
    dst->x = (FxFloat)div256_trunc(x);
    dst->y = (FxFloat)div256_trunc(y);
    dst->oow = (FxFloat)((kOneDouble / (double)z) * kScale256);
    dst->tmuvtx[0].sow = (FxFloat)u * dst->oow * kInv256;
    dst->tmuvtx[0].tow = (FxFloat)v * dst->oow * kInv256;
    Ign3dfx_SnapVertexCoord(&dst->x);
    Ign3dfx_SnapVertexCoord(&dst->y);
}

/* Shared helper for affine textured vertex setup (0x4525D0..0x45308B) */
static void setup_affine_vert(GrVertex *dst, int32_t x, int32_t y,
                              int32_t u, int32_t v) {
    dst->oow = 1.0f;
    dst->x = (FxFloat)div256_trunc(x);
    dst->y = (FxFloat)div256_trunc(y);
    dst->tmuvtx[0].sow = (FxFloat)div256_trunc(u);
    dst->tmuvtx[0].tow = (FxFloat)div256_trunc(v);
    Ign3dfx_SnapVertexCoord(&dst->x);
    Ign3dfx_SnapVertexCoord(&dst->y);
}

/* Missing-texture debug fallback (solid red ITRGB) used in all 11 textured drawers */
static void set_red_fallback(GrVertex *v0, GrVertex *v1, GrVertex *v2) {
    Ign3dfx_SetColorCombine(GR_COLORCOMBINE_ITRGB);
    v0->r = 255.0f; v0->g = 0.0f; v0->b = 0.0f;
    v1->r = 255.0f; v1->g = 0.0f; v1->b = 0.0f;
    v2->r = 255.0f; v2->g = 0.0f; v2->b = 0.0f;
}

/*
 * @original Ign3dfx_DrawTriPerspOpaque (Ign_3dfx.exe @ 0x004510C0)
 * @counterpart Lisa_DrawTexturedTriangle (decomp/src/lisa3d.c)
 * @summary Draws an opaque perspective-correct textured triangle (opcode 0x11).
 */
void Ign3dfx_DrawTriPerspOpaque(int32_t x0, int32_t y0, int32_t z0,
                                int32_t u0, int32_t v0,
                                int32_t x1, int32_t y1, int32_t z1,
                                int32_t u1, int32_t v1,
                                int32_t x2, int32_t y2, int32_t z2,
                                int32_t u2, int32_t v2,
                                GrMipMapId_t tex_id) {
    GrVertex va, vb, vc;

    Ign3dfx_SetBlendOpaque();
    if (tex_id >= 0 && tex_id < 256) {
        Ign3dfx_SetTexSource(tex_id);
        Ign3dfx_SetTexCombine(GR_TEXTURECOMBINE_DECAL);
        Ign3dfx_SetColorCombine(GR_COLORCOMBINE_DECAL_TEXTURE);
    } else {
        set_red_fallback(&va, &vb, &vc);
    }

    setup_persp_vert(&va, x0, y0, z0, u0, v0);
    setup_persp_vert(&vb, x1, y1, z1, u1, v1);
    setup_persp_vert(&vc, x2, y2, z2, u2, v2);
    guDrawTriangleWithClip(&va, &vb, &vc);
}

/*
 * @original Ign3dfx_DrawTriPerspCutout (Ign_3dfx.exe @ 0x00451380)
 * @counterpart Lisa_DrawCutoutTriangle (decomp/src/lisa3d.c)
 * @summary Draws a perspective-correct chromakey-0 cutout triangle (opcode 0x12).
 */
void Ign3dfx_DrawTriPerspCutout(int32_t x0, int32_t y0, int32_t z0,
                                int32_t u0, int32_t v0,
                                int32_t x1, int32_t y1, int32_t z1,
                                int32_t u1, int32_t v1,
                                int32_t x2, int32_t y2, int32_t z2,
                                int32_t u2, int32_t v2,
                                GrMipMapId_t tex_id) {
    GrVertex va, vb, vc;

    if (tex_id >= 0 && tex_id < 256) {
        Ign3dfx_SetBlendOpaque();
        Ign3dfx_SetTexSource(tex_id);
        Ign3dfx_SetTexCombine(GR_TEXTURECOMBINE_DECAL);
        Ign3dfx_SetColorCombine(GR_COLORCOMBINE_DECAL_TEXTURE);
        grChromakeyMode(GR_CHROMAKEY_ENABLE);
        grChromakeyValue(g_ign3dfx_pal_rgb888[0]);
    } else {
        Ign3dfx_SetBlendOpaque();
        set_red_fallback(&va, &vb, &vc);
    }

    setup_persp_vert(&va, x0, y0, z0, u0, v0);
    setup_persp_vert(&vb, x1, y1, z1, u1, v1);
    setup_persp_vert(&vc, x2, y2, z2, u2, v2);
    guDrawTriangleWithClip(&va, &vb, &vc);
    grChromakeyMode(GR_CHROMAKEY_DISABLE);
}

/*
 * @original Ign3dfx_DrawTriPerspTranslucent (Ign_3dfx.exe @ 0x00451630)
 * @counterpart 3Dfx-only (50% translucent water/swamp/glass, opcode 0x13)
 * @summary Draws a perspective-correct 50% alpha (0x7F) textured triangle with
 *          palette-0 chromakey cutout.
 */
void Ign3dfx_DrawTriPerspTranslucent(int32_t x0, int32_t y0, int32_t z0,
                                     int32_t u0, int32_t v0,
                                     int32_t x1, int32_t y1, int32_t z1,
                                     int32_t u1, int32_t v1,
                                     int32_t x2, int32_t y2, int32_t z2,
                                     int32_t u2, int32_t v2,
                                     GrMipMapId_t tex_id) {
    GrVertex va, vb, vc;

    if (tex_id >= 0 && tex_id < 256) {
        Ign3dfx_SetBlendTranslucent();
        Ign3dfx_SetAlphaSource(GR_ALPHASOURCE_CC_ALPHA);
        Ign3dfx_SetConstantColor(0x7F000000u);
        Ign3dfx_SetTexSource(tex_id);
        Ign3dfx_SetTexCombine(GR_TEXTURECOMBINE_DECAL);
        Ign3dfx_SetColorCombine(GR_COLORCOMBINE_DECAL_TEXTURE);
        grChromakeyMode(GR_CHROMAKEY_ENABLE);
        grChromakeyValue(g_ign3dfx_pal_rgb888[0]);
    } else {
        set_red_fallback(&va, &vb, &vc);
    }

    setup_persp_vert(&va, x0, y0, z0, u0, v0);
    setup_persp_vert(&vb, x1, y1, z1, u1, v1);
    setup_persp_vert(&vc, x2, y2, z2, u2, v2);
    guDrawTriangleWithClip(&va, &vb, &vc);
    grChromakeyMode(GR_CHROMAKEY_DISABLE);
}

/*
 * @original Ign3dfx_DrawTriPerspAdditive (Ign_3dfx.exe @ 0x004518F0)
 * @counterpart 3Dfx-only (additive glowing track lamps/lava/neon, opcode 0x18)
 * @summary Draws a perspective-correct additive (alpha 0x4F, SRC_ALPHA/ONE)
 *          textured triangle with palette-0 chromakey cutout.
 */
void Ign3dfx_DrawTriPerspAdditive(int32_t x0, int32_t y0, int32_t z0,
                                  int32_t u0, int32_t v0,
                                  int32_t x1, int32_t y1, int32_t z1,
                                  int32_t u1, int32_t v1,
                                  int32_t x2, int32_t y2, int32_t z2,
                                  int32_t u2, int32_t v2,
                                  GrMipMapId_t tex_id) {
    GrVertex va, vb, vc;

    if (tex_id >= 0 && tex_id < 256) {
        Ign3dfx_SetBlendAdditive();
        Ign3dfx_SetAlphaSource(GR_ALPHASOURCE_CC_ALPHA);
        Ign3dfx_SetConstantColor(0x4F000000u);
        Ign3dfx_SetTexSource(tex_id);
        Ign3dfx_SetTexCombine(GR_TEXTURECOMBINE_DECAL);
        Ign3dfx_SetColorCombine(GR_COLORCOMBINE_DECAL_TEXTURE);
        grChromakeyMode(GR_CHROMAKEY_ENABLE);
        grChromakeyValue(g_ign3dfx_pal_rgb888[0]);
    } else {
        set_red_fallback(&va, &vb, &vc);
    }

    setup_persp_vert(&va, x0, y0, z0, u0, v0);
    setup_persp_vert(&vb, x1, y1, z1, u1, v1);
    setup_persp_vert(&vc, x2, y2, z2, u2, v2);
    guDrawTriangleWithClip(&va, &vb, &vc);
    grChromakeyMode(GR_CHROMAKEY_DISABLE);
}

/* Shared quad emitter for the three billboard drawers (0x451BB0, 0x451F10, 0x452270) */
static void emit_billboard_quad(const Ign3dfxBillboardDesc *desc,
                                const Ign3dfxBillboardScale *scale,
                                int32_t cx_fp8, int32_t cy_fp8,
                                GrVertex *v0, GrVertex *v1,
                                GrVertex *v2, GrVertex *v3) {
    int32_t hx = (desc->half_u >> 8) * (scale->sx >> 8);
    int32_t hy = (desc->half_v >> 8) * (scale->sy >> 8);

    FxFloat x_left  = (FxFloat)div256_trunc(cx_fp8 - hx);
    FxFloat y_top   = (FxFloat)div256_trunc(cy_fp8 - hy);
    FxFloat x_right = (FxFloat)div256_trunc(cx_fp8 + hx);
    FxFloat y_bot   = (FxFloat)div256_trunc(cy_fp8 + hy);

    FxFloat su0 = (FxFloat)div256_trunc(desc->u0);
    FxFloat sv0 = (FxFloat)div256_trunc(desc->v0);
    FxFloat su1 = (FxFloat)div256_trunc(desc->u1);
    FxFloat sv1 = (FxFloat)div256_trunc(desc->v1);

    v0->x = x_left;  v0->y = y_top; v0->oow = 1.0f;
    v0->tmuvtx[0].sow = su0; v0->tmuvtx[0].tow = sv0;
    Ign3dfx_SnapVertexCoord(&v0->x);
    Ign3dfx_SnapVertexCoord(&v0->y);

    v1->x = x_right; v1->y = y_top; v1->oow = 1.0f;
    v1->tmuvtx[0].sow = su1; v1->tmuvtx[0].tow = sv0;
    Ign3dfx_SnapVertexCoord(&v1->x);
    Ign3dfx_SnapVertexCoord(&v1->y);

    v2->x = x_left;  v2->y = y_bot; v2->oow = 1.0f;
    v2->tmuvtx[0].sow = su0; v2->tmuvtx[0].tow = sv1;
    Ign3dfx_SnapVertexCoord(&v2->x);
    Ign3dfx_SnapVertexCoord(&v2->y);

    v3->x = x_right; v3->y = y_bot; v3->oow = 1.0f;
    v3->tmuvtx[0].sow = su1; v3->tmuvtx[0].tow = sv1;
    Ign3dfx_SnapVertexCoord(&v3->x);
    Ign3dfx_SnapVertexCoord(&v3->y);

    guDrawTriangleWithClip(v0, v2, v3);
    guDrawTriangleWithClip(v0, v1, v3);
    grChromakeyMode(GR_CHROMAKEY_DISABLE);
}

/*
 * @original Ign3dfx_DrawBillboardTranslucent (Ign_3dfx.exe @ 0x00451BB0)
 * @counterpart Lisa_DrawSpriteQuad (decomp/src/lisa3d.c)
 * @summary Draws a translucent alpha-blended sprite billboard (opcode 0x07)
 *          using per-sprite alpha (desc->alpha << 24) and palette-0 chromakey.
 */
void Ign3dfx_DrawBillboardTranslucent(const Ign3dfxBillboardDesc *desc,
                                      const Ign3dfxBillboardScale *scale,
                                      int32_t cx_fp8, int32_t cy_fp8) {
    GrVertex v0, v1, v2, v3;

    if (desc->tex_id >= 0 && desc->tex_id < 256) {
        Ign3dfx_SetBlendTranslucent();
        Ign3dfx_SetAlphaSource(GR_ALPHASOURCE_CC_ALPHA);
        Ign3dfx_SetConstantColor((GrColor_t)((uint32_t)desc->alpha << 24));
        Ign3dfx_SetTexSource((GrMipMapId_t)desc->tex_id);
        Ign3dfx_SetTexCombine(GR_TEXTURECOMBINE_DECAL);
        Ign3dfx_SetColorCombine(GR_COLORCOMBINE_DECAL_TEXTURE);
        grChromakeyMode(GR_CHROMAKEY_ENABLE);
        grChromakeyValue(g_ign3dfx_pal_rgb888[0]);
    } else {
        set_red_fallback(&v0, &v1, &v2);
    }

    emit_billboard_quad(desc, scale, cx_fp8, cy_fp8, &v0, &v1, &v2, &v3);
}

/*
 * @original Ign3dfx_DrawBillboardAdditive (Ign_3dfx.exe @ 0x00451F10)
 * @counterpart 3Dfx-only (additive sparks/lights/smoke/explosions/snow, opcode 0x1A)
 * @summary Draws an additive-blended sprite billboard (SRC_ALPHA, ONE) using
 *          per-sprite alpha (desc->alpha << 24) and palette-0 chromakey.
 */
void Ign3dfx_DrawBillboardAdditive(const Ign3dfxBillboardDesc *desc,
                                   const Ign3dfxBillboardScale *scale,
                                   int32_t cx_fp8, int32_t cy_fp8) {
    GrVertex v0, v1, v2, v3;

    if (desc->tex_id >= 0 && desc->tex_id < 256) {
        Ign3dfx_SetBlendAdditive();
        Ign3dfx_SetAlphaSource(GR_ALPHASOURCE_CC_ALPHA);
        Ign3dfx_SetConstantColor((GrColor_t)((uint32_t)desc->alpha << 24));
        Ign3dfx_SetTexSource((GrMipMapId_t)desc->tex_id);
        Ign3dfx_SetTexCombine(GR_TEXTURECOMBINE_DECAL);
        Ign3dfx_SetColorCombine(GR_COLORCOMBINE_DECAL_TEXTURE);
        grChromakeyMode(GR_CHROMAKEY_ENABLE);
        grChromakeyValue(g_ign3dfx_pal_rgb888[0]);
    } else {
        set_red_fallback(&v0, &v1, &v2);
    }

    emit_billboard_quad(desc, scale, cx_fp8, cy_fp8, &v0, &v1, &v2, &v3);
}

/*
 * @original Ign3dfx_DrawBillboardDarken (Ign_3dfx.exe @ 0x00452270)
 * @counterpart 3Dfx-only (multiplicative darkening smoke/soot, opcode 0x1B)
 * @summary Draws a multiplicative-darkening sprite billboard
 *          (ZERO, ONE_MINUS_SRC_COLOR) with palette-0 chromakey.
 */
void Ign3dfx_DrawBillboardDarken(const Ign3dfxBillboardDesc *desc,
                                 const Ign3dfxBillboardScale *scale,
                                 int32_t cx_fp8, int32_t cy_fp8) {
    GrVertex v0, v1, v2, v3;

    if (desc->tex_id >= 0 && desc->tex_id < 256) {
        Ign3dfx_SetBlendDarken();
        Ign3dfx_SetAlphaSource(GR_ALPHASOURCE_CC_ALPHA);
        Ign3dfx_SetConstantColor((GrColor_t)((uint32_t)desc->alpha << 24));
        Ign3dfx_SetTexSource((GrMipMapId_t)desc->tex_id);
        Ign3dfx_SetTexCombine(GR_TEXTURECOMBINE_DECAL);
        Ign3dfx_SetColorCombine(GR_COLORCOMBINE_DECAL_TEXTURE);
        grChromakeyMode(GR_CHROMAKEY_ENABLE);
        grChromakeyValue(g_ign3dfx_pal_rgb888[0]);
    } else {
        set_red_fallback(&v0, &v1, &v2);
    }

    emit_billboard_quad(desc, scale, cx_fp8, cy_fp8, &v0, &v1, &v2, &v3);
}

/*
 * @original Ign3dfx_DrawTriAffineOpaque (Ign_3dfx.exe @ 0x004525D0)
 * @counterpart 3Dfx-only (TEST.PFM menu / affine opaque triangle, opcode 0x75)
 * @summary Draws an opaque affine textured triangle (oow = 1.0f).
 */
void Ign3dfx_DrawTriAffineOpaque(int32_t x0, int32_t y0, int32_t z0,
                                 int32_t u0, int32_t v0,
                                 int32_t x1, int32_t y1, int32_t z1,
                                 int32_t u1, int32_t v1,
                                 int32_t x2, int32_t y2, int32_t z2,
                                 int32_t u2, int32_t v2,
                                 GrMipMapId_t tex_id) {
    GrVertex va, vb, vc;

    (void)z0; (void)z1; (void)z2;
    Ign3dfx_SetBlendOpaque();
    if (tex_id >= 0 && tex_id < 256) {
        Ign3dfx_SetTexSource(tex_id);
        Ign3dfx_SetTexCombine(GR_TEXTURECOMBINE_DECAL);
        Ign3dfx_SetColorCombine(GR_COLORCOMBINE_DECAL_TEXTURE);
    } else {
        set_red_fallback(&va, &vb, &vc);
    }

    setup_affine_vert(&va, x0, y0, u0, v0);
    setup_affine_vert(&vb, x1, y1, u1, v1);
    setup_affine_vert(&vc, x2, y2, u2, v2);
    guDrawTriangleWithClip(&va, &vb, &vc);
}

/*
 * @original Ign3dfx_DrawTriAffineCutout (Ign_3dfx.exe @ 0x00452860)
 * @counterpart 3Dfx-only (TEST.PFM menu / affine cutout triangle, opcode 0x76)
 * @summary Draws an affine chromakey-0 cutout textured triangle (oow = 1.0f).
 */
void Ign3dfx_DrawTriAffineCutout(int32_t x0, int32_t y0, int32_t z0,
                                 int32_t u0, int32_t v0,
                                 int32_t x1, int32_t y1, int32_t z1,
                                 int32_t u1, int32_t v1,
                                 int32_t x2, int32_t y2, int32_t z2,
                                 int32_t u2, int32_t v2,
                                 GrMipMapId_t tex_id) {
    GrVertex va, vb, vc;

    (void)z0; (void)z1; (void)z2;
    if (tex_id >= 0 && tex_id < 256) {
        Ign3dfx_SetBlendOpaque();
        Ign3dfx_SetTexSource(tex_id);
        Ign3dfx_SetTexCombine(GR_TEXTURECOMBINE_DECAL);
        Ign3dfx_SetColorCombine(GR_COLORCOMBINE_DECAL_TEXTURE);
        grChromakeyMode(GR_CHROMAKEY_ENABLE);
        grChromakeyValue(g_ign3dfx_pal_rgb888[0]);
    } else {
        Ign3dfx_SetBlendOpaque();
        set_red_fallback(&va, &vb, &vc);
    }

    setup_affine_vert(&va, x0, y0, u0, v0);
    setup_affine_vert(&vb, x1, y1, u1, v1);
    setup_affine_vert(&vc, x2, y2, u2, v2);
    guDrawTriangleWithClip(&va, &vb, &vc);
    grChromakeyMode(GR_CHROMAKEY_DISABLE);
}

/*
 * @original Ign3dfx_DrawTriAffineTranslucent (Ign_3dfx.exe @ 0x00452B10)
 * @counterpart 3Dfx-only (TEST.PFM menu / affine translucent triangle, opcode 0x77)
 * @summary Draws an affine 50% alpha (0x7F) textured triangle with chromakey-0.
 */
void Ign3dfx_DrawTriAffineTranslucent(int32_t x0, int32_t y0, int32_t z0,
                                      int32_t u0, int32_t v0,
                                      int32_t x1, int32_t y1, int32_t z1,
                                      int32_t u1, int32_t v1,
                                      int32_t x2, int32_t y2, int32_t z2,
                                      int32_t u2, int32_t v2,
                                      GrMipMapId_t tex_id) {
    GrVertex va, vb, vc;

    (void)z0; (void)z1; (void)z2;
    if (tex_id >= 0 && tex_id < 256) {
        Ign3dfx_SetBlendTranslucent();
        Ign3dfx_SetAlphaSource(GR_ALPHASOURCE_CC_ALPHA);
        Ign3dfx_SetConstantColor(0x7F000000u);
        Ign3dfx_SetTexSource(tex_id);
        Ign3dfx_SetTexCombine(GR_TEXTURECOMBINE_DECAL);
        Ign3dfx_SetColorCombine(GR_COLORCOMBINE_DECAL_TEXTURE);
        grChromakeyMode(GR_CHROMAKEY_ENABLE);
        grChromakeyValue(g_ign3dfx_pal_rgb888[0]);
    } else {
        set_red_fallback(&va, &vb, &vc);
    }

    setup_affine_vert(&va, x0, y0, u0, v0);
    setup_affine_vert(&vb, x1, y1, u1, v1);
    setup_affine_vert(&vc, x2, y2, u2, v2);
    guDrawTriangleWithClip(&va, &vb, &vc);
    grChromakeyMode(GR_CHROMAKEY_DISABLE);
}

/*
 * @original Ign3dfx_DrawTriAffineAdditive (Ign_3dfx.exe @ 0x00452DD0)
 * @counterpart 3Dfx-only (TEST.PFM menu / affine additive light, opcode 0x7C)
 * @summary Draws an affine additive (alpha 0x3F, SRC_ALPHA/ONE) textured
 *          triangle with palette-0 chromakey cutout.
 */
void Ign3dfx_DrawTriAffineAdditive(int32_t x0, int32_t y0, int32_t z0,
                                   int32_t u0, int32_t v0,
                                   int32_t x1, int32_t y1, int32_t z1,
                                   int32_t u1, int32_t v1,
                                   int32_t x2, int32_t y2, int32_t z2,
                                   int32_t u2, int32_t v2,
                                   GrMipMapId_t tex_id) {
    GrVertex va, vb, vc;

    (void)z0; (void)z1; (void)z2;
    if (tex_id >= 0 && tex_id < 256) {
        Ign3dfx_SetBlendAdditive();
        Ign3dfx_SetAlphaSource(GR_ALPHASOURCE_CC_ALPHA);
        Ign3dfx_SetConstantColor(0x3F000000u);
        Ign3dfx_SetTexSource(tex_id);
        Ign3dfx_SetTexCombine(GR_TEXTURECOMBINE_DECAL);
        Ign3dfx_SetColorCombine(GR_COLORCOMBINE_DECAL_TEXTURE);
        grChromakeyMode(GR_CHROMAKEY_ENABLE);
        grChromakeyValue(g_ign3dfx_pal_rgb888[0]);
    } else {
        set_red_fallback(&va, &vb, &vc);
    }

    setup_affine_vert(&va, x0, y0, u0, v0);
    setup_affine_vert(&vb, x1, y1, u1, v1);
    setup_affine_vert(&vc, x2, y2, u2, v2);
    guDrawTriangleWithClip(&va, &vb, &vc);
    grChromakeyMode(GR_CHROMAKEY_DISABLE);
}
