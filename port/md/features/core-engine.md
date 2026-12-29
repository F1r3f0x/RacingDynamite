# Core Engine (`port/core/`)

## Intent

`port/core/` (`librd_core.a`) faithfully runs *Ignition*'s 36 Hz simulation, 72 Hz physics, AI, audio mixer, file formats, and original software renderer (`320x200`, `640x480`, `800x600`) with zero OS dependencies.

## Design Decisions

- `PlatformServices` injects HAL interfaces (`IClock`, `IVideoOutput`, `IAudioOutput`, `IInputSource`, `IFileSystem`, `ICdAudio`, `INetworkTransport`). The same core runs under `rd_headless`, `rd_backend_sdl3`, and `rd_enhanced`.
- `EngineContext` exposes public read-accessible state (`world`, `lisa`, `primary_surface`, `fonts`, `sprites`, `menu`, `menu_graphics`). External renderers inspect this state without modifying simulation logic.
- Python selector scripts (`port/*.py`) reuse pure C files from `decomp/src/` through adapter headers where layouts match.

## Tricky Aspects

- **LP64 and alignment safety**: Use `BinaryReader`/`BinaryWriter` and 32-bit pool handles. Do not cast raw byte buffers to structs or store 64-bit pointers in 32-bit slots.
- **80-bit extended precision**: `IGN_WIN.EXE` runs with x87 control word `0x037f` (64-bit significand). All extended-precision paths must use `rd_ext80_t`, `RD_EXT80(...)`, and `rd_x87_*` from `rd/core/math/x87_trig.h`.
- **`SoftExt80` compilation**: Use the compiler target to select the default math mode. Use software math on all non-x86 targets. In software mode, compile the 19 generated `RD_EXT80_UNITS` files as C++20. Check the x86 core archive for x87 instructions, also in builds with sanitizers.
- **Angles**: Use Intel's 66-bit value of `pi/2` for range reduction. Keep the small angle correction on each side of the vertical axis. Calculate this correction in `Q3.124` before you round the result of `atan2` to 80 bits.
- **Audio mixer**: Keep the sample position as an integer. One step can go past the end of a short loop. Use the position as an array index only when you read a sample. Keep the carry between the two samples in each packed addition.
- **Legacy core limits**: Keep hardcoded limits untouched (`width <= 1400`, `height <= 600`, `rows[600]`, `TriangleEdgeBuffer::kMaxRows = 700`, 32-bit LISA transforms). High-resolution rendering belongs in `port/enhanced/`.

## References

- [Portable C++20 plan](../../../docs/portable_cpp_plan.md)
- [Native port and C adapters](../../../docs/native_port.md)
- [SoftExt80 design](../../../docs/soft_ext80.md)
- [Linux behavior inventory](../../../docs/linux_inventory.md)
