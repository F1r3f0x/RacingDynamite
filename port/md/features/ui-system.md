# UI System and Mod Tools (`port/ui/`, `port/mod_tools/`)

## Intent

Keep all player-facing UIs authentic to *Ignition* on one persistent SDL3 + OpenGL 3.3 Core window (`UiHost`). Isolate editor and mod tools on Dear ImGui in a separate executable.

## Design Decisions

- **Headless vs GPU split**: `rd_ui_core` has zero SDL or OpenGL dependencies (Clay arena, `FocusManager`, `IgnitionMenuController`, widget builders) so layout and input test headlessly. `rd_ui_gl` owns `UiHost`, `GlIndexedPipeline`, `GlFrameBlitter`, `HdMenuBackdrop`, `UiFontAtlas`, `MenuBandCompositor`, `ClayGlRenderer`, `IgnitionMenuRenderer`, `MenuSfxPlayer`, and `GlHorizontalWipe`.
- **Authentic *Ignition* menu grammar**: `IgnitionMenu` and `IgnitionMenuRenderer` drive player menus (Pre-Game Main Menu, Enhanced Settings, Enhanced Network Dialog, Phase 1 retail in-game menus via `EnhancedInGameMenu`, and future pack menus). They use a `480x360` 4:3 square-pixel logical canvas (`2x`/`3x`/`4x`/`6x` integer scaling at 720p/1080p/1440p/4K), left-aligned 19-unit stepped `MENUBKG.DAT` bands (single-column, two-column label/action rows, and confirmation choices), full-page option measurement for zero-overlap two-column layout, 1-2 line word-wrapped `MENUBKG.DAT` + `MINI.LFT` tooltip bars above the footer, indexed `.LFT` caption compositing via `MENU.TAB` before `kWaveFrag`, and retail SFX slots `0`/`1`/`2`.
- **Retail in-game menu replacement (Phases 1 and 2)**: `EnhancedInGameMenu` projects `rd_core`'s read-only `MenuState` for pages `0..23` (list, option, key-binding, player-name, confirmation, info, Multiplayer Lobby `14`, Track Select `15`, 3D Car Select `16..17`, and Best Times `21`) onto `IgnitionMenuRenderer` (`480x360`). Visual showcase hooks (`before_bands_hook` and `after_captions_hook`) render `BILAR.PIC`, `CAR_SEL.PIC`, 3D `MENUCAR.MSH` turntables, `TRK_SPR.PIC`, and lobby cars/names inside `GlIndexedPipeline` before corners and `kWaveFrag`. Mouse hover and click route through `EnhancedInputProxy` key taps (including Car Select left/center/right circles). Language Select (`24`) and idle credits stay on `HdInGameMenuRenderer`. `rd_core` remains the single source of truth so `F1`/`R3` Original toggle and all 6 languages stay synchronized with zero core edits.
- **Red/blue band rule**: Red bands (`alternate = false`) are navigation items and left-column labels (`RED_LITE` focused, `RED_DARK` unfocused, `RED_GREY` disabled). Blue bands (`alternate = true`) are right-column values and editors (`BLUELITE`/`BLUEDARK`/`BLUEGREY`). Do not flip a focused red navigation band to blue.
- **Clay overlay scope**: `ClayGlRenderer` stays on the pre-asset Media Launcher (before retail `.LFT`/`MENUBKG.DAT` files exist) and lightweight overlays (`F3` perf, `F11` debug, toasts, corner hint stack). Toast notifications (`ignition_toast`) and corner control labels (`ignition_hint_stack`) use `CustomKind::ignition_pill` (`MENUBKG.DAT` chrome pills) and `MINI.LFT` bitmap glyphs with translucent drop shadows.
- **Native-resolution `TEST.PFM` backdrop**: `HdMenuBackdrop` decodes retail LISA vector frames (`DEFAULT.PSQ` + `TEST.PFM`) at 17 Hz via public `rd_core` helpers. Retail `li01` coordinates already hold `1/16`-pixel (`5120x3200`) precision.
- **Strict Dear ImGui isolation**: `rd_imgui`, `rd_mod_tools`, and `racing_dynamite_tools` never link into `racing_dynamite` or Original Edition.

## Tricky Aspects

- Keep the menu hit result and zone in the headless menu interface. Settings code must compile without SDL or GL headers.
- Keep the retail font bytes when you measure and draw retail menu text. For example, the Swedish font uses `b` for Ä. Convert only plain UI labels to uppercase.
- Keep one mouse action for the active page until the control delay is zero and the input queue is empty. Cancel it on a page change, a conflicting key or gamepad event, or a blocked menu.
- Draw a personal race notice only in the target viewport. Draw a global notice once across the full race canvas.

- Use `GlHorizontalWipe` for `F1`/`R3` Original ↔ Enhanced swaps (smooth HD frontier into Enhanced, chunky `160x100` wipe into Classic). Use `kWaveFrag` for race and game-exit transitions; menu-to-menu and Enhanced Settings subpage switches are instant to match retail *Ignition*.
- `Play Original` closes `UiHost` and starts the unmodified `rd::sdl::Backend` + `rd_core`. `Play Enhanced` reuses `UiHost`.
- Opening Enhanced Settings from `Options -> Graphics` (page 10) queues at most one synthetic `Esc` tap inside `run_one_tick()` (guarded by `!has_injected_events()`) and lets `rd_core` play the single entry/exit confirm SFX. Opening Enhanced Settings in Classic Graphics mode still advances `HdMenuBackdrop` via `draw_settings_screen(...)` so the menu background stays live.

## References

- [UI framework plan](../../../docs/ui_framework_plan.md)
- [Enhanced menu system plan](../../../docs/enhanced_menu_system_plan.md)
- [MENUBKG.DAT format](../../../docs/formats/menubkg_dat.md)
- [PFM/PSQ format](../../../docs/formats/pfm_psq.md)
