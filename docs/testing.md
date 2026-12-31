# Testing & Verification Guide

Racing Dynamite uses **four test layers** to verify both the native Linux/ARM64 C++20 port (`port/`) and the underlying 803-function Windows C89 oracle (`decomp/`).

Always wrap build and test commands with the workspace storage-guarded launcher (`python ../run-build-scratch.py` from `RacingDynamite-port/`, or `python ./run-build-scratch.py` from the workspace root) so temporary build trees live in `$RACING_BUILD_SCRATCH` and are cleaned up automatically.

---

## 1. Native C++20 CTest Suite (`26` tests / `25` executables)

All native unit and subsystem tests live in `port/tests/test_*.cpp` and are registered in [`port/CMakeLists.txt`](../port/CMakeLists.txt):

| CTest Target | Source File | Coverage |
| :--- | :--- | :--- |
| `rd_sdl_tests` | `port/tests/test_sdl.cpp` | SDL3 backend, window/surface lifecycle, profiles, settings, virtual joystick + SDL3 gamepad default mapping (triggers, D-Pad, axial filter, Start/Back, UI hints), intro/race/results flow |
| `rd_sdl_no_device` | `port/tests/test_sdl.cpp` (`--no-device`) | Headless/no-audio-device startup and safe fallback |
| `rd_assets_tests` | `port/tests/test_assets.cpp` | Headless pack discovery, saved and CLI order, duplicate IDs, PNG alpha and size limits, unsafe paths, symlinks, per-image fallback, menu export, and 3Dfx `.TFX` bundle validation/discovery/non-destructive sheet composition. Requires libpng 1.6 and nlohmann_json. |
| `rd_core_tests` | `port/tests/test_core.cpp` | Portable types, 32-bit pool handles, misaligned `BinaryReader`/`BinaryWriter`, engine lifecycle, CD TOC, menu settings/navigation |
| `rd_ext80_tests` | `port/tests/test_ext80.cpp` | `SoftExt80` IEEE-754 binary80 vs hardware x87 (`0` ULP conversions/arithmetic/sqrt/floor/ceil, `<=1` ULP trig, 66-bit `pi/2` signatures, `320×200 p=13` and `640×480 p=5` wave boundaries, drift angle) |
| `rd_phase4_tests` | `port/tests/test_phase4_formats.cpp` | Foundation utilities, math, synthetic formats, and retail asset readers (`.TEX`, `.MSH`, `.3DS`, `.PLC`, `.SPL`, `.LFT`, `.FNT`, `.CDP`, `.BTZ`, `.GST`) |
| `rd_phase5_tests` | `port/tests/test_phase5_gfx.cpp` | Color/palette state, surface system, sprite atlas, 2D renderer, font system |
| `rd_phase5b_tests` | `port/tests/test_phase5b_lisa3d.cpp` | Lisa3D camera, spatial grid, object transforms, visibility |
| `rd_raster_tests` | `port/tests/test_phase5b_raster.cpp` | Perspective, flat, textured, shadow, billboard, and composited polygon rasterizer |
| `rd_audio_tests` | `port/tests/test_phase6_audio.cpp` | `.WAV`/`.PAT`/`.XI`/`.RW8` decoders, virtual voice pool, software stereo PCM mixer, CD-DA transport, and zero-`toc.json` multi-format (`flac`/`ogg`/`wav`/`mp3`) music directory playback |
| `rd_input_tests` | `port/tests/test_phase6_input.cpp` | PC scancode buffer, key repeat, hotkeys, joystick axis curves |
| `rd_road_tests` | `port/tests/test_phase7_road.cpp` | Road spline geometry, rail insets, track sequences |
| `rd_vehicle_tests` | `port/tests/test_phase7_vehicles.cpp` | Vehicle setup, poses, roster, stats |
| `rd_scene_tests` | `port/tests/test_phase7_scene.cpp` | 3D race scene setup, particles, weather, skids, HUD projection |
| `rd_ground_tests` | `port/tests/test_phase7_ground.cpp` | Ground surface queries, height/slope interpolation, track hazards |
| `rd_timing_tests` | `port/tests/test_phase7_timing.cpp` | Checkpoints, laps, race clocks, standings, pursuit elimination, results |
| `rd_camera_tests` | `port/tests/test_phase7_camera.cpp` | Chase camera smoothing, split-screen viewports, display rebuilds; also serves as the native trace/pixel runner for `replay_opening_clock.py` |
| `rd_dynamics_tests` | `port/tests/test_phase7_dynamics.cpp` | Powertrain, transmission, suspension, wall/pair contacts, drift/skid dynamics, recovery easing |
| `rd_ai_tests` | `port/tests/test_phase7_ai.cpp` | AI steering, lookahead, crush timer, recovery decisions |
| `rd_launcher_tests` | `port/tests/test_launcher.cpp` | SHA-1 vectors, ISO-9660 / CUE+BIN / GOG extraction, `TocCdAudio` round-trip, `launcher.json` (incl. `tfx_dir` / `tfx_valid` + staged `.TFX` import), and unified profile extension (`enhanced.json`, `enhanced_save.json`, untouched `IGN_WIN.BTZ`) |
| `rd_enhanced_tests` | `port/tests/test_enhanced.cpp` | `EnhancedClock` 28 ms / 36 Hz stepping, video/input proxies (including `F1` graphics toggle, `F2` settings, `F3` perf overlay, `F10` Free Cam + input blocking, `F11` debug overlay, `F12` screenshot, & legacy display key gating), `FreeCameraController` wrapped sync/mouse-look/basis math, `EnhancedSettingsMenu` (including `repair_track_seams`, `procedural_chrome`, `hd_fonts`, `tfx_effects`, `texture_filter_3d`, missing-`.TFX` notice, `make_classic_3dfx_config()`, and `perf_overlay` persistence), `TrackSeamStitcher` (`loop3`/`loop4`, hollow-cap & back-wall rejection, closest-first interval dedup, `op=21` bias, retail `CANADA`/`CARIB`), Options → Graphics (`page == 10`) intercept, `lut_blend` helper, 64-bit Hor+ projection (`depth_bias == 10.0`), `InterpolationState`, and bit-for-bit 36 Hz vs 144 Hz physics determinism |
| `rd_enhanced_gl_tests` | `port/tests/test_enhanced_gl.cpp` | OpenGL 3.3 Core `GL_RG8UI` race renderer across 8 track suites (7 tracks + split-screen) × 6 resolutions (`720p`–`4K`, `21:9` Hor+, `4:3`, pause, countdown wave), Software-vs-GL `800×600` visual-parity regression checks (boost bezel, `.SHD` compositing, zero cyan terrain seams), `TrackSeamStitcher` retail GL regression checks across all 6 reported `CANADA`/`CARIB` Free Cam seam poses (`repair_track_seams` Off vs On), instant Original Graphics toggle (`Enhanced → 320×200 → 640×480 → 800×600 → Enhanced`, preserving `800×600` post-tick), HD In-Game Menu Renderer (25 pages incl. 3D `MENUCAR.MSH`, 6 languages, Language Selection toggle guard), 3Dfx Glide race rendering across all 7 tracks + split-screen (Enhanced Hor+ & Classic `640×480`), Classic 3Dfx Edition menus/race, Enhanced `3DFX EFFECTS`/`3D TEX FILTER` ×4-combo + HD `.TEX` coexistence, `F2 → Graphics` Page 1/Page 2 layout, 25-tick physics/RNG determinism under active 3Dfx rendering, `RaceRenderStats` + `draw_perf_overlay` / `draw_debug_overlay` (`F11`) / `capture_gl_screenshot` (`F12`) smoke tests, Settings and network screens, bitmap and HD chrome and fonts, closed iris and visible notices, and `--bench` frame-time & telemetry measurement |
| `rd_ui_tests` | `port/tests/test_ui.cpp` | Headless Clay arena alignment/bounds, `FocusManager` keyboard/gamepad/mouse navigation, disabled-row skipping, hit-testing, and `glide_materials` table/classifier/RGB math tests without a display |
| `rd_ui_gl_tests` | `port/tests/test_ui_gl.cpp` | OpenGL 3.3 Core `GlIndexedPipeline` (incl. `P_8` bilinear, chromakey-0, Glide blend modes `6..11`), `HdMenuBackdrop` (`TEST.PFM` at `720p`–`4K` Cover & `4:3`, plus 3Dfx backdrop), `UiFontAtlas` (`.LFT` + FreeType2), `MenuBandCompositor`, `ProceduralChromeRenderer` (1080p, 1440p, 4K, offscreen readback and GL cleanup), `ClayGlRenderer`, and `GlHorizontalWipe` (smooth HD & pixelated retro passes) |
| `rd_mod_tools_tests` | `port/tests/test_mod_tools.cpp` | Headless `track_diagnostics` (`.PLC` placement summaries, `.MSH`/`.SRF`/`.TRI` statistics, road-sequence validation warnings) and `ModToolRegistry` |
| `rd_mod_tools_gl_tests` | `port/tests/test_mod_tools_gl.cpp` | Dear ImGui `ImGuiHost` docking lifecycle, offscreen `GlRaceRenderer` RGBA8 FBO viewport (`OffscreenViewport`), and `TrackSceneInspectorTool` smoke test |

### Enhanced asset packs

Run `python ../run-build-scratch.py -- sh -ec 'ninja -C port/build-rel rd_assets_tests && port/build-rel/rd_assets_tests'` after regenerating the standalone Ninja tree. The suite creates temporary packs and tests manifest order, `discover_packs` deduplication, `find_origin` provenance and diagnostics, the decoded size budget, 128-image PNG export round trips (including transparent index zero for `ui/` and `hud/` sprites, all 54 in-race HUD sprites including `hud.sign.15` at `(168, 168)`, and per-track `.COL` opaque index zero for `loading/track.{0..6}.png`), 12 custom menu/UI/HUD `.TTF`/`.OTF` font overrides (SFNT validation, bevel RGB color validation, multi-pack fallback, and path-traversal rejection), Phase 5 media overrides (7 `audio.music.track.{02..08}`, 131 `audio.sfx.*` decoded to 8-bit mono RIFF `.WAV` with `smpl` loop points, and 6 `video.intro.*` PNG sequences with `map_intro_frame`, `evaluate_intro_fade`, ring cache, and traversal/missing-frame rejection), and the 131-SFX + 6-clip/522-frame media export round-trip (`export_media_assets`, bit-exact PCM/loop and first/last PNG parity, selective category exports, and existing-directory refusal), and Phase 6 3D `.TEX` overrides (165 `tex.*` IDs, whole-page + `patches[]` + `.sub.` `uv_rect`, bounds/traversal/corrupt rejection, and 165-page `export_texture_assets` round-trip) without a display. The SDL3 build checks multiple simultaneous replacements, preview transforms, transparent and partially transparent pixels, iris blackout, retail restoration, Results badges/cars/reveal clipping, Championship trophies/awards/retry/game-over/pause credit icons, track loading screen / emblem independence with live progress advancement, in-race HUD sprites (dial + moving vector needle + retail hub on top, hollow transparent center, labels, gears, boost bezel, turbo icons, start lights, high-tier `hud.sign.15`, scaled podium banners, pursue progress bar/cars, pause-over-HUD, HUD-off and Classic restore), custom `GlUiRenderer` beveled menu & HUD (`font.hud.speed`) font overrides + Classic restore, atomic `reload_enhanced_packs` hot reload (reorder, failed reload preservation, retail clear), Phase 5 HD intro PNG sequence playback (fade in, clip boundary hold at frame 150, `IGN2` fallback, Classic bypass, skip), and Phase 6 HD 3D `.TEX` rendering (no-pack bit-exact `GL_RG8UI` parity, race whole-page + `uv_rect` patch overrides, rain darkening & lightning flash tinting, `hd_textures=false` retail restore, and 3D menu backdrop + `MENUCAR` overrides) in `rd_enhanced_gl_tests`. `rd_mod_tools_gl_tests` also verifies `AssetPackInspectorTool` (pack discovery, winning origin, live RGBA preview texture, failed reload preservation, and ImGui rendering). The `rd_ui_gl_tests` suite also checks alpha blending across overlapping images, `render_premultiplied_sprites` clipping, a rotated and clipped quad, indexed content between two replacements, reuse of the target on the next frame, per-slot `UiFontAtlas` beveled menu & HUD (`set_hud_font_override`, `render_hud_text_rgba`) font overrides (red/blue independence, corrupt font rejection, atomic batch replace, toggle restore), and `export_beveled_font_glyphs`. Configuration and settings tests in `rd_enhanced_tests` cover save and reload of the ordered pack IDs, the `F2` → `ASSET PACKS` manager (toggle, reorder, reload, rescan, empty banner), `TocCdAudio` soundtrack overrides (duration/PCM match, corrupt fallback, restore), and `AudioOverrideVfs` + `SampleBanks` + `AudioEngine::mix` playback across retail `.WAV`, `.PAT`, and `.XI` slots.

For an interactive check, use [two different logo packs](../README.md#enhanced-menu-artwork-packs). Put the first in the profile, enable its ID, then start Enhanced with `--pack` pointing to the second. On the main menu, switch to Original Graphics with F1 and back. Check for the retail logo and then the second logo. Restart without `--pack` to see the saved logo. Verify the same behavior with bitmap chrome.

For an export check, run `python ../run-build-scratch.py -- sh -ec 'port/build-rel/racing_dynamite_tools --assets build/port-assets --export-assets "$RACING_BUILD_SCRATCH/menu"'`. Check that a second export to an existing directory fails and leaves existing files unchanged. On Track Select, check all seven cards in game order. The source sheet uses a different order. On both Car Select pages, check the mapped car, the gauges and a single set of stat labels. A preview must disappear at the midpoint of a change.

### HD CHROME and HD FONTS checks

- `rd_enhanced_tests` checks the 2-subpage `GRAPHICS` layout (10 rows total: rows `0..6` on Page 1, `3DFX EFFECTS`, `3D TEX FILTER`, and `BACK` on Page 2) and verifies immediate live apply. Older profiles default to HD CHROME on, HD FONTS AUTO, `tfx_effects` AUTO, and `texture_filter_3d` AUTO. The tests cover automatic selection, independent overrides, unknown font modes and JSON persistence.
- `rd_ui_gl_tests` reads back capsules, corners and open and closed irises at 1080p, 1440p and 4K. It checks the full-screen and overlay menu paths, notice placement above a closed iris and GL state after drawing. It verifies the 92% scale for standard HD labels, larger option descriptions and footer instructions, unchanged click targets and the bitmap fallback. The same test compares the rendered I, M and V to H in the small help font.
- `rd_enhanced_gl_tests` compares both chrome and font styles for Settings, retail menus and idle credits. It checks that changing fonts preserves hit targets and that new pixels appear inside the original label bounds. It also checks hints, toasts, notices and iris blackout.
- On both Car Select pages, `rd_enhanced_gl_tests` checks the four stat labels at full and half scale, the original gauges and logo, the closed iris and the midpoint of a car change.
- The race checks use core-generated Pause, quit and restart prompts and Results. They sample capsule rims, names and scores, check partial row reveals and HUD-off output, and verify that rendering leaves the core scratch layers unchanged.

Look for `HD FONTS beveled` in the GL test output. If no supported bold sans-serif face is available, the suite reports `HD FONTS .LFT fallback` and expects the original glyphs. For a visual check, cycle AUTO, OFF and ON with HD CHROME both on and off. Verify accented characters, disabled gray text and unchanged button positions. Check that both yellow fills are solid and the bevel stays at the edges. Switch to Original Graphics with `F1` and back. The saved choice should return.

### 3Dfx Glide & Classic 3Dfx checks

- `rd_assets_tests` validates the 13 `.TFX` patch files (size bounds, symlink rejection), priority discovery (`--3dfx-dir`, `launcher.json`, `<assets>/3dfx`, `<assets>/data`, sibling `3DFX`), and non-destructive `compose_race_tfx_textures` / `compose_menu_tfx_textures`.
- `rd_launcher_tests` tests staged `.TFX` import (skipping `.exe`/`.dll` files) and `launcher.json` `tfx_dir` / `tfx_valid` round-tripping.
- `rd_ui_tests` and `rd_ui_gl_tests` test `glide_materials` tables/classifiers/RGB math, `GlIndexedPipeline` `P_8` bilinear filtering, chromakey-0 cutouts, Glide blend modes `6..11`, and `HdMenuBackdrop` 3Dfx rendering.
- `rd_enhanced_tests` covers `make_classic_3dfx_config()`, `use_3dfx_effects` / `use_3d_bilinear` truth tables, `enhanced.json` round-trips, legacy defaults, and the missing-`.TFX` notice in `F2 → Graphics`.
- `rd_enhanced_gl_tests` (when `../3DFX` is present) sweeps all 7 retail tracks (software baseline, 3Dfx ON, bilinear-only, byte-identical software round-trip, unmutated core sheets), Classic 3Dfx Edition menus (`24/23/10/15/16/21`) and `640×480` `4:3` solo/split-screen races (`wide_panel` HUD `1×`), Enhanced `1280×720` `Hor+` ×4 toggle combos with Phase 6 HD `.TEX` coexistence, `F2 → Graphics` Page 1/Page 2 non-overlapping hit rects, and 25-tick physics/RNG determinism across alternating render modes.
- CLI smoke checks verify `--mode 3dfx` (`renderer=opengl33_3dfx`, creates `IGN_WIN.BTZ`, never writes `enhanced.json`, exits `1` on invalid `--3dfx-dir`) and `--mode enhanced` (logs a diagnostic and falls back cleanly on invalid explicit `--3dfx-dir`).

### Phase 7 custom track & car session checks

- `rd_assets_tests` exports all 11 retail cars via `export_car_assets` and reloads them through `AssetRegistry`, then verifies valid custom track loading and hard rejection for missing `.SRF`, out-of-range `.TEX` `page_offset`, XZ bounds `>= 25600`, drivable road `Y > 1800`, unsupported obstacle tag `151`, symlinked files, and car wheels exceeding the `520`-DWORD vanilla buffer.
- `rd_enhanced_tests` verifies in-memory 11-car bank assembly (`assemble_custom_car_banks`) preserves all 10 unaffected retail cars and `MENUCAR` entries verbatim, runs a full Retail ↔ Pack A ↔ Pack B (same slot 0 + reset) ↔ Pack A ↔ Retail `CustomSessionManager` lifecycle asserting byte-identical `IGN_WIN.BTZ` and `GHOSTS/*.GST`, and checks `car_overrides` / `@retail` config persistence and the `F2 → CUSTOM TRACKS → CUSTOM CARS` menu.
- `rd_enhanced_gl_tests` mounts an exported custom car + custom track and verifies both Enhanced OpenGL and Classic (`F1`) software rendering plus clean Return to Retail. `rd_mod_tools_gl_tests` checks `AssetPackInspectorTool` custom track/car counters.

### Running the 4-Config CTest Matrix

The three tests labeled `opengl` use the current SDL video driver. If the context or required assets are unavailable, the suites exit with code 77. The UI suite runs its fallback checks first when only retail assets are missing. Optional builds report skips. The release matrix below requires all three suites. Use a GL 3.3 Core display or an SDL offscreen driver with working GL support. To run only these tests in an existing SDL3 build, use `python ../run-build-scratch.py -- uvx --offline --from cmake ctest --test-dir port/build-rel -L opengl --output-on-failure` from the checkout.

The matrix checks controller discovery after the picker, inline and late dialog callbacks, failed asset imports, shared display preferences, delayed car-selection clicks, Swedish font bytes and split-screen notice targets. The separate LAN test drives both real runners, including Enhanced Settings and loss of focus.

Run from the checkout (`RacingDynamite-port/`). Some SDL video drivers report leaks even in a program that only opens and closes an empty GL context. On systems with X11 or Xwayland, prefix the command with `SDL_VIDEO_DRIVER=x11` to test that driver with leak detection enabled.

```sh
python ../run-build-scratch.py -- bash -lc '
set -euo pipefail
ROOT="$(pwd)"
run_cfg() {
  local name="$1"; shift
  local dir="$RACING_BUILD_SCRATCH/$name"
  uvx --offline cmake -S "$ROOT/port" -B "$dir" -G Ninja -DRD_BUILD_SDL3=ON -DRD_REQUIRE_GL_TESTS=ON "$@"
  uvx --offline cmake --build "$dir" -j"$(nproc)"
  uvx --offline --from cmake ctest --test-dir "$dir" --output-on-failure
}
run_cfg clang-rel-hw   -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ -DRD_ENABLE_SANITIZERS=OFF -DRD_SOFT_EXT80=OFF
run_cfg clang-rel-soft -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ -DRD_ENABLE_SANITIZERS=OFF -DRD_SOFT_EXT80=ON
run_cfg clang-san-soft -DCMAKE_BUILD_TYPE=Debug   -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ -DRD_ENABLE_SANITIZERS=ON  -DRD_SOFT_EXT80=ON
run_cfg gcc-rel-soft   -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=gcc   -DCMAKE_CXX_COMPILER=g++     -DRD_ENABLE_SANITIZERS=OFF -DRD_SOFT_EXT80=ON
'
```

---

## 2. Differential & Live Replay Suites (`200` scripts in `port/tests/replay_*.py`)

`port/tests/` contains **200** Python differential and end-to-end replay scripts that compare native Linux code directly against `IGN_WIN.EXE` (via Unicorn emulation, retained Wine captures under `build/live-session/`, or live Xwayland/SDL3 runs).

### Prerequisites
- Extracted retail assets under `build/port-assets/data` (see [portable_cpp_plan.md](portable_cpp_plan.md#running-the-sdl3-game)).
- Built Ninja tree in `port/build-san` (`python3 port/configure_ninja.py --cxx clang++ && ninja -C port/build-san -j$(nproc)` — add `--soft-ext80` to test pure-software binary80).
- Run scripts with `uv run --frozen python -B port/tests/replay_<name>.py` (provides `unicorn` and pinned dependencies).
- SDL display/focus scripts (`replay_sdl*.py`, `replay_presentation.py`, `replay_focus.py`, `replay_network_sdl.py`) use Xwayland; Wine capture modes (`--capture`) require `--private-wine`.

### Replay Families by Subsystem

| Subsystem | Representative Scripts |
| :--- | :--- |
| **Physics, math, collisions & dynamics** | `replay_collision_math.py`, `replay_walls.py`, `replay_road.py`, `replay_dynamics.py`, `replay_powertrain.py`, `replay_transmission.py`, `replay_suspension.py`, `replay_recovery.py`, `replay_ai*.py`, `replay_ground.py`, `replay_splines.py`, `replay_math.py`, `replay_unit_random.py` |
| **Weather, particles & wave transitions** | `replay_weather.py`, `replay_wave.py`, `replay_environment.py`, `replay_smoke.py`, `replay_skids.py`, `replay_lightning.py`, `replay_dirt.py`, `replay_exhaust.py`, `replay_water.py` |
| **Graphics, Lisa3D, rasterizer & HUD** | `replay_lisa*.py`, `replay_raster_packets.py`, `replay_shade.py`, `replay_surface*.py`, `replay_fonts.py`, `replay_hud*.py`, `replay_bitmap_hud.py`, `replay_finish_hud.py`, `replay_progress.py`, `replay_palette_filters.py`, `replay_color.py`, `replay_sprites.py`, `replay_textures.py`, `replay_resources*.py` |
| **Audio, mixer & CD-DA** | `replay_audio*.py`, `replay_mixer.py`, `replay_sample_banks.py`, `replay_cd_transport.py`, `replay_music.py`, `replay_skid_audio.py`, `replay_sound*.py` |
| **Input, keyboard & virtual joysticks** | `replay_input.py`, `replay_keyboard.py`, `replay_joystick.py`, `replay_menu_joystick.py`, `replay_race_joystick.py`, `replay_bindings.py` |
| **Menus, intro, profiles, saves & modes** | `replay_menu*.py`, `replay_cdp.py`, `replay_intro*.py`, `replay_profile*.py`, `replay_save_trial.py`, `replay_ghost.py`, `replay_single_race.py`, `replay_championship*.py`, `replay_awards.py`, `replay_split_awards.py`, `replay_results*.py`, `replay_standings.py`, `replay_retry.py` |
| **SDL3 display, focus & multiplayer** | `replay_sdl*.py`, `replay_presentation.py`, `replay_focus.py`, `replay_video_modes.py`, `replay_display_keys.py`, `replay_network_sdl.py`, `replay_lobby.py`, `replay_roster.py`, `replay_packets.py` |
| **Live synchronized trace & pixel compare** | `replay_opening_clock.py` (drives `rd_camera_tests` against retained Windows captures under `build/live-session/`) |

### Live LAN regression

Use `python ../run-build-scratch.py -- uv run --frozen python -B port/tests/replay_network_sdl.py --executable port/build-rel/racing_dynamite` from the checkout with retail assets in `build/port-assets`. The test uses Xwayland and `xdotool` on isolated displays. It checks race updates on both peers during pause and resume, then checks the Enhanced settings overlay, focus loss and orderly disconnect.

### Common Replay Commands

Run from `RacingDynamite-port/`:

```sh
# 1. Core math / physics / wave / weather / save / awards sweep (9 scripts; add --soft-ext80 to configure_ninja.py for SoftExt80)
python ../run-build-scratch.py -- bash -lc '
set -euo pipefail
python3 port/configure_ninja.py --cxx clang++
ninja -C port/build-san -j"$(nproc)"
for s in replay_collision_math.py replay_walls.py replay_road.py replay_save_trial.py \
         replay_wave.py replay_recovery.py replay_weather.py replay_awards.py; do
  uv run --frozen python -B "port/tests/$s"
done
uv run --frozen python -B port/tests/replay_single_race.py build/live-session/full-single-race/windows
'

# 2. Live Windows-vs-Linux Canada Pursue comparisons against retained captures
python ../run-build-scratch.py -- bash -lc '
uv run --frozen python -B port/tests/replay_opening_clock.py \
  build/live-session/mode-pursue-CANADA-45sec --out "$RACING_BUILD_SCRATCH/pursue-45s"
uv run --frozen python -B port/tests/replay_opening_clock.py \
  build/live-session/mode-pursue-CANADA-results-pixels --out "$RACING_BUILD_SCRATCH/pursue-results"
'

# 3. Phase 8 SDL3 presentation, multiplayer & virtual joystick suite
python ../run-build-scratch.py -- bash -lc '
set -euo pipefail
for s in replay_network_sdl.py replay_lobby.py replay_presentation.py replay_focus.py \
         replay_sdl_flags.py replay_sdl_pause.py replay_sdl_media.py replay_video_modes.py \
         replay_joystick.py replay_menu_joystick.py replay_race_joystick.py; do
  uv run --frozen python -B "port/tests/$s"
done
'
```

---

## 3. Windows C89 Oracle & Tooling Tests (`tests/` + `.githooks/pre-commit`)

- **Behavioral proof suites (`275` directories under `tests/*/`)**: Qualify the `803/803` pure C Windows functions compiled with pinned VC4.2 `/TC` under the incremental `behavior-v2` gate (see [workflow.md](workflow.md)). Pass `RACING_FORCE_FULL_GATE=1` to force a full replay.
- **Tooling & contract tests (`121` modules in `tests/test_*.py`)**: Unit tests for tracking records, storage budgets, symbol tables, and build tooling; **89** core tests execute automatically on every commit via `.githooks/pre-commit`.
- **Standalone staged verification** (from `RacingDynamite-port/`):
  ```sh
  python ../run-build-scratch.py --private-wine -- sh .githooks/pre-commit
  ```
- **Live inventory & status tools**:
  ```sh
  python -B tools/linux_inventory.py   # 803 functions: 498 verified, 254 partial, 51 missing
  python tools/port_status.py          # Windows C89 oracle status
  ```

---

## 4. `SoftExt80` Zero-Leak & Zero-x87 Static Audits

When modifying extended-precision paths or Python code generators, verify that `RD_SOFT_EXT80=ON` emits **0** raw `long double` / `*L` / `*l` leaks in generated `.c` files and **0** x87 instructions in `librd_core.a`. The x86 software build automatically runs [check_no_x87.py](../port/check_no_x87.py) with `objdump` or `llvm-objdump` after archiving. The check covers compiler-generated instructions such as `fprem`. See [SoftExt80](soft_ext80.md) for the generated-source check.
