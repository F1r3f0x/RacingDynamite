# UI Framework Migration, HD Moving Backdrop & Mod Tools Plan

This document specifies the design, module boundaries, native-resolution animated backdrop pipeline, authentic *Ignition* styling layer, `F1`/`R3` graphics-toggle integration, Dear ImGui mod tools isolation, and phased roadmap for migrating custom UIs in Racing Dynamite.

> **Status**: **Implemented (Phases 1–6)**. All phases preserve the zero-core-touch invariant (`git diff port/core/ decomp/` empty), **Play Original** remains unmodified, and Dear ImGui (`rd_imgui` / `rd_mod_tools` / `racing_dynamite_tools`) is strictly isolated from `racing_dynamite`.

---

## 1. Overview, Goals & Scope Decisions

- **Player UI** uses one persistent SDL3 + OpenGL 3.3 Core window (`UiHost`) from the Media Launcher through Enhanced Edition. Clay lays out the launcher, hints and toasts. `IgnitionMenuRenderer` handles game menus, including Pause and Results.
  - HD CHROME defaults to on. Disabling it restores `MENUBKG.DAT` bands, lookup-table shading, `N_SYSGFX.PIC` corners and the indexed wave (`kWaveFrag`).
  - HD FONTS follows HD CHROME by default. Both bitmap and procedural bands support either font style.
- **Mod Tools & Editors — Dear ImGui (`port/mod_tools/`)**:
  - Vendors Dear ImGui (`docking` branch) strictly inside an isolated `rd_imgui` / `rd_mod_tools` / `racing_dynamite_tools` stack.
  - Dear ImGui is never linked into **Original Edition** and never used for player-facing game menus.
- **Race HUD** keeps the retail instruments, fonts, signs, notifications, Pursue progress bar and start lights at the selected integer HUD scale. The turbo bezel (rect `27`) still draws after `rd_hud_bar`. Pause and Results use the shared renderer for optional HD capsules, lettering, corners and iris transitions. The core continues to supply scores, selection and reveal timing.
- **Instant Original ↔ Enhanced Graphics Toggle (`F1` / Gamepad `R3`)**:
  - Unified session-wide toggle across both active races and in-game menus (disabled on Language Selection page `24` and intros; persists across menu ↔ race within a session without writing to `enhanced.json`).
  - Preserves 0-tick switching reading `ctx.primary_surface` directly, live `Numpad +`/`-` and `-`/`=` resolution stepping while in Original mode, keeps the active Original resolution (`320×200`/`640×480`/`800×600`) across in-race Original ↔ Enhanced swaps (no downgrade to `320×200`), continuous `InterpolationState` snapshotting, fading mode-switch toast, stacked corner badges, and a GPU horizontal cross-wipe (`rd::ui::GlHorizontalWipe`: smooth HD crimson-gold frontier into Enhanced, chunky `160×100` pixelated wipe into Classic) with a separate iris for race and game transitions.
- **Zero-Core-Touch Invariant**:
  - `port/core/` (`librd_core.a`) and `decomp/` stay completely untouched. **Play Original** remains faithful to `IGN_WIN.EXE`.

---

## 2. Rendering architecture

The launcher and edition picker share `UiHost`. Play Original closes the host and starts the software backend. Play Enhanced keeps the window and context. Its [`GlUiRenderer`](../port/enhanced/src/gl_ui_renderer.cpp) owns the instance of `IgnitionMenuRenderer` used by the game. Both the menu and race scene providers submit procedural layers to that instance. The Dear ImGui host belongs to the separate tools executable.

```mermaid
flowchart TD
    APP["racing_dynamite (port/apps/racing_dynamite/)"] --> HOST["UiHost - Single SDL3 + GL 3.3 Core Window (port/ui/)"]
    HOST --> BG["HdMenuBackdrop - Native-Res TEST.PFM + Pre-Asset Fallback (port/ui/)"]
    HOST --> CLAY["ClayGlRenderer for Media Launcher"]
    HOST --> MM["IgnitionMenuRenderer for edition picker"]
    ENH --> UI["GlUiRenderer"]
    UI --> GAME["Shared IgnitionMenuRenderer"]
    UI --> HINTS["Clay hints and toasts"]
    HD["HdInGameMenuRenderer"] -->|"scene and rows"| GAME
    RACE["GlRaceRenderer"] -->|"Pause and Results"| GAME
    GAME --> CHROME["ProceduralChromeRenderer"]
    HINTS --> CHROME
    BG --> PIPE["GlIndexedPipeline"]
    PIPE --> HD
    PIPE --> RACE
    HOST --> BLIT["GlFrameBlitter - draw_indexed_4_3 (F1/R3 Original Race & .CDP Intros)"]
    TOOLS["racing_dynamite_tools (port/mod_tools/)"] --> IMGUI["ImGuiHost - Dear ImGui Docking (SDL3 + GL3)"]
    IMGUI --> RACE
    MM -->|"Play Original"| ORIG["Close UiHost -> Unmodified rd::sdl::Backend + rd_core"]
    MM -->|"Play Enhanced"| ENH["Reuse UiHost -> EnhancedRunner + rd_core (36 Hz)"]
    ENH --> CORE["port/core/ (librd_core.a) - UNTOUCHED"]
    ORIG --> CORE
```

### Module & Build-Target Map

All new libraries, sources, and tests are registered in **both** [`port/CMakeLists.txt`](../port/CMakeLists.txt) and [`port/configure_ninja.py`](../port/configure_ninja.py), compiling `port/third_party/` headers with `-isystem` so strict project warnings (`-Wall -Wextra -Wpedantic`) stay clean.

| Module / Directory | Target | Dependencies | Purpose |
| :--- | :--- | :--- | :--- |
| `port/third_party/clay/` | Header-only (`clay.h`) | None | Single-header C flexbox layout, clipping, scroll, and pointer hit-test engine. |
| `port/third_party/imgui/` | `rd_imgui` (STATIC) | `SDL3` | Pinned Dear ImGui (`docking` branch: core + `imgui_impl_sdl3` + `imgui_impl_opengl3`). Never linked into Original Edition. |
| `port/ui/` *(headless core)* | `rd_ui_core` (STATIC) | `rd_core` | `Clay` arena wrapper (`alignas(std::max_align_t)`), `FocusManager` (keyboard/gamepad/mouse), Ignition widget builders, screen view-models, and asset metadata. **Zero SDL/GL dependency** (headless-testable). |
| `port/ui/` *(SDL3 + GL3)* | `rd_ui_gl` (STATIC) | `rd_ui_core`, `rd_backend_headless`, `SDL3`, `freetype2` | `UiHost`, `GlIndexedPipeline`, `GlFrameBlitter`, `HdMenuBackdrop`, `MenuAssetBundle`, `UiFontAtlas`, `IgnitionMenuRenderer`, `ProceduralChromeRenderer` and `ClayGlRenderer`. |
| `port/mod_tools/` | `rd_mod_tools` (STATIC) + `racing_dynamite_tools` | `rd_imgui`, `rd_enhanced_sdl`, `rd_ui_gl` | `ImGuiHost` docking shell, offscreen `GlRaceRenderer` RGBA8 FBO viewport (`ImGui::Image`), `IModTool` registry, and starter live Track & Scene Inspector. |
| `port/core/`, `decomp/` | `rd_core` (**untouched**) | — | `git diff port/core/ decomp/` remains strictly empty. |

---

## 3. Native-Resolution Moving Background (`HdMenuBackdrop`)

### Why Retail `TEST.PFM` Scales Cleanly to HD

The original animated menu background ([`backdrop.cpp`](../port/core/src/menu/backdrop.cpp), [`pfm_psq.md`](formats/pfm_psq.md)) is **not** a low-resolution video — it is a recorded stream of LISA vector polygons and billboards:

- **Assets**: `BALTAZAR/DATA/DEFAULT.PSQ` (24 sequences) + `BALTAZAR/DATA/TEST.PFM` (1,124 frames, ~5.83 MB).
- **Cadence**: Plays at **17 Hz** via `rd_menu_advance_script` (`36 / 17 ≈ 2.117647` threshold in `menu_widgets.c`).
- **Hidden sub-pixel precision**: In [`menu.c`](../decomp/src/menu.c), `li01` vertex coordinates are signed `int16` values shifted `<< 4` into LISA `8.8` fixed-point `320×200` space — meaning the retail data **already encodes `1/16`-pixel sub-pixel precision (`5120×3200` coordinate grid)**.

### Zero-Core-Touch Decoding

`HdMenuBackdrop` decodes frames directly using public helpers already compiled into `librd_core.a` ([`menu_script.h`](../port/core/include/rd/core/gfx/menu_script.h), [`menu_backdrop.hpp`](../port/core/include/rd/core/gfx/menu_backdrop.hpp)):

- `rd::formats::load_psq_file`
- `rd_script_page_count`, `rd_script_size_a`, `rd_script_size_b`
- `rd_script_triangles`, `rd_script_quads`, `rd_script_points`
- `rd_script_build`, `rd_script_blend`, `rd_script_next`, `rd_menu_advance_script`

### Shared `GlIndexedPipeline` & Exact Opcode/LUT Mapping

`GlIndexedPipeline` is factored directly out of [`gl_race_renderer.hpp`](../port/enhanced/include/rd/enhanced/gl_race_renderer.hpp) / [`gl_race_renderer.cpp`](../port/enhanced/src/gl_race_renderer.cpp) (paired `GL_RG8UI` `idx_fbo_` / `snap_fbo_`, `256×256×4` `GL_R8UI` LUT array, `GL_ARB_texture_barrier` fast path + dirty-rect `glBlitFramebuffer` fallback batcher, `kSceneFrag`, `kOverlayFrag`, `kWaveFrag`, and `kResolveFrag`).

`TEST.PFM` uses only **6 LISA opcodes**, all of which map 1:1 to `kSceneFrag`:

| Opcode | Primitive | `kSceneFrag` Handling | LUT Layer |
| :--- | :--- | :--- | :--- |
| `7` | Billboard quad | Scaled textured quad (table `0` = `.SHD`, `1` = `transparency`) | Layer `1` or `2` |
| `11` | Flat line | Solid indexed line | Layer `0` (`MENU.TAB`) |
| `15` | Flat triangle | Solid indexed triangle | Layer `0` (`MENU.TAB`) |
| `17` | Opaque textured triangle | Textured indexed triangle | — |
| `18` | Cutout / LUT-blended textured triangle | `srcIdx == 0` discard or LUT blend (`table == 0/1`) | Layer `1` or `2` |
| `19` | LUT-shaded flat triangle | Flat color blended via LUT (`table == 0/1`) | Layer `1` or `2` |

**LUT Array Layers for `HdMenuBackdrop`:**

- **Layer `0`**: `BALTAZAR/DATA/MENU.TAB` (opcodes `11`, `15`)
- **Layer `1`**: `LEVELS/CANADA/CANADA.SHD` (`table == 0` on opcodes `7`, `18`, `19`)
- **Layer `2`**: `rd_script_blend()` generated transparency table (`table == 1` on opcodes `7`, `18`, `19`)
- **Layer `3`**: `BALTAZAR/DATA/MENU.TAB` (`MENUBKG.DAT` translucent band compositing + GPU `kWaveFrag` transition)

**Textures & Palette:**

- Uploads the 8 `.TEX` banks (`CANADA`, `CARS`, `DIVSPR`, `LIGHT`, `SMOKE`, `DARKSMOK`, `BOOM`, `EXSMOKE`) via `rd::gfx::LisaTextures` into the `GL_TEXTURE_2D_ARRAY` sheet cache.
- Resolves final indices through `BALTAZAR/DATA/MENU.COL` (`256×1` RGBA8 palette texture).

### Framing Modes & Pre-Asset Fallback

- **Cover (default for widescreen)**: Scales the `4:3` `TEST.PFM` canvas uniformly to fill `16:9` / `16:10` / `21:9` edge-to-edge at native resolution (`1080p`/`1440p`/`4K`) with clean centered crop.
- **4:3 Pillarboxed (selectable)**: Preserves the full uncropped `4:3` frame with pure black `(0, 0, 0)` sidebars.
- **Pre-asset procedural fallback (Launcher first run)**: Before game assets are extracted, renders a lightweight GLSL 330 procedural animated background using *Ignition*'s dark metallic slate, perspective racing grid, and crimson/gold accents. Immediately after extraction validates, `HdMenuBackdrop` hot-loads `TEST.PFM` + `MENUBKG.DAT` + `.LFT` and transitions in with Ignition's GPU wave shader (`kWaveFrag`).
- **Optional future backdrop enhancement**: Because `GlRaceRenderer` shares `GlIndexedPipeline`, a live Hor+ 3D track camera flyover can later be offered as an extra Enhanced backdrop mode without changing the UI layer.

---

## 4. Authentic *Ignition* UI Styling & Clay Integration (`port/ui/`)

### `MenuAssetBundle`

Centralizes loading (via `PosixCaseInsensitiveVfs` pre-game, or borrowing directly from `EngineContext` while inside Enhanced Edition):

- **Palettes & LUTs**: `BALTAZAR/DATA/MENU.COL`, `BALTAZAR/DATA/MENU.TAB`, `LEVELS/CANADA/CANADA.SHD`.
- **Panel chrome**: `MENUBKG.DAT` (37,720 bytes — see [`menubkg_dat.md`](formats/menubkg_dat.md)) and `N_SYSGFX.PIC` (4 rounded screen corners + cursor).
- **Branding & previews**: `IGN_LOGO.PIC`, `FLAGGOR.PIC`, `BILAR.PIC`, `TRK_SPR.PIC`, `CAR_SEL.PIC`, and lobby/credit sprites from `N_SYSGFX.PIC`.
- **Fonts**: Retail `.LFT` fonts (`BLUELITE`, `BLUEDARK`, `BLUEGREY`, `RED_LITE`, `RED_DARK`, `RED_GREY`, `SMALL`, `MINI`, `RESULT` — see [`lft.md`](formats/lft.md)).

### Menu and overlay layers

Enhanced Edition loads [menu artwork packs](asset_pack_architecture.md#active-menu-pack-format) after the profile. The renderer keeps each replacement in its original position in the draw order. A separate RGBA layer holds the artwork while the indexed pass retains backdrop colors and marks coverage. Later draws cover earlier sprites. Resolve applies wave lighting and the active palette. Use the same layer for the Enhanced side of a graphics switch. The edition picker retains retail artwork.

- **Controller layout** – The edition picker, Settings, network dialog and retail pages `0..23` use `IgnitionMenuController` and a centered `480×360` layout. Changing HD CHROME or HD FONTS preserves the hit rectangles.
- **Shared layers** – After the indexed scene resolves, `IgnitionMenuRenderer::render_layers` draws the requested band groups, foreground, corners, iris and notices in order. `MenuLayers` supplies the logical size, viewport and target FBO. Language Selection, idle credits and race menus can use their own scene coordinates. See [procedural chrome](asset_pack_architecture.md#52-procedural-hd-chrome-proceduralchromerenderer).
- **Clay labels** – `ClayGlRenderer` draws an `ignition_pill` command behind each hint or toast. In HD mode it flushes pending geometry, fits a capsule to the Clay box, then restores the target, blending and clip for the text. The toast opacity applies to both the band and glyphs.
- **Media Launcher** – Clay handles the setup card, paths, status and progress. It retains its fallback colors before extraction and can use the retail logo and corner commands after extraction.

### Hybrid `UiFontAtlas` (`Clay_SetMeasureTextFunction`)

1. **Retail metrics and bitmaps** come from [`FontSystem`](../port/core/include/rd/core/gfx/font_system.hpp) and [`SpriteAtlas`](../port/core/include/rd/core/gfx/sprite_atlas.hpp). The `.LFT` atlas uses nearest filtering.
2. **Beveled text** uses FreeType and a bold sans-serif face from the Linux system font directories. [`UiFontAtlas`](../port/ui/src/ui_font_atlas.cpp) keeps `.LFT` advances for layout. Standard HD labels use 92% scale. The menu renderer fits HD tooltips and footer instructions at up to 104%. The atlas preserves accented characters, focus colors and disabled gray. It falls back to retail glyphs when the face or a character is unavailable.
3. **General UI text** uses a FreeType sans or monospace atlas for the pre-asset Launcher and characters absent from `.LFT`. The embedded `8×8` font provides a final fallback.

### `UiHost`, `FocusManager` & Shared Widget Kit

- **`UiHost`**: Owns the single persistent SDL3 + OpenGL 3.3 Core window created at startup for **Launcher → Main Menu → Enhanced Edition**, plus HiDPI coordinate conversion (`SDL_GetWindowSizeInPixels` / `SDL_GetWindowSize`) and `SDL_StartTextInput` lifecycle. Only when the user selects **Play Original** does `UiHost` close cleanly before instantiating the unmodified software `rd::sdl::Backend`.
- **`FocusManager`**: Gives every Clay screen consistent navigation across:
  - **Keyboard**: `Up`/`Down`/`Left`/`Right`, `WASD`, `Tab`, `Enter`/`Space`, `Esc`, `Backspace`, and digits.
  - **SDL3 Gamepad**: `D-Pad`, `Left Stick` (with deadzone + repeat delay), `A`/`Start` confirm, `B` back.
  - **Mouse**: Hover syncs focus, left-click activates, wheel scrolls Clay scroll containers.
- **Shared Widget Kit (`port/ui/`)**:
  - `ignition_header`, `ignition_band_button`, `ignition_cycler`, `ignition_toggle`
  - `ignition_number_field`, `ignition_text_input`, `ignition_progress_bar`, `ignition_scroll_list`
  - `ignition_toast`, `ignition_hint_stack`, `ignition_footer_hints`, `ignition_corners`

---

## 5. Preserving & Integrating the Instant `F1` / `R3` Original Graphics Toggle

The `F1` / Gamepad `R3` toggle implemented in commits `022bc844` / `1bee41c0` stays fully intact across the migration:

### Splitting `GlUiRenderer` Cleanly

| Responsibility | Current Location | Target Owner | Notes |
| :--- | :--- | :--- | :--- |
| `draw_indexed_4_3` / `draw_frame_4_3` | [`gl_ui_renderer.cpp`](../port/enhanced/src/gl_ui_renderer.cpp) | **Permanent `GlFrameBlitter`** | Renders any indexed framebuffer 4:3 pillarboxed with pure black borders. Preserves bit-62 cache-key isolation `(1ull << 62) \| (race_surface_generation & ((1ull << 62) - 1ull))` and direct `ctx.primary_surface` 0-tick reads (never `video_proxy.last_frame()`). Used for `F1`/`R3` Original race mode, `.CDP` intros, and classic `320×200` menus. |
| `draw_settings_overlay` | [`gl_ui_renderer.cpp`](../port/enhanced/src/gl_ui_renderer.cpp) | `IgnitionMenuRenderer` | Draws translucent SDF or bitmap bands, captions and sliders directly over the paused race. |
| `draw_perf_overlay` / `draw_debug_overlay` / `capture_gl_screenshot` | [`gl_ui_renderer.cpp`](../port/enhanced/src/gl_ui_renderer.cpp) | **Lightweight GL overlay / readback** | Preserves `F3` live diagnostics (`PerfOverlayData`, `RaceRenderStats`, 120-frame sparkline), `F11` top-right geometry/race debug HUD (`DebugOverlayData`), and `F12` overlay-inclusive PNG backbuffer capture. |
| `draw_mode_toast` | [`gl_ui_renderer.cpp`](../port/enhanced/src/gl_ui_renderer.cpp) | Clay `ignition_toast` | Top-center pill with a 1.8 s duration and a 0.5 s fade. Updates when the Classic resolution changes. |
| `draw_settings_badge` | [`gl_ui_renderer.cpp`](../port/enhanced/src/gl_ui_renderer.cpp) | Clay `ignition_hint_stack` | Right-aligned `F1` / `R3` and `F2` / `Back` hints follow the menu chrome and font settings. |

### Strict 4-Pass GL State Contract

Scene rendering, frame blits and UI overlays share one OpenGL 3.3 Core context. The tools executable also draws `ImGuiHost` after these passes.

- `ProceduralChromeRenderer` draws into the resolved target. Each draw leaves the full framebuffer viewport, FBO and VAO zero, texture unit zero with no 2D binding, and blending, depth and scissor tests disabled.
- `GlIndexedPipeline::resolve()` explicitly restores `BindFramebuffer(0)`, `Disable(GL_SCISSOR_TEST)`, and `ActiveTexture(GL_TEXTURE0)` on exit (fixing the `GL_TEXTURE1` leak left active after palette resolution).
- `GlFrameBlitter::draw_indexed_4_3()` binds FBO `0`, disables `GL_SCISSOR_TEST` and `GL_DEPTH_TEST`, and activates `GL_TEXTURE0` before binding/uploading `frame_tex_`.
- `ClayGlRenderer` binds the requested target, sets the viewport and restores clipping after a capsule draw. It disables scissor and blending and unbinds the VAO, 2D texture and framebuffer on exit.

### Input, Lifecycle & Persistence Rules

- Preserve [`EnhancedInputProxy`](../port/enhanced/include/rd/enhanced/enhanced_proxies.hpp)'s `kScanF1 = 59` press-edge-only intercept (`f1_held_`, `graphics_toggle_requested_`), `SDL_GAMEPAD_BUTTON_RIGHT_STICK`, and dynamic `set_block_legacy_display_keys(false/true)` forwarding of `Numpad +`/`-` and `-`/`=`.
- Discard pending `F1`/`R3` toggles while Enhanced Settings or the network dialog is open.
- Keep `classic_graphics` ephemeral per session (`false` by default, never persisted to `enhanced.json`): unified across both races and in-game menus (disabled on Language Selection page `24` and intros), persisting across Retry, next Championship round, and menu ↔ race transitions within the session.
- Preserve the active Original Graphics resolution (`320×200`, `640×480`, or `800×600`) across in-race Original ↔ Enhanced swaps so `ctx.primary_surface` never drops to `320×200` mid-wipe or during Enhanced play (deferring `screen_size = 0` clamping until any active race wipe completes).
- Keep `InterpolationState` capturing snapshots on every 36 Hz tick while Original Graphics is active so returning to Enhanced resumes smooth high-FPS interpolation with zero stutter.
- **GPU horizontal cross-wipe (`GlHorizontalWipe`)**. The automatic `0.95 s` wipe belongs to the first visit to the in-game Main Menu (page `23`). Wait through Language Selection and the intro. Menu controls work during the intro fade, so leaving page `23` cancels both a pending and an active startup wipe. Loading a race also cancels it. Returning to Main never starts another automatic wipe. Manual `F1`/`R3` switches keep their own `0.72 s` wipe with a smooth crimson-gold edge into Enhanced and a pixelated `160×100` edge into Classic. Race and game transitions use a separate iris.
- **Menu settings in `enhanced.json`**
  - `"procedural_chrome": true` enables [analytical menu chrome](asset_pack_architecture.md#52-procedural-hd-chrome-proceduralchromerenderer). The GRAPHICS page changes it live. Original Graphics bypasses it.
  - `"hd_fonts": "auto"` follows HD CHROME. `"lft"` requests retail lettering and `"beveled_ttf"` requests beveled text. Original Graphics bypasses the preference without changing it.
  - `"menu_backdrop_aspect": "cover" | "4_3"` — framing for the HD `TEST.PFM` moving background (default `"cover"`). In-game menu mode switching is unified under `F1` / `R3` rather than a separate persistent setting.

---

## 6. Mod Tools Architecture with Dear ImGui (`port/mod_tools/`)

- **Build isolation (`rd_imgui`)**: Vendors the minimal Dear ImGui `docking` branch (core `.cpp`/`.h` files + `imgui_impl_sdl3` + `imgui_impl_opengl3` — no examples, docs, or extra fonts) compiled with `-isystem`. Never linked into `rd_core`, `rd_backend_sdl3`, or **Original Edition**.
- **`ImGuiHost`**:
  - Enables `ImGuiConfigFlags_DockingEnable`.
  - Persists layout in `<profile>/mod_tools_imgui.ini`.
  - Matches display/framebuffer HiDPI scaling and routes SDL events through `ImGui_ImplSDL3_ProcessEvent`, respecting `WantCaptureMouse` / `WantCaptureKeyboard` (including gating `F1`/`R3`).
- **Offscreen 3D Viewport**:
  - Adds an optional RGBA8 color-FBO output target on `GlIndexedPipeline` / `GlRaceRenderer` so live tracks render straight into a dockable `Scene Viewport` panel via `ImGui::Image`.
  - Reuses `GlFrameBlitter` so the editor viewport can optionally toggle Original vs. Enhanced preview live for parity verification.
- **`IModTool` Registry & Starter Panel**:
  - Ships a starter **Track & Scene Inspector** (track selector, free-fly camera, `.PLC` placement tree, `.MSH`/`.SRF`/`.TRI` statistics, and live road-sequence chaining warnings) as the direct foundation for Tier 1 of [`track_architecture_and_editor.md`](track_architecture_and_editor.md).

---

## 7. Phased Implementation Roadmap

### Phase 1 — Vendoring, Dual Build Wiring & Shared GL Primitives

- Vendor `port/third_party/clay/clay.h` and minimal `port/third_party/imgui/` (pinned `docking` release + SDL3/GL3 backends) with `port/third_party/THIRD_PARTY_LICENSES.md`.
- Add `freetype2` detection and new targets (`rd_ui_core`, `rd_ui_gl`, `rd_imgui`, `rd_ui_tests`) to both [`port/CMakeLists.txt`](../port/CMakeLists.txt) and [`port/configure_ninja.py`](../port/configure_ninja.py) with `-isystem` includes.
- Extract `GlIndexedPipeline` from [`gl_race_renderer.cpp`](../port/enhanced/src/gl_race_renderer.cpp) and split `GlFrameBlitter` (`draw_indexed_4_3` / `draw_frame_4_3`) out of [`gl_ui_renderer.cpp`](../port/enhanced/src/gl_ui_renderer.cpp), enforcing the GL state-hygiene contract.
- **Gate**: All 21 existing CTest targets pass (including `rd_enhanced_gl_tests` 7-track MAE checks and `run_instant_classic_toggle_check`), `git diff port/core/ decomp/` is empty.

### Phase 2 — High-Res `HdMenuBackdrop`, Asset Bundle & Hybrid Font Atlas

- Implement `port/ui/src/hd_menu_backdrop.cpp` (native-res `DEFAULT.PSQ` + `TEST.PFM` playback on `GlIndexedPipeline`, `Cover` + `4:3` framing, and procedural GLSL fallback for pre-asset Launcher).
- Implement `port/ui/src/menu_assets.cpp` (`MENU.COL`, `MENU.TAB`, `MENUBKG.DAT`, `IGN_LOGO.PIC`, `N_SYSGFX.PIC`, `.LFT` fonts) and `port/ui/src/ui_font_atlas.cpp` (`.LFT` atlas + `freetype2` HiDPI atlas + `8×8` backup + `Clay_SetMeasureTextFunction`).
- Implement `MENUBKG.DAT` stepped-band compositor (`rd::gfx::draw_menu_panels()` → `GL_R8UI` → `MENU.TAB` composite over `HdMenuBackdrop`).
- **Gate**: New GL tests render `TEST.PFM` cleanly at `1280×720`, `1920×1080`, `2560×1080`, and `3840×2160` with zero GL/ASan/UBSan errors, plus `.LFT` / FreeType text-measurement parity tests.

### Phase 3 — `UiHost`, `ClayGlRenderer`, `FocusManager` & Ignition Widget Kit

- Implement `port/ui/src/ui_host.cpp` (single persistent SDL3 + OpenGL 3.3 Core window, HiDPI scaling, keyboard/gamepad/mouse/text input routing).
- Implement `port/ui/src/clay_gl_renderer.cpp` (executes Clay `RECTANGLE`, `BORDER`, `TEXT`, `IMAGE`, `SCISSOR`, and `CUSTOM` *Ignition* commands with explicit GL state resets).
- Implement `port/ui/src/focus_manager.cpp` and `port/ui/src/widgets.cpp` (complete widget kit including `ignition_toast` and `ignition_hint_stack`).
- Add headless CTest suite `rd_ui_tests` covering Clay arena alignment/bounds, focus traversal, disabled-row skipping, and hit-testing without requiring a display.
- **Gate**: `rd_ui_tests` passes in both Sanitizer (`build-san`) and Release (`build-rel`) builds under `SDL_VIDEO_DRIVER=dummy`.

### Phase 4 — Migrate All Custom UI Screens

- **Pre-Game Main Menu** ([`main_menu.cpp`](../port/apps/racing_dynamite/main_menu.cpp)) uses `UiHost` and requests three procedural capsules with beveled text. If retail assets are unavailable, the picker uses the fallback backdrop and fonts.
- **Media Launcher** ([`launcher_ui.cpp`](../port/launcher/src/launcher_ui.cpp)): Runs on the same `UiHost`; uses procedural *Ignition* fallback backdrop + FreeType fonts before extraction, hot-loads `TEST.PFM` + `.LFT` + `MENUBKG.DAT` immediately after extraction completes, keeps native `SDL_ShowOpenFileDialog`/`FolderDialog` and async extraction thread.
- **Enhanced Settings** uses `IgnitionMenuRenderer`. The Clay toast and hint stack follow its HD CHROME and HD FONTS settings.
- **Enhanced Network Game Dialog** uses the same renderer and graphics preferences as Enhanced Settings.
- **Window handoff**: Keeps `UiHost` alive across **Launcher → Main Menu → Enhanced Edition**, closing cleanly before instantiating `rd::sdl::Backend` if **Play Original** is selected.
- **Gate**: All CTest suites (`rd_launcher_tests`, `rd_enhanced_tests`, `rd_enhanced_gl_tests`, `rd_ui_tests`, `rd_sdl_tests`) pass with zero diff in `port/core/` and `decomp/`.

### Phase 5 — HD Native-Resolution In-Game Enhanced Menus *(with `Original` Option)*

- `HdInGameMenuRenderer` supplies the indexed scene, including the `TEST.PFM` backdrop, track and lobby sprites, and spinning `MENUCAR.MSH` previews. Pages `0..23` use the controller path. Page `24` and idle credits supply flag and credits artwork and use the same procedural layer order.
- `GlRaceRenderer` shares this menu renderer for Pause, confirmations, Results, retry prompts, corners and iris transitions. The indexed path remains available when HD CHROME is off.
- Keep live backdrop framing (`Cover` / `4:3`). `F1` / Gamepad `R3` triggers a horizontal wipe independent of the iris. Original Graphics bypasses procedural chrome and beveled fonts during the wipe and after it.
- Keep `rd_core` owning all menu navigation, all 6 languages, keybinding, lobby state, cheat codes, and `.BTZ` saves so switching `Enhanced (HD)` ↔ `Original (320×200)` applies live with identical behavior.
- **Gate**: Smoke checks confirm every menu page, language, preview car rotation, and live mode switch work cleanly at `1080p` / `1440p` / `4K` and `4:3`.

### Phase 6 — Dear ImGui Mod Tools Shell (`port/mod_tools/`)

- Implement `ImGuiHost` (`imgui_impl_sdl3` + `imgui_impl_opengl3`, docking, `<profile>/mod_tools_imgui.ini`, HiDPI scaling, input capture guards).
- Add offscreen RGBA8 color-FBO target to `GlIndexedPipeline` / `GlRaceRenderer` and embed it inside a dockable `Scene Viewport` via `ImGui::Image`.
- Ship standalone `racing_dynamite_tools` executable with `IModTool` registry and starter **Track & Scene Inspector** (track selector, free-fly camera, `.PLC` tree, `.MSH`/`.SRF`/`.TRI` stats, road-sequence validation warnings, optional `F1` Original vs. Enhanced preview toggle).
- **Gate**: Builds and runs cleanly in both CMake and Ninja (`build-san` and `build-rel`) with zero impact on `racing_dynamite` Original Edition.

---

## 8. Verification Plan & Recorded Pitfalls

### Verification Checklist (Every Phase)

- **Zero-core-touch gate**: `git diff port/core/ decomp/` must be empty.
- **Dual build systems**: Build and test in both Sanitizer (`build-san`) and Release (`build-rel`) configurations via both CMake and [`configure_ninja.py`](../port/configure_ninja.py), wrapped with `python ../run-build-scratch.py -- ...`.
- **Full CTest suite**: All `25` CTest targets (`rd_ui_tests`, `rd_ui_gl_tests`, `rd_mod_tools_tests`, `rd_mod_tools_gl_tests`, plus all `21` prior targets) must pass across both Clang and GCC Release builds.
- **`F1`/`R3` toggle regression gates**:
  - [`test_enhanced.cpp`](../port/tests/test_enhanced.cpp): `F1` press-edge-only intercept, non-forwarding, repeat suppression, and dynamic `set_block_legacy_display_keys(false/true)` forwarding/blocking of `Numpad +`/`-` and `-`/`=`.
  - [`test_enhanced_gl.cpp`](../port/tests/test_enhanced_gl.cpp) (`run_instant_classic_toggle_check`): bit-62 cache-key isolation, pure black `4:3` pillarboxes, Hor+ side coverage, toast + stacked paused badges, and `GL_NO_ERROR`, plus 7-track MAE visual-parity checks.
- **Staged check**: Run `python ../run-build-scratch.py --private-wine -- sh .githooks/pre-commit` before committing.

### Recorded Pitfalls & Invariants

1. **GL 3.3 Core integer FBO & multi-pass state leaks**: Always clear `GL_RG8UI` with `glClearBufferuiv` (never `glClear`), disable `GL_SCISSOR_TEST` around `glBlitFramebuffer`, keep `sampler2D` (palette / TTF / ImGui) and `usampler2D`/`usampler2DArray` (sheets / LUTs / idx FBO) on distinct texture units, and reset FBO `0` / viewport / scissor / depth / `GL_TEXTURE0` across every pass boundary (`resolve_to_screen` previously left `GL_TEXTURE1` active).
2. **Bit-62 cache-key isolation & direct `ctx.primary_surface` reads**: Menu `CapturedFrame::generation` starts at `1, 2, ...`; Original race frames must keep the `(1ull << 62) | gen` tag and `width != tex_w_ || height != tex_h_` guard in `GlFrameBlitter`, and must read `ctx.primary_surface` directly (never `video_proxy.last_frame()`, which is suppressed in race mode and lags 1 tick).
3. **`.LFT` missing glyphs**: Retail `.LFT` fonts omit lowercase letters and several path characters (`/`, `:`, `_`, `~`). `UiFontAtlas` must fall back per glyph/run to `freetype2`.
4. **`Clay_Arena` alignment under UBSan**: Back Clay's arena buffer with `alignas(std::max_align_t)` storage and confirm zero ASan/UBSan violations in `build-san`.
5. **`SDL_HINT_RENDER_DRIVER="software"` scoping**: [`main.cpp`](../port/apps/racing_dynamite/main.cpp) sets the software render hint for Original Edition's `SDL_Renderer`. Ensure it never interferes with `UiHost`'s OpenGL 3.3 Core context, and cleanly tear down `UiHost` before opening `rd::sdl::Backend`.
6. **Storage & Git hygiene**: Vendor only minimal `clay.h` and core Dear ImGui files (no examples, demos, docs, or bundled fonts) to respect the workspace storage budget and keep diffs small.
