# Enhanced Edition Architecture & Implementation Plan

This document specifies the design, module boundaries, data formats, rendering pipeline, frame interpolation strategy, and phased implementation roadmap for the **Enhanced Edition** of Racing Dynamite, alongside the integrated **Launcher** and pre-game **Main Menu**.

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
- **Strict architectural constraint**: **zero modifications to `port/core/` (`librd_core.a`) or `decomp/`**. Original Edition stays bit-for-bit faithful to `IGN_WIN.EXE`, and all 18/18 CTest targets, `rd_headless`, `SoftExt80`, and `.githooks/pre-commit` remain unchanged by construction.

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
    MM -->|Play Enhanced| ENH["Enhanced Runner (port/enhanced/) - Fixed 36 Hz Clock Proxy + Input/Video Proxies"]
    ORIG --> CORE["port/core/ (librd_core.a) - UNTOUCHED 36 Hz sim / 72 Hz physics / AI / audio / .BTZ / .GST"]
    ENH -->|"Drives exact 36 Hz sim ticks"| CORE
    ENH --> SNAP["Interpolation Snapshotter - prev and curr poses, cameras, .POS, particles, weather"]
    SNAP --> REND["Enhanced GPU Renderer (port/enhanced/) - OpenGL 3.3 Core, arbitrary WxH, Hor+, scaled HUD/Pause/Results, Settings UI"]
    REND --> SDL["SDL3 Backend (port/backends/sdl3/) - Window, OpenGL context, input, gamepad, audio"]
```

### Module Boundaries

| Module | CMake / Ninja Target | Responsibility |
| :--- | :--- | :--- |
| `port/launcher/` | `rd_launcher` | Media detection, CD/ISO/CUE/GOG/`innoextract` extraction, `toc.json` generation, asset validation, `launcher.json`, and SDL3 Launcher UI. |
| `port/enhanced/` | `rd_enhanced` | `EnhancedRunner` (`EnhancedClock`, `EnhancedVideoProxy`, `EnhancedInputProxy`), `InterpolationState`, OpenGL 3.3 Core GPU renderer, scaled overlays/HUD/Pause/Results/Wave, in-game Enhanced Settings UI, `enhanced.json`, and `enhanced_save.json` extension helpers. |
| `port/backends/sdl3/` | `rd_backend_sdl3` | Unmodified faithful SDL3 backend for Original Edition; exposes SDL3 window/input/gamepad/audio/GL primitives for Launcher, Main Menu, and Enhanced Edition. |
| `port/apps/racing_dynamite/` | `racing_dynamite` | Single executable orchestrating CLI flags, Launcher, 3-option Main Menu, unified profile routing, and launching Original or Enhanced mode. |
| `port/core/` | `rd_core` (**untouched**) | Faithful 36 Hz simulation / 72 Hz physics, AI, audio mixer, `.BTZ`/`.GST` formats, and original 320×200 / 640×480 / 800×600 renderer (`git diff port/core/ decomp/` remains empty). |

### Proxy & Fixed-Timestep Strategy

`EnhancedRunner` wraps `rd::Engine` via three HAL proxies without modifying `rd_core`:

- **`EnhancedClock` (`hal::IClock`)**: Advances `rd::Engine::tick()` strictly on the exact `1/36 s` (`27,777,778 ns`) simulation boundary (leaving `rd_core` running in resolution mode `0`, `320×200`, where its throwaway race draw costs ~0.3 ms/tick).
- **`EnhancedVideoProxy` (`hal::IVideoOutput`)**: During menus, intros, CD prompt, and loading screens, forwards `present()` to the GPU presenter; during active races (`ctx.game.in_race == 1`), suppresses `rd_core`'s `320×200` presentation so the OpenGL 3.3 Core renderer owns race rendering exclusively.
- **`EnhancedInputProxy` (`hal::IInputSource`)**: Forwards keyboard and gamepad state during gameplay, intercepts the Enhanced Settings trigger (`F2` / Gamepad `Back`), and freezes `EnhancedClock` while the Enhanced Settings overlay is open.

Running unmodified `rd_core` at `320×200` guarantees:
- **Exact RNG & physics parity**: `ai_random` (which `rd_core` touches inside `render_scene` and `draw_hud`), 72 Hz physics (`while (physics_accumulator > 0.5)` in [`driving.cpp`](../port/core/src/race/driving.cpp)), AI decisions, `.GST` ghosts, and LAN multiplayer remain bit-for-bit identical.
- **Zero exposure to legacy core limits**: `port/core/` never hits its hardcoded `width <= 1400`, `height <= 600`, `rows[600]` ([`lisa_packets.h`](../port/core/include/rd/core/gfx/lisa/lisa_packets.h)), `TriangleEdgeBuffer::kMaxRows = 700` ([`renderer_2d.hpp`](../port/core/include/rd/core/gfx/renderer_2d.hpp)), `transition.cpp` 800×600 cap, or 32-bit vertex transform overflows in [`lisa_transform.cpp`](../port/core/src/gfx/lisa/lisa_transform.cpp).
- **Read-only rendering guarantee**: The Enhanced renderer accepts `const EngineContext&`, making it compiler-enforced impossible to corrupt simulation state or `LisaSystem`'s private spatial hash grid.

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
  "menu_filter": "nearest"
}
```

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

The Launcher is compiled into `racing_dynamite` (`rd_launcher`). It auto-opens on startup whenever assets are missing or fail validation, or when `--launcher` is passed explicitly. In developer checkouts, it auto-detects `build/port-assets` if valid; otherwise it defaults extraction to `<pref>/assets`.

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

- Required directories and files: `LEVELS/` (all 7 tracks: `CANADA`, `USA`, `CARIB`, `BRAZIL`, `AUSTRIA`, `ICELAND`, `JAPAN`), `CARS/`, `BALTAZAR/`, `FONTS/`, `MENUBKG.DAT`, `N_SYSGFX.PIC`.
- Optional SHA-1 integrity verification against known retail / GOG dumps (matching `KNOWN_HASHES` in [`tools/extract_assets.py`](../tools/extract_assets.py)).
- Soundtrack scan reporting found music tracks and generated `toc.json` status (music remains optional so the game can launch without audio tracks if desired).

### Launcher UI

- Crisp SDL3/OpenGL UI with native file and folder dialogs (`SDL_ShowOpenFolderDialog`, `SDL_ShowOpenFileDialog`).
- Full keyboard and SDL3 gamepad navigation.
- Live extraction progress bar, validation summary, and direct transition to the Main Menu once assets are ready.

---

## 5. Pre-Game Main Menu & CLI Overrides (`port/apps/racing_dynamite/`)

Once assets are validated, the executable displays a minimal **Main Menu** containing **only three options**:

1. **Play Original** — launches unmodified `rd::Engine` with the faithful SDL3 backend (using `<profile>/IGN_WIN.BTZ` and `<profile>/GHOSTS/`).
2. **Play Enhanced** — launches `EnhancedRunner` (`port/enhanced/`) with the OpenGL 3.3 Core GPU renderer and frame interpolation (sharing `<profile>/IGN_WIN.BTZ` and `<profile>/GHOSTS/`, plus `enhanced.json` / `enhanced_save.json`).
3. **Exit** — closes the application cleanly.

No Enhanced Settings appear in the pre-game Main Menu.

### CLI Options

| Flag | Behavior |
| :--- | :--- |
| `--launcher` | Force-open the Launcher setup UI even if assets are already valid. |
| `--mode original\|enhanced` | Bypass the Main Menu and launch the specified edition directly. |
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

While open, the overlay freezes `EnhancedClock`, applies supported settings live immediately, and persists changes atomically to `<profile>/enhanced.json`.

| Setting | Options | Notes |
| :--- | :--- | :--- |
| **Display Mode** | `Windowed`, `Borderless Fullscreen`, `Fullscreen` | Applied via SDL3 window flags. |
| **Race Resolution** | `Match Window / Native`, presets (`640×480`, `800×600`, `1280×720`, `1600×900`, `1920×1080`, `2560×1080`, `2560×1440`, `3840×2160`), **Custom `W × H`** | Any valid even dimensions supported. `Match Window` dynamically tracks resize events. |
| **Aspect / FOV** | `Auto (Hor+ Widescreen)`, `4:3` | Hor+ preserves classic vertical FOV and expands horizontal FOV cleanly on 16:9 / 16:10 / 21:9. |
| **HUD Scale** | `Auto`, `1×`, `2×`, `3×`, `4×` | `Auto = max(1, round(H / 600))`. Integer scaling keeps HUD sprites and bitmap fonts sharp. |
| **Frame Rate Limit** | `36 (Original)`, `60`, `90`, `120`, `144`, `165`, `240`, `Match Display`, `Unlimited` | Governs render cadence only; simulation stays locked to 36 Hz / 72 Hz physics. |
| **VSync** | `Off`, `On`, `Adaptive` | Applied via `SDL_GL_SetSwapInterval`. |
| **Frame Interpolation** | `On`, `Off` | Smooth high-FPS rendering between 36 Hz simulation steps. |
| **Menu Scaling Filter** | `Nearest`, `Linear` | Controls filtering for 4:3 pillarboxed 320×200 original menus and `.CDP` intro clips. |
| **Actions** | `Apply`, `Reset Defaults`, `Back` | Persists to `<profile>/enhanced.json`; never touches `IGN_WIN.BTZ`. |

---

## 7. GPU Renderer — OpenGL 3.3 Core (`port/enhanced/`)

- **Context & shaders**: SDL3 `SDL_GL_*` OpenGL 3.3 Core profile with embedded GLSL 330 shaders (no external build-time shader compiler dependency in CMake or Ninja).
- **64-bit Hor+ Widescreen Transform & Culling**:
  - Computes square-pixel focal length from viewport height: `scale_x = scale_y = round(height * 550.0 / 600.0)` (preserving the vertical FOV of original `800×600` while expanding horizontal FOV naturally on widescreen and ultrawide displays, including split-screen viewports).
  - Iterates all linked `ctx.lisa.spatial_objects` (~400–900 objects, ~15 µs) with 64-bit/`double` frustum culling and vertex projection — eliminating 4:3 spatial-grid edge pop-in and 32-bit projection wraparound at 1080p–4K.
- **Exact Depth Ordering**:
  - Preserves LISA's 6,000-bucket painter's order (including material/extended biases `-80`, `-84`, `-92`) so car shadows and skid marks never Z-fight with road geometry.
- **Full LISA Opcode Coverage**:
  - `1, 2`: flat and lookup points.
  - `7, 8`: shaded and lookup billboards (flare, snow, smoke, fire — normalized to Enhanced resolution relative to `ctx.world.scene.projection` so sprites stay circular).
  - `11, 12, 13`: flat, shaded, and lookup lines (including rain streaks).
  - `15, 16`: flat and Gouraud-shaded triangles.
  - `17, 21`: opaque textured triangles (with mipmaps from `LisaTextureSheet::mip_level()` / `expanded_plane()`).
  - `18, 19, 22, 23`: transparent / depth-blended textured triangles.
  - `20`: shadow and skid-mark triangles.
- **Palette & LUT Shader Architecture**:
  - Uploads the 8 texture sheets (+ mipmaps) as `R8UI` textures and the live 256-entry palette (reflecting live rain darkening and lightning flashes) as a `256×1` RGBA texture.
  - For 64 KiB LUTs (`.SHD`, `.TAB`, `.PAN`, `transparency`), fits exact per-source-index `(add_rgb[s], mul_factor[s])` against `clear_palette` at track load (~0.1 ms) and composites with a single hardware blend state:
    ```text
    glBlendFunc(GL_ONE, GL_SRC_ALPHA)
    dst_new = add_rgb + mul_factor * dst_old
    ```
    This handles keyed transparency (`discard`), opaque texels (`mul = 0`), alpha blending, additive flares/fire (`mul = 1`), and darkening shadows/skid marks (`add = 0`) cleanly at 4K / 240+ FPS.
- **Overlays & Non-Race Presentation**:
  - **Race HUD**: integer-scaled (`Auto` or `1×–4×`) reading `ctx.world.raster` small/normal/wide sheets, `ctx.world.instruments`, `ctx.fonts`, and `ctx.sprites` — covering speedometer dial/needle, turbo bar, gear indicator, lap/split/position readouts, road signs, Pursue progress bar, notifications, start lights, and finish panels.
  - **Pause & Results**: scaled translucent panel compositing matching the active Enhanced resolution.
  - **Sky/Horizon, Corners & Split Divider**: supports all 7 tracks (including CARIB horizon height), screen corners, and split-screen divider at arbitrary `W × H`.
  - **Wave Transitions**: GPU shader resampling the `405×800` gradient table to arbitrary `W × H`.
  - **Original Menus & `.CDP` Intros**: presented pillarboxed at 4:3 with selectable `Nearest` / `Linear` filtering.

---

## 8. Arbitrary Frame Rate & Physics-Preserving Frame Interpolation

### Decoupled Fixed-Timestep Loop

- **Simulation step**: `EnhancedClock` triggers unmodified `rd::Engine::tick()` strictly at `1/36 s` (`27,777,778 ns`), with catch-up capped at 4 steps per render frame to prevent spiral-of-death. Inside `rd_core`, 72 Hz physics substeps (`0.5` unit) run identically to Original Edition.
- **Render step**: executes at the configured target frame rate (`36`–`240`, `Match Display`, or `Unlimited`) using `SDL_GL_SetSwapInterval` when VSync is On/Adaptive and `SDL_DelayPrecise` + short spin-wait when frame-capped with VSync Off.
- **Input & audio**: SDL3 input polling and `fill_audio()` run every render frame for low input latency and glitch-free sound.
- **Interpolation factor**: `alpha = interpolation_enabled ? clamp(accumulator_ns / 27777778.0, 0.0, 1.0) : 1.0`, frozen while paused or while the Enhanced Settings overlay is open.

### Interpolation Snapshot Table

Before each 36 Hz simulation tick, `EnhancedRunner` snapshots `prev`; right after, it snapshots `curr`. During rendering, poses are interpolated read-only (never writing back into `ctx.world` or `ctx.lisa`). Angles use shortest-arc interpolation modulo `3600` tenths-of-a-degree for LISA angles.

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

1. **Phase 1 — Launcher, Main Menu & Unified Profile Wiring**:
   - Create `port/launcher/` (`rd_launcher`): CD/ISO/CUE/GOG/`innoextract` extraction, `toc.json` generation, asset validation, `launcher.json`, and SDL3 UI.
   - Add unified profile extension helpers (`enhanced.json`, `enhanced_save.json`, `enhanced_ghosts/`) alongside shared `IGN_WIN.BTZ` and `GHOSTS/*.GST`.
   - Implement the 3-option Main Menu (`Play Original` / `Play Enhanced` / `Exit`) and CLI flags in `port/apps/racing_dynamite/`.
   - Wire `rd_launcher` and `rd_enhanced` into both [`port/CMakeLists.txt`](../port/CMakeLists.txt) and [`port/configure_ninja.py`](../port/configure_ninja.py).
2. **Phase 2 — Enhanced Runner & In-Game Settings UI**:
   - Create `port/enhanced/` (`rd_enhanced`): `EnhancedClock`, `EnhancedVideoProxy`, `EnhancedInputProxy`, and `EnhancedRunner`.
   - Implement the in-game Enhanced Settings overlay (`F2` / Gamepad `Back` and **Options → Graphics** `page == 10`), live-apply logic, and atomic `enhanced.json` persistence.
3. **Phase 3 — OpenGL 3.3 Core GPU Renderer**:
   - Implement GL context management, embedded GLSL 330 shaders, `R8UI` texture sheet + mipmap uploads, live `256×1` palette texture, and `(add_rgb, mul_factor)` LUT blend tables.
   - Implement 64-bit Hor+ widescreen transform/culling and all LISA opcodes in 6,000-bucket painter's order.
   - Implement scaled HUD, Pause, Results, Sky/Horizon, Split Divider, Screen Corners, GPU Wave Transition, and pillarboxed 4:3 Menu/Intro presentation.
4. **Phase 4 — Frame Interpolation, Pacing & Verification**:
   - Implement `InterpolationState` snapshot/lerp/snap table and VSync / `SDL_DelayPrecise` frame pacing.
   - Add automated tests and benchmarks, verify zero changes to `port/core/` and `decomp/`, and run full regression checks.

---

## 10. Verification & Test Plan

- **Zero-core-touch gate**: `git diff port/core/ decomp/` must be empty.
- **Original regression suite**: Run all existing 18/18 CTest targets across Clang/GCC builds, `rd_headless` replays, and `.githooks/pre-commit` (`python ../run-build-scratch.py --private-wine -- sh .githooks/pre-commit`). See [testing.md](testing.md).
- **New automated tests**:
  1. **Physics determinism test**: Run identical race inputs in Original (`36 Hz`) vs. Enhanced (`144 Hz` interpolated, `1920×1080`) and assert bit-for-bit identical `RacerState`, `RacerPhysics`, and `.GST` output at every simulation step.
  2. **Arbitrary resolution smoke test**: Render all 7 tracks (solo, split-screen, pause, results, wave transitions) at `1280×720`, `1920×1080`, `2560×1080` (21:9), `2560×1440`, `3840×2160`, and custom `1366×768` with valid non-empty frames and zero GL/ASan/UBSan errors.
  3. **Interpolation unit tests**: Shortest-arc wrap (`3590 → 10` through `0`), teleport / wreck recovery / particle respawn / weather-wrap snapping, and paused-frame freeze.
  4. **Launcher & unified profile tests**: ISO-9660/GOG extraction, soundtrack import/`toc.json`, `launcher.json` + `enhanced.json` + `enhanced_save.json` round-trip, and verification that `IGN_WIN.BTZ` remains byte-identical when Enhanced settings/saves change.
- **Performance check**: Measure Release-build GPU/CPU frame times at `1080p`, `1440p`, and `4K` to confirm sustained high-FPS rendering.

---

## 11. Recorded Pitfalls & Invariants

1. **`ai_random` touched during rendering**: `rd_core`'s `render_scene` and `draw_hud` consume `ctx.world.ai_random`. Keeping `rd_core`'s `320×200` tick running (while suppressing its `present()`) preserves RNG determinism bit-for-bit.
2. **Spatial grid hash invariant**: `LisaSystem::unlink()` hashes `obj.position` into private `cells_`. Never mutate `LisaSpatialObject::position` for interpolation — always interpolate into a separate read-only snapshot structure.
3. **32-bit projection overflow**: `port/core/src/gfx/lisa/lisa_transform.cpp` overflows `int32_t` in `panorama` mode above `800×600`. Always use 64-bit/`double` projection in `port/enhanced/`.
4. **4:3 culling fan pop-in**: `rd_scan_rows` covers a fixed 4:3 frustum fan. Widescreen Hor+ rendering must scan all linked `spatial_objects` with 64-bit frustum culling so track geometry never pops out at screen edges.
5. **Billboard scale coupling**: `ctx.world.scene.projection` reflects `rd_core`'s `320×200` mode; normalize flare, snow, and model-7 antenna billboard sizes to Enhanced viewport height so sprites remain circular.
6. **CARIB horizon band**: Track index `2` (`CARIB`) has a special horizon-offset rule relative to `height / 200 * 25`; generalize cleanly for arbitrary viewport heights.
7. **Weather cell wrap discontinuities**: Rain/snow cells wrap every `800`/`1000` units; snap interpolation whenever `|delta| > 400` to avoid streaks flying across the screen.
8. **Dual build systems**: Register all new sources, libraries, and tests in **both** [`port/CMakeLists.txt`](../port/CMakeLists.txt) and [`port/configure_ninja.py`](../port/configure_ninja.py).
