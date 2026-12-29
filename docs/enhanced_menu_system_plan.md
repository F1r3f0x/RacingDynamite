# Enhanced Ignition-Native Menu System & Extended Widget Architecture

This document specifies the design, red/blue stepped-band visual grammar, headless `IgnitionMenu` engine, extended widget catalog, multi-page Enhanced Settings hierarchy, screen conversions (Enhanced Settings, Enhanced Network Dialog, Pre-Game Main Menu), layout/typography/input contracts, and phased implementation roadmap for making Enhanced Edition's menus look, sound, and navigate like the original *Ignition* (1997) menu while supporting modern controls and upcoming asset packs.

> **Implemented.** Enhanced Edition uses one menu renderer for Settings, the network dialog, retail pages `0..24`, idle credits, Pause and Results. The pre-game menu uses the same rendering code in `UiHost`. [HD CHROME and HD FONTS](asset_pack_architecture.md#52-procedural-hd-chrome-proceduralchromerenderer) apply live. Original Graphics bypasses both. `port/core/` and `decomp/` remain unchanged.

---

## 1. Motivation & Authentic *Ignition* Menu Grammar

### Menu appearance

1. **Menu capsules** – Each label and value has a separate rounded band. HD CHROME keeps the [retail](formats/menubkg_dat.md) 19-unit pitch and draws the curved ends of every row.
2. **Authentic Red / Blue color grammar**:
   - **Red bands (`alternate = false`)** — navigation items, action buttons, and left-column option labels, rendered with `RED_LITE` (focused), `RED_DARK` (unfocused), and `RED_GREY` (disabled).
   - **Blue bands (`alternate = true`)** — right-column option values and inline editors, rendered with `BLUELITE` (focused), `BLUEDARK` (unfocused), and `BLUEGREY` (disabled).
   - Focus changes the font brightness. A focused navigation item stays red.
3. **Translucent bands** sit over the live `TEST.PFM` backdrop or race. HD CHROME blends them into the resolved scene. The indexed path retains retail palette and lookup-table shading.
4. **Framing** uses a logo where requested, rounded corners, top-center notices and a compact bottom prompt. Paused Settings omits the logo and corners.
5. **Compact 4–7 row pages**: Long option lists split cleanly into a shallow, authentic multi-page hierarchy.
6. **Audio and transitions** use retail slots `0` (confirm or back), `1` (move or cycle) and `2` (error or conflict). Menu pages switch immediately. Race and game transitions use the iris.

---

## 2. Unified Menu Engine Architecture (`rd::ui::IgnitionMenu`)

```mermaid
flowchart TD
    CORE_UI["rd_ui_core (headless, zero SDL/GL)"] --> DEF["MenuPage / MenuItem / MenuStepEvent"]
    DEF --> CTRL["IgnitionMenuController (page stack, focus, paging, edit, confirm, SFX queue)"]

    UI["GlUiRenderer (Enhanced Edition)"] -->|owns| REND["IgnitionMenuRenderer"]
    CTRL --> REND
    HD["HdInGameMenuRenderer"] -->|"retail pages 0..23"| CTRL
    HD -->|"Language Selection and credits"| REND
    RACE["GlRaceRenderer"] -->|"Pause, confirmations, Results, retry"| REND
    REND --> LAYERS["render_layers (resolved target)"]
    LAYERS --> BANDS["ProceduralChromeRenderer (SDF)"]
    LAYERS --> FONTS["UiFontAtlas (beveled or bitmap text)"]
    REND --> PIPE["Indexed fallback (MENUBKG.DAT, corners, kWaveFrag)"]
    CLAY["ClayGlRenderer"] -->|"Hints and toasts"| BANDS
    CLAY --> FONTS
```

### Rendering responsibilities

- **Controller pages** use the `480×360` square-pixel layout.
  - **Pre-Game Main Menu** (`main_menu.cpp`) — shares the unified engine and authentic red-band focus + retail menu SFX when assets are loaded.
  - **Enhanced Settings** (`F2` and `Options → Graphics` page `10`) — with one or two lines of help above the footer.
  - **Enhanced Network Game Dialog** (`Host / Join TCP` IPv4 + Port) — with tooltips.
  - **Retail pages `0..23`** read `rd_core` state through [`EnhancedInGameMenu`](../port/enhanced/src/enhanced_in_game_menu.cpp). Mouse actions use `EnhancedInputProxy` key taps. [`HdInGameMenuRenderer`](../port/enhanced/src/hd_in_game_menu_renderer.cpp) provides the scene, including the indexed car, track and lobby previews. It routes these pages through the controller without a second page layout.
- **Shared procedural layers** use `IgnitionMenuRenderer::render_layers`. Controller pages, Language Selection (`24`), idle credits and race menus all use this method. Each caller supplies the appropriate viewport, rows and foreground. The renderer draws capsules, foreground, corners, iris and notices in that order. Only requested layers draw.
- **Clay** handles Media Launcher layout and the top-center toast and corner hint stack. Hints and toasts use the menu chrome and font preferences. The toast fade applies to both text and capsule. The performance and debug overlays keep their own lightweight GL draws.

### Module & File Map

All new source files and tests are registered in **both** [`port/CMakeLists.txt`](../port/CMakeLists.txt) and [`port/configure_ninja.py`](../port/configure_ninja.py):

| File / Module | Target | Responsibility |
| :--- | :--- | :--- |
| `port/ui/include/rd/ui/ignition_menu.hpp`<br>`port/ui/src/ignition_menu.cpp` | `rd_ui_core` *(headless)* | `MenuItemKind`, `MenuItem`, `MenuPage`, `MenuSoundEvent`, `MenuStepEvent`, `IgnitionMenuController` (page stack, focus traversal, pagination, inline number/text edit, `confirm_action`, key-binder state, SFX event queue). Zero SDL/GL dependency. |
| `port/ui/include/rd/ui/ignition_menu_renderer.hpp`<br>`port/ui/src/ignition_menu_renderer.cpp` | `rd_ui_gl` | Computes controller page rows, captions, sliders and framebuffer hit rectangles. Coordinates the shared foreground, corners, iris and notices in `render_layers`. |
| `port/ui/src/procedural_chrome.cpp` | `rd_ui_gl` | Draws the SDF capsules, rounded corners and analytical iris. |
| `port/ui/src/ui_font_atlas.cpp` | `rd_ui_gl` | Measures retail glyphs and supplies bitmap and beveled text. |
| `port/enhanced/src/gl_ui_renderer.cpp` | `rd_enhanced_sdl` | Owns the Enhanced player's menu renderer. Shares it with `HdInGameMenuRenderer` and `GlRaceRenderer`. |
| `port/ui/include/rd/ui/menu_sfx_player.hpp`<br>`port/ui/src/menu_sfx_player.cpp` | `rd_ui_gl` | Lightweight optional `SampleBanks` + SDL3 audio stream wrapper playing retail menu SFX slots `0`/`1`/`2` for the Pre-Game Main Menu when assets are loaded (gracefully silent before extraction). |
| `port/enhanced/src/settings_menu.cpp`<br>`port/enhanced/src/network_dialog.cpp`<br>`port/enhanced/src/enhanced_runner.cpp` | `rd_enhanced` / `rd_enhanced_sdl` | Builds controller pages for Settings and the network dialog, routes input, applies configuration and plays menu sounds. |
| `port/apps/racing_dynamite/main_menu.cpp` | `racing_dynamite` | Reuses `IgnitionMenu` + `IgnitionMenuRenderer` for the 3-option Main Menu (`PLAY ORIGINAL`, `PLAY ENHANCED`, `EXIT`) with red-band focus and `MenuSfxPlayer`. |

---

## 3. Extended Widget & Control Catalog

### Headless Data Model (`rd::ui::ignition_menu.hpp`)

- **`MenuSoundEvent`**: `{ none, move, confirm, error }` → maps 1:1 to retail SFX slots `{ -, 1, 0, 2 }` (`play_menu_sound(slot, 65000, 22000)`).
- **`MenuStepEvent`**: `{ bool page_changed, bool value_changed, bool closed, bool confirm_triggered, MenuSoundEvent sound, std::string notice_text }`.
- **`MenuItemKind`** (all 10 controls share the same red/blue `MENUBKG.DAT` band grammar):

| `MenuItemKind` | Band Layout | Controls (Keyboard / Gamepad / Mouse) | State & Behavior |
| :--- | :--- | :--- | :--- |
| **`subpage`** | Single red band (centered or left) | `Enter`/`A`/click pushes target page onto stack | Emits `sound = confirm`, `page_changed = true`, changes pages immediately. |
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

The default limit is `IgnitionMenuController::kMaxVisibleRows = 6`. GRAPHICS allows seven rows and retail pages allow up to eight. Longer lists paginate automatically.

- Displays `PG 1/2` in the footer alongside contextual hints.
- Supports `PageUp` / `PageDown`, `LB` / `RB`, mouse wheel, and optional `PREV PAGE` / `NEXT PAGE` edge indicators so bands never collide with `IGN_LOGO.PIC` or clip off-screen.

---

## 4. Multi-Page Enhanced Settings Hierarchy

Settings has a six-item hub and four subpages. Apply changes immediately and save the profile to `<profile>/enhanced.json` on close.

### Root Hub — `ENHANCED OPTIONS`

| Row | Label | Widget | Destination / Behavior |
| :---: | :--- | :--- | :--- |
| 1 | `DISPLAY` | `subpage` | Pushes `DISPLAY` page |
| 2 | `GRAPHICS` | `subpage` | Pushes `GRAPHICS` page |
| 3 | `PERFORMANCE` | `subpage` | Pushes `PERFORMANCE` page |
| 4 | `CLASSIC / DEBUG` | `subpage` | Pushes `CLASSIC / DEBUG` page |
| 5 | `RESET DEFAULTS` | `confirm_action` | Prompts `RESET ALL ENHANCED SETTINGS?` → `YES` / `NO` |
| 6 | `BACK` | `action` | Saves changes and closes Enhanced Settings |

The [asset pack roadmap](asset_pack_architecture.md) reserves the Asset Packs page for Phase 6.

### Subpage 1 — `DISPLAY` (6 rows)

| Row | Label | Widget | Values / Notes |
| :---: | :--- | :--- | :--- |
| 1 | `DISPLAY MODE` | `cycler` | `WINDOWED` / `BORDERLESS` / `FULLSCREEN` |
| 2 | `RESOLUTION` | `cycler` | `MATCH WINDOW` / presets / `CUSTOM` |
| 3 | `CUSTOM WIDTH` | `number_field` | Step `16`, inline digit edit *(enabled when `CUSTOM`)* |
| 4 | `CUSTOM HEIGHT` | `number_field` | Step `16`, inline digit edit *(enabled when `CUSTOM`)* |
| 5 | `ASPECT / FOV` | `cycler` | `AUTO HOR+` / `4:3` |
| 6 | `BACK` | `action` | Pops to `ENHANCED OPTIONS` |

### Subpage 2 — `GRAPHICS` (7 rows, one page)

| Row | Label | Widget | Values / Notes |
| :---: | :--- | :--- | :--- |
| 1 | `HUD SCALE` | `cycler` | `AUTO` / `1X` / `2X` / `3X` / `4X` |
| 2 | `BACKDROP` | `cycler` | `COVER` / `4:3` |
| 3 | `MENU FILTER` | `cycler` | `NEAREST` / `LINEAR` |
| 4 | `3D SEAM REPAIR` | `toggle` | `ON` / `OFF` |
| 5 | `HD CHROME` | `toggle` | `ON` (default) / `OFF`. Applies immediately and saves as `procedural_chrome`. |
| 6 | `HD FONTS` | `cycler` | `AUTO` (default) follows HD CHROME. `OFF` selects original lettering. `ON` selects beveled text. Saves as `hd_fonts`. |
| 7 | `BACK` | `action` | Pops to `ENHANCED OPTIONS` |

`HD TEXTURES` remains planned for asset packs.

### Subpage 3 — `PERFORMANCE` (5 rows)

| Row | Label | Widget | Values / Notes |
| :---: | :--- | :--- | :--- |
| 1 | `FPS LIMIT` | `cycler` | `36` / `60` / `90` / `120` / `144` / `165` / `240` / `MATCH DISPLAY` / `UNLIMITED` |
| 2 | `VSYNC` | `cycler` | `OFF` / `ON` / `ADAPTIVE` |
| 3 | `INTERPOLATION` | `toggle` | `ON` / `OFF` |
| 4 | `PERF OVERLAY` | `toggle` | `ON` / `OFF` |
| 5 | `BACK` | `action` | Pops to `ENHANCED OPTIONS` |

### Subpage 4 — `CLASSIC / DEBUG` (4 rows)

| Row | Label | Widget | Values / Notes |
| :---: | :--- | :--- | :--- |
| 1 | `CLASSIC RES` | `cycler` | `320X200` / `640X480` / `800X600` |
| 2 | `GRAPHICS MODE` | `cycler` | `ENHANCED` / `ORIGINAL` *(synced live with ephemeral `F1` / `R3` session toggle)* |
| 3 | `DEBUG OVERLAY` | `toggle` | `ON` / `OFF` *(synced with `F11`)* |
| 4 | `BACK` | `action` | Pops to `ENHANCED OPTIONS` |

The footer shows navigation or editing controls. Transient confirmations such as `SETTINGS SAVED` appear as a top-center notice above the iris.

---

## 5. Screen Conversions & Seamless Integration

### 5.1 Enhanced Settings (`F2` / `Options → Graphics` page `10`)

Two host contexts share the exact same `IgnitionMenuController` + `IgnitionMenuRenderer`:

- **In menus** the moving backdrop and logo stay indexed. With HD CHROME enabled, the renderer adds the bands, text, corners and iris after resolve. With it disabled, the renderer uses `MENUBKG.DAT`, `MENU.TAB`, `N_SYSGFX.PIC` and `kWaveFrag`.
- **Over a paused race** Settings draws translucent bands and text directly over the scene. It omits the logo and corners. Original Graphics bypasses HD CHROME and HD FONTS in both contexts.
- **Seamless `Options → Graphics` (`page == 10`) handoff**:
  - Preserve `EnhancedRunner`'s `pending_exit_page_10` / `exit_page_10_guard` tap-out so closing Enhanced Settings never leaks an `Esc` tap into the Main Menu.
  - Switch instantaneously between `OPTIONS` and `ENHANCED OPTIONS` (and between subpages), matching every other *Ignition* menu page.
  - Keep the retail entry and exit sounds. The Settings menu uses `MenuSfxPlayer` for its own commands outside races.

### 5.2 Enhanced Network Game Dialog (`Host / Join TCP`)

[`GlUiRenderer`](../port/enhanced/src/gl_ui_renderer.cpp) draws a five-row `IgnitionMenu` over the live `TEST.PFM` backdrop. The fallback draws the same controls over a captured frame.

| Row | Label | Widget | Notes |
| :---: | :--- | :--- | :--- |
| 1 | `SESSION MODE` | `toggle` | `HOST` / `JOIN` |
| 2 | `HOST IP` / `BIND IP` | `text_field` | IPv4 character filter, default `127.0.0.1` |
| 3 | `TCP PORT` | `text_field` | Up to five digits, placeholder `24700` |
| 4 | `HOST GAME` / `JOIN GAME` | `action` | Starts TCP host/join session |
| 5 | `CANCEL` | `action` | Returns to menu |

Connection errors use a top-center red notice and SFX slot `2`.

### 5.3 Pre-Game Main Menu (`port/apps/racing_dynamite/main_menu.cpp`)

The 3-option Main Menu (`PLAY ORIGINAL`, `PLAY ENHANCED`, `EXIT`) uses `UiHost`'s `IgnitionMenuRenderer`.

- Requests procedural capsules and beveled text for all three choices. Fallback fonts and the fallback backdrop keep the picker usable before extraction.
- Adds optional menu SFX via `MenuSfxPlayer` playing retail menu bank `0` slots `0`/`1`/`2` when assets are loaded (silent fallback if not yet extracted).
- Keeps Enhanced Settings inside Enhanced Edition.

### 5.4 Race menus

`GlRaceRenderer` uses the shared menu renderer for race corners, iris transitions, Pause, quit and restart confirmations, Results and retry choices. The core determines selection, labels, icons, scores and which part of each Results row is visible. Draw icons and the selected text style above each capsule. Keep the integer-scaled HUD and the indexed fallback. When a camera view suppresses the HUD, it also suppresses these overlays.

---

## 6. Layout, Typography & Input Specification

### `480×360` 4:3 Safe-Area Coordinate Contract

`IgnitionMenuRenderer` centers the controller layout in a 4:3 safe area. At 720p, 1080p, 1440p and 4K, the scale is `2×`, `3×`, `4×` and `6×` respectively.

```text
unit      = max(1, min(fb_w / 4, fb_h / 3))
ui_canvas = { (fb_w - 4 * unit) / 2, (fb_h - 3 * unit) / 2, 4 * unit, 3 * unit }
```

- **Row spacing** uses 19-unit steps in both modes. Each band sets `cell = row_y / 19`, `offset = row_y % 19 - 12`, `panel.x = text_x - 13`.
- **Single-column actions** share the text origin `left_x = max(34, 240 - max_lw / 2)` unless the page supplies its own. Each red capsule keeps both rounded ends.
- **Two-column option pages**:
  - Left label column (red, `alternate = false`) and single-column action rows (such as `BACK`): left-aligned to `left_x`.
  - Right value column (blue, `alternate = true`): anchored at `right_x = left_x + max_left_w + 40`, measured across all items and options on the page so columns stay rock-steady and chrome join caps never overlap.
- **Tooltips** use `MINI.LFT` spacing and wrap to one or two lines above the footer. HD option descriptions and footer instructions use 104% of their measured size when space allows. Each blue band fits the displayed line.
- **Bitmap mode** uses separate columns. Submit left-column red bands and right-column blue bands in **separate** `draw_menu_panels` passes so curved S-joins only connect vertically adjacent bands within the same column and never bleed horizontally across the center gap.

### Typography & `.LFT` + FreeType Parity

- [`UiFontAtlas`](../port/ui/src/ui_font_atlas.cpp) uses retail `.LFT` advances in both styles. Switching fonts keeps the same columns, line breaks, accented letters and mouse targets.
- HD FONTS uses a bold system sans-serif face with a solid yellow fill, thin bevel, black outline and short shadow. Standard HD labels draw at 92% of their original width and height around the center of each line. The retail color roles still determine focus brightness and disabled gray. Missing shapes fall back to the corresponding `.LFT` glyph.
- On Car Select pages 16 and 17, the shared renderer fits ACC, TURBO, SPEED and GRIP to the animated preview card. With bitmap fonts, the card keeps its original labels.
- Bitmap text uses the original red, blue and compact fonts. FreeType supplies missing characters such as punctuation in paths and IP addresses. The race HUD keeps its original fonts in every mode.

### Unified Input & Hit-Testing

The controller layout records framebuffer-space hit rectangles. The first fields of `MenuHitRect` are shown below.

```cpp
struct MenuHitRect {
    i32 item_index = -1;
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
| **Phase 3** | Enhanced Settings and Network Dialog use `IgnitionMenu` with both menu and paused-race contexts. | Check `Options → Graphics` handoff, live HD CHROME and HD FONTS changes and `F1`/`R3` in Release and sanitizer builds. |
| **Phase 4** | Share rendering across retail pages, credits and race menus. Preserve launcher, diagnostics and Clay label layout. | Check Pause, confirmations, Results reveal, iris blackout and notices in `rd_enhanced_gl_tests`. Keep `git diff port/core/ decomp/` empty. |

---

## 8. Recorded Pitfalls & Architectural Invariants

1. **Red vs. Blue `alternate` flag & separate-column `rd_draw_panels`**: `Menu_DrawBackgroundNode` uses `alternate = false` for red bands and `alternate = true` for blue bands — do **not** tie `alternate` to focus. Always submit left and right columns separately so S-joins never bridge across columns, and pad scratch widths so end caps (`x >= 20`, `x + width + 45 <= logical_w`) never clip.
2. **`.LFT` missing-glyph baseline alignment**: Verify `.` / `:` / `/` / `-` / `0–9` / `A–Z` coverage across `RED_*`, `BLUE*`, and `MINI.LFT` so values like `1920X1080`, `127.0.0.1`, and `4:3` render with aligned baselines when FreeType fallback supplies missing symbols.
3. **`Options → Graphics` (`page == 10`) exit tap-out**: Preserve `pending_exit_page_10`, `exit_page_10_guard`, and the `control_delay == 0` check in [`enhanced_runner.cpp`](../port/enhanced/src/enhanced_runner.cpp) so exiting Enhanced Settings never leaks an `Esc` press back to the Main Menu.
4. **Scene palettes** – Resolve the menu with `MENU.COL` or the race with its active palette before drawing HD capsules. Preserve the indexed lookup tables for the bitmap path.
5. **GL state and zero-core-touch** – Restore the full viewport, FBO and VAO zero, and texture unit zero with the 2D texture unbound. Disable scissor, depth and blend. Keep `port/core/` and `decomp/` untouched.
6. **Dual build system registration**: Register every new header/source/test in **both** [`port/CMakeLists.txt`](../port/CMakeLists.txt) and [`port/configure_ninja.py`](../port/configure_ninja.py).
