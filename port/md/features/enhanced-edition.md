# Enhanced Edition (`port/enhanced/`)

## Intent

Provide modern display features (arbitrary resolutions, Hor+ widescreen, high FPS with interpolation, GPU rendering, Free Cam, overlays) while keeping physics, AI, RNG, `.GST` ghosts, and LAN multiplayer bit-for-bit identical to Original Edition.

## Design Decisions

- **Zero-core-touch**: `EnhancedRunner` wraps `rd::Engine` externally via `EnhancedClock`, `EnhancedVideoProxy`, and `EnhancedInputProxy`. The renderer accepts `const EngineContext&` so the compiler blocks writes to simulation state.
- **Bit-exact `GL_RG8UI` pipeline**: OpenGL 3.3 Core renders indexed color and shade data. Shaders resolve palettes and `.SHD`/`.PAN` lookup tables on the GPU to preserve 1997 art fidelity.
- **Fixed 36 Hz simulation + interpolation**: `EnhancedClock` steps `rd::Engine::tick()` on exact `1/36 s` boundaries (`27,777,778 ns`). `InterpolationState` snapshots previous and current poses, cameras, `.POS` objects, particles, and weather.
- **Original in-race HUD policy**: Enhanced Edition keeps the 1997 in-race HUD, pause, and results panels, integer-scaled via `HUD Scale`. Do not replace the in-race HUD.
- **Instant `F1` / Gamepad `R3` toggle**: Switches between Original and Enhanced graphics in 0 ticks during races and in-game menus (disabled on Language Selection page `24` and intros). This toggle is session-only and never writes to `enhanced.json`.

## Tricky Aspects

- `rd_core` updates `ai_random` inside `render_scene` and `draw_hud`. Stepping unmodified `rd_core` prevents RNG divergence.
- Keep `ctx.world.settings.resolution_mode` synced with `classic_resolution` (`320x200`, `640x480`, `800x600`). Otherwise `F1`/`R3` swaps downgrade Classic mode to `320x200`. Unblock `Numpad +`/`-` and `-`/`=` while Original graphics are active.
- Freeze `EnhancedClock` while Enhanced Settings is open. Block driving and pause inputs during Settings and Free Cam (`F10`).
- `TrackSeamStitcher` repairs load-time 3D track cracks (controlled by `repair_track_seams`) without modifying retail track files.

## References

- [Enhanced Edition plan](../../../docs/enhanced_edition_plan.md)
- [Track architecture and editor](../../../docs/track_architecture_and_editor.md)
- [Asset pack architecture](../../../docs/asset_pack_architecture.md)
