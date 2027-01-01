# HD Asset Pack Upscaling Plan

This document is the persistent roadmap and technical specification for Racing Dynamite's optional `4×` HD remaster asset packs built with `tools/build_hd_pack.py` and `port/tools/hd_pipeline/`.

## 1. Goals and Invariants

- **Zero core touch:** Keep `port/core/` and `decomp/` completely unmodified. All upscaling runs offline and produces standard schema-1 `pack.json` asset packs loaded only by Enhanced Edition (`--mode enhanced --pack <dir>`).
- **Isolated Python runtime:** Keep PyTorch, `spandrel`, and downloaded model weights outside Git and outside the repo's frozen `uv.lock` / `pyproject.toml`:
  - Virtual environment: `../runtime/hd-upscale-venv` (Python 3.13 + CUDA PyTorch + `spandrel`)
  - Model weights cache: `../runtime/hd-upscale-models/`
- **Deterministic offline fallback:** Support `--backend lanczos` for CI/unit tests and environments without CUDA or model weights.
- **Git hygiene:** Generated HD packs (`build/packs/ignition_hd`), SHA-256 disk caches (`build/hd-pack-cache/`), QA contact sheets (`build/packs/ignition_hd_qa/`), and model caches stay untracked.
- **Fast pre-commit compliance:** Keep pipeline Python submodules under `port/tools/hd_pipeline/` and only the top-level CLI script `tools/build_hd_pack.py` in `tools/`.

## 2. Asset Inventory and VRAM Budget

| Category | Asset Count | Retail Size | HD Size (`4×`) | Runtime Memory Strategy |
| :--- | ---: | :--- | :--- | :--- |
| **2D UI / HUD / Loading** (`ui.*`, `hud.*`, `loading.track.{0..6}`) | 128 PNGs | Varies | `4×` (original `logical_size` preserved in `pack.json`) | Loaded into `GlArtworkStore` RGBA8 textures |
| **3D `.TEX` Pages** (`tex.menucar.*`, `tex.menu_bg.*`, `tex.cars.*`, `tex.general.*`, `tex.track.*`) | 164 PNGs | `256×256` indexed | `1024×1024` RGBA8 (`4 MiB` / page) | Streamed via `GlTexturePageStore` (`256 MiB` LRU GPU cache); an active race (~28–38 pages = `112–152 MiB`) fits cleanly without thrashing |
| **Intro `.CDP` Video** (`video.intro.{ign1,ign2,ign3_0,ign3_1,ign3_2,ign3_3}`) | 6 clips (522 frames: `150+129+97+60+40+46`) | `320×200` indexed @ `18.0` fps | `1280×800` RGBA8 PNG sequences | Streamed lazily through `PngSequenceIntroSource`'s 4-slot ring buffer (no startup RAM bloat) |
| **Already Vector / Native HD** | — | — | Native viewport resolution | Beveled `.LFT`/TTF text (`UiFontAtlas` / `beveled_font.cpp`), procedural menu chrome (`procedural_chrome.cpp`), and 3D polygon geometry (`GlIndexedPipeline`) |

## 3. Model Selection (`spandrel` + PyTorch CUDA)

| Domain | Preset | Weights File | Rationale |
| :--- | :--- | :--- | :--- |
| **2D UI / HUD / Loading** | `anime_6b` | `RealESRGAN_x4plus_anime_6B.pth` (`17.1 MiB`) | Crisp line art, gradients, logos, and flat color panels without photographic noise hallucination |
| **3D `.TEX` Surfaces** | `nomos8k_sc` | `4xNomos8kSC.pth` (`64.0 MiB`) | Strong surface texture recovery (asphalt, rock, foliage, metal, painted livery) at `4×` |
| **Intro `.CDP` Video** | `anime_6b` | `RealESRGAN_x4plus_anime_6B.pth` (`17.1 MiB`) | Matches Ignition's pre-rendered stylized cartoon intro frames and runs fast on 6 GiB VRAM |

`SpandrelTorchUpscaler` uses overlap-tiled `fp16` inference with automatic `fp32` fallback to remain well within a 6 GiB GPU VRAM budget.

## 4. Domain-Specific Pre/Post-Processing Contracts

### 4.1 `.COL` 776-Byte Palette Layout
Every Ignition `.COL` palette file is 776 bytes: an 8-byte header (`u32 size = 776`, `u32 signature`) followed by `256 × 3` raw 8-bit RGB triplets (`raw[8:776]`). `load_col_palette()` validates length and skips the header explicitly.

### 4.2 Atlas Sub-Tile Partitioning (`port/tools/hd_pipeline/atlas_scanner.py`)
To prevent neighboring sprites or textures from bleeding across cell borders during `4×` inference, `atlas_scanner.py` parses:
- `port/assets/src/tex_catalog.hpp` (all 164 pages)
- `port/ui/src/glide_materials.cpp` (`kGlideRaceSpriteBlend`, `kGlideRaceTrackBlend`, `kGlideMenuSpriteBlend`, `kGlideMenuTrackBlend`)
- All 7 track `.PLC`/`.MSH` files, `CARS.{PLC,MSH}`, `MENUCAR.{PLC,MSH}`, and `BALTAZAR/DATA/TEST.PFM` (`li02`/`li03`)

Each page is partitioned into strictly disjoint sub-tiles:
- Standard `64×64` base cells
- `DIVSPR.TEX` `42×42` sprite cells
- Merged multi-cell UV spans where meshes cross cell boundaries

Each tile records its alpha mode (`opaque`, `cutout`, or `mixed`) and boundary padding mode (`wrap` vs `clamp`).

### 4.3 Cutout Alpha & `uHdHasAlpha` Shader Contract
In `port/ui/src/gl_indexed_pipeline.cpp`, `GlTexturePageStore` sets `uHdHasAlpha = 1` for a page if and only if at least one uploaded pixel has `alpha < 255`:
- When `uHdHasAlpha == 0`, cutout/blend modes (`vMode ∈ {3, 4, 6, 7, 8}`) fall back to retail `srcIdx == 0u` (`256×256` stair-stepped mask).
- When `uHdHasAlpha == 1`, those modes sample `hd.a` (`1024×1024` smooth SDF cutout), while opaque polygons (`vMode == 2`) ignore `hd.a` and read `hd.rgb`.

Pipeline handling:
- Before `4×` inference, transparent (`alpha == 0` / index-0) pixels receive Euclidean distance-transform RGB dilation from neighboring opaque texels (`dilate_rgb_into_transparent`) to prevent dark halos.
- Alpha masks upscale `4×` via signed-distance-field interpolation (`upscale_alpha_mask_sdf`).
- `loading.*` screens and fully opaque `.TEX` pages preserve `alpha = 255`.

### 4.4 Car Banner Stat Label Recomposition (`ui.car_banner.{0..10}`)
In `port/enhanced/src/hd_in_game_menu_renderer.cpp`, replacement `ui.car_banner.{0..10}` images supply their own labels rather than having the game draw them. For every `186×61` `BILAR.PIC` card, the pipeline:
1. Erases the baked bitmap English labels (`ACC`, `TURBO`, `SPEED`, `GRIP`) in `x = stat.x..56` using the clear row background color sampled from column `58`.
2. Upscales the clean card `4×`.
3. Composites crisp beveled HD lettering from `racing_dynamite_tools --export-font-sheet` (`glyphs/lite/`) onto the `4×` banner.

### 4.5 De-Dithering, Color Anchoring, and Temporal Video Stabilization
- Light edge-preserving bilateral de-dithering calms `2×2` palette checkerboard dithering before inference.
- `match_color_to_reference()` anchors per-channel mean and softly bounds contrast ratio (`[0.85, 1.15]`) against the retail reference palette so weather tinting and track lighting remain faithful.
- For `.CDP` intro video sequences, a motion-gated 3-frame temporal blend (`[f-1, f, f+1]`) stabilizes static RLE backgrounds and palette dithering at 18 fps while dropping blend weight linearly to zero at `motion_thresh` so moving subjects stay ghost-free.

### 4.6 `.SHD`/`.PAN` LUT Tile Decoding and `4×` 3Dfx `"tfx_path"` Variants
In Ignition's LISA 3D software renderer, blended polygons (`vMode == 4`, `op ∈ {7(table=0), 19, 23}`) store row indices into the 64 KiB `<TRK>.SHD` table (`out_idx = SHD[(s << 8) | dst_idx]`), and the `DIVSPR` starting-grid player arrows (`u=31..74, v=117..153`, `op == 8`) use `LEVELS/CANADA/CANADA.PAN` — **not** direct `.COL` palette colors:
- `atlas_scanner.py` isolates `DIVSPR_ARROW_RECT = (31, 116, 65, 38)` as an unsplit tile decoded through `CANADA.PAN`, assigns `CANADA.SHD` to the remaining `DIVSPR`/`LIGHT`/`SMOKE`/`DARKSMOK`/`BOOM`/`EXSMOKE` sprite tiles, and assigns `<TRK>.SHD` strictly to blended track cells (keeping opaque/cutout `.COL` cells such as `USA` `0xAB` checkered start banner and `ICELAND` `0x7F`/`0x80` on direct `.COL` decoding).
- `image_ops.py` fits each `.SHD`/`.PAN` table with the exact same affine solver as `port/enhanced/src/lut_blend.cpp` (`fit_shd_lut`) and recovers true foreground RGB + transparent mask (`decode_shd_tile`).
- In `port/ui/src/gl_indexed_pipeline.cpp`, `vMode == 4` preserves consistent additive/LUT blending across `4×` SDF feathered borders by falling back to the nearest non-zero neighbor index when `srcIdx == 0u` and discarding identity `.SHD` rows.
- When a 3Dfx `.TFX` patch directory is present, `builder.py` generates `33` `4×` whole-page 3Dfx variants under `textures_tfx/` referenced via optional `"tfx_path"` in `pack.json` (preserving the retail `DIVSPR.TEX` starting-grid arrow rect inside `DIVSPR.TFX` where the 1997 patch stored a `32×32` solid square). `AssetRegistry` validates `"tfx_path"` without following symlinks, and `GlTexturePageStore` caches retail and `#tfx` GPU pages separately (with an automatic cell-level fallback if a pack omits `"tfx_path"`).

## 5. Phased Roadmap

### Phase 1 — 2D UI/HUD/Loading + Atlas-Aware 3D `.TEX` *(Complete)*
- Isolated `../runtime/hd-upscale-venv` (`torch 2.16.0+cu132`, `spandrel 0.4.2`) on RTX 3060 Laptop GPU.
- Implemented `tools/build_hd_pack.py` (`bootstrap`, `analyze-atlas`, `build`, `qa`) and `port/tools/hd_pipeline/`.
- Verified full 292-asset `4×` build (`build/packs/ignition_hd`, `243 MiB`, `181.52s`, `avg_mae = 11.01`, `max_mae = 33.94`, `wrap_seam_warnings = 0`), `qa_ui_sheet.png`, `qa_tex_sheet.png`, and `AssetRegistry::load()` (`imgs=128 texs=164 failed_packs=0 diagnostics=0`).

### Phase 2 — 522-Frame `.CDP` Intro Video Temporal Pass *(Complete)*
- Added `video` category (`video.intro.{ign1,ign2,ign3_0,ign3_1,ign3_2,ign3_3}`, `320×200` -> `1280×800` opaque RGBA8 PNG sequences) using `racing_dynamite_tools --export-media`.
- Preserved SHA-256 cache compatibility for existing 2D/3D `.TEX` outputs (`CACHE_VERSION_2D = "1.0.1"`, `CACHE_VERSION_TEX = "1.0.1"`, `CACHE_VERSION_VIDEO = "1.1.0"`).
- Added motion-gated 3-frame temporal stabilization (`temporal_stabilize_rgb`), `video` QA validation (dimensions, `min_alpha == 255`, temporal static-pixel flicker delta), and `qa_video_sheet.png`.
- Verified all 6 clips / 522 frames (`1280×800` opaque, `131.16s` on RTX 3060, `mid_mae_vs_nearest` `2.46..6.49`).

### Phase 3 — Offscreen OpenGL 3.3 In-Engine Visual QA Harness & `.SHD`/`.TFX` Fixes *(Complete)*
- Added `racing_dynamite_tools --render-pack-qa OUT_DIR` using a hidden SDL3 OpenGL 3.3 Core window and `OffscreenViewport` at `1280×720`.
- Wired `tools/build_hd_pack.py render-qa` to invoke the capture mode and stitch comparison contact sheets (`qa_in_engine_tracks.png`, `qa_in_engine_menus_intro.png`).
- Caught and resolved all visual defects revealed by in-engine renders: `.SHD` LUT decoding for menu smoke, `BRAZIL` jungle/pennants, `JAPAN` fence/signs, and `CARIB` foam; `vMode == 4` feathered border blending; optional `"tfx_path"` `4×` 3Dfx texture variants; `USA` `0xAB` checkered banner `.COL` gating; and `DIVSPR` `(31, 116, 65, 38)` `CANADA.PAN` starting-grid arrow preservation.
- Final verified pack (`build/packs/ignition_hd`): **847 PNGs** (`128` 2D + `164` `.TEX` + `33` `tfx_path` variants + `522` intro video frames), `0` QA errors, `0` wrap-seam warnings, `peak_tex_gpu_bytes = 201,326,580` (`192.0 MiB` / `256 MiB` LRU budget), visually verified across all 7 tracks (retail, HD, HD+3Dfx), 3 menus, and 2 intro clips.
