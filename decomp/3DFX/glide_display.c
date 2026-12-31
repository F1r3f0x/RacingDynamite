/*
 * Decompiled Glide 2.x display, LFB 2D presentation, HUD blitter, and palette
 * management functions from Ignition 3Dfx Release 3 (Ign_3dfx.exe, 1998-12-29).
 */
#include "ign_3dfx.h"

#include <string.h>

/* Global display and palette tables */
uint16_t g_ign3dfx_pal_rgb565[256];      /* VA 0x0061E520 */
uint32_t g_ign3dfx_pal_rgb888[256];      /* VA 0x0061E720 */
uint32_t g_ign3dfx_pal_rgba8888[256];    /* VA 0x0061E120 */
uint8_t  g_ign3dfx_pal_rgb332[256];      /* VA 0x0061E020 */
int32_t  g_ign3dfx_board_kind = 1;       /* VA 0x0061EB20 */
int32_t  g_ign3dfx_glide_inited = 0;     /* VA 0x004F68EC */
int32_t  g_ign3dfx_screen_w = 640;       /* VA 0x0048EB38 */
int32_t  g_ign3dfx_screen_h = 480;       /* VA 0x0048EB3C */

/*
 * @original Ign3dfx_InitDisplay (Ign_3dfx.exe @ 0x0045863C..0x00458719)
 * @counterpart Platform_InitDirectDraw (decomp/src/platform.c)
 * @summary Initializes Glide 2.x at 640x480 ARGB upper-left with 2 color buffers,
 *          disables hardware Z-buffer and backface culling (Lisa3D painter's order),
 *          and classifies Voodoo/Voodoo2/Rush hardware in g_ign3dfx_board_kind.
 */
int32_t Ign3dfx_InitDisplay(void) {
    GrHwConfiguration hwconfig;

    if (g_ign3dfx_glide_inited == 0) {
        grGlideInit();
        if (!grSstQueryHardware(&hwconfig)) {
            return 0;
        }
        if (hwconfig.SSTs[0].type == GR_SSTTYPE_VOODOO) {
            /* [esp+0x0C] is VoodooConfig.fbiRev; rev 1 -> board_kind 0, else 1 */
            g_ign3dfx_board_kind = (hwconfig.SSTs[0].fbiRev != 1) ? 1 : 0;
        } else if (hwconfig.SSTs[0].type == GR_SSTTYPE_SST96) {
            g_ign3dfx_board_kind = IGN3DFX_BOARD_VOODOO2;
        }
        grSstSelect(0);
    }

    g_ign3dfx_glide_inited = 1;
    if (!grSstWinOpen(0,
                      GR_RESOLUTION_640x480,
                      GR_REFRESH_60Hz,
                      GR_COLORFORMAT_ARGB,
                      GR_ORIGIN_UPPER_LEFT,
                      2,
                      0)) {
        grGlideShutdown();
        return 0;
    }

    grRenderBuffer(GR_BUFFER_BACKBUFFER);
    grDepthBufferMode(GR_DEPTHBUFFER_DISABLE);
    grDepthMask(FXFALSE);
    grDepthBufferFunction(GR_CMP_ALWAYS);
    grCullMode(GR_CULL_DISABLE);
    return 1;
}

/*
 * @original Ign3dfx_ClearBothBuffers (Ign_3dfx.exe @ 0x00458720)
 * @counterpart 3Dfx-only
 * @summary Clears and swaps both front and back Glide buffers, then sets the
 *          full-screen clip window (0, 0, g_ign3dfx_screen_w, g_ign3dfx_screen_h).
 */
int32_t Ign3dfx_ClearBothBuffers(void) {
    grBufferClear(0, 0xFFu, 0xFFFFu);
    grBufferSwap(0);
    grBufferClear(0, 0xFFu, 0xFFFFu);
    grBufferSwap(0);
    grClipWindow(0u, 0u, (FxU32)g_ign3dfx_screen_w, (FxU32)g_ign3dfx_screen_h);
    return 1;
}

/*
 * @original Ign3dfx_ShutdownDisplay (Ign_3dfx.exe @ 0x00458770)
 * @counterpart Platform_ShutdownDirectDraw (decomp/src/platform.c)
 * @summary Closes the Glide SST window.
 */
int32_t Ign3dfx_ShutdownDisplay(void) {
    grSstWinClose();
    return 1;
}

/*
 * @original Ign3dfx_BlitHudSpriteLfb (Ign_3dfx.exe @ 0x00458780)
 * @counterpart DirectDraw surface blitter (decomp/src/platform.c)
 * @summary Blits 8-bit HUD/overlay sprites onto the locked RGB565 Glide backbuffer
 *          LFB. When aligned and width is a multiple of 160, translates non-zero
 *          palette indices through g_ign3dfx_pal_rgb565 (skipping index 0).
 */
int32_t Ign3dfx_BlitHudSpriteLfb(const uint8_t *src, int32_t src_pitch,
                                 int32_t src_x, int32_t src_y,
                                 int32_t width, int32_t height,
                                 Ign3dfxSurface *dst,
                                 int32_t dst_x, int32_t dst_y) {
    int32_t prev_lock_mode;
    const uint8_t *src_ptr;
    uint8_t *dst_ptr;

    if (!dst || dst->active == 0) {
        return 0;
    }

    prev_lock_mode = dst->lock_mode;
    if (prev_lock_mode == 0) {
        if (!Ign3dfx_LockLfb(dst, 3)) {
            return 0;
        }
    } else if (prev_lock_mode == 1) {
        if (!Ign3dfx_UnlockLfb(dst)) {
            return 0;
        }
        if (!Ign3dfx_LockLfb(dst, 3)) {
            return 0;
        }
    }

    src_ptr = src + (size_t)(src_y * src_pitch + src_x);
    dst_ptr = (uint8_t *)dst->back_ptr + (size_t)((dst_y * dst->stride + dst_x) * 2);

    if ((((uintptr_t)src_ptr & 3u) == 0u) && ((src_pitch & 3) == 0) &&
        ((width % 160) == 0)) {
        int32_t blocks = width / 160;
        int32_t src_step = src_pitch - width;
        int32_t dst_step = dst->stride - width * 2;
        int32_t row;

        for (row = 0; row < height; ++row) {
            int32_t b;
            for (b = 0; b < blocks; ++b) {
                int32_t col;
                for (col = 0; col < 160; ++col) {
                    uint8_t px = *src_ptr++;
                    if (px != 0u) {
                        uint16_t rgb565 = g_ign3dfx_pal_rgb565[px];
                        *(uint16_t *)dst_ptr = rgb565;
                    }
                    dst_ptr += 2;
                }
            }
            src_ptr += src_step;
            dst_ptr += dst_step;
        }
    } else if (height > 0) {
        int32_t row;
        for (row = 0; row < height; ++row) {
            memcpy(dst_ptr, src_ptr, (size_t)width);
            src_ptr += src_pitch;
            dst_ptr += dst->stride * 2;
        }
    }

    if (prev_lock_mode != dst->lock_mode) {
        if (prev_lock_mode == 0) {
            if (!Ign3dfx_UnlockLfb(dst)) {
                return 0;
            }
        } else {
            if (!Ign3dfx_UnlockLfb(dst)) {
                return 0;
            }
            if (!Ign3dfx_LockLfb(dst, prev_lock_mode)) {
                return 0;
            }
        }
    }

    return 1;
}

/*
 * @original Ign3dfx_ClearSurfaceLfb (Ign_3dfx.exe @ 0x00458970)
 * @counterpart 3Dfx-only
 * @summary Clears a Glide LFB surface to zero using 32-bit stores and restores
 *          the caller's prior lock state.
 */
int32_t Ign3dfx_ClearSurfaceLfb(Ign3dfxSurface *surf) {
    int32_t prev_lock_mode;
    uint32_t *base;
    int32_t y;

    if (!surf || surf->active == 0) {
        return 0;
    }

    prev_lock_mode = surf->lock_mode;
    if (prev_lock_mode == 0) {
        if (!Ign3dfx_LockLfb(surf, 3)) {
            return 0;
        }
    } else if (prev_lock_mode == 1) {
        if (!Ign3dfx_UnlockLfb(surf)) {
            return 0;
        }
        if (!Ign3dfx_LockLfb(surf, 3)) {
            return 0;
        }
    }

    base = (uint32_t *)surf->back_ptr;
    for (y = 0; y < surf->height; ++y) {
        int32_t x;
        for (x = 0; x < surf->width; ++x) {
            base[y * surf->stride + x] = 0u;
        }
    }

    if (prev_lock_mode != surf->lock_mode) {
        if (prev_lock_mode == 0) {
            if (!Ign3dfx_UnlockLfb(surf)) {
                return 0;
            }
        } else {
            if (!Ign3dfx_UnlockLfb(surf)) {
                return 0;
            }
            if (!Ign3dfx_LockLfb(surf, prev_lock_mode)) {
                return 0;
            }
        }
    }

    return 1;
}

/*
 * @original Ign3dfx_SwapBuffers (Ign_3dfx.exe @ 0x00458A30)
 * @counterpart DirectDraw Flip (decomp/src/platform.c)
 * @summary Waits for SST idle and swaps buffers with vertical sync interval 1.
 */
int32_t Ign3dfx_SwapBuffers(void) {
    grSstIdle();
    grBufferSwap(1);
    return 1;
}

/*
 * @original Ign3dfx_GetBytesPerPixel (Ign_3dfx.exe @ 0x00458A50)
 * @counterpart 3Dfx-only
 * @summary Returns 2 (16-bit RGB565 LFB pixel format).
 */
int32_t Ign3dfx_GetBytesPerPixel(void) {
    return 2;
}

/*
 * @original Ign3dfx_LockLfb (Ign_3dfx.exe @ 0x00458A60)
 * @counterpart 3Dfx-only
 * @summary Locks the Glide frontbuffer (mode 1, read-only) or backbuffer
 *          (mode 3, write-only) in RGB565 upper-left format.
 */
int32_t Ign3dfx_LockLfb(Ign3dfxSurface *surf, int32_t mode) {
    GrLfbInfo_t info;

    info.size = (FxI32)sizeof(GrLfbInfo_t);
    if (!surf || surf->active == 0) {
        return 0;
    }

    if (surf->locked == 1) {
        if (surf->lock_mode == mode) {
            return 1;
        }
        if (surf->lock_mode == 1) {
            grLfbUnlock(GR_LFB_READ_ONLY, GR_BUFFER_FRONTBUFFER);
        } else if (surf->lock_mode == 3) {
            grLfbUnlock(GR_LFB_WRITE_ONLY, GR_BUFFER_BACKBUFFER);
        } else {
            return 0;
        }
        surf->lock_mode = 0;
    }

    if (mode == 1) {
        if (!grLfbLock(GR_LFB_READ_ONLY, GR_BUFFER_BACKBUFFER,
                       GR_LFBWRITEMODE_565, GR_ORIGIN_UPPER_LEFT, FXFALSE, &info)) {
            return 0;
        }
        surf->back_ptr = NULL;
        surf->front_ptr = info.lfbPtr;
    } else if (mode == 2) {
        return 2;
    } else if (mode == 3) {
        if (!grLfbLock(GR_LFB_WRITE_ONLY, GR_BUFFER_BACKBUFFER,
                       GR_LFBWRITEMODE_565, GR_ORIGIN_UPPER_LEFT, FXFALSE, &info)) {
            return 0;
        }
        surf->front_ptr = NULL;
        surf->back_ptr = info.lfbPtr;
    } else {
        return 0;
    }

    surf->lock_mode = mode;
    surf->stride = (int32_t)info.strideInBytes;
    surf->locked = 1;
    return 1;
}

/*
 * @original Ign3dfx_UnlockLfb (Ign_3dfx.exe @ 0x00458B50)
 * @counterpart 3Dfx-only
 * @summary Unlocks a previously locked Glide LFB surface.
 */
int32_t Ign3dfx_UnlockLfb(Ign3dfxSurface *surf) {
    if (!surf || surf->active == 0) {
        return 0;
    }
    if (surf->locked == 0) {
        return 1;
    }

    if (surf->lock_mode == 1) {
        grLfbUnlock(GR_LFB_READ_ONLY, GR_BUFFER_BACKBUFFER);
    } else if (surf->lock_mode == 3) {
        grLfbUnlock(GR_LFB_WRITE_ONLY, GR_BUFFER_BACKBUFFER);
    } else {
        return 0;
    }

    surf->locked = 0;
    surf->lock_mode = 0;
    return 1;
}

/*
 * @original Ign3dfx_SetPalette (Ign_3dfx.exe @ 0x00458BA0)
 * @counterpart DirectDraw SetEntries (decomp/src/platform.c)
 * @summary Converts a 256-entry 8-bit RGB palette into:
 *            - g_ign3dfx_pal_rgb565  (VA 0x61E520, RGB565 for LFB blits),
 *            - g_ign3dfx_pal_rgb888  (VA 0x61E720, 0x00RRGGBB for P_8 TMU table),
 *            - g_ign3dfx_pal_rgba8888 (VA 0x61E120, 0xRRGGBBFF),
 *          and downloads g_ign3dfx_pal_rgb888 to GR_TMU0 via grTexDownloadTable.
 */
int32_t Ign3dfx_SetPalette(const uint8_t *rgb768) {
    if (rgb768 != NULL) {
        int32_t i;
        for (i = 0; i < 256; ++i) {
            uint32_t r = rgb768[i * 3 + 0];
            uint32_t g = rgb768[i * 3 + 1];
            uint32_t b = rgb768[i * 3 + 2];

            uint32_t rgb565 = ((((r & 0xF8u) << 5) + ((g << 3) & 0x1FFCu)) << 3) + (b >> 3);
            g_ign3dfx_pal_rgb565[i] = (uint16_t)rgb565;

            uint32_t rgb888 = (r << 16) | (g << 8) | b;
            g_ign3dfx_pal_rgb888[i] = rgb888;
            g_ign3dfx_pal_rgba8888[i] = (rgb888 << 8) | 0xFFu;
        }
    }

    grTexDownloadTable(GR_TMU0, GR_TEXTABLE_PALETTE, g_ign3dfx_pal_rgb888);
    return 1;
}

/*
 * @original Ign3dfx_PresentMenu320x200Lfb (Ign_3dfx.exe @ 0x00404EF0..0x00404F74)
 * @counterpart Menu framebuffer presenter (decomp/src/menu.c)
 * @summary Locks the 640x480 backbuffer LFB and 2x2 pixel-doubles a 320x200
 *          8-bit indexed menu buffer through g_ign3dfx_pal_rgb565 into the top
 *          640x400 region of the Glide backbuffer.
 */
void Ign3dfx_PresentMenu320x200Lfb(const uint8_t *src_320x200) {
    GrLfbInfo_t info;
    uint8_t *dst_row;
    const uint8_t *src_ptr;
    uint32_t stride;
    int32_t y;

    info.size = (FxI32)sizeof(GrLfbInfo_t);
    grLfbLock(GR_LFB_WRITE_ONLY, GR_BUFFER_BACKBUFFER,
              GR_LFBWRITEMODE_565, GR_ORIGIN_UPPER_LEFT, FXFALSE, &info);

    stride = info.strideInBytes;
    dst_row = (uint8_t *)info.lfbPtr;
    src_ptr = src_320x200;

    for (y = 0; y < 200; ++y) {
        uint16_t *row0 = (uint16_t *)dst_row;
        uint16_t *row1 = (uint16_t *)(dst_row + stride);
        int32_t x;
        for (x = 0; x < 320; ++x) {
            uint16_t px = g_ign3dfx_pal_rgb565[*src_ptr++];
            row0[x * 2 + 0] = px;
            row0[x * 2 + 1] = px;
            row1[x * 2 + 0] = px;
            row1[x * 2 + 1] = px;
        }
        dst_row += stride * 2u;
    }

    grLfbUnlock(GR_LFB_WRITE_ONLY, GR_BUFFER_BACKBUFFER);
}

/*
 * @original Ign3dfx_WaitVRetrace (Ign_3dfx.exe @ 0x00405E76)
 * @counterpart 3Dfx-only
 * @summary Spins until grSstVRetraceOn() reports vertical retrace.
 */
void Ign3dfx_WaitVRetrace(void) {
    while (!grSstVRetraceOn()) {
    }
}

/*
 * @original Ign3dfx_LockMenuLfb (Ign_3dfx.exe @ 0x004065A0)
 * @counterpart 3Dfx-only
 * @summary Locks the backbuffer LFB for direct 16-bit menu writes and returns
 *          both the base pointer and pixel stride (strideInBytes >> 1).
 */
void Ign3dfx_LockMenuLfb(void **out_ptr, uint32_t *out_stride_px) {
    GrLfbInfo_t info;

    info.size = (FxI32)sizeof(GrLfbInfo_t);
    grLfbLock(GR_LFB_WRITE_ONLY, GR_BUFFER_BACKBUFFER,
              GR_LFBWRITEMODE_565, GR_ORIGIN_UPPER_LEFT, FXFALSE, &info);
    if (out_ptr) {
        *out_ptr = info.lfbPtr;
    }
    if (out_stride_px) {
        *out_stride_px = info.strideInBytes >> 1;
    }
}

/*
 * @original Ign3dfx_UnlockMenuLfb (Ign_3dfx.exe @ 0x004065E0)
 * @counterpart 3Dfx-only
 * @summary Unlocks the backbuffer LFB locked by Ign3dfx_LockMenuLfb.
 */
void Ign3dfx_UnlockMenuLfb(void) {
    grLfbUnlock(GR_LFB_WRITE_ONLY, GR_BUFFER_BACKBUFFER);
}

/*
 * @original Ign3dfx_ClearLoadingBuffers (Ign_3dfx.exe @ 0x0040E960)
 * @counterpart Menu loading transition (decomp/src/menu.c)
 * @summary Clears front and back Glide buffers to black (alpha 0xFF, depth 0).
 */
void Ign3dfx_ClearLoadingBuffers(void) {
    grBufferClear(0u, 0xFFu, 0u);
    grBufferSwap(0);
    grBufferClear(0u, 0xFFu, 0u);
}

/*
 * @original Ign3dfx_LockScreenshotLfb (Ign_3dfx.exe @ 0x00445160)
 * @counterpart 3Dfx-only
 * @summary Locks the backbuffer LFB for 16-bit RGB565 surface access, returning
 *          base pointer and 16-bit pixel stride (strideInBytes >> 1).
 */
void Ign3dfx_LockScreenshotLfb(void **out_ptr, uint32_t *out_stride_px) {
    GrLfbInfo_t info;

    info.size = (FxI32)sizeof(GrLfbInfo_t);
    grLfbLock(GR_LFB_WRITE_ONLY, GR_BUFFER_BACKBUFFER,
              GR_LFBWRITEMODE_565, GR_ORIGIN_UPPER_LEFT, FXFALSE, &info);
    if (out_ptr) {
        *out_ptr = info.lfbPtr;
    }
    if (out_stride_px) {
        *out_stride_px = info.strideInBytes >> 1;
    }
}

/*
 * @original Ign3dfx_LockOverlayLfb (Ign_3dfx.exe @ 0x004549F0)
 * @counterpart 3Dfx-only
 * @summary Saves the active 2D framebuffer pointer, locks the Glide backbuffer
 *          LFB, and exposes its base pointer and byte stride.
 */
void Ign3dfx_LockOverlayLfb(void **prev_ptr, void **cur_ptr,
                            uint32_t *stride_bytes) {
    GrLfbInfo_t info;

    info.size = (FxI32)sizeof(GrLfbInfo_t);
    grLfbLock(GR_LFB_WRITE_ONLY, GR_BUFFER_BACKBUFFER,
              GR_LFBWRITEMODE_565, GR_ORIGIN_UPPER_LEFT, FXFALSE, &info);
    if (prev_ptr && cur_ptr) {
        *prev_ptr = *cur_ptr;
        *cur_ptr = info.lfbPtr;
    }
    if (stride_bytes) {
        *stride_bytes = info.strideInBytes;
    }
}

/*
 * @original Ign3dfx_UnlockOverlayLfb (Ign_3dfx.exe @ 0x00454A40)
 * @counterpart 3Dfx-only
 * @summary Unlocks the Glide backbuffer LFB and restores the saved 2D pointer.
 */
void Ign3dfx_UnlockOverlayLfb(void *prev_ptr, void **cur_ptr) {
    grLfbUnlock(GR_LFB_WRITE_ONLY, GR_BUFFER_BACKBUFFER);
    if (cur_ptr) {
        *cur_ptr = prev_ptr;
    }
}
