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
- **`SoftExt80` compilation**: When `-DRD_SOFT_EXT80=ON`, the 19 `RD_EXT80_UNITS` generated `.c` files compile as C++20. `SoftExt80` evaluates transcendentals in `Q3.124` fixed-point with Intel's exact 66-bit `pi/2` constant.
- **Legacy core limits**: Keep hardcoded limits untouched (`width <= 1400`, `height <= 600`, `rows[600]`, `TriangleEdgeBuffer::kMaxRows = 700`, 32-bit LISA transforms). High-resolution rendering belongs in `port/enhanced/`.

## References

- [Portable C++20 plan](../../../docs/portable_cpp_plan.md)
- [Native port and C adapters](../../../docs/native_port.md)
- [SoftExt80 design](../../../docs/soft_ext80.md)
- [Linux behavior inventory](../../../docs/linux_inventory.md)
