# Windows Menu: Menu_InitRasterizer (0x00402BE0)

## Binary Provenance

- **Executable**: `Ignition/Ignition/IGN_WIN.EXE`
- **SHA-256**: `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`
- **Virtual Address**: `0x00402BE0`
- **Relative Virtual Address (RVA)**: `0x2BE0`
- **Byte Size**: `27` bytes
- **FPO Record**: `(27, 0, 3, 514)` -> 27 bytes, 0 locals, 3 dwords parameter space, flags 514 (ebx/esi saved)
- **SHA-256 Digest**: `37592fa9bbdb9645c1bdfa7eef5d8eda42a6f0ce146facdf652c2b0aae9b255a`
- **Historical fidelity**: `EXACT`

## Architecture & Subsystem Role

`Menu_InitRasterizer` (`0x00402BE0`) initializes software rasterizer tables for the specified display dimensions and mode. It provides a standard C calling convention interface to the underlying register-based rasterizer initialization routine `Lisa_InitRasterizerTables` (`0x0044F070`).

### Disassembly

```x86asm
00402BE0  push ebx
00402BE1  push esi
00402BE2  mov  eax, dword ptr [esp+0x0C] ; width
00402BE6  mov  ebx, dword ptr [esp+0x10] ; height
00402BEA  mov  esi, dword ptr [esp+0x14] ; mode
00402BEE  call 0x0044F070                ; Lisa_InitRasterizerTables(eax=width, ebx=height, esi=mode)
00402BF3  mov  eax, 1                    ; return 1 unconditionally
00402BF8  pop  esi
00402BF9  pop  ebx
00402BFA  ret
```

### Signature

```c
int32_t Menu_InitRasterizer(int32_t width, int32_t height, int32_t mode);
```

### Parameters & Calling Convention

- Calling convention: `__cdecl`
- Parameters:
  - `int32_t width`: Viewport/rasterizer horizontal resolution in pixels.
  - `int32_t height`: Viewport/rasterizer vertical resolution in pixels.
  - `int32_t mode`: Forwarded unchanged. No mode-dependent branch was observed in the original initializer or callbacks.
- Return value: `int32_t` (always `1` on normal return).

## C entry and error handling

[Menu initialization](../../decomp/src/menu.c) passes width, height and zero.
The original wrapper discards the result of the signed dimension checks.
Even a width of 1401 leaves the tables unchanged and returns one. See
[the C interface and test limits](windows_rasterizer_initialization.md#dimensions-and-perspective-tables-in-the-c-port),
[the forwarding comparison](../../tests/raster_tables/setup_tables.py)
and [the native rejection check](../../tests/raster_tables/caller.c).
