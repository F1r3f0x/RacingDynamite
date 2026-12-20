[Reviewed li02 and li03 behavior](windows_menu_model_parser_schedule.md#reviewed-record-expansion)

Historical byte-matching evidence: [complete parser schedule](windows_menu_model_parser_schedule.md).
The historical test descriptions use the old allocator label. The actual
call at each allocation site targets Mem_Alloc at VA 0x0045AE10. All three complete parsers
now relocation-match,and the li02/li03 pointer cells use canonical shared storage.
Historical behavioral observations below are not current byte-match receipts.

# Authentic Windows Menu 3D Script Player Chunk Loaders & CDP Frame Decoder (`0x0040FFE0`..`0x00412610`)

## Binary Provenance & Fingerprints

- **Target Executable**: `Ignition/Ignition/IGN_WIN.EXE`
  - SHA-256: `7665E4E736BFD6C90790CEDBB27E2DE7E98A167374EB77933533C54EF0DC8782`
  - Image Base: `0x00400000`

| Routine | VA | RVA | Size (bytes) | FPO `(size, locals, params, flags)` | SHA-256 |
|---|---|---|---|---|---|
| `Menu_LoadModelChunks` | `0x0040FFE0` | `0x00FFE0` | 397 | `(397, 0, 3, 5126)` | `169f095b3352d6d7e613103b20071b372ad2d53cf81b84edb6f5d2434c6afe57` |
| `Menu_ParseModelChunks` | `0x00410170` | `0x010170` | 123 | `(123, 1, 1, 774)` | `91c97ad1e50d89a5f7a325ebb9fe28f6c94ce644b4a0d0e3c48affe24c9acd81` |
| `Menu_UpdateModelBufferSizeA` | `0x004101F0` | `0x0101F0` | 28 | `(28, 0, 1, 0)` | `70f61a5d32b8ce17c2ae0efeafa6ad52d8d992fb18c0230d8309db999b136873` |
| `Menu_UpdateModelBufferSizeB` | `0x00410210` | `0x010210` | 25 | `(25, 0, 1, 0)` | `e4862559774b42bbe7f4f93f47aa853d1a11736fad6555367ac3d53e2afa5a7a` |
| `Menu_ParseModelChunkSingleTable` | `0x00410230` | `0x010230` | 242 | `(242, 0, 2, 775)` | `c99dc700968b50692382a37b7863374d81b7943f2670810bae40a9fd4d9c7929` |
| `Menu_ParseModelChunkDualTable` | `0x00410330` | `0x010330` | 270 | `(270, 0, 3, 5131)` | `67e235f87849ca5a8ac131c0af914e49a19654faed44214ded68d6dadf892af6` |
| `Menu_CdpDecodeFrame` | `0x00412610` | `0x012610` | 48 | `(48, 2, 1, 7)` | `324150c3378ee12472ca8c8e945d4bf834712d526f2ff1e5db44121685342e77` |

---

## Global State Layout

| Symbol | VA | Size | Description |
|---|---|---|---|
| `g_menuMemoryPool` | `0x0063A300` | 4 bytes | Active `"Script Player"` memory pool ID returned by `Mem_CreatePool("Script Player")` |
| `g_menuModelChunkTable` | `0x004C4C50` | 4 bytes | Pointer to 12-byte per-`"li00"` chunk descriptor table |
| `g_menuModelBufferSizeB` | `0x004C4C54` | 4 bytes | Maximum byte capacity required for `"li01"` workspace buffer (`count * 2`) |
| `g_menuModelChunkLi03Table` | `0x004C4C58` | 4 bytes | Pointer to 32-byte per-record table allocated by `Menu_ParseModelChunkDualTable` |
| `g_menuModelBufferPrimary` | `0x004C4C5C` | 4 bytes | Pointer to `g_menuModelBufferSizeA / 4` byte buffer allocated by `Menu_LoadModelChunks` |
| `g_menuModelBufferSecondary` | `0x004C4C60` | 4 bytes | Pointer to `g_menuModelBufferSizeB` byte buffer allocated by `Menu_LoadModelChunks` |
| `g_menuModelChunkLi02Table` | `0x004C4C64` | 4 bytes | Pointer to 28-byte per-record table allocated by `Menu_ParseModelChunkSingleTable` |
| `g_menuModelSprites` | `0x004C4C68` | 64 bytes | 16-entry `uint32_t` sprite handle array (`0x004C4C68..0x004C4CA7`) populated by `Menu_LoadModelChunks` |
| `g_menuModelBufferSizeA` | `0x004C4CA8` | 4 bytes | Maximum byte capacity required for `"li00"` workspace buffer (`count * 6`) |
| `g_menuModelBufferAuxiliary` | `0x004C4CAC` | 4 bytes | Pointer to `g_menuModelBufferSizeA` byte buffer allocated by `Menu_LoadModelChunks` |

---

## Routine Behavior & ABI Contracts

### 1. `Menu_ParseModelChunkSingleTable` (`0x00410230`, RVA `0x10230`)
- **Calling Convention**: `__cdecl` (`int32_t Menu_ParseModelChunkSingleTable(const void *chunk, const uint32_t *lookup_table)`)
- **Behavior**:
  1. Computes signed record count `count = ((const int32_t *)chunk)[1] / 16` (`cdq; and edx, 0xf; add eax, edx; sar eax, 4`).
  2. Allocates `count * 28` raw bytes from `g_menuMemoryPool` via `Mem_Alloc` (`0x0045AE10`) and stores the pointer in `g_menuModelChunkLi02Table` (`0x004C4C64`). Returns `-1` if `NULL`.
  3. If `count > 0`, iterates over `count` 16-byte input records starting at `(const uint8_t *)chunk + 8`:
     - Zero-extends 6 `uint16_t` fields at record offsets `+0x00, +0x02, +0x04, +0x06, +0x08, +0x0A` into `uint32_t` fields at output offsets `+0x00, +0x04, +0x08, +0x0C, +0x10, +0x14`, reloading `g_menuModelChunkLi02Table` before each store.
     - Reads signed 32-bit index `idx = *(const int32_t *)(src + 0x0C)`; if `idx > 30 || idx < 0`, clamps `idx = 0`.
     - Stores `lookup_table[idx]` at output offset `+0x18`.
  4. Returns `0`.

### 2. `Menu_ParseModelChunkDualTable` (`0x00410330`, RVA `0x10330`)
- **Calling Convention**: `__cdecl` (`int32_t Menu_ParseModelChunkDualTable(const void *chunk, const uint32_t *table_a, const uint32_t *table_b)`)
- **Behavior**:
  1. Computes signed record count `count = ((const int32_t *)chunk)[1] / 16`.
  2. Allocates `count * 32` raw bytes from `g_menuMemoryPool` via `Mem_Alloc` and stores the pointer in `g_menuModelChunkLi03Table` (`0x004C4C58`). Returns `-1` if `NULL`.
  3. If `count > 0`, iterates over `count` 16-byte input records starting at `(const uint8_t *)chunk + 8`:
     - Sign-extends `int16_t` at `+0x00` and `+0x02` and shifts left by 8 into output offsets `+0x00` and `+0x04`.
     - Zero-extends `uint16_t` at `+0x04, +0x06, +0x08, +0x0A` and shifts left by 8 into output offsets `+0x08, +0x0C, +0x10, +0x14`.
     - Uses `uint16_t` at `+0x0C` to index `table_a` and stores the 32-bit entry at output offset `+0x18`.
     - Uses `uint16_t` at `+0x0E` to index `table_b` and stores the 32-bit entry at output offset `+0x1C`.
  4. Returns `0`.

### 3. `Menu_LoadModelChunks` (`0x0040FFE0`, RVA `0x00FFE0`)
- **Calling Convention**: `__cdecl` (`int32_t Menu_LoadModelChunks(const void *chunk_stream, const uint32_t *lookup_table, const uint32_t *sprite_list)`)
- **Behavior**:
  1. Creates the `"Script Player"` pool (`0x00492AF0`) via `Mem_CreatePool` (`0x0045AD80`), stores the pool ID in `g_menuMemoryPool` (`0x0063A300`), and returns `-1` if `-1`.
  2. Copies up to 16 non-zero `uint32_t` sprite handles from `sprite_list` into `g_menuModelSprites` (`0x004C4C68..0x004C4CA7`), stopping at the first `0` entry or after 16 entries.
  3. Walks the tagged chunk stream until `"lixx"` (`0x7878696C`):
     - `"li00"` (`0x3030696C`): increments `li00_count` and calls `Menu_UpdateModelBufferSizeA(ptr)`.
     - `"li01"` (`0x3130696C`): calls `Menu_UpdateModelBufferSizeB(ptr)`.
     - `"li02"` (`0x3230696C`): calls `Menu_ParseModelChunkSingleTable(ptr, lookup_table)`.
     - `"li03"` (`0x3330696C`): calls `Menu_ParseModelChunkDualTable(ptr, lookup_table, g_menuModelSprites)`.
     - Any other tag: returns `-1` immediately.
     - Advances `ptr += *(const int32_t *)(ptr + 4) + 8`.
  4. Allocates 4 workspace buffers from `g_menuMemoryPool` via `Mem_Alloc`, returning `-1` on any `NULL`:
     - `g_menuModelBufferPrimary` (`0x004C4C5C`): `g_menuModelBufferSizeA / 4` bytes.
     - `g_menuModelBufferAuxiliary` (`0x004C4CAC`): `g_menuModelBufferSizeA` bytes.
     - `g_menuModelBufferSecondary` (`0x004C4C60`): `g_menuModelBufferSizeB` bytes.
     - `g_menuModelChunkTable` (`0x004C4C50`): `li00_count * 12` bytes.
  5. Calls `Menu_ParseModelChunks(chunk_stream)` (`0x00410170`) to populate `g_menuModelChunkTable` and returns `li00_count`.

### 4. `Menu_CdpDecodeFrame` (`0x00412610`, RVA `0x12610`)
- **Calling Convention**: `__cdecl` (`int32_t Menu_CdpDecodeFrame(MenuCdpStream *cdp)`)
- **Behavior**:
  1. Checks `cdp->is_open` at offset `+0x16`. If `0`, returns `-1`.
  2. Otherwise passes `cdp` in `EAX` to `Cdp_DecompressRLE` (`0x00499ABC`) and returns `EAX`.

---

## Historical Differential Validation

Verified in `tools/verify_menu.py` against `IGN_WIN.EXE` in Unicorn emulation across 62 menu routines:
- `Menu_ParseModelChunkSingleTable`: 25 differential trials (empty/sub-16 sizes, `Mem_Calloc` failure, index clamping `< 0` and `> 30`, multi-record unsigned 16-bit zero extension).
- `Menu_ParseModelChunkDualTable`: 25 differential trials (empty/sub-16 sizes, `Mem_Calloc` failure, signed vs unsigned 16-bit `<< 8` shifts, dual lookup table indexing).
- `Menu_LoadModelChunks`: 25 differential trials (pool creation failure, sprite list copying up to 16 entries, unknown chunk tags `< "li01"` and `> "li01"`, all 4 workspace allocation failure branches, multi-chunk stream loading and table population).
- `Menu_CdpDecodeFrame`: 42 differential trials (`is_open == 0` early return vs non-zero `Cdp_DecompressRLE` invocation and return value propagation).


## Current matching correction

The authenticated LEA(count*3)/ADD schedule at4101FD/410200 scales the li00 count
by6, not the16 previously written in the capacity table. The existing production
behavior already used6. Both scalar helpers cache their maximum before reading
the chunk count. Historical behavioral receipts above do not certify matches;
see [the complete-unit capacity evidence](windows_menu_model_capacity_matching.md)
for fresh strict comparisons, preservation and scoped execution checks.

## Current C behavior review

The complete `Menu_LoadModelChunks` body is now recovered as ordinary C. The
historical register/size comparisons above are not its acceptance criterion.
Its raw allocator is `Mem_Alloc`; old `Mem_Calloc` labels in the historical
trial list do not describe the production call.
[Behavior, evidence and limits](../ports/menu-model-loader.md).

The real scene caller passes texture pages as argument two (lookup) and shade
pages as argument three (sprite input). Only the nonzero source prefix is
copied, leaving the remaining sixteen-word destination entries unchanged.
Native fixtures demonstrate a two-shade prefix and a `li03` lookup into the
retained tail. They preserve the pre-`li01` stack-word bug, unchecked traversal,
ignored child failure and partial raw allocations. These bounded synthetic
inputs do not establish arbitrary original-asset behavior.
