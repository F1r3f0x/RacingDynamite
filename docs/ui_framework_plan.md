# UI Framework Migration, HD Moving Backdrop & Mod Tools Plan

This document specifies the design, module boundaries, native-resolution animated backdrop pipeline, authentic *Ignition* styling layer, `F1`/`R3` graphics-toggle integration, Dear ImGui mod tools isolation, and phased roadmap for migrating custom UIs in Racing Dynamite.

> **Status**: **Implemented (Phases 1–6)**. All phases preserve the zero-core-touch invariant (`git diff port/core/ decomp/` empty), **Play Original** remains unmodified, and Dear ImGui (`rd_imgui` / `rd_mod_tools` / `racing_dynamite_tools`) is strictly isolated from `racing_dynamite`.

---

## 1. Overview, Goals & Scope Decisions

- **Game & Shell UI — Clay (`clay.h`) + Ignition-styled OpenGL 3.3 Core renderer (`port/ui/`)**:
  - Migrates custom port UIs (**Media Launcher**, **Pre-Game Main Menu**, **Enhanced Settings Overlay**, **Enhanced Network Game Dialog**, and **Enhanced in-game menus**) to a single persistent SDL3 + OpenGL 3.3 Core window (`UiHost`) using Clay for flexbox layout, clipping, scroll containers, and pointer hit-testing.
  - Renders authentic *Ignition* visual chrome directly from retail assets: `MENUBKG.DAT` stepped joined bands, `MENU.TAB` LUT-shaded translucency, embossed `.LFT` fonts, `IGN_LOGO.PIC`, `N_SYSGFX.PIC` rounded corners, and GPU wave transitions (`kWaveFrag`).
- **Mod Tools & Editors — Dear ImGui (`port/mod_tools/`)**:
  - Vendors Dear ImGui (`docking` branch) strictly inside an isolated `rd_imgui` / `rd_mod_tools` / `racing_dynamite_tools` stack.
  - Dear ImGui is never linked into **Original Edition** and never used for player-facing game menus.
- **In-Race UI Policy — Original *Ignition* In-Race Interface Only**:
  - Enhanced Edition keeps the **100% original *Ignition* in-race interface**: authentic retail HUD sprites, speedometer dial and needle, turbo bar (with bezel rect `27` composited after `rd_hud_bar`), gear indicator, lap/split/position bitmap fonts, road signs, notifications, Pursue progress bar, start lights, Pause, and Results panels via bit-exact `.PAN` LUT compositing, cleanly integer-scaled via `HUD Scale: Auto / 1×–4×`.
  - No replacement custom race HUD is planned; if an alternate HUD is ever explored later, Original will remain the default.
- **Instant Original ↔ Enhanced Graphics Toggle (`F1` / Gamepad `R3`)**:
  - Unified session-wide toggle across both active races and in-game menus (disabled on Language Selection page `24` and intros; persists across menu ↔ race within a session without writing to `enhanced.json`).
  - Preserves 0-tick switching reading `ctx.primary_surface` directly, live `Numpad +`/`-` and `-`/`=` resolution stepping while in Original mode, keeps the active Original resolution (`320×200`/`640×480`/`800×600`) across in-race Original ↔ Enhanced swaps (no downgrade to `320×200`), continuous `InterpolationState` snapshotting, fading mode-switch toast, stacked corner badges, and a GPU horizontal cross-wipe (`rd::ui::GlHorizontalWipe`: smooth HD crimson-gold frontier into Enhanced, chunky `160×100` pixelated wipe into Classic) while preserving Ignition's original circle wave wipe (`kWaveFrag`) on menu transitions.
- **Zero-Core-Touch Invariant**:
  - `port/core/` (`librd_core.a`) and `decomp/` stay completely untouched. **Play Original** remains faithful to `IGN_WIN.EXE`.

---

## 2. Current State vs. Target Architecture

### Current Hand-Rolled UI Paths

Today, custom UI outside `port/core/` uses two separate hand-rolled systems with hardcoded `640×480` logical layouts:

1. **SDL3 2D `SDL_Renderer` + `SDL_RenderDebugText`** (software render driver by default per [`main.cpp`](../port/apps/racing_dynamite/main.cpp)):
   - **Media Launcher** ([`launcher_ui.cpp`](../port/launcher/src/launcher_ui.cpp)) — own 960×720 window/renderer, `ButtonRect` hit-test arrays, inline text input, native `SDL_ShowOpenFileDialog` / `SDL_ShowOpenFolderDialog`, and async extraction progress bar.
   - **Pre-Game Main Menu** ([`main_menu.cpp`](../port/apps/racing_dynamite/main_menu.cpp)) — separate 960×720 window/renderer for the 3-button edition picker (`Play Original`, `Play Enhanced`, `Exit`), torn down before launching the chosen edition.
   - **Network Game Dialog** ([`sdl_backend.cpp`](../port/backends/sdl3/sdl_backend.cpp)) — modal Host/Join IPv4+Port dialog for Original Edition using blocking keyboard-only `SDL_WaitEvent`.
2. **Custom OpenGL 3.3 Core Quad Batcher** ([`gl_ui_renderer.hpp`](../port/enhanced/include/rd/enhanced/gl_ui_renderer.hpp), [`gl_ui_renderer.cpp`](../port/enhanced/src/gl_ui_renderer.cpp)):
   - Draws `draw_indexed_4_3` / `draw_frame_4_3`, `draw_settings_badge`, `draw_mode_toast`, `draw_settings_overlay` (`15` rows including `Classic Resolution` and `Perf Overlay`), and `draw_perf_overlay` (`F3` performance & runtime diagnostics with `RaceRenderStats` and 120-frame sparkline) using an embedded 95-character ASCII `8×8` bitmap font atlas (`kFont8x8`), paired with the headless `EnhancedSettingsMenu` state machine ([`settings_menu.hpp`](../port/enhanced/include/rd/enhanced/settings_menu.hpp), [`settings_menu.cpp`](../port/enhanced/src/settings_menu.cpp)).

### Limitations Solved by the Migration

- Eliminates duplicated per-screen event loops and manual `640×480` pixel coordinates.
- Replaces ASCII-only `8×8` monospace text with retail embossed `.LFT` fonts plus crisp HiDPI `freetype2` fallback for lowercase text, punctuation, and filesystem paths.
- Adds reusable layout, clipping, scrolling, focus navigation, and widget primitives across every screen.
- Eliminates window destroy/recreate hops across **Launcher → Main Menu → Enhanced Edition**.
- Gives **Mod Tools** a proper dockable editor UI (`Dear ImGui`) without polluting game menus or Original Edition.

### Target Architecture

```mermaid
flowchart TD
    APP["racing_dynamite (port/apps/racing_dynamite/)"] --> HOST["UiHost - Single SDL3 + GL 3.3 Core Window (port/ui/)"]
    HOST --> BG["HdMenuBackdrop - Native-Res TEST.PFM + Pre-Asset Fallback (port/ui/)"]
    HOST --> CLAY["Clay Layout + Ignition Renderer + MENUBKG.DAT / .LFT / FreeType2 (port/ui/)"]
    CLAY --> LAUNCH["Media Launcher (port/launcher/)"]
    CLAY --> MM["3-Option Main Menu (Play Original | Play Enhanced | Exit)"]
    CLAY --> ENH_UI["Enhanced Settings, Toast, Hint Stack & Network Dialog (port/enhanced/)"]
    CLAY --> HD_MENU["HD In-Game Menus + Original 320x200 Toggle (Phase 5)"]
    BG --> PIPE["GlIndexedPipeline - Shared GL_RG8UI FBOs, LUT Array, Wave & Resolve"]
    PIPE --> RACE["GlRaceRenderer (port/enhanced/)"]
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
| `port/ui/` *(SDL3 + GL3)* | `rd_ui_gl` (STATIC) | `rd_ui_core`, `rd_backend_headless`, `SDL3`, `freetype2` | `UiHost` (unified window/GL context/input), `GlIndexedPipeline`, `GlFrameBlitter`, `HdMenuBackdrop`, `MenuAssetBundle`, `UiFontAtlas` (`.LFT` + FreeType2), and `ClayGlRenderer`. |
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

### Two-Tier Panel Rendering via Clay `CUSTOM` Commands

Clay computes layout rectangles, spacing, clipping, scrolling, and pointer hit-tests. `ClayGlRenderer` executes Clay draw commands in two coordinated passes:

1. **Indexed *Ignition* Chrome Pass** (composited onto `GL_RG8UI` via `MENU.TAB` before palette resolve):
   - **`CustomKind::IgnitionBandGroup`**: Groups vertical stacks of menu rows (Pre-Game Main Menu, Enhanced Settings rows, Network Game buttons, and Phase 5 HD menu pages) and renders them through [`rd::gfx::draw_menu_panels()`](../port/core/include/rd/core/gfx/menu_panel.hpp) into an integer-scaled `GL_R8UI` scratch buffer, then composites over the live `HdMenuBackdrop` via `MENU.TAB` — producing authentic curved `32×19` stepped edge joins and translucent shading.
   - **Classic chrome & transitions**: `IGN_LOGO.PIC` banner, `N_SYSGFX.PIC` 4 rounded screen corners, and GPU wave transitions (`kWaveFrag`) between Launcher → Main Menu → Enhanced Edition.
2. **True-Color RGBA Overlay Pass** (drawn over the resolved screen):
   - **`CustomKind::IgnitionCard`**: Beveled metallic containers for wide/scrollable content (Media Launcher status card, progress bar, path editor, missing-file scroll list, mode toast, paused corner hints). Samples `MENUBKG.DAT`'s 24-row scanline fill gradient (bytes `0x9340..0x9357`) mapped through `MENU.COL`, with a matching baked RGB palette fallback before extraction.

### Hybrid `UiFontAtlas` (`Clay_SetMeasureTextFunction`)

1. **Primary (when assets are loaded)**: Retail embossed `.LFT` fonts parsed via [`FontSystem`](../port/core/include/rd/core/gfx/font_system.hpp) / [`SpriteAtlas`](../port/core/include/rd/core/gfx/sprite_atlas.hpp) and packed into a GPU nearest-filtered atlas scaled by crisp integer steps.
2. **Secondary / Fallback**: System **`freetype2`** rasterizing a clean sans/mono TTF into a HiDPI `GL_R8` texture atlas — used for the pre-asset Launcher and as an automatic per-glyph fallback whenever an `.LFT` font lacks a character (lowercase letters, `/`, `:`, `_`, `~`, etc.).
3. **Zero-failure backup**: The existing embedded 95-glyph `8×8` bitmap font if no TTF file is available.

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
| `draw_settings_overlay` | [`gl_ui_renderer.cpp`](../port/enhanced/src/gl_ui_renderer.cpp) | **Clay `ClayGlRenderer`** | Uses existing `EnhancedSettingsMenu` logic (`16` rows including `Backdrop Framing`, `Classic Resolution`, and `Perf Overlay`) with `MENUBKG.DAT` stepped bands, `.LFT` labels, and subtitle `"Live apply -> enhanced.json  \|  Original: F1 / R3  Perf: F3"`. |
| `draw_perf_overlay` / `draw_debug_overlay` / `capture_gl_screenshot` | [`gl_ui_renderer.cpp`](../port/enhanced/src/gl_ui_renderer.cpp) | **Lightweight GL overlay / readback** | Preserves `F3` live diagnostics (`PerfOverlayData`, `RaceRenderStats`, 120-frame sparkline), `F11` top-right geometry/race debug HUD (`DebugOverlayData`), and `F12` overlay-inclusive PNG backbuffer capture. |
| `draw_mode_toast` | [`gl_ui_renderer.cpp`](../port/enhanced/src/gl_ui_renderer.cpp) | **Clay `ignition_toast`** | Top-center translucent pill (`1.8 s` duration, `0.5 s` fade; crimson accent for Original, gold for Enhanced). Live-updates when `ctx.primary_surface` dimensions change via `Numpad +`/`-` or `-`/`=`. |
| `draw_settings_badge` | [`gl_ui_renderer.cpp`](../port/enhanced/src/gl_ui_renderer.cpp) | **Clay `ignition_hint_stack`** | Right-aligned vertical Clay stack showing `[F1]` / `[F1 / R3]` above `[F2]` / `[F2 / Back]` when paused in-race (eliminating manual vertical offsets). |

### Strict 4-Pass GL State Contract

Four rendering passes share one OpenGL 3.3 Core context: **`GlIndexedPipeline` → `GlFrameBlitter` → `ClayGlRenderer` → `ImGuiHost`**. Every pass enforces strict state hygiene:

- `GlIndexedPipeline::resolve_to_screen()` explicitly restores `BindFramebuffer(0)`, `Disable(GL_SCISSOR_TEST)`, and `ActiveTexture(GL_TEXTURE0)` on exit (fixing the `GL_TEXTURE1` leak left active after palette resolution).
- `GlFrameBlitter::draw_indexed_4_3()` binds FBO `0`, disables `GL_SCISSOR_TEST` and `GL_DEPTH_TEST`, and activates `GL_TEXTURE0` before binding/uploading `frame_tex_`.
- `ClayGlRenderer` resets FBO `0`, viewport, `GL_SCISSOR_TEST`, `GL_DEPTH_TEST`, `GL_BLEND`, and `GL_TEXTURE0` on entry, and disables `GL_SCISSOR_TEST` / unbinds VAO on exit so Clay clip regions never leak into `GlFrameBlitter` or `ImGuiHost`.

### Input, Lifecycle & Persistence Rules

- Preserve [`EnhancedInputProxy`](../port/enhanced/include/rd/enhanced/enhanced_proxies.hpp)'s `kScanF1 = 59` press-edge-only intercept (`f1_held_`, `graphics_toggle_requested_`), `SDL_GAMEPAD_BUTTON_RIGHT_STICK`, and dynamic `set_block_legacy_display_keys(false/true)` forwarding of `Numpad +`/`-` and `-`/`=`.
- Extend the rule *"discard pending `F1`/`R3` toggles while Enhanced Settings is open"* to **all** modal Clay overlays (Enhanced Settings and Enhanced Network Game Dialog).
- Keep `classic_graphics` ephemeral per session (`false` by default, never persisted to `enhanced.json`): unified across both races and in-game menus (disabled on Language Selection page `24` and intros), persisting across Retry, next Championship round, and menu ↔ race transitions within the session.
- Preserve the active Original Graphics resolution (`320×200`, `640×480`, or `800×600`) across in-race Original ↔ Enhanced swaps so `ctx.primary_surface` never drops to `320×200` mid-wipe or during Enhanced play (deferring `screen_size = 0` clamping until any active race wipe completes).
- Keep `InterpolationState` capturing snapshots on every 36 Hz tick while Original Graphics is active so returning to Enhanced resumes smooth high-FPS interpolation with zero stutter.
- **GPU horizontal cross-wipe (`GlHorizontalWipe`)**: Quintic smootherstep horizontal transition triggered on initial Main Menu (page `23`) load (`0.95 s`, smooth HD crimson-gold frontier) and `F1`/`R3` mode toggles (`0.72 s`, smooth HD into Enhanced / chunky `160×100` pixelated into Classic), while preserving Ignition's original circle wave wipe (`kWaveFrag`) on menu transitions.
- **New `enhanced.json` field**:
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

- **Pre-Game Main Menu** ([`main_menu.cpp`](../port/apps/racing_dynamite/main_menu.cpp)): Runs on `UiHost` with live HD `TEST.PFM` backdrop, `IGN_LOGO.PIC`, 3-row `MENUBKG.DAT` stepped band stack (`Play Original`, `Play Enhanced`, `Exit`), `N_SYSGFX.PIC` corners, and wave transition into Enhanced Edition.
- **Media Launcher** ([`launcher_ui.cpp`](../port/launcher/src/launcher_ui.cpp)): Runs on the same `UiHost`; uses procedural *Ignition* fallback backdrop + FreeType fonts before extraction, hot-loads `TEST.PFM` + `.LFT` + `MENUBKG.DAT` immediately after extraction completes, keeps native `SDL_ShowOpenFileDialog`/`FolderDialog` and async extraction thread.
- **Enhanced Settings, Toast & Paused Hint Stack** ([`enhanced_runner.cpp`](../port/enhanced/src/enhanced_runner.cpp)): Reuses `EnhancedSettingsMenu` logic rendered through Clay with `MENUBKG.DAT` bands, `.LFT` labels, `"Live apply -> enhanced.json  |  Original GFX: F1 / R3"` subtitle, `ignition_toast`, and `ignition_hint_stack`.
- **Enhanced Network Game Dialog**: Wires a Clay *Ignition*-styled Host/Join IPv4+Port dialog into `EnhancedRunner`'s `net.prompt` (closing the current gap where `net.prompt` is only wired for Original Edition in [`main.cpp`](../port/apps/racing_dynamite/main.cpp)).
- **Window handoff**: Keeps `UiHost` alive across **Launcher → Main Menu → Enhanced Edition**, closing cleanly before instantiating `rd::sdl::Backend` if **Play Original** is selected.
- **Gate**: All CTest suites (`rd_launcher_tests`, `rd_enhanced_tests`, `rd_enhanced_gl_tests`, `rd_ui_tests`, `rd_sdl_tests`) pass with zero diff in `port/core/` and `decomp/`.

### Phase 5 — HD Native-Resolution In-Game Enhanced Menus *(with `Original` Option)*

- Implement `HdInGameMenuRenderer` covering all 25 in-game menu pages (`ctx.menu` / `ctx.menu_graphics`) at native resolution using `HdMenuBackdrop`, `MENUBKG.DAT` stepped bands, `.LFT` fonts, `FLAGGOR.PIC`, `BILAR.PIC`, `TRK_SPR.PIC`, `CAR_SEL.PIC`, and HD `MENUCAR.MSH` spinning 3D preview cars rendered on `GlIndexedPipeline`.
- Wire live **`Backdrop Framing`** (`Cover` / `4:3`) in Enhanced Settings (`enhanced.json`) and unify Original ↔ Enhanced switching across both in-game menus (except Language Selection page `24`) and races via `F1` / Gamepad `R3` with `GlHorizontalWipe` transitions while preserving Ignition's circle wave wipe (`kWaveFrag`).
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
