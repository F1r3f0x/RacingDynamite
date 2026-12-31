# Ignition 3Dfx Release 3 (`Ign_3dfx.exe`) Decompilation Reference

This directory contains standalone, assembly-free C99 decompilations of the 3Dfx Glide 2.x functions and material blend tables from the official 1998 UDS *Ignition* 3Dfx patch (`Ign_3dfx.exe`, Release 3).

It is kept completely separate from `decomp/src/` and `decomp/matching.json` so the frozen `IGN_WIN.EXE` (1997 Software) VC4.2 build and tracking baselines remain untouched.

## Binary Provenance
- **Executable**: `3DFX/Ign_3dfx.exe` (not committed to Git; user-supplied patch media)
- **Format**: PE32 i386, MSVC 6.0, 626,688 bytes, timestamp `1998-12-29`
- **Graphics API**: `glide2x.dll` (34 imported functions)
- **Release 3 Notes** (`3DFX/readme_3dfx.txt`): Voodoo2 board classification fix (`g_ign3dfx_board_kind = 2` at `0x4586AB`), separate `ign_3dfx.btz` configuration file (`0x482D1C`), `"3DFX PROGRAMMING"` credits entries in all 6 languages (`0x481840..0x4828AC`), and keyboard language fixes.

## Module & Virtual Address Cross-Reference

| File | Symbol | `Ign_3dfx.exe` VA | `IGN_WIN.EXE` Counterpart | Notes |
| --- | --- | --- | --- | --- |
| `glide_display.c` | `Ign3dfx_InitDisplay` | `0x0045863C..0x00458719` | `platform.c` (DirectDraw init) | Opens `640x480` ARGB Glide window, disables Z-buffer & backface cull, classifies Voodoo1/Voodoo2/Rush |
| `glide_display.c` | `Ign3dfx_ClearBothBuffers` | `0x00458720` | 3Dfx-only | Clears & swaps both color buffers, sets `grClipWindow` |
| `glide_display.c` | `Ign3dfx_ShutdownDisplay` | `0x00458770` | `platform.c` | Calls `grSstWinClose()` |
| `glide_display.c` | `Ign3dfx_BlitHudSpriteLfb` | `0x00458780` | `platform.c` | Blits 8-bit HUD sprites (skipping index 0) into RGB565 LFB |
| `glide_display.c` | `Ign3dfx_ClearSurfaceLfb` | `0x00458970` | 3Dfx-only | Zero-fills locked LFB surface |
| `glide_display.c` | `Ign3dfx_SwapBuffers` | `0x00458A30` | `platform.c` | `grSstIdle()` + `grBufferSwap(1)` |
| `glide_display.c` | `Ign3dfx_GetBytesPerPixel` | `0x00458A50` | 3Dfx-only | Returns `2` (RGB565) |
| `glide_display.c` | `Ign3dfx_LockLfb` / `UnlockLfb` | `0x00458A60` / `0x00458B50` | 3Dfx-only | Manages Glide LFB read/write locks |
| `glide_display.c` | `Ign3dfx_SetPalette` | `0x00458BA0` | `platform.c` | Builds RGB565 (`0x61E520`), RGB888 (`0x61E720`), RGBA8888 (`0x61E120`) and calls `grTexDownloadTable(GR_TMU0, GR_TEXTABLE_PALETTE, ...)` |
| `glide_display.c` | `Ign3dfx_PresentMenu320x200Lfb` | `0x00404EF0` | `menu.c` | 2x2 pixel-doubles `320x200` 8-bit menus into `640x480` RGB565 LFB |
| `glide_display.c` | `Ign3dfx_WaitVRetrace` | `0x00405E76` | 3Dfx-only | Spins on `grSstVRetraceOn()` |
| `glide_display.c` | `Ign3dfx_LockMenuLfb` / `UnlockMenuLfb` | `0x004065A0` / `0x004065E0` | 3Dfx-only | Direct backbuffer LFB lock for menu 2D writes |
| `glide_display.c` | `Ign3dfx_ClearLoadingBuffers` | `0x0040E960` | `menu.c` | Clears front & back buffers on loading transitions |
| `glide_display.c` | `Ign3dfx_LockScreenshotLfb` | `0x00445160` | 3Dfx-only | Locks backbuffer LFB for 16-bit surface copy |
| `glide_display.c` | `Ign3dfx_LockOverlayLfb` / `UnlockOverlayLfb` | `0x004549F0` / `0x00454A40` | 3Dfx-only | Saves/restores 2D surface pointer around backbuffer LFB lock |
| `glide_textures.c` | `Ign3dfx_ResetTextureMemory` | `0x0044A320` | `lisa3d.c` | Resets 2 MB TMU tracker and calls `guTexMemReset()` |
| `glide_textures.c` | `Ign3dfx_UploadTexturePage256` | `0x0044FE70` | `lisa3d.c` | Uploads `256x256` page as `GR_TEXFMT_P_8` (or `RGB_332` on board 0) with `GR_TEXTUREFILTER_BILINEAR` |
| `glide_textures.c` | `Ign3dfx_CopySubTile64x64` | `0x00409CE0` | 3Dfx-only | Copies `64x64` `.TFX` sub-tile into `256x256`-stride `.TEX` sheet |
| `glide_textures.c` | `Ign3dfx_ApplyMenuCanadaTfxOverlays` | `0x00409C03` | `menu.c` | Patches `CANADA.TEX` tiles `0x55..0x58` from `canada.tfx` for `TEST.PFM` |
| `glide_textures.c` | `Ign3dfx_ApplyTrackTfxOverlays` | `0x004149F8..0x00414FC4` | `race.c` | Patches all 7 tracks (`0..6`: `CANADA, USA, CARIB, BRAZIL, AUSTRIA, ICELAND, JAPAN`) from `LEVELS\<TRACK>\<TRACK>.TFX` |
| `glide_raster.c` | `Ign3dfx_DispatchPackets` | `0x0044FF20..0x00450538` | `lisa3d.c` | Full 20-opcode Glide packet dispatcher (`0x00..0x7C`) |
| `glide_raster.c` | `Ign3dfx_SetBlend*` + state cache | `0x004506C0..0x0045137B` | 3Dfx-only | Cached `grConstantColorValue`, `guColorCombineFunction`, `guAlphaSource`, `guTexCombineFunction`, `guTexSource`, `SnapVertexCoord`, and 4 `grAlphaBlendFunction` modes |
| `glide_raster.c` | `Ign3dfx_DrawPoint*` / `DrawLine*` / `DrawTri*` | `0x00450630..0x00451095` | `lisa3d.c` | Points (`0x01`/`0x02`), lines (`0x0B`/`0x0D` — note `grDrawLine` omitted in Release 3), flat (`0x0F`), translucent shadow (`0x14`), additive ghost (`0x1C`), darken shadow (`0x1D`) |
| `glide_raster.c` | `Ign3dfx_DrawTriPersp*` / `DrawTriAffine*` | `0x004510C0..0x0045308B` | `lisa3d.c` | Perspective (`0x11, 0x12, 0x13, 0x18`) & affine (`0x75, 0x76, 0x77, 0x7C`) textured triangles |
| `glide_raster.c` | `Ign3dfx_DrawBillboard*` | `0x00451BB0..0x004525C3` | `lisa3d.c` | Translucent (`0x07`), additive (`0x1A`), and multiplicative-darken (`0x1B`) sprite billboards |
| `glide_materials.c` | `g_ign3dfx_race_sprite_blend[8][16]` | `0x004843A8` | 3Dfx-only | Exact 256-byte particle blend & alpha table |
| `glide_materials.c` | `g_ign3dfx_race_track_blend[7][256]` | `0x004844A8` | 3Dfx-only | Exact 3,584-byte per-track sub-tile blend table |
| `glide_materials.c` | `g_ign3dfx_menu_sprite_blend[8][16]` | `0x0048ACD8` | 3Dfx-only | Exact 256-byte `TEST.PFM` sprite blend & alpha table (rows `2..7`) |
| `glide_materials.c` | `g_ign3dfx_menu_track_blend[256]` | `0x0048ADD8` | 3Dfx-only | Exact 512-byte `TEST.PFM` Canada tile blend table |
| `glide_materials.c` | `Ign3dfx_ClassifyTile64x64` / `ClassifyDivsprTile42x42` | `0x00417590` / `0x0042C000` | 3Dfx-only | `64x64` and `DIVSPR` `42x42` sub-tile classifiers |
| `glide_materials.c` | `Ign3dfx_RemapTrackPolyOpcode` | `0x00417246..0x00417536` | 3Dfx-only | Post-load mesh opcode remapper (+ Japan tile `0x20 -> 0x18` neon) |
| `glide_materials.c` | `Ign3dfx_ClassifyParticleBillboard` | `0x0042BCE0`, `0x0042C0B5` | `race.c` | Maps particle sheet & UV to `0x1A` / `0x1B` / `0x07` + alpha |
| `glide_materials.c` | `Ign3dfx_ClassifyMenuPfmTriangle` / `Quad` | `0x004490E2` / `0x00449296` | `menu.c` | Maps `TEST.PFM` triangles (`0x75..0x7C`) and quads (`0x07, 0x1A, 0x1B`) |
| `glide_materials.c` | `Ign3dfx_RewriteGhostCarPolygons` | `0x0041C74F` | `race_ghost_motion.c` | Upgrades Time-Trial ghost car triangles to `0x1C` (50% additive glow) |
| `glide_materials.c` | `Ign3dfx_EmitSnowWeatherPacket` | `0x004332A1`, `0x00433436` | `race.c` | Emits `0x1A` additive `DIVSPR.TFX` snowflake billboards (`0x3F` / `0x7F`) |

## Glide Hardware Blend Modes

| State (`0x4F25CC`) | Function | `grAlphaBlendFunction` | Formula | Used By |
| --- | --- | --- | --- | --- |
| `0` (`OPAQUE`) | `0x450C90` | `ONE, ZERO` | `Src` | Opaque & chromakey-0 cutout triangles (`0x0F, 0x11, 0x12, 0x75, 0x76`) |
| `1` (`ADDITIVE`) | `0x450B30` | `SRC_ALPHA, ONE` | `Dst + Src * Alpha` | Track lamps/lava/neon (`0x18` @ `0x4F`, `0x7C` @ `0x3F`), sparks/lights/smoke/explosions/snow (`0x1A`), glowing ghost (`0x1C` @ `0x7F`), rain setup (`0x0D` @ `0x80`) |
| `2` (`DARKEN`) | `0x4510A0` | `ZERO, ONE_MINUS_SRC_COLOR` | `Dst * (1 - SrcColor)` | Dark damage smoke & `EXSMOKE` soot (`0x1B`), multiplicative ground shadows (`0x1D`) |
| `3` (`TRANSLUCENT`) | `0x450750` | `SRC_ALPHA, ONE_MINUS_SRC_ALPHA` | `Src * Alpha + Dst * (1 - Alpha)` | Water/swamp/glass (`0x13, 0x77` @ `0x7F`), translucent billboards (`0x07`), translucent shadows (`0x14` @ `0x7F`), points (`0x01, 0x02`) |

## Standalone Syntax & Table Verification

From `RacingDynamite-port/`:

```sh
python ../run-build-scratch.py -- sh -c '
  for f in decomp/3DFX/*.c; do
    cc -std=c99 -Wall -Wextra -Werror -Wno-unused-parameter -Idecomp/3DFX/include \
       -c "$f" -o "$RACING_BUILD_SCRATCH/$(basename "$f" .c).o"
  done
'
```
