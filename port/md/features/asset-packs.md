# Enhanced asset packs

## Intent

Load optional artwork for Enhanced Edition. Keep the game file system, simulation, saves and indexed images unchanged. Do not open packs in Play Original.

## Rules

- Read packs in the application and profile `packs/` directories. Use the IDs in `enhanced.json` (`enabled_packs`) in list order. An empty list disables installed packs. A profile pack takes precedence over an application pack with the same ID.
- Apply each `--pack DIR` after the installed packs, in command order. Do not save this option.
- Check the schema, ID, file paths, file sizes and PNG dimensions before use. Read only regular files inside a pack. Do not follow symbolic links in a pack.
- For each asset, use the last valid replacement. If a file fails a check, report the problem and try the previous pack. Use retail artwork if no replacement works.
- Phase 1 supports `ui.logo`. Keep its logical size of 173 by 57. Draw it at display resolution in the Enhanced game menu. Keep its position, layer order and transitions. Use the original image in the software view.
- Keep the pack reader free of SDL and OpenGL. Test it with generated images and temporary packs. Test the graphics path with and without a replacement.

## Phase 3 menu, results, trophy and loading artwork

- Support 74 images: the logo, 12 flags, 11 car banners, 7 track cards, the car selection frame, 12 lobby and results car images, 2 credit logos, the loading emblem, 6 rank badges, the credit icon, the game over banner, 12 championship trophies (4 leagues by 3 places) and 7 track loading screens. Select each image by its retail index. Use the car ID after mapping the selected slot. Use the preview slot during a change. Hide the card when the scale is zero.
- Keep the position, origin, rotation, scale, clipping, reveal edge, draw order and transition of each image. Show replacement images together. Keep the original sprite when its replacement is absent. Keep the original images in Original Graphics.
- A replacement car banner includes the four stat labels. Do not draw a second set of labels on it. Keep the HD labels for retail banners.
- In Race Results, Championship Awards, Retry and Pause, use `award_tier` on the award screen and draw trophies behind rank badges on split-screen championship totals. Reuse `ui.lobby_car.{0..11}` for result car icons and respect partial row reveals and Pause over Results.
- In track loading screens, treat `loading.track.{0..6}` and `ui.loading_emblem` independently. Preserve the live progress bar and retail fallback when only one is supplied. Keep `EngineContext` read-only.
- Limit total decoded image memory. Report an invalid replacement and keep the previous valid image.
- Export the 74 supported retail images and a matching manifest to a new directory with `racing_dynamite_tools --export-assets DIR`. Use `BALTAZAR/DATA/MENU.COL` with palette index zero transparent for `ui/` and `hud/` sprites. Use each track's own `LEVELS/<TRACK>/<TRACK>.COL` with palette index zero opaque for `loading/track.{0..6}.png`. Do not start the editor, open a profile or overwrite existing work. Keep generated art outside Git.

## Phase 3 custom menu and UI fonts

- Support 9 menu and UI font override IDs: `font.menu.{red_lite,red_dark,red_grey,blue_lite,blue_dark,blue_grey}` and `font.ui.{small,mini,result}`.
- Accept `.ttf` and `.otf` files. Check regular-file safety, the 16 MiB per-font limit, the shared 128 MiB pack budget and the SFNT header and table directory inside `rd_assets_core` without SDL, OpenGL or FreeType.
- Support optional `"bevel": {"face": [r,g,b], "shine": [r,g,b], "shade": [r,g,b]}` color overrides per font ID. Keep default slot bevel colors when omitted.
- Apply multi-pack precedence in pack order. If a font file fails validation or FreeType loading, report the problem and keep the previous valid pack font or the default font.
- Disable pack font overrides in Original Graphics and never open packs in Play Original. Keep pack font overrides active on the Enhanced side of F1/R3 wipes.
- Export beveled HD glyph sheets and metrics with `racing_dynamite_tools --export-font-sheet NEW_DIR` (headless, no profile, refuses existing directories and paths inside `data/`). Build installable `IgnitionHD-Beveled.ttf` (color `CBDT`/`CBLC` with monochrome `glyf` fallback) and `IgnitionHD-Mono.ttf` (vector outlines) with `tools/export_beveled_ttf.py`. Keep generated fonts outside Git.

## Phase 3 in-game pack manager and hot reload

- Discover valid packs across application and profile `packs/` directories without following symbolic links or decoding image/font files. A profile pack replaces an application pack with the same ID. Show active `--pack DIR` overrides as read-only entries and do not save them.
- Provide an `ASSET PACKS` subpage under `F2` Enhanced Settings to enable, disable and reorder installed packs (later wins), save `enabled_packs` atomically to `<profile>/enhanced.json`, and trigger live `RELOAD PACKS`.
- Perform hot reload atomically at a frame boundary: stage all decoded images into a temporary `GlArtworkStore` and stage all custom font faces in `UiFontAtlas`, then swap the complete set into the active renderers only when staging succeeds. Keep the previous valid set intact and report a notice if reload fails.
- Preserve Original Graphics and Play Original isolation across live reloads.
- Provide `AssetPackInspectorTool` in `racing_dynamite_tools` (with repeatable `--pack DIR`) to inspect all 74 image IDs and 9 font IDs, show winning pack vs. retail fallback and dimensions/sizes, preview active `RGBA8` textures live, display manifest/load warnings, toggle/reorder discovered packs, and reload atomically while keeping the previous valid set on failure.

## Phase 4 in-race HUD artwork and fonts

- Support 54 in-race HUD sprite IDs (128 active images total): `hud.dial`, `hud.dial_hub`, `hud.boost_bezel`, `hud.turbo_icon.{0..1}`, `hud.gear.{0..8}`, `hud.label.{lap,time,pos}`, `hud.start_light.{0..3}`, `hud.sign.{0..15}`, `hud.podium_banner.{0..2}`, `hud.pursue.bar`, `hud.pursue.leader`, and `hud.pursue.car.{0..11}`.
- Support 3 in-race HUD font IDs (12 active fonts total): `font.hud.pos`, `font.hud.speed`, and `font.hud.yellow` (`.ttf`/`.otf` with optional `"bevel"` RGB colors).
- Keep per-viewport painter order in `GlRaceRenderer`: background labels, dial, gears and readout digits; moving vector speedometer needle and turbo bar; dial hub, boost bezel, turbo icon, pursue bar, speed digits, pursue car markers and leader, road signs, countdown lights and finish podium banners; then Pause, Results, corners and countdown iris on top.
- Support partial packs (such as dial-only or pursue-bar-only overrides), split-screen viewport clipping, zero RGBA target allocation when no overrides are active, and Original Graphics / Play Original isolation. Export all 128 PNGs with `racing_dynamite_tools --export-assets` using `MENU.COL` and transparent index zero for `hud/`.

## Phase 5 audio and intro video overrides

- Support 7 soundtrack overrides (`audio.music.track.{02..08}`) via `TocCdAudio` single-source probing and streaming. Keep explicit music-source options (`--music-dir`, TOC/music overrides) authoritative. Fall back per track on invalid or unreadable overrides so selection, duration and playback always agree.
- Support 131 explicit `audio.sfx.*` sample overrides (menu, 11 cars, general `boost`/`coll`/`div`/`roll`/`skid`, and 7 levels). Decode with `libsndfile` under bounded limits (<= 16 MiB file, <= 2,000,000 frames), convert to canonical 8-bit unsigned mono RIFF `.WAV` (preserving sample rate and loop points via `smpl` chunk), and serve through `AudioOverrideVfs` without mounting arbitrary raw files. `F1`/`R3` changes graphics only; audio overrides remain active across graphics switches.
- Support 6 intro video overrides (`video.intro.{ign1,ign2,ign3_0,ign3_1,ign3_2,ign3_3}`, 522 total frames: 150, 129, 97, 60, 40, 46) via `IIntroClipSource` and `PngSequenceIntroSource` (lazy 4-slot ring buffer cache, symlink-safe regular-file reads at playback time). Drive playback solely from `ctx.intro.frame` (`frame - 1` mapped through cumulative clip lengths) and `rd_menu_fade(ctx.intro.elapsed, 0)`. Preserve the initial blank frame, clip boundary hold, player skip, same-tick menu handoff, partial-pack fallback and Original Graphics bypass.
- Never open packs or apply audio/video overrides in Play Original. Keep `port/core/` and `decomp/` untouched.
- Open music and intro sequence files with `O_NOFOLLOW` from the pack root at read and stream time. Reject symbolic links placed after pack load.
- `export_media_assets` (`racing_dynamite_tools --assets build/port-assets --export-media NEW_DIR`) atomically exports all 131 retail SFX samples (8-bit unsigned mono RIFF `.WAV` with standard inclusive `smpl` `dwEnd` loop points and explicit manifest `loop_start`/`loop_end` for sub-range loops) and all 6 retail `.CDP` intro clips (522 opaque `320×200` `RGBA8` PNG frames decoded on one persistent buffer) with bit-exact round-trip fidelity into a new directory outside `data/`.

## Phase 6 true-color 3D texture overrides

- Support 164 explicit 3D `.TEX` page IDs: `tex.menucar.page.{0..6}` (7), `tex.menu_bg.{canada,cars,divspr,light,smoke,darksmok,boom,exsmoke}.page.*` (29: `canada` `0..15`, `cars` `0..6`, and 6 single-page general banks), `tex.cars.page.{0..6}` (7), `tex.general.{divspr,light,smoke,darksmok,boom,exsmoke}` (6), and `tex.track.{canada,usa,carib,brazil,austria,iceland,japan}.page.*` (115).
- Accept whole-page PNG overrides, `patches` arrays (at most 64 patches per page), and `<page_id>.sub.<tag>` `uv_rect` sub-rectangle patches (`[x, y, w, h]` within `256×256` retail coordinates) in `"overrides"` or `"textures"`. Validate PNG `IHDR` headers and CRCs and check symlinks eagerly at pack load time, and decode/upload scene pages lazily on GPU demand via `GlTexturePageStore` with mipmaps, anisotropic filtering, per-track cache eviction, and a 256 MiB GPU cache limit.
- Keep zero-override and `hd_textures = false` frames on the bit-exact `GL_RG8UI` `GlIndexedPipeline` path without allocating extra targets. When active, switch `GlIndexedPipeline` into hybrid `RGBA8` + `RG8UI` MRT scene mode preserving source-index coverage, opaque index-0 pixels, cutouts, affine `.SHD`/`.PAN`/`transparency` LUT blending, enclosed-crack seam sealing, weather/lightning palette tinting, deferred HUD/menu artwork, and Original Graphics (`F1`/`R3`) bypass.
- `export_texture_assets` (`racing_dynamite_tools --assets build/port-assets --export-textures NEW_DIR`) atomically exports all 164 retail `.TEX` pages as opaque `256×256` `RGBA8` PNGs with a schema-1 `pack.json`.

## Phase 7 custom sessions

- Support `"tracks"` and `"cars"` arrays in `pack.json` with optional `track.json` and `car.json` sidecars, content IDs, versions, symlink-safe regular-file reads, and strict compiled track and car validation against engine bounds.
- Mount only validated files in the declared track slot (`0..6`) or car slot (`0..10`). Never mount a general `raw/` directory. Bypass custom sessions in LAN multiplayer and CLI `--race-ghost` playback. Keep `F1`/`R3` Original Graphics rendering the software view of the mounted custom content. Return to retail by starting a clean retail session.
- Assemble in-memory `CARS.PLC` and `CARS.MSH` (and optional `MENUCAR.PLC` and `MENUCAR.MSH`) banks replacing only overridden car slots while keeping all unaffected retail cars and compiled base handling unchanged. Export standalone templates for all 11 retail cars with `racing_dynamite_tools --export-cars NEW_DIR`.
- Isolate live progress, unlocks, best times, and Time Trial ghosts by content ID, version, track, and car into `<profile>/enhanced_save.json` (`"custom_content"`) and `<profile>/enhanced_ghosts/`. Leave `<profile>/IGN_WIN.BTZ` and `<profile>/GHOSTS/*.GST` byte-identical across best times, resets, settings saves, restarts, exits, slot collisions between packs, and return to retail.

## 3Dfx .TFX patch assets

- Validate the 13 optional 3Dfx patch files without following symbolic links: 6 general `64 KiB` sheets (`DIVSPR`, `LIGHT`, `SMOKE`, `DARKSMOK`, `BOOM`, `EXSMOKE`) and 7 track `64×64` sub-tile banks (`CANADA`, `USA`, `CARIB`, `BRAZIL`, `AUSTRIA`, `ICELAND`, `JAPAN`) sized as `4096`-byte multiples within per-track minimums and a `256 KiB` cap.
- Discover a 3Dfx patch root in priority order: explicit `--3dfx-dir` (fails closed when invalid), saved `launcher.json` `tfx_dir`, `<assets>/3dfx`, `<assets>/data`, then local development `3DFX` sibling directories.
- Compose patched `gfx::LisaTextures` copies non-destructively (`compose_race_tfx_textures`, `compose_menu_tfx_textures`) so `ctx.lisa.textures` and `port/core/` remain unmodified.

## HD pack upscaling pipeline

- `tools/build_hd_pack.py` and `port/tools/hd_pipeline/` build optional `4×` HD asset packs for Enhanced Edition from read-only retail files.
- Keep the PyTorch and `spandrel` virtual environment under `../runtime/hd-upscale-venv` and cached model weights under `../runtime/hd-upscale-models`. Do not modify `pyproject.toml` or `uv.lock`.
- Export the 128 retail 2D images, 164 retail 3D `.TEX` pages, beveled font glyphs, and 6 intro `.CDP` clips (522 frames) with `racing_dynamite_tools`.
- Scan `.PLC`, `.MSH`, `TEST.PFM`, and `glide_materials` tables to split each `.TEX` page into disjoint sub-tiles (`64×64`, `DIVSPR` `42×42` with an unsplit starting-grid arrow rectangle at `(31, 116, 65, 38)`, and merged multi-cell UV spans) with `opaque`, `cutout`, or `mixed` alpha rules and `wrap` or `clamp` padding.
- Decode `.SHD`-indexed sprite and track blend tiles through fitted `<TRK>.SHD` lookup tables and the `DIVSPR` starting-grid arrow through `LEVELS/CANADA/CANADA.PAN`. Keep direct `.COL` decoding for opaque and cutout track tiles such as `USA` `0xAB`.
- Optionally generate `4×` 3Dfx whole-page texture variants (`"tfx_path"` in `pack.json`) when a `.TFX` patch directory is found (`--tfx-dir` or automatic discovery). Preserve the retail `DIVSPR.TEX` starting-grid arrow rectangle inside the `DIVSPR.TFX` variant. `AssetRegistry` validates `"tfx_path"` headers without following symbolic links, and `GlTexturePageStore` caches retail and 3Dfx GPU pages separately.
- Upscale all 6 intro `.CDP` clips (522 frames) from `320×200` to `1280×800` opaque RGBA8 PNG sequences using motion-gated 3-frame temporal stabilization to reduce static dither flicker without ghosting.
- Dilate RGB colors into transparent pixels before `4×` upscaling, erase and re-composite beveled HD stat labels on `ui.car_banner.{0..10}`, anchor tile colors to the retail palette, and preserve `alpha = 255` on loading screens and intro video frames.
- Target `1024×1024` (`4×`) `.TEX` pages so an active race (up to `192 MiB` with both retail and `#tfx` variants cached) stays within the 256 MiB `GlTexturePageStore` GPU cache budget.
- Cache processed outputs by SHA-256 under `build/hd-pack-cache`, validate the generated schema-1 `pack.json`, PNG headers, and frame sequences, and keep generated packs, caches, and model weights outside Git.
- Verify finished packs with `racing_dynamite_tools --render-pack-qa OUT_DIR` (or `tools/build_hd_pack.py render-qa`), which renders `1280×720` offscreen OpenGL 3.3 comparison sheets across all 7 tracks (retail Enhanced, `4×` HD pack, and `4×` HD pack with 3Dfx), menus, and intro frames.

## Reference

See the [asset pack architecture](../../../docs/asset_pack_architecture.md) for the file format and later phases, and the [HD upscaling plan](../../../docs/hd_upscaling_plan.md) for the `4×` upscaling roadmap and QA gates.
