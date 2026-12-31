# Enhanced Edition (`port/enhanced/`)

## Intent

Provide modern display features (arbitrary resolutions, Hor+ widescreen, high FPS with interpolation, GPU rendering, Free Cam, overlays) while keeping physics, AI, RNG, `.GST` ghosts, and LAN multiplayer bit-for-bit identical to Original Edition.

## Design Decisions

- **Zero-core-touch**: `EnhancedRunner` wraps `rd::Engine` externally via `EnhancedClock`, `EnhancedVideoProxy`, and `EnhancedInputProxy`. The renderer must preserve simulation state. Tests check that drawing does not change the random seed, vehicles, or objects.
- **Bit-exact `GL_RG8UI` pipeline**: OpenGL 3.3 Core renders indexed color and shade data. Shaders resolve palettes and `.SHD`/`.PAN` lookup tables on the GPU to preserve 1997 art fidelity.
- **OpenGL 3.3 3Dfx Glide pipeline**: When 3Dfx effects or bilinear filtering are enabled, `GlIndexedPipeline` uses the shared `RGBA8 + RG8UI` MRT scene path to apply `P_8` palette-expanded bilinear filtering with chromakey-0 cutout handling and four hardware RGB blend modes (`OPAQUE`, `TRANSLUCENT`, `ADDITIVE`, `DARKEN`) in Lisa3D painter's order. Verified `Ign_3dfx.exe` material tables classify track, particle, and `TEST.PFM` menu surfaces, including `0x1C` additive glowing Time-Trial ghost cars, `0x1D`/`0x14` smooth RGB shadows and skidmarks, `0x1A` additive `DIVSPR.TFX` snowflakes, and `0x0D`/`0x450940` additive `#0000FF -> #FFFFFF` gradient rain streaks. This path coexists with Phase 6 HD `.TEX` overrides and never modifies `port/core/`.
- **Enhanced 3Dfx settings**: Store `tfx_effects` (`auto`, `on`, `off`) and `texture_filter_3d` (`auto`, `nearest`, `bilinear`) in `enhanced.json` and expose them under `F2 -> Graphics` as `3DFX EFFECTS` and `3D TEX FILTER`. Both apply live across races, in-game menus, startup/toggle wipes, the Settings screen, and the Network dialog. When no `.TFX` patch is installed, `3DFX EFFECTS` falls back to software shading without error while `3D TEX FILTER` still controls `P_8` bilinear filtering. `F1`/`R3` Original 1997 Software comparison always stays pure software (`glide = {false, false}`), and Phase 6 HD `.TEX` texture packs remain active alongside 3Dfx effects.
- **Classic 3Dfx Edition**: `RunPreset::classic_3dfx` and `make_classic_3dfx_config()` lock the renderer to an authentic 1998 preset: `640x480` `4:3` offscreen target, locked 36 Hz uninterpolated clock, `2x` retail bitmap menus composited over 3Dfx `TEST.PFM` (including `640x480` 3Dfx Car Select models and `locked_graphics_mask = 0x0F` on `Options -> Graphics`), native `640x480` `wide_panel` HUD (`HudScale::x1`), and 3Dfx effects plus bilinear filtering locked ON. Enhanced Settings, `F1`/`R3` graphics toggle, Free Cam, asset packs, and custom overrides are disabled. Classic 3Dfx shares `IGN_WIN.BTZ` and `GHOSTS/*.GST` with Original Edition, preserves Original display preferences, and never reads or writes `enhanced.json`.
- **Race clock and interpolation**. The core uses 36 time units per second. `EnhancedClock` advances in 28 ms steps. This is the shortest whole millisecond interval that gives the core at least one time unit per step (1.008 units). `InterpolationState` saves the previous and current poses, cameras, `.POS` objects, and (when `set_interpolate_particles(true)`, the default) particles and weather. `wrap_angle_tenths()` and `lerp_angle_tenths()` use fast range checks in `[-3600, 7200)` with one wrap per input angle.
- **Original in-race HUD policy**: Keep the 1997 in-race HUD and its integer scale. Limit the corner radius to the size of the HUD corners so they do not hide the text. With HD CHROME on, draw the race menu bands, corners and iris at framebuffer resolution. Use the core pause and results state for each item. Keep the retail labels, score data, selection state and reveal timing. Use the shared font atlas for HD menu text. Store the HD FONTS choice in `enhanced.json` as `hd_fonts` with values `auto`, `lft` or `beveled_ttf`. With HD CHROME off or in Original Graphics, keep the indexed panels and transitions.
- **Graphics toggle**. `F1` or Gamepad `R3` switches between Original and Enhanced graphics during races and in-game menus, except on Language Selection page `24` and during intros. Never advance the simulation for a switch. If the software surface is stale, wait for the next regular software frame. The toggle lasts for this session and never writes to `enhanced.json`.

Use [asset packs](asset-packs.md) only on the Enhanced side of a graphics switch. Keep the retail logo for Original Graphics.

## Tricky Aspects

- Keep software scene drawing while `textures.touch_iteration` is nonzero. This pass uses the race random number generator. After it ends, skip duplicate software drawing in stable GL views. Keep the HUD logic active. Restore software drawing before a wipe, Classic view, or paused display refresh.
- Use the HD menu path only when the renderer has the assets. Keep the initial software frame for the first wipe. Wait for a fresh software frame before drawing the Classic side of a switch.
- Show the automatic wipe only on the first visit to the Main Menu (page `23`) at startup. If the player leaves this page during the intro fade or the wipe, cancel the wipe. Do not start it on return from a submenu or a race. Keep manual `F1` and `R3` switches independent.
- Keep `ctx.world.settings.resolution_mode` synced with `classic_resolution` (`320x200`, `640x480`, `800x600`). Otherwise `F1`/`R3` swaps downgrade Classic mode to `320x200`. Unblock `Numpad +`/`-` and `-`/`=` while Original graphics are active.
- In a local game, stop the race clock during pause, in Enhanced Settings, or when the window loses focus. Continue to poll the local pause menu.
- In a LAN race (modes 3 and 4), continue the race clock and packet exchange during pause, in Enhanced Settings, and when the window loses focus. Let the core process the pause menu as in Original Edition.
- Block driving and pause inputs during Settings, Free Cam (`F10`), and focus loss. Process keyboard and gamepad releases in all modes so the next press works.
- `TrackSeamStitcher` repairs load-time 3D track cracks (controlled by `repair_track_seams`) without modifying retail track files.
- `TrackOverlayVfs` serves `<profile>/tracks/<id>/` (configured via `track_overrides` in `enhanced.json` or `--track-overlay DIR`) over retail track files in Enhanced Edition. Custom overlays stay active across `F1`/`R3` graphics switches during a single-player race. While an overlay race is loaded, the port isolates `.BTZ` records and unlocks and skips `.GST` trial saving. Overlay selection changes apply only on menu return and before race load. Overlays are bypassed in Original Edition, LAN multiplayer, and retail `.GST` ghost trials.

## References

- [Enhanced Edition plan](../../../docs/enhanced_edition_plan.md)
- [Track architecture and editor](../../../docs/track_architecture_and_editor.md)
- [Asset pack architecture](../../../docs/asset_pack_architecture.md)
