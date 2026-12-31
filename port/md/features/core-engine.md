# Core Engine (`port/core/`)

## Intent

`port/core/` (`librd_core.a`) faithfully runs *Ignition*'s 36 Hz simulation, 72 Hz physics, AI, audio mixer, file formats, and original software renderer (`320x200`, `640x480`, `800x600`) with zero OS dependencies.

## Design Decisions

- `PlatformServices` injects HAL interfaces (`IClock`, `IVideoOutput`, `IAudioOutput`, `IInputSource`, `IFileSystem`, `ICdAudio`, `INetworkTransport`). The same core runs under `rd_headless`, `rd_backend_sdl3`, and `rd_enhanced`.
- `EngineContext` exposes public read-accessible state (`world`, `lisa`, `primary_surface`, `fonts`, `sprites`, `menu`, `menu_graphics`). External renderers inspect this state without modifying simulation logic.
- `MenuState::locked_rows_mask` locks and dims selected widget rows on any menu page (combining page 10 with `locked_graphics_mask`). Locked rows use the grey fonts, skip during navigation, and ignore activation or edits.
- Python selector scripts (`port/*.py`) reuse pure C files from `decomp/src/` through adapter headers where layouts match.

## Tricky Aspects

- **LP64 and alignment safety**: Use `BinaryReader`/`BinaryWriter` and 32-bit pool handles. Do not cast raw byte buffers to structs or store 64-bit pointers in 32-bit slots.
- **80-bit extended precision**: `IGN_WIN.EXE` runs with x87 control word `0x037f` (64-bit significand). All extended-precision paths must use `rd_ext80_t`, `RD_EXT80(...)`, and `rd_x87_*` from `rd/core/math/x87_trig.h`.
- **`SoftExt80` compilation**: Use the compiler target to select the default math mode. Use software math on all non-x86 targets unless an embedded port sets `RD_ALLOW_NON_X86_NATIVE_DOUBLE=ON`. In software mode, compile the 19 generated `RD_EXT80_UNITS` files as C++20. Check the x86 core archive for x87 instructions, also in builds with sanitizers.
- **Angles**: Use Intel's 66-bit value of `pi/2` for range reduction. Keep the small angle correction on each side of the vertical axis. Calculate this correction in `Q3.124` before you round the result of `atan2` to 80 bits.
- **Audio mixer**: Keep the sample position as an integer. One step can go past the end of a short loop. Use the position as an array index only when you read a sample. Keep the carry between the two samples in each packed addition.
- **Legacy core limits**: Keep hardcoded limits untouched (`width <= 1400`, `height <= 600`, `rows[600]`, `TriangleEdgeBuffer::kMaxRows = 700`, 32-bit LISA transforms). High-resolution rendering belongs in `port/enhanced/`.
- **Baked `.SRF` raycast triangles**: `RaceWorldState::bake_srf_triangles()` caches static vertex, normal, material, and height data after `setup_scene()`. `raycast()` validates the baked owner, position, `poly_offset`, and mesh slice, and falls back to live parsing on unbaked or mutated entries.
- **Wall-edge collection and visibility**: `RacerPhysics::collect_edges()` uses multiplication-based mesh bounds checks and a 64-bucket spatial list to remove shared reversed edges with the same smallest-`j > i` match order as the linear scan. `step_drivers()` only refreshes `collect_orthographic_visible_objects()` when a car needs new wall edges or is the last wall-checking car in the substep.
- **Menu overlay dirty-gating**: `MenuGraphics` tracks `panel_generation`, `overlay_generation`, and `overlay_cache` so `draw_menu()` under `skip_software_menu_3d` can skip repeated transparent-surface clears and blits when only the 3D backdrop or models update. Notice frames leave `overlay_cache_valid = false` so the next frame clears the notice cleanly. Call `invalidate_overlay_cache()` on paths that write `primary_surface.pixels` outside the cached menu overlay (`present_menu_loading()`, `prepare_loading()`, `draw_loading()`, `process_cd_prompt()`, `update_intro()`, and software `draw_menu()`).

## References

- [Portable C++20 plan](../../../docs/portable_cpp_plan.md)
- [Native port and C adapters](../../../docs/native_port.md)
- [SoftExt80 design](../../../docs/soft_ext80.md)
- [Linux behavior inventory](../../../docs/linux_inventory.md)
