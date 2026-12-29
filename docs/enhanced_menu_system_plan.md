# Enhanced Ignition-Native Menu System & Extended Widget Architecture

This document specifies the design, red/blue stepped-band visual grammar, headless `IgnitionMenu` engine, extended widget catalog, multi-page Enhanced Settings hierarchy, screen conversions (Enhanced Settings, Enhanced Network Dialog, Pre-Game Main Menu), layout/typography/input contracts, and phased implementation roadmap for making Enhanced Edition's menus look, sound, and navigate like the original *Ignition* (1997) menu while supporting modern controls and upcoming asset packs.

> **Status**: **Implemented (Core `IgnitionMenu` System, Enhanced Settings with Tooltips, Enhanced Network Dialog, Pre-Game Main Menu, and Retail In-Game Menu Migration Phases 1 & 2 covering pages `0..23` on `480x360`)**. Page `24` (Language Selection flags) and Idle Credits remain on `HdInGameMenuRenderer`. Preserves the **zero-core-touch invariant** (`git diff port/core/ decomp/` empty), keeps **Play Original** and the **`F1` / Gamepad `R3` Original Graphics** toggle completely untouched, and connects cleanly to [`asset_pack_architecture.md`](asset_pack_architecture.md) so Phase 2 procedural SDF chrome and Phase 6 Asset Packs drop directly into this menu engine with zero UI rewrites.

---

## 1. Motivation & Authentic *Ignition* Menu Grammar

### Current Gap vs. Original *Ignition*

Today, Enhanced Edition's custom screens use two inconsistent visual languages:

- **Original in-game menus** ([`hd_in_game_menu_renderer.cpp`](../port/enhanced/src/hd_in_game_menu_renderer.cpp), `p0_10_visuals` / `p0_11_visuals` in [`port/menu_widgets.py`](../port/menu_widgets.py)): translucent two-column stepped `MENUBKG.DAT` pill bands floating directly over the live `TEST.PFM` moving backdrop, paired with `IGN_LOGO.PIC`, 4 rounded screen corners (`N_SYSGFX.PIC`), embossed `.LFT` typography, compact 4–7 row pages, menu SFX clicks, and `kWaveFrag` circle wave transitions.
- **Current Enhanced Settings & Network Dialog** ([`gl_ui_renderer.cpp`](../port/enhanced/src/gl_ui_renderer.cpp)): opaque dark-slate rectangular Clay modal cards (`SettingsCard` / `NetDialogCard`) using `ui_sans` FreeType text, `< Value >` arrows, no menu SFX, and all 17 settings rows crammed into a single flat list.

### Authentic *Ignition* Menu Grammar to Match

1. **Two-column stepped `MENUBKG.DAT` pill bands**: Rows sit on exact `19`-unit vertical steps so `rd_draw_panels` (`Menu_DrawBackgroundNode` — see [`formats/menubkg_dat.md`](formats/menubkg_dat.md)) generates the curved chrome S-joins between adjacent bands.
2. **Authentic Red / Blue color grammar**:
   - **Red bands (`alternate = false`)** — navigation items, action buttons, and left-column option labels, rendered with `RED_LITE` (focused), `RED_DARK` (unfocused), and `RED_GREY` (disabled).
   - **Blue bands (`alternate = true`)** — right-column option values and inline editors, rendered with `BLUELITE` (focused), `BLUEDARK` (unfocused), and `BLUEGREY` (disabled).
   - *Note on current parity bug*: [`main_menu.cpp`](../port/apps/racing_dynamite/main_menu.cpp) / [`widgets.cpp`](../port/ui/src/widgets.cpp) (`ignition_band_group`) currently sets `alternate = (i == focused_row)`, flipping the focused band to blue. Authentic *Ignition* keeps navigation/label bands **red** and communicates focus strictly via `RED_LITE` vs `RED_DARK` (and `BLUELITE` vs `BLUEDARK` on paired right-column value bands).
3. **No opaque dark modal box**: Bands float translucently directly over the live `TEST.PFM` backdrop via `MENU.TAB` (in-menu) or directly over the live paused race canvas via `.PAN` / `MENU.TAB` (matching native `draw_pause()` in [`pause.cpp`](../port/core/src/race/pause.cpp)).
4. **Original chrome framing**: `IGN_LOGO.PIC` header (in-menu contexts), `N_SYSGFX.PIC` 4 rounded screen corners, optional top-center red notice banner (`y = 6`), and bottom `y = 191` `MINI.LFT` contextual prompt line.
5. **Compact 4–7 row pages**: Long option lists split cleanly into a shallow, authentic multi-page hierarchy.
6. **Original SFX & wave transitions**: Menu audio events route to `Engine::play_menu_sound(slot, 65000, 22000)` using retail bank slots **`0`** (confirm/back), **`1`** (move/cycle), and **`2`** (error/conflict), paired with `kWaveFrag` circle wave transitions between subpages and on entry/exit.

---

## 2. Unified Menu Engine Architecture (`rd::ui::IgnitionMenu`)

```mermaid
flowchart TD
    CORE_UI["rd_ui_core (headless, zero SDL/GL)"] --> DEF["MenuPage / MenuItem / MenuStepEvent"]
    DEF --> CTRL["IgnitionMenuController (page stack, focus, paging, edit, confirm, SFX queue)"]

    GL_UI["rd_ui_gl (SDL3 + GL 3.3 Core)"] --> REND["IgnitionMenuRenderer (320x200 4:3 bands, .LFT + FreeType, slider, cursor, hit rects)"]
    CTRL --> REND
    REND --> BANDS["MenuBandCompositor (MENUBKG.DAT - future ProceduralChromeRenderer SDF)"]
    REND --> FONTS["UiFontAtlas (.LFT + FreeType fallback - future beveled TTF)"]
    REND --> PIPE["GlIndexedPipeline (MENU.TAB / .PAN, IGN_LOGO, corners, kWaveFrag)"]

    CTRL --> MM["Pre-Game Main Menu (main_menu.cpp) + MenuSfxPlayer"]
    CTRL --> SET["Enhanced Settings (settings_menu.cpp / enhanced_runner.cpp)"]
    CTRL --> NET["Enhanced Network Dialog (network_dialog.cpp / enhanced_runner.cpp)"]
    CTRL --> PACKS["Future Asset Packs & Custom Content Pages"]

    CLAY["ClayGlRenderer (unchanged)"] --> LAUNCH["Pre-Asset Media Launcher (launcher_ui.cpp)"]
    CLAY --> DIAG["F3 Perf Overlay, F11 Debug Overlay, Toasts & Hint Stack"]
```

### What Moves vs. What Stays on Clay

- **Moves to `IgnitionMenu` + `IgnitionMenuRenderer` (`480x360` square-pixel canvas)**:
  - **Pre-Game Main Menu** (`main_menu.cpp`) — shares the unified engine and authentic red-band focus + retail menu SFX when assets are loaded.
  - **Enhanced Settings** (`F2` and `Options → Graphics` page `10`) — with 1–2 line `MENUBKG.DAT` + `MINI.LFT` tooltips above the footer.
  - **Enhanced Network Game Dialog** (`Host / Join TCP` IPv4 + Port) — with tooltips.
  - **Retail In-Game Menus — Phases 1 & 2 (Implemented)** (`enhanced_in_game_menu.cpp`): read-only `rd_core` → `IgnitionMenu` adapter covering all pages `0..23` (Main Menu, Options, Game/Sound/Player/Key Bindings, Race Mode, Multiplayer, Confirmations, Info pages, Multiplayer Lobby `14`, Track Select `15`, 3D Car Select `16..17`, and Best Times `21`) with mouse hover/click support bridged through `EnhancedInputProxy` key taps and indexed showcase hooks (`before_bands_hook` / `after_captions_hook`) running before corners and `kWaveFrag`. Page `24` (Language Selection flags) and Idle Credits stay on `HdInGameMenuRenderer`.
  - **Future Asset Packs / Custom Content menus** (reusing `reorderable_toggle`, `confirm_action`, and pagination directly).
- **Stays on `ClayGlRenderer`**:
  - **Pre-Asset Media Launcher** (`launcher_ui.cpp`), which runs before retail `.LFT` / `MENUBKG.DAT` / `MENU.TAB` assets exist.
  - **`F3` Performance Overlay**, **`F11` Debug Overlay**, top-center mode toasts (`ignition_toast`), and corner `[F1]`/`[F2]` hint stack (`ignition_hint_stack`).

### Module & File Map

All new source files and tests are registered in **both** [`port/CMakeLists.txt`](../port/CMakeLists.txt) and [`port/configure_ninja.py`](../port/configure_ninja.py):

| File / Module | Target | Responsibility |
| :--- | :--- | :--- |
| `port/ui/include/rd/ui/ignition_menu.hpp`<br>`port/ui/src/ignition_menu.cpp` | `rd_ui_core` *(headless)* | `MenuItemKind`, `MenuItem`, `MenuPage`, `MenuSoundEvent`, `MenuStepEvent`, `IgnitionMenuController` (page stack, focus traversal, pagination, inline number/text edit, `confirm_action`, key-binder state, SFX event queue). Zero SDL/GL dependency. |
| `port/ui/include/rd/ui/ignition_menu_renderer.hpp`<br>`port/ui/src/ignition_menu_renderer.cpp` | `rd_ui_gl` | `IgnitionMenuRenderer`: computes `320×200` 4:3 safe-area single/two-column `MenuBandRow` geometry, renders bands via `MenuBandCompositor` (swappable with `ProceduralChromeRenderer`), draws `IGN_LOGO.PIC`, corners, `kWaveFrag` wave, `.LFT` + FreeType text, stepped slider bars, blinking edit cursors, top red notices, bottom `MINI.LFT` prompt, and records framebuffer `MenuHitRect` entries. |
| `port/ui/include/rd/ui/menu_sfx_player.hpp`<br>`port/ui/src/menu_sfx_player.cpp` | `rd_ui_gl` | Lightweight optional `SampleBanks` + SDL3 audio stream wrapper playing retail menu SFX slots `0`/`1`/`2` for the Pre-Game Main Menu when assets are loaded (gracefully silent before extraction). |
| `port/enhanced/src/settings_menu.cpp`<br>`port/enhanced/src/network_dialog.cpp`<br>`port/enhanced/src/enhanced_runner.cpp` | `rd_enhanced` / `rd_enhanced_sdl` | Builds multi-page Enhanced Settings and Network Dialog descriptors over `IgnitionMenuController`; routes rendering for both in-menu and paused-race host contexts and forwards SFX to `engine.play_menu_sound`. |
| `port/apps/racing_dynamite/main_menu.cpp` | `racing_dynamite` | Reuses `IgnitionMenu` + `IgnitionMenuRenderer` for the 3-option Main Menu (`PLAY ORIGINAL`, `PLAY ENHANCED`, `EXIT`) with red-band focus and `MenuSfxPlayer`. |

---

## 3. Extended Widget & Control Catalog

### Headless Data Model (`rd::ui::ignition_menu.hpp`)

- **`MenuSoundEvent`**: `{ none, move, confirm, error }` → maps 1:1 to retail SFX slots `{ -, 1, 0, 2 }` (`play_menu_sound(slot, 65000, 22000)`).
- **`MenuStepEvent`**: `{ bool page_changed, bool value_changed, bool closed, bool confirm_triggered, MenuSoundEvent sound, std::string notice_text }`.
- **`MenuItemKind`** (all 10 controls share the same red/blue `MENUBKG.DAT` band grammar):

| `MenuItemKind` | Band Layout | Controls (Keyboard / Gamepad / Mouse) | State & Behavior |
| :--- | :--- | :--- | :--- |
| **`subpage`** | Single red band (centered or left) | `Enter`/`A`/click pushes target page onto stack | Emits `sound = confirm`, `page_changed = true`, triggers short `kWaveFrag` transition. |
| **`action`** | Single red band (centered or left) | `Enter`/`A`/click fires action ID | Emits `sound = confirm`, `confirm_triggered = true`. |
| **`confirm_action`** | Single red band | `Enter`/`A`/click pushes an *Ignition*-style confirmation subpage (`<PROMPT>` caption + `YES` / `NO` red bands) | Used for destructive actions (e.g. `RESET DEFAULTS`). `NO`/`Esc`/`B` pops back cleanly. |
| **`cycler`** | Left red label + right blue value | `Left`/`Right`, `Enter`/`A`, or clicking left/right half of blue band cycles options | Emits `sound = move`, `value_changed = true`. |
| **`toggle`** | Left red label + right blue `ON`/`OFF` | Same as `cycler` | Thin specialization of `cycler` with boolean labels. |
| **`number_field`** | Left red label + right blue numeric value | `Left`/`Right` steps by `step` (e.g. `±16` for `W×H`, `±1` for Port); `Enter`/`A` or clicking blue band enters inline digit edit | Blinking Ignition cursor (`_`), accepts `0–9` + `Backspace`, `Enter` commits & sanitizes, `Esc`/`B` cancels. |
| **`text_field`** | Left red label + right blue text value | `Enter`/`A` or clicking blue band enters inline text edit (`SDL_StartTextInput`) | Blinking cursor, max length, optional character filter (e.g. IPv4), automatic FreeType per-glyph fallback in `UiFontAtlas` for lowercase and punctuation (`.`, `:`, `/`, `_`). |
| **`slider`** | Left red label + right blue band with stepped metallic/gold bar + numeric readout | `Left`/`Right` adjusts by step; mouse click/drag along the blue band sets value directly | Ready for future FOV, audio volume, HUD opacity, and brightness controls. |
| **`reorderable_toggle`** | Left red/blue pack-name band + right blue `[ON]`/`[OFF]` band | `Enter`/`A` toggles enabled state; `Shift+Up`/`Down`, `LB`/`RB`, or `[▲]`/`[▼]` click zones reorder priority | Designed directly for the upcoming **Asset Packs** priority list. |
| **`key_binder`** | Left red action label + right blue binding name | `Enter`/`A` enters blinking `PRESS KEY` state; captures next keyboard scancode or SDL3 gamepad button | On conflict, shows Ignition top-center red notice (`y = 6`) and emits `sound = error` (slot `2`). |

### Automatic Band Pagination

Any page exceeding **`kMaxVisibleRows = 6`** (the vertical capacity inside `320×200` space beneath `IGN_LOGO.PIC` at `19`-unit row spacing) automatically paginates:

- Displays `PG 1/2` in the bottom `MINI.LFT` line alongside contextual hints.
- Supports `PageUp` / `PageDown`, `LB` / `RB`, mouse wheel, and optional `PREV PAGE` / `NEXT PAGE` edge indicators so bands never collide with `IGN_LOGO.PIC` or clip off-screen.

---

## 4. Multi-Page Enhanced Settings Hierarchy

All 14+ Enhanced Settings rows map cleanly into compact 4–6 row *Ignition* pages, keeping live-apply on every change and atomic save to `<profile>/enhanced.json`:

### Root Hub — `ENHANCED OPTIONS`

| Row | Label | Widget | Destination / Behavior |
| :---: | :--- | :--- | :--- |
| 1 | `DISPLAY` | `subpage` | Pushes `DISPLAY` page |
| 2 | `GRAPHICS` | `subpage` | Pushes `GRAPHICS` page |
| 3 | `PERFORMANCE` | `subpage` | Pushes `PERFORMANCE` page |
| 4 | `CLASSIC & DEBUG` | `subpage` | Pushes `CLASSIC & DEBUG` page |
| 5 | `ASSET PACKS` | `subpage` *(disabled placeholder until `rd_assets_core` lands)* | Pushes `ASSET PACKS` page (uses `reorderable_toggle` — see [`asset_pack_architecture.md`](asset_pack_architecture.md)) |
| 6 | `RESET DEFAULTS` | `confirm_action` | Prompts `RESET ALL ENHANCED SETTINGS?` → `YES` / `NO` |
| 7 | `BACK` | `action` | Saves `enhanced.json` (if dirty) and closes Enhanced Settings |

*(Note: With 6 visible rows per page, `ASSET PACKS` stays hidden/omitted until Phase 6 of `asset_pack_architecture.md` lands — keeping the hub at exactly 6 rows with zero pagination — or cleanly triggers automatic pagination once enabled.)*

### Subpage 1 — `DISPLAY` (6 rows)

| Row | Label | Widget | Values / Notes |
| :---: | :--- | :--- | :--- |
| 1 | `DISPLAY MODE` | `cycler` | `WINDOWED` / `BORDERLESS` / `FULLSCREEN` |
| 2 | `RESOLUTION` | `cycler` | `MATCH WINDOW` / presets / `CUSTOM` |
| 3 | `CUSTOM WIDTH` | `number_field` | Step `16`, inline digit edit *(enabled when `CUSTOM`)* |
| 4 | `CUSTOM HEIGHT` | `number_field` | Step `16`, inline digit edit *(enabled when `CUSTOM`)* |
| 5 | `ASPECT / FOV` | `cycler` | `AUTO HOR+` / `4:3` |
| 6 | `BACK` | `action` | Pops to `ENHANCED OPTIONS` |

### Subpage 2 — `GRAPHICS` (5 rows, +3 reserved for Asset Packs)

| Row | Label | Widget | Values / Notes |
| :---: | :--- | :--- | :--- |
| 1 | `HUD SCALE` | `cycler` | `AUTO` / `1X` / `2X` / `3X` / `4X` |
| 2 | `BACKDROP` | `cycler` | `COVER` / `4:3` |
| 3 | `MENU FILTER` | `cycler` | `NEAREST` / `LINEAR` |
| 4 | `3D SEAM REPAIR` | `toggle` | `ON` / `OFF` |
| 5 | `BACK` | `action` | Pops to `ENHANCED OPTIONS` |

*(Reserved slots for [`asset_pack_architecture.md`](asset_pack_architecture.md): `PROCEDURAL CHROME`, `HD TEXTURES`, `HD FONTS` — cleanly bringing the page to 8 rows with automatic pagination or splitting into `ENHANCED VISUALS`.)*

### Subpage 3 — `PERFORMANCE` (5 rows)

| Row | Label | Widget | Values / Notes |
| :---: | :--- | :--- | :--- |
| 1 | `FPS LIMIT` | `cycler` | `36` / `60` / `90` / `120` / `144` / `165` / `240` / `MATCH DISPLAY` / `UNLIMITED` |
| 2 | `VSYNC` | `cycler` | `OFF` / `ON` / `ADAPTIVE` |
| 3 | `INTERPOLATION` | `toggle` | `ON` / `OFF` |
| 4 | `PERF OVERLAY` | `toggle` | `ON` / `OFF` |
| 5 | `BACK` | `action` | Pops to `ENHANCED OPTIONS` |

### Subpage 4 — `CLASSIC & DEBUG` (4 rows)

| Row | Label | Widget | Values / Notes |
| :---: | :--- | :--- | :--- |
| 1 | `CLASSIC RES` | `cycler` | `320X200` / `640X480` / `800X600` |
| 2 | `GRAPHICS MODE` | `cycler` | `ENHANCED` / `ORIGINAL` *(synced live with ephemeral `F1` / `R3` session toggle)* |
| 3 | `DEBUG OVERLAY` | `toggle` | `ON` / `OFF` *(synced with `F11`)* |
| 4 | `BACK` | `action` | Pops to `ENHANCED OPTIONS` |

Contextual feedback uses authentic *Ignition* placement:
- Bottom `y = 191` `MINI.LFT` line shows concise contextual hints (e.g. `ARROWS: NAVIGATE   ENTER: SELECT   ESC: BACK`, switching to `0-9: EDIT   ENTER: OK   ESC: CANCEL` during inline editing).
- Transient confirmations (e.g. `SETTINGS SAVED`) appear as a top-center red notice at `y = 6` matching `m.notices` in [`hd_in_game_menu_renderer.cpp`](../port/enhanced/src/hd_in_game_menu_renderer.cpp).

---

## 5. Screen Conversions & Seamless Integration

### 5.1 Enhanced Settings (`F2` / `Options → Graphics` page `10`)

Two host contexts share the exact same `IgnitionMenuController` + `IgnitionMenuRenderer`:

- **In-Menu Context (`!ctx.game.in_race`)**: Renders on `HdInGameMenuRenderer`'s `GlIndexedPipeline` with live advancing `HdMenuBackdrop` (`TEST.PFM`), `IGN_LOGO.PIC`, left-aligned `MENUBKG.DAT` bands composited through `MENU.TAB` (Layer `3`), 4 rounded screen corners (`N_SYSGFX.PIC`), and crisp `.LFT` + FreeType text pass (instant page switching matching retail *Ignition*, reserving `kWaveFrag` for race/game transitions).
- **In-Race Paused Context (`ctx.game.in_race && ctx.platform.race_paused`)**: Renders the live paused race canvas first (Enhanced or Classic), then composites the exact same translucent `MENUBKG.DAT` bands + `.LFT` + FreeType text directly over the scene using `.PAN` (or `MENU.TAB`) LUT shading — **without** `IGN_LOGO.PIC` and **without** an opaque dark modal box, matching native `draw_pause()`.
- **Seamless `Options → Graphics` (`page == 10`) handoff**:
  - Preserve `EnhancedRunner`'s `pending_exit_page_10` / `exit_page_10_guard` tap-out so closing Enhanced Settings never leaks an `Esc` tap into the Main Menu.
  - Switch instantaneously between `OPTIONS` and `ENHANCED OPTIONS` (and between subpages), matching every other *Ignition* menu page.
  - Forward every emitted `MenuSoundEvent` directly to `engine.play_menu_sound(slot, 65000, 22000)`.

### 5.2 Enhanced Network Game Dialog (`Host / Join TCP`)

Replaces `NetDialogCard` in [`gl_ui_renderer.cpp`](../port/enhanced/src/gl_ui_renderer.cpp) with a 5-row `IgnitionMenu` page over the live `TEST.PFM` backdrop + `IGN_LOGO.PIC` + rounded corners:

| Row | Label | Widget | Notes |
| :---: | :--- | :--- | :--- |
| 1 | `SESSION MODE` | `toggle` | `HOST` / `JOIN` |
| 2 | `HOST IP` / `BIND IP` | `text_field` | IPv4 character filter, default `127.0.0.1` |
| 3 | `TCP PORT` | `number_field` | Step `1`, inline digit edit, default `27015` |
| 4 | `HOST GAME` / `JOIN GAME` | `action` | Starts TCP host/join session |
| 5 | `CANCEL` | `action` | Returns to menu |

Connection errors display using *Ignition*'s native top-center red notice (`y = 6`) + SFX slot `2` instead of a red paragraph inside a modal box.

### 5.3 Pre-Game Main Menu (`port/apps/racing_dynamite/main_menu.cpp`)

Migrates the 3-option Main Menu (`PLAY ORIGINAL`, `PLAY ENHANCED`, `EXIT`) onto `IgnitionMenu` + `IgnitionMenuRenderer`:

- Fixes focused band color to authentic *Ignition* **red bands** (`alternate = false`, `RED_LITE` focused / `RED_DARK` idle) rather than flipping the focused row to blue.
- Adds optional menu SFX via `MenuSfxPlayer` playing retail menu bank `0` slots `0`/`1`/`2` when assets are loaded (silent fallback if not yet extracted).
- Preserves the strict 3-option rule (no Enhanced Settings exposed in the Pre-Game Main Menu).

---

## 6. Layout, Typography & Input Specification

### `480×360` 4:3 Safe-Area Coordinate Contract

Matches [`HdInGameMenuRenderer`](../port/enhanced/src/hd_in_game_menu_renderer.cpp)'s centered 4:3 safe area with square-pixel integer scaling (`2×`/`3×`/`4×`/`6×` at 720p/1080p/1440p/4K):

```text
unit      = max(1, min(fb_w / 4, fb_h / 3))
ui_canvas = { (fb_w - 4 * unit) / 2, (fb_h - 3 * unit) / 2, 4 * unit, 3 * unit }
```

- **Row spacing**: `19`-unit vertical steps so `rd_draw_panels` generates authentic curved S-joins. Each band sets `cell = row_y / 19`, `offset = row_y % 19 - 12`, `panel.x = text_x - 13`.
- **Single-column action/nav pages**: Left-aligned to a shared `left_x = max(34, 240 - max_lw / 2)` (block centered under `IGN_LOGO.PIC`, crisp straight left chrome edge), `alternate = false` (red).
- **Two-column option pages**:
  - Left label column (red, `alternate = false`) and single-column action rows (such as `BACK`): left-aligned to `left_x`.
  - Right value column (blue, `alternate = true`): anchored at `right_x = left_x + max_left_w + 40`, measured across all items and options on the page so columns stay rock-steady and chrome join caps never overlap.
- **Tooltips**: Focused items with `MenuItem::tooltip` render as a 1–2 line word-wrapped blue `MENUBKG.DAT` + `MINI.LFT` pill bar above the bottom footer hint.
- **Separate-column `rd_draw_panels` submission rule**: Submit left-column red bands and right-column blue bands in **separate** `draw_menu_panels` passes so curved S-joins only connect vertically adjacent bands within the same column and never bleed horizontally across the center gap.

### Typography & `.LFT` + FreeType Parity

- Uppercase labels and standard option values render via retail embossed `.LFT` fonts (`RED_LITE`/`RED_DARK`/`RED_GREY`, `BLUELITE`/`BLUEDARK`/`BLUEGREY`, `MINI.LFT`).
- Any glyph missing from `.LFT` (such as lowercase paths, `.`, `:`, `_`, or symbols) falls back seamlessly per glyph through [`UiFontAtlas`](../port/ui/src/ui_font_atlas.cpp)'s FreeType atlas scaled to match the 15-unit `.LFT` line height and baseline.
- Swapping in [`asset_pack_architecture.md`](asset_pack_architecture.md)'s procedural SDF `MENUBKG.DAT` bands and beveled FreeType shader later requires **zero** changes to `IgnitionMenu` page definitions.

### Unified Input & Hit-Testing

On every render, `IgnitionMenuRenderer` populates framebuffer-space hit rectangles:

```cpp
struct MenuHitRect {
    i32 row_index = -1;
    PixelRect full_rect{};
    PixelRect label_rect{};
    PixelRect value_rect{};
    PixelRect value_left_half{};
    PixelRect value_right_half{};
};
```

- **Mouse hover**: Moves focus silently (no SFX spam).
- For retail pages, keep one pending mouse action until the core input queue is clear and `control_delay` is zero. This includes Car Select and info pages. Cancel the action when the page changes or a keyboard or controller command takes over.
- Preserve the retail font bytes in captions, banners, values and table rows during layout and drawing. For example, Swedish `b` selects the Ä glyph in the retail font.
- **Mouse click**:
  - `subpage` / `action` / `confirm_action` → confirms.
  - `cycler` / `toggle` → left half of blue band decrements (`-1`), right half increments (`+1`), label clicks increment (`+1`).
  - `number_field` / `text_field` → clicking blue band enters inline edit mode.
  - `slider` → click/drag inside blue band maps X directly to `[min, max]`.
  - `reorderable_toggle` → `[▲]`/`[▼]` click zones reorder; value band toggles.
- **Mouse wheel**: Adjusts focused `slider`/`cycler` or pages when `page_count > 1`.
- **Keyboard & SDL3 Gamepad**: `Up`/`Down`/`W`/`S`/`D-Pad`/`Left Stick`, `Left`/`Right`/`A`/`D`, `Enter`/`Space`/`Gamepad A`/`Start`, `Esc`/`Gamepad B`, `PageUp`/`PageDown`/`LB`/`RB`.

---

## 7. Phased Implementation Roadmap & Verification Gates

| Phase | Scope | Verification Gate |
| :--- | :--- | :--- |
| **Phase 1** | Headless `IgnitionMenu` core (`port/ui/include/rd/ui/ignition_menu.hpp`, `src/ignition_menu.cpp`) in `rd_ui_core`: page stack, all 10 widget kinds, pagination, inline number/text edit, `confirm_action`, `MenuSoundEvent` queue. Dual CMake + Ninja wiring. | `rd_ui_tests` passes in `build-san` & `build-rel` covering stack push/pop, disabled-row skipping, pagination, inline digit/text edit, slider clamping, reorderable toggle, key-bind conflict, and SFX events. Zero SDL/GL deps. |
| **Phase 2** | `IgnitionMenuRenderer` (`rd_ui_gl`), `MenuSfxPlayer`, and Pre-Game Main Menu migration (`main_menu.cpp` with authentic red-band focus + SFX). | `rd_ui_gl_tests` renders single-column and two-column pages at `1080p`/`1440p`/`4K` and `4:3` with zero GL/ASan/UBSan errors; verifies red/blue column separation and hit-rect alignment. |
| **Phase 3** | Convert Enhanced Settings (`EnhancedSettingsMenu` → multi-page hierarchy) and Enhanced Network Dialog onto `IgnitionMenu`; wire in-menu (`TEST.PFM` + `IGN_LOGO` + corners + `kWaveFrag`) and in-race paused (translucent bands over live paused canvas) contexts plus `engine.play_menu_sound`. | `rd_enhanced_tests`, `rd_enhanced_gl_tests`, `rd_ui_tests`, `rd_ui_gl_tests` pass in `build-san` & `build-rel` (CMake + Ninja); `Options → Graphics` (`page == 10`) handoff and `F1`/`R3` toggle checks pass. |
| **Phase 4** | Verify unchanged Clay screens (`Launcher`, `F3`, `F11`, toasts, hint stack), confirm `ASSET PACKS` subpage hook matches `asset_pack_architecture.md`, and run full verification. | All 25+ CTest targets pass, `git diff port/core/ decomp/` empty, `.githooks/pre-commit` staged check passes. |

---

## 8. Recorded Pitfalls & Architectural Invariants

1. **Red vs. Blue `alternate` flag & separate-column `rd_draw_panels`**: `Menu_DrawBackgroundNode` uses `alternate = false` for red bands and `alternate = true` for blue bands — do **not** tie `alternate` to focus. Always submit left and right columns separately so S-joins never bridge across columns, and pad scratch widths so end caps (`x >= 20`, `x + width + 45 <= logical_w`) never clip.
2. **`.LFT` missing-glyph baseline alignment**: Verify `.` / `:` / `/` / `-` / `0–9` / `A–Z` coverage across `RED_*`, `BLUE*`, and `MINI.LFT` so values like `1920X1080`, `127.0.0.1`, and `4:3` render with aligned baselines when FreeType fallback supplies missing symbols.
3. **`Options → Graphics` (`page == 10`) exit tap-out**: Preserve `pending_exit_page_10`, `exit_page_10_guard`, and the `control_delay == 0` check in [`enhanced_runner.cpp`](../port/enhanced/src/enhanced_runner.cpp) so exiting Enhanced Settings never leaks an `Esc` press back to the Main Menu.
4. **In-menu vs. paused-race palette & LUT context**: In-menu uses `MENU.COL` + `MENU.TAB` (Layer `3`) + `IGN_LOGO.PIC` + corners; paused-race uses the live race `ctx.primary_surface.palette` + track `.PAN` (or `MENU.TAB`) with no `IGN_LOGO.PIC` so colors match the active track and weather.
5. **4-pass GL state contract & zero-core-touch**: Reset FBO `0`, viewport, scissor, depth, blend, VAO `0`, and `GL_TEXTURE0` across every pass boundary (`GlIndexedPipeline → GlFrameBlitter → ClayGlRenderer → ImGuiHost`). Keep `port/core/` and `decomp/` strictly untouched.
6. **Dual build system registration**: Register every new header/source/test in **both** [`port/CMakeLists.txt`](../port/CMakeLists.txt) and [`port/configure_ninja.py`](../port/configure_ninja.py).
