/*
 * Decompiled Glide 2.x TMU texture upload and .TFX sub-tile patching functions
 * from Ignition 3Dfx Release 3 (Ign_3dfx.exe, 1998-12-29).
 */
#include "ign_3dfx.h"

#include <stddef.h>
#include <stdint.h>

uint8_t  g_ign3dfx_rush_scratch[65536];  /* VA 0x004E25C0 */
uint32_t g_ign3dfx_tmu_free_bytes = 0x200000u; /* VA 0x004A24FC */

/*
 * Menu 3D backdrop texture table at VA 0x0046F498 (8 x 50-byte entries):
 *   [0] "baltazar\\data\\textures\\CANADA.TEX" (patched with levels\\canada\\canada.tfx)
 *   [1] "cars\\CARS.TEX"
 *   [2] "general\\DIVSPR.TFX"
 *   [3] "general\\LIGHT.TFX"
 *   [4] "general\\SMOKE.TFX"
 *   [5] "general\\SMOKE.TFX"
 *   [6] "general\\BOOM.TFX"
 *   [7] "general\\EXSMOKE.TFX"
 */
const char *const g_ign3dfx_menu_texture_paths[8] = {
    "baltazar\\data\\textures\\CANADA.TEX",
    "cars\\CARS.TEX",
    "general\\DIVSPR.TFX",
    "general\\LIGHT.TFX",
    "general\\SMOKE.TFX",
    "general\\SMOKE.TFX",
    "general\\BOOM.TFX",
    "general\\EXSMOKE.TFX"
};

/*
 * @original Ign3dfx_ResetTextureMemory (Ign_3dfx.exe @ 0x0044A320..0x0044A339)
 * @counterpart Lisa_ResetTextures (decomp/src/lisa3d.c)
 * @summary Resets the Glide TMU allocator (2 MB budget tracked in
 *          g_ign3dfx_tmu_free_bytes) and clears downloaded mipmap handles.
 */
void Ign3dfx_ResetTextureMemory(void) {
    g_ign3dfx_tmu_free_bytes = 0x200000u;
    guTexMemReset();
}

/*
 * @original Ign3dfx_UploadTexturePage256 (Ign_3dfx.exe @ 0x0044FE70..0x0044FF07)
 * @counterpart Lisa_GenerateMipmaps (decomp/src/lisa3d.c)
 * @summary Allocates and downloads a 256x256 8-bit texture page to GR_TMU0
 *          with hardware bilinear filtering (GR_TEXTUREFILTER_BILINEAR) and
 *          wrap clamping. Uses GR_TEXFMT_P_8 on Voodoo1/Voodoo2, or converts
 *          through g_ign3dfx_pal_rgb332 to GR_TEXFMT_RGB_332 on board_kind 0.
 */
GrMipMapId_t Ign3dfx_UploadTexturePage256(const uint8_t *page_64k) {
    const uint8_t *upload_src;
    GrTextureFormat_t fmt;
    GrMipMapId_t mmid;

    if (g_ign3dfx_board_kind == IGN3DFX_BOARD_VOODOO_RUSH) {
        int32_t i;
        for (i = 0; i < 65536; ++i) {
            g_ign3dfx_rush_scratch[i] = g_ign3dfx_pal_rgb332[page_64k[i]];
        }
        upload_src = g_ign3dfx_rush_scratch;
        fmt = GR_TEXFMT_RGB_332;
    } else {
        upload_src = page_64k;
        fmt = GR_TEXFMT_P_8;
    }

    mmid = guTexAllocateMemory(GR_TMU0,
                               3u,
                               256,
                               256,
                               fmt,
                               GR_MIPMAP_DISABLE,
                               GR_LOD_256,
                               GR_LOD_256,
                               GR_ASPECT_1x1,
                               GR_TEXTURECLAMP_WRAP,
                               GR_TEXTURECLAMP_WRAP,
                               GR_TEXTUREFILTER_BILINEAR,
                               GR_TEXTUREFILTER_BILINEAR,
                               0.0f,
                               FXFALSE);
    if (mmid == GR_NULL_MIPMAP_HANDLE) {
        return GR_NULL_MIPMAP_HANDLE;
    }

    g_ign3dfx_tmu_free_bytes -= 0x10000u;
    guTexDownloadMipMap(mmid, upload_src, NULL);
    return mmid;
}

/*
 * @original Ign3dfx_CopySubTile64x64 (Ign_3dfx.exe @ 0x00409CE0..0x00409D3E)
 * @counterpart 3Dfx-only
 * @summary Copies one 64x64 8-bit sub-tile from a 256-pixel-wide .TFX atlas
 *          (indexed by src_tile) into a 256-pixel-wide .TEX sheet buffer
 *          (indexed by dst_tile).
 *          Tile address formula: (((tile & 0xFFFC) << 6) + (tile & 3)) << 6.
 */
void Ign3dfx_CopySubTile64x64(uint8_t *dst_tex, int32_t dst_tile,
                              const uint8_t *src_tfx, int32_t src_tile) {
    uint32_t dst_off = ((((uint32_t)dst_tile & 0xFFFCu) << 6) + ((uint32_t)dst_tile & 3u)) << 6;
    uint32_t src_off = ((((uint32_t)src_tile & 0xFFFCu) << 6) + ((uint32_t)src_tile & 3u)) << 6;
    uint8_t *dst_ptr = dst_tex + dst_off;
    const uint8_t *src_ptr = src_tfx + src_off;
    int32_t row;

    for (row = 0; row < 64; ++row) {
        int32_t col;
        for (col = 0; col < 64; ++col) {
            *dst_ptr++ = *src_ptr++;
        }
        dst_ptr += 192; /* 256 - 64 = 0xC0 */
        src_ptr += 192;
    }
}

/*
 * @original Ign3dfx_ApplyMenuCanadaTfxOverlays (Ign_3dfx.exe @ 0x00409C03..0x00409C32)
 * @counterpart Menu backdrop texture load (decomp/src/menu.c)
 * @summary Patches tiles 0x55..0x58 of CANADA.TEX with tiles 0..3 from
 *          levels\\canada\\canada.tfx for the TEST.PFM 3D menu backdrop.
 */
void Ign3dfx_ApplyMenuCanadaTfxOverlays(uint8_t *canada_tex_buf,
                                        const uint8_t *canada_tfx) {
    Ign3dfx_CopySubTile64x64(canada_tex_buf, 0x55, canada_tfx, 0);
    Ign3dfx_CopySubTile64x64(canada_tex_buf, 0x56, canada_tfx, 1);
    Ign3dfx_CopySubTile64x64(canada_tex_buf, 0x57, canada_tfx, 2);
    Ign3dfx_CopySubTile64x64(canada_tex_buf, 0x58, canada_tfx, 3);
}

/*
 * @original Ign3dfx_ApplyTrackTfxOverlays (Ign_3dfx.exe @ 0x004149F8..0x00414FC4)
 * @counterpart Race_LoadTrackTextures (decomp/src/race.c)
 * @summary Overwrites specific 64x64 translucent/additive/cutout sub-tiles in
 *          the loaded <TRACK>.TEX buffer with palette-indexed tiles from
 *          LEVELS\\<TRACK>\\<TRACK>.TFX for all 7 tracks (0..6).
 */
void Ign3dfx_ApplyTrackTfxOverlays(int32_t track_id,
                                   uint8_t *track_tex_buf,
                                   const uint8_t *track_tfx_buf) {
    if (!track_tex_buf || !track_tfx_buf) {
        return;
    }

    if (track_id == IGN3DFX_TRACK_ICELAND) {
        /* Track 5: ICELAND (CAPETHOR) — 8 sub-tiles */
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0x4B, track_tfx_buf, 0);
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0x98, track_tfx_buf, 1);
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0x7F, track_tfx_buf, 2);
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0x80, track_tfx_buf, 3);
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0x47, track_tfx_buf, 4);
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0x48, track_tfx_buf, 5);
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0x49, track_tfx_buf, 6);
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0x4A, track_tfx_buf, 7);
    }

    if (track_id == IGN3DFX_TRACK_CANADA) {
        /* Track 0: CANADA (MOOSEJAW) — 4 sub-tiles */
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0x55, track_tfx_buf, 0);
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0x56, track_tfx_buf, 1);
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0x57, track_tfx_buf, 2);
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0x58, track_tfx_buf, 3);
    }

    if (track_id == IGN3DFX_TRACK_USA) {
        /* Track 1: USA (GOLDRUSH) — 14 sub-tiles */
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0xAC, track_tfx_buf, 0);
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0xAD, track_tfx_buf, 1);
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0xAE, track_tfx_buf, 2);
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0xAF, track_tfx_buf, 3);
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0xB4, track_tfx_buf, 4);
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0xB5, track_tfx_buf, 5);
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0xB6, track_tfx_buf, 6);
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0xB7, track_tfx_buf, 7);
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0x4A, track_tfx_buf, 8);
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0x52, track_tfx_buf, 9);
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0x5B, track_tfx_buf, 10);
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0x61, track_tfx_buf, 11);
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0x88, track_tfx_buf, 12);
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0xAB, track_tfx_buf, 13);
    }

    if (track_id == IGN3DFX_TRACK_CARIB) {
        /* Track 2: CARIB (SNAKEISL) — 20 sub-tiles */
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0x00, track_tfx_buf, 0);
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0x28, track_tfx_buf, 1);
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0x16, track_tfx_buf, 2);
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0x17, track_tfx_buf, 3);
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0x18, track_tfx_buf, 4);
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0x19, track_tfx_buf, 5);
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0x1A, track_tfx_buf, 6);
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0x1B, track_tfx_buf, 7);
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0x1C, track_tfx_buf, 8);
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0x1D, track_tfx_buf, 9);
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0x1E, track_tfx_buf, 10);
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0x1F, track_tfx_buf, 11);
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0x20, track_tfx_buf, 12);
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0x21, track_tfx_buf, 13);
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0x22, track_tfx_buf, 14);
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0x23, track_tfx_buf, 15);
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0x2F, track_tfx_buf, 16);
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0x25, track_tfx_buf, 17);
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0x26, track_tfx_buf, 18);
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0x27, track_tfx_buf, 19);
    }

    if (track_id == IGN3DFX_TRACK_AUSTRIA) {
        /* Track 4: AUSTRIA (YODELPEA) — 7 sub-tiles */
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0x1D, track_tfx_buf, 0);
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0x1E, track_tfx_buf, 1);
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0x1F, track_tfx_buf, 2);
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0x23, track_tfx_buf, 3);
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0x20, track_tfx_buf, 4);
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0x21, track_tfx_buf, 5);
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0x22, track_tfx_buf, 6);
    }

    if (track_id == IGN3DFX_TRACK_JAPAN) {
        /* Track 6: JAPAN (TOKYOBUL) — 3 sub-tiles */
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0x20, track_tfx_buf, 0);
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0x21, track_tfx_buf, 1);
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0x22, track_tfx_buf, 2);
    }

    if (track_id == IGN3DFX_TRACK_BRAZIL) {
        /* Track 3: BRAZIL (LOSTRUIN) — 22 sub-tiles */
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0xA6, track_tfx_buf, 0);
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0x55, track_tfx_buf, 1);
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0x56, track_tfx_buf, 2);
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0x57, track_tfx_buf, 3);
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0x58, track_tfx_buf, 4);
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0x59, track_tfx_buf, 5);
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0x5A, track_tfx_buf, 6);
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0x5B, track_tfx_buf, 7);
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0x5C, track_tfx_buf, 8);
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0x5D, track_tfx_buf, 9);
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0x5E, track_tfx_buf, 10);
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0x5F, track_tfx_buf, 11);
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0x60, track_tfx_buf, 12);
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0x61, track_tfx_buf, 13);
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0x62, track_tfx_buf, 14);
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0x63, track_tfx_buf, 15);
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0x64, track_tfx_buf, 16);
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0x65, track_tfx_buf, 17);
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0x66, track_tfx_buf, 18);
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0x67, track_tfx_buf, 19);
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0x9B, track_tfx_buf, 20);
        Ign3dfx_CopySubTile64x64(track_tex_buf, 0x9C, track_tfx_buf, 21);
    }
}
