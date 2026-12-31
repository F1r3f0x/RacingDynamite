# Enhanced Edition Architecture & Implementation

This document specifies the design, module boundaries, data formats, rendering pipeline, frame interpolation strategy, and implementation status for the **Enhanced Edition** of Racing Dynamite, alongside the integrated **Launcher** and pre-game **Main Menu**.

> **Status**: Phases 1–4, the bit-exact `GL_RG8UI` visual-parity renderer upgrade, and the Clay UI + HD `TEST.PFM` moving backdrop + HD in-game menus + Dear ImGui mod tools migration ([`ui_framework_plan.md`](ui_framework_plan.md)) are **implemented and verified** with zero modifications to `port/core/` or `decomp/`.

---

## 1. Overview & Goals

- **Single executable (`racing_dynamite`)**:
  1. **Launcher** — auto-opens on first run (or when assets are missing/incomplete, or via `--launcher`) to locate original game media (Retail CD or GOG), extract game data and soundtrack, and validate files.
  2. **Pre-Game Main Menu** — presents **only three options**: **Play Original**, **Play Enhanced**, and **Exit** (Keyboard + SDL3 Gamepad).
  3. **Chosen Edition** — launches either the faithful 1997 **Original Edition** or the **Enhanced Edition**.
- **Enhanced Settings inside Enhanced Edition**: Configuration for Enhanced features lives strictly inside the Enhanced game (never in the pre-game Main Menu or Original Edition).
- **Initial Enhancement Goals**:
  - **Arbitrary resolutions** with **Hor+ widescreen** support (including 1080p, 1440p, 4K, ultrawide, `Match Window`, and custom `W × H`).
  - **Arbitrary frame rates** (`36` / `60` / `90` / `120` / `144` / `165` / `240` / `Match Display` / `Unlimited` + VSync) with **physics-preserving frame interpolation** so gameplay physics remain 100% identical to the original game.
  - **GPU-accelerated rendering** via **OpenGL 3.3 Core** (through SDL3 `SDL_GL_*`) with embedded GLSL 330 shaders.
- **Unified extensible profile**: Original and Enhanced share `IGN_WIN.BTZ` and `GHOSTS/*.GST` unchanged, while Enhanced stores its settings and future gameplay progression in versioned JSON sidecars.
- **Strict architectural constraint**: **zero modifications to `port/core/` (`librd_core.a`) or `decomp/`**. Original Edition stays bit-for-bit faithful to `IGN_WIN.EXE`, and all 18 original CTest targets (21 total with Launcher and Enhanced tests), `rd_headless`, `SoftExt80`, and `.githooks/pre-commit` remain unchanged by construction.

---

## 2. Zero-Core-Touch Architecture

`librd_core.a` already supports strict external layering through two properties:

1. **Dependency-injected HAL services** ([`port/core/include/rd/core/context.hpp`](../port/core/include/rd/core/context.hpp)): `PlatformServices` injects virtual interfaces for `IClock`, `IVideoOutput`, `IAudioOutput`, `IInputSource`, `IFileSystem`, `ICdAudio`, and `INetworkTransport`.
2. **Public read-accessible scene and simulation state** across `EngineContext`:
   - `ctx.world` — racers, physics, cameras, scene, vehicles, placements, checkpoints, particles, weather, skids, replay, raster tables (all 3 HUD tiers + `panel_lookup` / `shade` / `table` / `transparency`), instruments, fonts, sprites, pause, results, timing, and settings.
   - `ctx.lisa` — `spatial_objects`, `textures.sheets` (`mip_level()`, `expanded_plane()`), `camera`, `sine`, and `visibility_region`.
   - `ctx.primary_surface`, `ctx.fonts`, `ctx.sprites`, `ctx.menu`, and `ctx.menu_graphics`.

```mermaid
flowchart TD
    L["Launcher (port/launcher/) - Locate CD or GOG, extract assets and music, validate"] --> MM["Main Menu (port/apps/racing_dynamite/) - Play Original | Play Enhanced | Exit"]
    MM -->|Play Original| ORIG["Original Runner - Unmodified rd::Engine + SDL3 Backend"]
    MM -->|Play Enhanced| ENH["Enhanced Runner (port/enhanced/) - Fixed 28 ms Clock Proxy + Input/Video Proxies"]
    ORIG --> CORE["port/core/ (librd_core.a) - UNTOUCHED 36 Hz sim / 72 Hz physics / AI / audio / .BTZ / .GST"]
    ENH -->|"Advances active races in 28 ms steps"| CORE
    ENH --> SNAP["Interpolation Snapshotter - prev and curr poses, cameras, .POS, particles, weather"]
    SNAP --> REND["Enhanced GPU Renderer (port/enhanced/) - OpenGL 3.3 Core, Hor+, scaled HUD, shared menu renderer"]
    REND --> SDL["SDL3 Backend (port/backends/sdl3/) - Window, OpenGL context, input, gamepad, audio"]
```

### Module Boundaries

| Module | CMake / Ninja Target | Responsibility |
| :--- | :--- | :--- |
| `port/launcher/` | `rd_launcher` | Media detection, CD/ISO/CUE/GOG/`innoextract` extraction, `toc.json` generation, asset validation, `launcher.json`, and SDL3 Launcher UI. |
| `port/enhanced/` | `rd_enhanced` / `rd_enhanced_sdl` | `EnhancedRunner` and HAL proxies, interpolation, OpenGL 3.3 Core scene providers, scaled HUD, shared menu renderer, Enhanced Settings and profile extensions. |
| `port/backends/sdl3/` | `rd_backend_sdl3` | Unmodified faithful SDL3 backend for Original Edition; exposes SDL3 window/input/gamepad/audio/GL primitives for Launcher, Main Menu, and Enhanced Edition. |
| `port/apps/racing_dynamite/` | `racing_dynamite` | Single executable orchestrating CLI flags, Launcher, 3-option Main Menu, unified profile routing, and launching Original or Enhanced mode. |
| `port/core/` | `rd_core` (**untouched**) | Faithful 36 Hz simulation / 72 Hz physics, AI, audio mixer, `.BTZ`/`.GST` formats, and original 320×200 / 640×480 / 800×600 renderer (`git diff port/core/ decomp/` remains empty). |

### Proxy & Fixed-Timestep Strategy

`EnhancedRunner` wraps `rd::Engine` via three HAL proxies without modifying `rd_core`:

- **`EnhancedClock` (`hal::IClock`)**: Advances active races in 28 ms steps. The runner keeps `ctx.world.settings.resolution_mode` synchronized to the active `classic_resolution` (`320×200`, `640×480`, or `800×600`) so instant `F1`/`R3` Original ↔ Enhanced swaps never drop to `320×200`.
- **`EnhancedVideoProxy` (`hal::IVideoOutput`)** forwards menus, intros, CD prompts and loading screens to the GPU presenter. In active races the GL renderer presents the frame. The runner can also skip duplicate software scene drawing once the texture sampler has finished. It keeps the software HUD logic and restores drawing for Classic, display changes, pauses and wipes.
- **`EnhancedInputProxy` (`hal::IInputSource`)**: Forwards keyboard and gamepad state during gameplay, intercepts the instant Original/Enhanced graphics toggle (`F1` / Gamepad `R3`), Enhanced Settings (`F2` / Gamepad `Back`), Performance Overlay (`F3`), Free Cam (`F10`), Debug Overlay (`F11`), and Overlay Screenshot (`F12`), unblocks legacy display keys (`Numpad +`/`-`, `-`/`=`) while Original graphics are active, blocks driving/pause inputs cleanly while `settings_open` or `set_free_cam_active(true)` is active, and tracks physical releases while overlays consume input.

The runner uses the following rules.
- **Exact RNG & physics parity**: `ai_random` (which `rd_core` touches inside `render_scene` and `draw_hud`), 72 Hz physics (`while (physics_accumulator > 0.5)` in [`driving.cpp`](../port/core/src/race/driving.cpp)), AI decisions, `.GST` ghosts, and LAN multiplayer remain bit-for-bit identical.
- **Zero exposure to legacy core limits**: `port/core/` never hits its hardcoded `width <= 1400`, `height <= 600`, `rows[600]` ([`lisa_packets.h`](../port/core/include/rd/core/gfx/lisa/lisa_packets.h)), `TriangleEdgeBuffer::kMaxRows = 700` ([`renderer_2d.hpp`](../port/core/include/rd/core/gfx/renderer_2d.hpp)), `transition.cpp` 800×600 cap, or 32-bit vertex transform overflows in [`lisa_transform.cpp`](../port/core/src/gfx/lisa/lisa_transform.cpp).
- **Read-only rendering guarantee**: Rendering must preserve simulation state. The GL tests compare RNG, racer, physics and object state before and after rendering. Font alignment changes are scoped to drawing.

---

## 3. Unified Profile & Extensible Save Data Layout

Original and Enhanced share a single `<profile>/` directory (default: SDL3 per-user preference directory; override: `--profile DIR`) so progress, best times, unlocks, and ghosts stay unified while future Enhanced gameplay content gets a clean, versioned extension.

| Path | Owner | Purpose |
| :--- | :--- | :--- |
| `<profile>/IGN_WIN.BTZ` | Shared (Original + Enhanced) | Untouched binary version-30 settings, unlocks, difficulty tier, best times, and key bindings (1:1 compatible with `IGN_WIN.EXE`). |
| `<profile>/GHOSTS/*.GST` | Shared (Original + Enhanced) | Untouched retail ghost recordings for the 7 original tracks. |
| `<profile>/enhanced.json` | Enhanced only | Schema-versioned Enhanced display, frame-rate, interpolation, and rendering settings (never affects Original Edition). |
| `<profile>/enhanced_save.json` | Enhanced only | Schema-versioned extension storing future Enhanced-only gameplay save data (new cars, tracks, championships, modes, records) without touching `IGN_WIN.BTZ`. |
| `<profile>/enhanced_ghosts/` | Enhanced only | Future ghost recordings for Enhanced-only tracks, cars, or modes. |
| `<pref>/launcher.json` | Launcher | Configured assets path, music/TOC path, detected media source, and validation metadata. |

On profile load Enhanced remembers the two Original display selectors. Every shared save exports those values, including the derived screen size, alongside current records, controls and unlocks. Changes to Classic resolution in Enhanced stay in `enhanced.json`.

All JSON writes use atomic temporary-file + `rename()` replacement matching [`profile.hpp`](../port/apps/racing_dynamite/profile.hpp).

### JSON Schema Sketches

#### `<pref>/launcher.json`

```json
{
  "schema_version": 1,
  "assets_dir": "/path/to/assets",
  "music_dir": "/path/to/assets/music",
  "toc_path": "/path/to/assets/toc.json",
  "source_kind": "retail_cd",
  "validated_at": "2026-12-23T00:00:00Z",
  "data_valid": true,
  "music_tracks": 7
}
```

#### `<profile>/enhanced.json`

```json
{
  "schema_version": 1,
  "display_mode": "windowed",
  "resolution_mode": "match_window",
  "custom_width": 1920,
  "custom_height": 1080,
  "aspect_mode": "hor_plus",
  "hud_scale": "auto",
  "fps_limit": "match_display",
  "vsync": "on",
  "interpolation": true,
  "menu_filter": "nearest",
  "menu_backdrop_aspect": "cover",
  "procedural_chrome": true,
  "hd_fonts": "auto",
  "enabled_packs": [],
  "classic_resolution": "320x200",
  "perf_overlay": false
}
```

The ordered `enabled_packs` array selects installed [Enhanced artwork packs](asset_pack_architecture.md#active-menu-pack-format). Its default is empty. The last valid replacement wins. Repeated `--pack DIR` options apply after the saved choices for one session. Reset Defaults on the existing settings pages preserves this list.

#### `<profile>/enhanced_save.json`

```json
{
  "schema_version": 1,
  "unlocks": {},
  "track_records": {},
  "championships": {},
  "custom_content": {}
}
```

Unknown keys inside `enhanced_save.json` are preserved across saves where possible, and schema migrations are keyed strictly on `schema_version`.

---

## 4. Integrated Launcher (`port/launcher/`)

The Launcher is compiled into `racing_dynamite` (`rd_launcher`). Interactive startup opens it when assets are missing or fail validation. The `--launcher` flag always opens it. Startup resolves paths before deciding whether to display the UI, including for `--host`, `--join`, `--race-ghost`, `--debug-socket`, and `--ticks`. An explicit `--assets` takes precedence over a valid installation in `launcher.json`. Development builds also check `build/port-assets` and the legacy `<pref>/assets` location. The saved audio paths apply only to the saved installation. `--music-dir` takes precedence for playback.

The Launcher reads existing asset directories in place. Each extraction creates a separate private directory named `<pref>/assets-XXXXXX` with a unique suffix. The Launcher validates that directory independently and checks the selected files again on Continue. It then saves absolute paths by atomically replacing `<pref>/launcher.json`. A failed save leaves the previous selection intact. Canceling removes only unpublished imports. Previous installations stay on disk, so an interrupted import cannot overwrite an active installation.

### Supported Media Sources

1. **Original Retail CD**:
   - Physical or virtual optical drive (e.g., `/dev/sr0`) via Linux `CDROMREADTOCHDR` / `CDROMREADTOCENTRY` / `CDROMREADAUDIO` ioctls, encoding Red Book audio tracks to lossless FLAC (`music/track02..08.flac`) via `libsndfile` and generating `toc.json`.
   - Mounted CD directory (copies required data files and imports soundtrack if present).
   - Disc image files (`.cue` + `.bin`, `.iso`) via a native C++ ISO-9660 / 2352-byte Mode1/Mode2 extractor matching [`tools/extract_assets.py`](../tools/extract_assets.py) and [`tools/port_cd.py`](../tools/port_cd.py).
2. **GOG Release**:
   - Installed GOG directory containing `game.gog` and `.ogg` / `.flac` / `.mp3` soundtrack files.
   - Standalone `game.gog` disc image.
   - GOG `.exe` installer via optional `innoextract` subprocess invocation (if `innoextract` is not installed on the system, gracefully reports the missing helper and prompts for an extracted GOG folder or `game.gog`).

### Asset Validation Checklist

- The required directories `LEVELS/`, `CARS/`, `BALTAZAR/`, and `FONTS/` must contain data. Check for nonempty `MENUBKG.DAT` and `N_SYSGFX.PIC` files and for a nonempty `LEVELS/<track>/<track>.PLC` for each of `CANADA`, `USA`, `CARIB`, `BRAZIL`, `AUSTRIA`, `ICELAND`, and `JAPAN`. This checks the installation layout. It does not decode every resource.
- Optional SHA-1 integrity verification against known retail / GOG dumps (matching `KNOWN_HASHES` in [`tools/extract_assets.py`](../tools/extract_assets.py)).
- Soundtrack scan reporting found music tracks and generated `toc.json` status (music remains optional so the game can launch without audio tracks if desired).

### Launcher UI

- Native file and folder dialogs (`SDL_ShowOpenFolderDialog`, `SDL_ShowOpenFileDialog`) can finish immediately or after the Launcher closes. The callback owns its response until completion. Manual path entry remains available if SDL cannot open a dialog.
- Full keyboard and SDL3 gamepad navigation.
- Live extraction progress bar, validation summary, and direct transition to the Main Menu once assets are ready.

---

## 5. Pre-Game Main Menu & CLI Overrides (`port/apps/racing_dynamite/`)

Once assets are validated, the executable displays a minimal **Main Menu** containing **only three options**:

1. **Play Original** — launches unmodified `rd::Engine` with the SDL3 backend (using `<profile>/IGN_WIN.BTZ` and `<profile>/GHOSTS/`). The backend enumerates connected joysticks after the picker closes and ignores duplicate connection events for the same SDL instance ID.
2. **Play Enhanced** — launches `EnhancedRunner` (`port/enhanced/`) with the OpenGL 3.3 Core GPU renderer and frame interpolation (sharing `<profile>/IGN_WIN.BTZ` and `<profile>/GHOSTS/`, plus `enhanced.json` / `enhanced_save.json`).
3. **Exit** — closes the application cleanly.

The picker requests procedural capsules and beveled fonts. It can run with the fallback fonts and backdrop. Enhanced Settings is available only inside Enhanced Edition.

### CLI Options

| Flag | Behavior |
| :--- | :--- |
| `--launcher` | Force-open the Launcher setup UI even if assets are already valid. |
| `--mode original\|enhanced` | Bypass the Main Menu and launch the specified edition directly. |
| `--perf-overlay` | Start Enhanced Edition with the Performance & Runtime Diagnostics Overlay enabled. |
| `--assets DIR` | Override the asset root (defaults to `launcher.json` or `build/port-assets`). |
| `--music-dir DIR` | Stream soundtrack tracks directly from a folder without `toc.json`. |
| `--profile DIR` | Use an isolated unified profile directory. |
| `--no-intro` | Skip the 6 intro clips on startup. |
| `--race-ghost FILE` | Drive against a recorded `.GST` ghost. |
| `--host IPv4:PORT` / `--join IPv4:PORT` | Direct LAN/loopback multiplayer setup. |
| `--ticks N` | Run a bounded number of ticks and exit. |

Automated/scripted flags (`--ticks`, `--race-ghost`, `--host`, `--join`) automatically skip the interactive Launcher and Main Menu so existing smoke tests remain non-interactive.

---

## 6. In-Game Enhanced Settings Menu (`port/enhanced/`)

Enhanced Settings exist **only inside Enhanced Edition** and are reachable in two ways:

1. **Dedicated shortcut**: **`F2`** (keyboard) or **`Back` / `Select`** (SDL3 gamepad) from Enhanced menus and in-race pause, indicated by a subtle on-screen prompt badge.
2. **Menu route**: Selecting **Options → Graphics** (`ctx.menu.active_page == 10`) while running in Enhanced Edition.

Settings freeze the local simulation in offline play. LAN sessions keep polling peers and advancing race time during settings, local pause and focus loss. The input adapter consumes physical releases in all modes so the next press is recognized. Apply writes `<profile>/enhanced.json` atomically.

| Setting | Options | Notes |
| :--- | :--- | :--- |
| **Display Mode** | `Windowed`, `Borderless Fullscreen`, `Fullscreen` | Applied via SDL3 window flags. |
| **Race Resolution** | `Match Window / Native`, presets (`640×480`, `800×600`, `1280×720`, `1600×900`, `1920×1080`, `2560×1080`, `2560×1440`, `3840×2160`), **Custom `W × H`** | Any valid even dimensions supported. `Match Window` dynamically tracks resize events. |
| **Aspect / FOV** | `Auto (Hor+ Widescreen)`, `4:3` | Hor+ preserves classic vertical FOV and expands horizontal FOV cleanly on 16:9 / 16:10 / 21:9. |
| **HUD Scale** | `Auto`, `1×`, `2×`, `3×`, `4×` | `Auto = max(1, round(H / 600))`. Integer scaling keeps HUD sprites and bitmap fonts sharp. |
| **Frame Rate Limit** | `36 (Original)`, `60`, `90`, `120`, `144`, `165`, `240`, `Match Display`, `Unlimited` | Governs render cadence only. Active races use the same 28 ms step at all render rates. |
| **VSync** | `Off`, `On`, `Adaptive` | Applied via `SDL_GL_SetSwapInterval`. |
| **Frame Interpolation** | `On`, `Off` | Smooth high-FPS rendering between 28 ms simulation steps. |
| **Menu Scaling Filter** | `Nearest`, `Linear` | Controls filtering for 4:3 pillarboxed 320×200 original menus and `.CDP` intro clips. |
| **Classic Resolution** | `320×200`, `640×480`, `800×600` | Sets the software resolution used by Original Graphics mode (`F1` / `R3`); updates live when toggled on. |
| **HD Chrome** | `On`, `Off` | Draws native-resolution capsules for menus, Pause, confirmations, Results, retry choices, hints and toasts. Also controls rounded corners and the iris. Defaults to On and applies immediately. |
| **HD Fonts** | `Auto`, `Off`, `On` | Auto follows HD Chrome. Off uses retail bitmaps. On requests beveled FreeType text even on bitmap bands. The race HUD stays unchanged. |
| **3D Seam Repair** | `On`, `Off` | Load-time 3D static-track seam stitcher (`TrackSeamStitcher`) that closes 1997 `.MSH` T-junction wedges and narrow open slits (`loop3`/`loop4`/`ribbon`) with live UV sampling and exact painter's-order buckets. Active in Enhanced mode only (`repair_track_seams` in `enhanced.json`, default `On`). |
| **Performance Overlay** | `Off`, `On` | Real-time FPS, sparkline, loop/renderer breakdown, and runtime info HUD (also toggled anytime with **`F3`**). |
| **Actions** | `Apply`, `Reset Defaults`, `Back` | Persists to `<profile>/enhanced.json`; never touches `IGN_WIN.BTZ`. |

### Performance & Runtime Diagnostics Overlay (`F3` / `--perf-overlay`)

Toggleable anytime with **`F3`**, via **Enhanced Settings → Performance Overlay**, or at startup via `--perf-overlay` ([`perf_stats.hpp`](../port/enhanced/include/rd/enhanced/perf_stats.hpp), `GlRaceRenderer::last_stats()`, `GlUiRenderer::draw_perf_overlay()`):

- **Frame Pacing & Sparkline**: Smoothed FPS, frame time (`ms`), `1% Low` FPS, rolling `Min/Max`, and a live 120-frame bar sparkline with `16.67 ms` (60 FPS) and `27.78 ms` (36 Hz) reference lines.
- **Main-Loop & Race Breakdown**: Per-stage timings (`Sim` + steps/Hz, `Aud`, `Ren`, `UI`, `Swp`, `Pac`) and race sub-phases (`Syn`, `Cul`, `Drw`, `Sem`, `HUD`, `Res`), plus object/triangle/draw-call/barrier (`Bar`)/blit/upload counters.
- **Running Info**: Build flavor (`Release(-O2)` vs `Sanitizer(ASan/UBSan)`, compiler, `x87`/`SoftExt80`), `GL_RENDERER`, `GL_VERSION`, SDL video driver, Window → FBO resolution & refresh rate, active Enhanced config (including actual `SDL_GL_GetSwapInterval`), and current track/mode state.

### Geometry & Camera Debug Tools (`F10` Free Cam, `F11` Debug Overlay, `F12` Screenshots)

Ephemeral session debugging tools (not persisted to `enhanced.json`) designed for inspecting and reproducing geometry gaps:

- **Geometry & Race Debug Overlay (`F11`)** ([`debug_overlay.hpp`](../port/enhanced/include/rd/enhanced/debug_overlay.hpp), `GlUiRenderer::draw_debug_overlay()`): Top-right cyan-accented monospace HUD (non-overlapping with `F3` top-left and `[F1]/[F2]` bottom-right). Displays track name/index, Enhanced/Classic mode, formatted race clock & raw seconds/elapsed/countdown, `Race` (`timing.updates`) / `Phys` (`timing.physics_steps`) / `App` ticks, `interp_alpha`, `ai_random`, viewport/render dims, projection `scale_x`/`scale_y`/`depth_bias`/`seam_radius`, per-view car position/ground delta/orientation (degrees)/speed/gear/lap/road section/gate/ground hit handle/state flags, effective `LisaCamera` position/target/angles (degrees + raw LISA tenths)/zoom/region/mode, `RaceRenderStats` object & triangle cull counts (`frustum_culled_objects`, `culled_depth_tris`, `culled_near_tris`, `culled_backface_tris`, `Stitch:<drawn>/<cached>` via `stitch_tris_drawn` / `stitch_tris_cached` or `Stitch:Off`), and the 3 closest linked `.PLC` placements (`#idx(h<handle> t<type> d<dist>)`).
- **In-Race Free Cam (`F10`)** ([`free_camera.hpp`](../port/enhanced/include/rd/enhanced/free_camera.hpp), `FreeCameraController`): Available in Enhanced races (running or paused). Syncs seamlessly from the live View 0 `LisaCamera` (normalizing wrapped LISA `[0, 3600)` pitch angles), engages SDL relative mouse mode for mouse look, derives movement axes directly from `build_camera_basis()`, supports `WASD`/Arrows, `E`/`Space` (up), `Q`/`C` (down), `Shift` (3× fast), `Ctrl` (0.25× slow), Mouse Wheel speed scaling, and `R` (snap back to car). Suppresses `rd_core` driving/pause inputs via `EnhancedInputProxy::set_free_cam_active(true)`, hides the race HUD/pause overlay for an unobstructed view, updates `F11`'s Cam0 & nearest `.PLC` list to the Free Cam pose, and cleanly returns to the car camera while releasing relative mouse mode on `F10`, `F2` Settings, `F1` Classic switch, leaving the race, focus loss, or exit.
- **Overlay-Inclusive Screenshots (`F12`)** (`capture_gl_screenshot()` in [`gl_ui_renderer.cpp`](../port/enhanced/src/gl_ui_renderer.cpp)): Captures `FBO 0` *after* all overlays (`F11`, `F3`, `F2`) are drawn and right before `SDL_GL_SwapWindow`, flips vertically with opaque alpha (`255`), saves PNG via `SDL_SavePNG` (BMP fallback on SDL < 3.4) to `<profile>/screenshots/rd_<TRACK|MENU>_<YYYYMMDD>_<HHMMSS>.png`, prints the full path to stdout, and displays a confirmation toast starting on the next frame.

---

## 7. GPU Renderer — OpenGL 3.3 Core (`port/enhanced/`)

- **Context & shaders**: SDL3 `SDL_GL_*` OpenGL 3.3 Core profile with embedded GLSL 330 shaders (no external build-time shader compiler dependency in CMake or Ninja).
- **64-bit Hor+ Widescreen Transform & Culling** ([`lisa_projection.cpp`](../port/enhanced/src/lisa_projection.cpp)):
  - Computes square-pixel focal length from viewport height: `scale_x = scale_y = height * 550.0 / 600.0` (preserving the vertical FOV of original `800×600` while expanding horizontal FOV naturally on widescreen and ultrawide displays, including split-screen viewports).
  - Uses **`depth_bias = 10.0`** (`min_depth = 40.0`, matching 640×480 / 800×600 `rd_race_display(1/2)`) rather than mode-0's `25.0`, preventing near-camera cliff/tunnel triangles from bypassing `depth_sum <= 600` culling and covering the viewport.
  - Iterates all linked `ctx.lisa.spatial_objects` with 64-bit/`double` frustum culling (far plane `150,000.0`, conservative radius padding `max(radius, 500) + 256`) and disables legacy 1997 `vis_region` (`option_c`) far-side culling (verified zero cross-region overlaps across all 7 retail tracks; eliminates Hor+ empty-map voids and chunk pop-in).
- **Exact Depth Ordering**:
  - Preserves LISA's back-to-front painter's order with an expanded **`16,384`-bucket** depth table (preventing far-depth clamping at `5999` on `CARIB`/`BRAZIL`) and all material/extended biases (`-76`, `-80`, `-84`, `-92`).
- **Full LISA Opcode Coverage**:
  - `1, 2`: flat and lookup points.
  - `7, 8`: depth-scaled (`.SHD`) and fixed-scale (`.PAN`) billboards (fog, smoke, dust, turbo flame, lights, flares — normalized to Enhanced resolution relative to `ctx.world.scene.projection` so sprites stay circular).
  - `11, 12, 13`: flat, shaded, and lookup lines (including rain streaks via `.SHD`).
  - `15, 16`: flat and Gouraud-shaded triangles (`.TAB`).
  - `17, 21`: opaque textured triangles (solid terrain/geometry, coverage tag `1`).
  - `18, 22`: cutout textured triangles (`transparency`, zero-snapshot `if (idx == 0u) discard;`, coverage tag `2`).
  - `19, 23`: LUT-blended textured triangles (`.SHD` — water, jungle canopy, ski-lift truss, light cones).
  - `20`: LUT-blended shadow and tiremark triangles (`.SHD`).
- **Bit-Exact `GL_RG8UI` Palette-Indexed GPU Pipeline** ([`gl_race_renderer.cpp`](../port/enhanced/src/gl_race_renderer.cpp)):
  - Replaces the earlier planned approximate `GL_ONE, GL_SRC_ALPHA` RGB blend (which could not accurately represent `.SHD`'s nonlinear over-brightened glow/fire/lights or palette-specific remaps). Standalone `lut_blend.{hpp,cpp}` remains unit-tested in `librd_enhanced`, while `GlRaceRenderer` performs exact indexed LUT lookups on the GPU.
  - Renders every race frame into paired unsigned-integer offscreen FBOs (`idx_fbo_` / `snap_fbo_`, `GL_RG8UI`):
    - Channel `.r` (`0..255`): exact 8-bit palette index.
    - Channel `.g` (`0`, `1`, or `2`): coverage tag (`0` = sky/uncovered crack, `1` = solid opaque 3D geometry, `2` = cutout/blended/overlay pixels).
  - Uploads all four raw 64 KiB 8-bit LUTs to a single `256×256×4` `GL_R8UI` `GL_TEXTURE_2D_ARRAY` (`luts_tex_`):
    - Layer `0`: `.TAB` (`LisaLookup::none` — op `1, 11, 12, 15, 16`).
    - Layer `1`: `.SHD` (`LisaLookup::active_shade` — op `2, 7, 13, 19, 20, 23`).
    - Layer `2`: `transparency` (`LisaLookup::transparency` — op `18, 22`).
    - Layer `3`: `.PAN` (`LisaLookup::shade` — op `8` and HUD / Wave / Results / Corners / Pause overlays).
  - Uses an exact pixel-AABB overlap batcher (`BlendRect` with O(1) union-bbox fast-reject, `v.w > 0.01f` front check, `±1 px` pad, and shared `group_id` per 2-triangle quad for 2D quads and consecutive 3D `op 19/20/23` triangles sharing ≥2 vertices) to preserve exact sequential painter's order for LUT-blended primitives without self-splitting quads.
  - Uses `glTextureBarrier()` (`GlApi::has_texture_barrier`, loaded on GL 4.5+ / `GL_ARB_texture_barrier` / `GL_NV_texture_barrier`) to read `idx_tex_` directly with `0` snapshot blits, falling back automatically to dirty-rect `glBlitFramebuffer` snapshots (`idx_fbo_` → `snap_fbo_`) on strict GL 3.3 Core.
- **Watertight Unrotated Transform, Load-Time 3D Seam Stitcher & Enclosed-Crack Seam-Seal Pass**:
  - Unrotated track chunks add local offsets in world space `(obj_pos + v) - cam_pos` before the `view_mat` multiply so shared chunk edges produce bit-identical clip coordinates.
  - **Load-time 3D Static-Track Seam Stitcher** ([`track_seam_stitcher.hpp`](../port/enhanced/include/rd/enhanced/track_seam_stitcher.hpp), toggleable live via **Enhanced Settings → 3D Seam Repair** / `repair_track_seams`, default `On`): welds static unrotated road/terrain (`model_type <= 50`, non-animated, opaque `op 17/21`) vertices within `< 3.0` world units for topology discovery, closes 3- and 4-edge narrow sliver loops (`Pass A`) and anti-parallel open boundary ribbons (`Pass B`, closest-first interval claiming) with normal compatibility guards to reject hollow pillar end-caps and back-to-back walls, reads live UVs/`page_offset` straight from `binding.mesh` (preserving animated textures with a 2% inward nudge to prevent atlas bleed), and preserves `op 21` / `extended_run` `-80` depth bias with a `+2` tie-breaker. Adds only `71–252` triangles per track (`F11` displays `Stitch:<drawn>/<cached>` on the `Cull` line).
  - A post-3D seam-seal pass (`kSeamFrag`) remains active as a lightweight fallback scanning 4 axes (H, V, Diag1, Diag2) within `R = clamp(round(vp.h / 240), 2, 8)` pixels for residual `g == 0u` pixels bounded on opposite sides by solid 3D geometry (`g == 1u`), without touching open sky or `g == 2u` tree/fence cutouts. `run_seam_seal_pass()` renders all viewports via zero-blit ping-pong (`idx_tex_` → `snap_fbo_`, then `std::swap(idx_fbo_, snap_fbo_)` / `std::swap(idx_tex_, snap_tex_)`).
- **Final Palette Resolve + Aspect-Fit Blit (`kResolveFrag`)**:
  - Converts `idx_tex_.r` through the live `256×1` RGBA8 palette (reflecting live rain darkening and lightning flashes) directly into default framebuffer `0`: single-tap exact nearest for 1:1 / integer upscales, and 4-tap post-palette bilinear RGB for downscales / non-integer scaling.
  - Enforces pure RGB `(0, 0, 0)` 4:3 pillarboxes and split-screen divider even on `CARIB` (where `pal[0] != (0, 0, 0)`).
- **Overlays & Non-Race Presentation**:
  - **Race HUD**: integer-scaled (`Auto` or `1×–4×`) reading `ctx.world.raster` small/normal/wide sheets, `ctx.world.instruments`, `ctx.fonts`, and `ctx.sprites` — covering speedometer dial/needle (computed directly from current/interpolated `needle_angle` without double-stepping `rd_hud_needle`), turbo bar (with bezel rect `27` composited in `hud_fg_` *after* `rd_hud_bar`, matching `hud.cpp`), gear indicator, lap/split/position readouts, road signs, Pursue progress bar, notifications, start lights, and finish panels. Overlays use dedicated persistent `GL_R8UI` texture slots (`hud_bg_tex_[2]`, `hud_fg_tex_[2]`, once-cached `corner_tex_[4]`, `misc_overlay_tex_`) and per-viewport `HudBgCacheKey`/`HudFgCacheKey` subframe caching to avoid per-frame texture reallocations and redundant CPU/GPU uploads.
  - **Menu ownership** – `GlUiRenderer` owns one `IgnitionMenuRenderer` in Enhanced Edition. Both scene providers use its [shared rendering layers](enhanced_menu_system_plan.md#rendering-responsibilities). The resolved framebuffer receives capsules, foreground, corners, iris and notices in order.
  - **Pause and Results** – `GlRaceRenderer` supplies each Pause choice, quit and restart confirmations, Results rows and retry choices. The foreground keeps the core labels, icons and scores. Clip bands and text to the same reveal width as each row. With HD CHROME off, use the indexed panels and track `.PAN`. HD FONTS controls the lettering independently.
  - **Sky, corners and split divider** – All seven tracks support arbitrary resolutions. Keep the existing split-screen rules for corner visibility. HD CHROME draws analytical corners and iris transitions. The bitmap path uses corner sprites and the `800×405` gradient table.
  - **Menus and intros** – `HdInGameMenuRenderer` supplies the moving `TEST.PFM` backdrop, spinning `MENUCAR.MSH` previews, flags and credits. It routes pages `0..23` through the menu controller and sends Language Selection and credits to the same renderer. Original Graphics and `.CDP` intros use 4:3 frame blits with selectable filtering.
- **Instant Original ↔ Enhanced Graphics Toggle (`F1` / Gamepad `R3`)**: Unified session-wide toggle across both active races and in-game menus (disabled on Language Selection page `24` and intros; ephemeral, never written to `enhanced.json`). Uses a GPU horizontal cross-wipe (`GlHorizontalWipe`: smooth HD crimson-gold frontier into Enhanced, chunky `160×100` pixelated wipe into Classic), waits for a fresh `ctx.primary_surface` before showing Classic when the previous frame skipped software drawing, preserves the active Original resolution (`320×200`, `640×480`, `800×600`) across in-race swaps without dropping to `320×200`, and unblocks legacy display keys (`Numpad +`/`-`, `-`/`=`) while Original mode is active.

---

## 8. Arbitrary Frame Rate & Physics-Preserving Frame Interpolation

### Decoupled Fixed-Timestep Loop

- **Simulation step**: `EnhancedClock` steps by 28,000,000 ns, the smallest integer millisecond step that clears the core timer gate. Each call advances 1.008 game time units at about 35.71 calls per second. Catch-up is capped at four steps per render frame. Inside `rd_core`, 72 Hz physics substeps (`0.5` unit) run identically to Original Edition.
- **Render step**: executes at the configured target frame rate (`36`–`240`, `Match Display`, or `Unlimited`) using `SDL_GL_SetSwapInterval` when VSync is On/Adaptive and `SDL_DelayPrecise` + short spin-wait when frame-capped with VSync Off.
- **Input & audio**: SDL3 input polling and `fill_audio()` run every render frame for low input latency and glitch-free sound.
- **Interpolation factor**: `alpha = interpolation_enabled ? clamp(accumulator_ns / 28000000.0, 0.0, 1.0) : 1.0`, frozen while paused or while the Enhanced Settings overlay is open.

### Interpolation Snapshot Table

Before each active race tick, `EnhancedRunner` snapshots `prev`; right after, it snapshots `curr`. During rendering, poses are interpolated read-only (never writing back into `ctx.world` or `ctx.lisa`). Angles use shortest-arc interpolation modulo `3600` tenths-of-a-degree for LISA angles.

| Entity | Source State | Interpolated Fields | Discontinuity Snap Rule |
| :--- | :--- | :--- | :--- |
| **Cameras (1–2 views)** | `ctx.world.cameras` / `set_race_view` | `position[3]`, `rotation[3]`, `zoom`, smooth `elapsed` (flyby) | Rear-view toggle, results camera cut, orbit/cinematic toggle, or large jump |
| **Vehicles** | `ctx.world.scene.vehicles` | `body`, `wheels[0..3]`, `shadow`, `projection` (model 7), `name` | `runtime_state` `0 → 1`, `reset_to_road`/recovery, or jump `> 500` units |
| **Live Ghost** | `ctx.world.replay.parts[0..4]` | Position & rotation of all 5 ghost parts | First frame or loop wrap |
| **Animated `.POS` Scenery** | `ctx.world.track.animations.tracks` → `scene.placements` | `position[3]`, `parameter[3]` | Loop wrap / jump |
| **Dynamic Checkpoints** | `ctx.world.scene.checkpoints` | `position[3]`, `parameter[3]` | Respawn / jump |
| **Active Particles** | `ctx.world.scene.scenery_particles[0..199]` | `position[3]`, `parameter[3]` | Only interpolate if `curr.age == prev.age + 1` and slot stayed linked; snap new spawns |
| **Weather Cells** | `ctx.world.scene.weather.objects` | `position[3]` | Snap when `\|delta\| > 400` (cell wrap boundary) |
| **HUD & Transitions** | `racers[i].needle_angle`, `timing.countdown`, `results.fade` | Needle angle, wave progress, fade alpha | Freeze while paused |

Menu animations render smoothly at high FPS in Enhanced mode without altering Original menu timing.

---

## 9. Phased Implementation Roadmap

1. **Phase 1 — Launcher, Main Menu & Unified Profile Wiring** *(Implemented)*:
   - Created `port/launcher/` (`rd_launcher`): CD/ISO/CUE/GOG/`innoextract` extraction, `toc.json` generation, asset validation, `launcher.json`, and SDL3 UI.
   - Added unified profile extension helpers (`enhanced.json`, `enhanced_save.json`, `enhanced_ghosts/`) alongside shared `IGN_WIN.BTZ` and `GHOSTS/*.GST`.
   - Implemented the 3-option Main Menu (`Play Original` / `Play Enhanced` / `Exit`) and CLI flags in `port/apps/racing_dynamite/`.
   - Wired `rd_launcher` and `rd_enhanced` into both [`port/CMakeLists.txt`](../port/CMakeLists.txt) and [`port/configure_ninja.py`](../port/configure_ninja.py).
2. **Phase 2 — Enhanced Runner & In-Game Settings UI** *(Implemented)*:
   - Created `port/enhanced/` (`rd_enhanced`): `EnhancedClock`, `EnhancedVideoProxy`, `EnhancedInputProxy`, and `EnhancedRunner`.
   - Implemented the in-game Enhanced Settings overlay (`F2` / Gamepad `Back` and **Options → Graphics** `page == 10`), live-apply logic, and atomic `enhanced.json` persistence.
3. **Phase 3 — OpenGL 3.3 Core GPU Renderer** *(Implemented)*:
   - Implemented GL context management, embedded GLSL 330 shaders, `R8UI` texture sheet uploads, live `256×1` palette texture, and 64-bit Hor+ widescreen transform/culling across all LISA opcodes.
   - Implemented scaled HUD, Pause, Results, Sky/Horizon, Split Divider, Screen Corners, GPU Wave Transition, and pillarboxed 4:3 Menu/Intro presentation.
4. **Phase 4 — Frame Interpolation, Pacing & Verification** *(Implemented)*:
   - Implemented `InterpolationState` snapshot/lerp/snap table and VSync / `SDL_DelayPrecise` frame pacing.
   - Added automated tests and benchmarks (`rd_launcher_tests`, `rd_enhanced_tests`, `rd_enhanced_gl_tests`) and verified zero changes to `port/core/` and `decomp/`.
5. **Visual-Parity Upgrade — Bit-Exact `GL_RG8UI` Renderer** *(Implemented)*:
   - Replaced approximate RGB `GL_BLEND` with the bit-exact `GL_RG8UI` palette-indexed pipeline using raw `256×256×4` `.TAB`/`.SHD`/`transparency`/`.PAN` LUT layers and a `32×32` tile-overlap dirty-rect `glBlitFramebuffer` batcher.
   - Fixed `depth_bias = 10.0` (eliminating near-camera wall occlusion), disabled legacy `vis_region` far-side culling, padded culling radii, expanded depth buckets to `16,384`, and raised far-plane cull to `150,000.0`.
   - Added watertight unrotated world-relative vertex transforms, the enclosed-crack seam-seal pass (`kSeamFrag`), HUD boost-bezel ordering (rect `27` in `hud_fg_`), and direct `needle_angle` drawing without double-stepping.
6. **Instant Original Graphics Toggle (`F1` / Gamepad `R3`)** *(Implemented)*:
   - Added press-edge `kScanF1` (`59`) interception in `EnhancedInputProxy` and `SDL_GAMEPAD_BUTTON_RIGHT_STICK` (`R3`) handling in `EnhancedSdlInput`.
   - Added `GlUiRenderer::draw_indexed_4_3`, fading top-center `draw_mode_toast`, and stacked pause-menu `[F1 / R3]` hint in `draw_settings_badge`.
   - Wired in-race switching from `ctx.primary_surface` and kept interpolation snapshots active. The mode persists across races and menus for the session. Original Graphics allows `Numpad +`/`-` and `-`/`=` to select `320×200`, `640×480` or `800×600`.
7. **Renderer Performance Optimization Pass** *(Implemented)*:
   - Fixed the screen-space `all_front` clip-`w` test (`v.w > 0.01f` instead of `kLisaNearW`), eliminating full-viewport fallback snapshots on 2D billboards, rain lines, and points.
   - Replaced the `32×32` tile bitmask with an exact pixel-AABB overlap batcher (`BlendRect` + union-bbox fast-reject) and shared quad `group_id`s so 2-triangle quads never self-split.
   - Added `GlApi::has_texture_barrier` (`glTextureBarrier` on GL 4.5+ / `GL_ARB_texture_barrier` / `GL_NV_texture_barrier`) with `Bar:<n>` telemetry, zero-blit ping-pong `run_seam_seal_pass()`, and persistent per-role overlay textures with per-viewport HUD subframe caching.
8. **Geometry & Camera Debug Tools (`F10` / `F11` / `F12`)** *(Implemented)*:
   - Added `F11` live geometry/race debug overlay (`DebugOverlayData`, `GlUiRenderer::draw_debug_overlay`) with extended `RaceRenderStats` culling/projection/seam counters and nearest `.PLC` placement reporting.
   - Added `F10` in-race Free Cam (`FreeCameraController`, `EnhancedInputProxy::set_free_cam_active`, SDL relative mouse look + keyboard flight + automatic return to car).
   - Added `F12` overlay-inclusive OpenGL backbuffer PNG screenshot capture (`capture_gl_screenshot`) saving to `<profile>/screenshots/`.
9. **OpenGL 3.3 3Dfx Glide Pipeline & Classic 3Dfx Edition** *(Implemented)*:
   - Decompiled reference `Ign_3dfx.exe` Release 3 Glide functions and blend tables into isolated `decomp/3DFX/` without altering frozen `decomp/src/` or `port/core/`.
   - Added symlink-safe `.TFX` discovery/validation, Launcher staged import (`launcher.json` `tfx_dir` / `tfx_valid`), `--3dfx-dir` (fail-closed in Classic 3Dfx, diagnostic fallback in Enhanced), and non-destructive `LisaTextures` composition.
   - Added `glide_materials` classification, `P_8` bilinear filtering with chromakey-0 cutouts, and Glide blend modes `6..11` in `GlIndexedPipeline` / `HdMenuBackdrop` / `GlRaceRenderer` / `HdInGameMenuRenderer`.
   - Added **Classic 3Dfx Edition** (`Play Classic 3Dfx` / `--mode 3dfx`, locked `640×480` `4:3`, 36 Hz uninterpolated, `2×` retail bitmap menus over 3Dfx `TEST.PFM`, `wide_panel` HUD `1×`, `locked_graphics_mask = 0x0F`, shared `IGN_WIN.BTZ`/`GHOSTS/*.GST`, never touches `enhanced.json`).
   - Added Enhanced **3DFX EFFECTS** (`tfx_effects`: `auto`/`on`/`off`) and **3D TEX FILTER** (`texture_filter_3d`: `auto`/`nearest`/`bilinear`) settings under `F2 → Graphics` Page 2 with live toggling, `F1`/`R3` pure-software comparison, and Phase 6 HD `.TEX` coexistence.

---

## 10. Verification & Test Plan

- **Zero-core-touch gate**: `git diff port/core/ decomp/` must be empty.
- **Native CTest suite (`25` targets / `24` executables)**: Includes all `18` original core/SDL tests plus `rd_launcher_tests`, `rd_enhanced_tests`, `rd_enhanced_gl_tests`, `rd_ui_tests`, `rd_ui_gl_tests`, `rd_mod_tools_tests`, and `rd_mod_tools_gl_tests` (see [testing.md](testing.md)).
- **Enhanced automated checks**:
  1. **Physics determinism, Free Cam & input proxy test** (`rd_enhanced_tests`): Drives two engine instances with the same 28 ms clock. It compares software drawing to the Enhanced path with four interpolated samples per tick, checks return to Classic drawing, and compares physics, RNG and exported `.GST` bytes. The live network replay checks the two actual runners. This suite also verifies `F1`/`F2`/`F3`/`F10`/`F11`/`F12` press-edge interception, `set_free_cam_active` input blocking, dynamic legacy display key blocking/unblocking, and `FreeCameraController` wrapped angle sync, mouse-look, and basis movement directions.
  2. **Arbitrary resolution, visual-parity, instant toggle & debug overlay/screenshot test** (`rd_enhanced_gl_tests`): Renders all 7 tracks + split-screen across 6 resolutions (`1280×720`, `1920×1080`, `2560×1080`, `2560×1440`, `3840×2160`, `1366×768`) with zero GL/ASan/UBSan errors, Software-vs-GL `800×600` pixel parity checks (`CANADA-t28 MAE=10.32, cyan_seams=0`, `CANADA-t85 MAE=12.43`, `CARIB-t28 MAE=13.26`, `AUSTRIA-t120 MAE=16.20`, `JAPAN-t28 MAE=4.70`), `run_instant_classic_toggle_check` (`Enhanced → 320×200 → 800×600 → Enhanced`, cache-key isolation, black 4:3 pillarboxes, toast/badge, zero GL errors), and `draw_perf_overlay` / `draw_debug_overlay` / `capture_gl_screenshot` live GL checks.
  3. **Interpolation unit tests** (`rd_enhanced_tests`): Shortest-arc wrap (`3590 → 10` through `0`), teleport / wreck recovery / particle respawn / weather-wrap snapping, and paused-frame freeze.
  4. **Launcher & unified profile tests** (`rd_launcher_tests`): ISO-9660/GOG extraction, soundtrack import/`toc.json`, `launcher.json` + `enhanced.json` + `enhanced_save.json` round-trip, and verification that `IGN_WIN.BTZ` remains byte-identical when Enhanced settings/saves change.
- **Recorded Release Benchmark (`rd_enhanced_gl_tests --bench`, `CANADA`, 60 interpolated frames, `AMD Radeon Graphics`, GL 4.6)**:
  - **`1080p` (`1920×1080`)**: `1.01 ms/frame` (**`990.3 FPS`**) | `Bar:10 Blt:0(0.0MP)`
  - **`1440p` (`2560×1440`)**: `1.69 ms/frame` (**`590.3 FPS`**) | `Bar:10 Blt:0(0.0MP)`
  - **`4K` (`3840×2160`)**: `3.48 ms/frame` (**`287.2 FPS`**) | `Bar:10 Blt:0(0.0MP)`
  - **Active-driving `1080p` across all 7 retail tracks**: `1.04–1.63 ms` (**`613.8–961.2 FPS`**, `0.0 MP` blits; up from `7.51–43.82 ms` / `22.8–133.1 FPS` prior to the optimization pass).

---

## 11. Recorded Pitfalls & Invariants

1. **Random state during rendering**. While `textures.touch_iteration` is nonzero, `LisaSystem::finish_scene` consumes random numbers. Keep those software passes for both the race and the menu car preview. The race also needs HUD logic every tick. The determinism test checks random state, physics and ghost data across the transition to GL and back to Classic.
2. **Spatial grid hash invariant**: `LisaSystem::unlink()` hashes `obj.position` into private `cells_`. Never mutate `LisaSpatialObject::position` for interpolation — always interpolate into a separate read-only snapshot structure.
3. **32-bit projection overflow**: `port/core/src/gfx/lisa/lisa_transform.cpp` overflows `int32_t` in `panorama` mode above `800×600`. Always use 64-bit/`double` projection in `port/enhanced/`.
4. **4:3 culling fan & `vis_region` pop-in**: `rd_scan_rows` covers a fixed 4:3 frustum fan, and legacy `vis_region` (`option_c`) culls far-side chunks in Hor+ widescreen. Enhanced scans all linked `spatial_objects` with 64-bit frustum culling (far `150,000.0`, padded radius) and no `vis_region` culling.
5. **Billboard scale coupling**: `ctx.world.scene.projection` reflects `rd_core`'s `320×200` mode; normalize flare, snow, and model-7 antenna billboard sizes to Enhanced viewport height so sprites remain circular.
6. **CARIB horizon band & non-black `pal[0]`**: Track index `2` (`CARIB`) has a `height / 200 * 25` horizon band (`g = 0`) and `pal[0] = (2, 2, 2)`. Handle 4:3 pillarboxes and the split-screen divider in `kResolveFrag` so borders are always pure RGB `(0, 0, 0)`.
7. **Weather cell wrap discontinuities**: Rain/snow cells wrap every `800`/`1000` units; snap interpolation whenever `|delta| > 400` to avoid streaks flying across the screen.
8. **Dual build systems**: Register all new sources, libraries, and tests in **both** [`port/CMakeLists.txt`](../port/CMakeLists.txt) and [`port/configure_ninja.py`](../port/configure_ninja.py).
9. **Exact LUT layer assignment (`.TAB` vs `.SHD` vs `.PAN`)**: `LisaRasterContext` assigns `.TAB` (`lookup`, layer `0`) only to opcodes `1, 11, 12, 15, 16`; `.SHD` (`active_shade`, layer `1`) to opcodes `2, 7, 13, 19, 20, 23`; `transparency` (layer `2`) to `18, 22`; and `.PAN` (`shade`, layer `3`) to opcode `8` and overlays. Swapping `.TAB` into `.SHD` opcodes causes black billboard backgrounds, inverted glow/water/canopy colors, and opaque tiremarks/shadows.
10. **Near-clip `depth_bias`**: `rd_race_display(1/2)` (640×480 / 800×600) uses `depth_bias = 10.0`, not mode-0's `25.0`. Using `25.0` adds `+180` to `depth_sum`, letting near-camera cliff/tunnel triangles occlude the whole screen.
11. **`.MSH` T-junction cracks**: The 1997 track meshes contain 1–2 px T-junction cracks hidden in software only because software does not clear between frames. Use world-relative `(obj_pos + v) - cam_pos` transforms for unrotated chunks plus the `g == 1u`-only seam-seal pass (`kSeamFrag`) so open sky and `g == 2u` tree/fence cutouts stay untouched.
12. **Integer `GL_RG8UI` FBO rules**: Clear integer attachments with `glClearBufferuiv` (never `glClear`), disable `GL_SCISSOR_TEST` around `glBlitFramebuffer` (which is scissor-clipped), and keep distinct sampler texture units bound in OpenGL 3.3 Core so `sampler2D` and `usampler2D` uniforms never collide on unit `0`.
13. **Classic toggle GL state and texture cache isolation** – Original Graphics bypasses HD CHROME and HD FONTS for menus and races, including wipe targets. Use `video_proxy.last_frame()` for menus and a fresh `ctx.primary_surface` for races. Tag race uploads with `(1ull << 62) | race_surface_generation` to keep them separate from menu frames. Each draw must restore framebuffer and texture unit zero.
14. **Blended batcher & overlay texture pitfalls**: (a) `make_screen_vert()` emits `w = 1.0f < kLisaNearW (4.0f)`, so `all_front` must test `w > 0.01f` rather than `kLisaNearW` to avoid full-viewport fallback copies on billboards/lines/points; (b) 2-triangle quads must share a `group_id` so adjacent shared-edge triangles do not self-split blended batches; and (c) reusing a single `GL_R8UI` texture across differently sized overlays (`hud_bg_`/`hud_fg_` vs `20×20` corners) triggers `glTexImage2D` reallocations and GPU pipeline stalls every frame — keep dedicated persistent slots and cache unchanging HUD subframes.
