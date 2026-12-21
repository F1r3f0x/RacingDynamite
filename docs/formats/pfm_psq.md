# Ignition (1997) `.PFM` & `.PSQ` Menu 3D Animation Formats

## Overview

The 3D car preview in the Windows menu loads two paired animation files from `BALTAZAR/DATA/` in [`Menu_InitSceneResources`](../../decomp/src/menu.c#L1687-L1760):

* **`DEFAULT.PSQ` (288 bytes)** + **`TEST.PFM` (5,831,571 bytes)** — active in `IGN_WIN.EXE`.
* **`DEFAULT2.PSQ` (132 bytes)** + **`TEST2.PFM` (1,294,365 bytes)** — present on the retail disc, not opened by `IGN_WIN.EXE`.

Parser behavior and stack quirks are verified in [windows_menu_model_parser_schedule.md](../ghidra/windows_menu_model_parser_schedule.md).

---

## 1. `.PSQ` Sequence Table Format

Headerless little-endian array of **12-byte** (`3 × int32_t`) records:

| Offset | Type | Field | Description |
| :--- | :--- | :--- | :--- |
| `0x00` | `int32_t` | `start_frame` | Starting frame index into the paired `.PFM` frame table. |
| `0x04` | `int32_t` | `frame_count` | Number of consecutive frames in this sequence. |
| `0x08` | `int32_t` | `flags` | `0` across all entries in both retail files. |

### Retail Inventory

| File | Size (bytes) | Sequences | Frame Range Covered |
| :--- | ---: | ---: | :--- |
| `BALTAZAR/DATA/DEFAULT.PSQ` | 288 | 24 | `0..1123` (`1071 + 53 = 1,124` frames in `TEST.PFM`) |
| `BALTAZAR/DATA/DEFAULT2.PSQ` | 132 | 11 | `0..208` (`180 + 29 = 209` frames in `TEST2.PFM`) |

---

## 2. `.PFM` Tagged Chunk Stream Format

A `.PFM` file is a sequential stream of little-endian tagged chunks terminated by `lixx`:

| Offset | Type | Size | Field | Description |
| :--- | :--- | ---: | :--- | :--- |
| `0x00` | `char[4]` | 4 | `tag` | ASCII chunk identifier (`li00`, `li01`, `li02`, `li03`, `lixx`). |
| `0x04` | `uint32_t` | 4 | `payload_bytes` | Length of payload following this 8-byte header. |
| `0x08` | `uint8_t[]` | `payload_bytes` | `payload` | Chunk payload; next chunk begins at `header + 8 + payload_bytes`. |

### Retail Chunk Counts

| File | Size (bytes) | `li01` | `li00` | `li02` (bytes / recs) | `li03` (bytes / recs) | `lixx` |
| :--- | ---: | ---: | ---: | :--- | :--- | ---: |
| `BALTAZAR/DATA/TEST.PFM` | 5,831,571 | 1,124 | 1,124 | `25,552` B / `1,597` | `944` B / `59` | 1 (`0` B) |
| `BALTAZAR/DATA/TEST2.PFM` | 1,294,365 | 209 | 209 | `25,552` B / `1,597` | `944` B / `59` | 1 (`0` B) |

### Chunk Types & Windows Parsers

[`Menu_LoadModelChunks`](../../decomp/src/menu.c#L2850-L2935) (VA `0x0040FFE0`) walks the stream once to accumulate buffer sizes and expand `li02`/`li03`, allocates the descriptor/frame buffers from the `"Script Player"` pool, and then calls `Menu_ParseModelChunks` (RVA `0x10170`):

* **`li01` (`0x3130696C`):** Per-frame sequence/vertex transform payload. Caches `payload_ptr = header + 8` and signed `word_count = payload_bytes / 4` for the next `li00` chunk.
* **`li00` (`0x3030696C`):** Per-frame draw command stream. Emits a 12-byte descriptor binding the frame payload to the most recent `li01` pointer and length. (If `li00` appears before any `li01`, the original parser copies the same uninitialized stack word into both fields; see [windows_menu_model_parser_schedule.md](../ghidra/windows_menu_model_parser_schedule.md#reviewed-descriptor-parser).)
* **`li02` (`0x3230696C`, RVA `0x10230`):** Single-table primitive templates. Signed record count = `payload_bytes / 16`. Each 16-byte record contains six unsigned coordinate words and a signed lookup index (clamped to `0` if outside `0..30`), expanded to **28 bytes** in memory.
* **`li03` (`0x3330696C`, RVA `0x10330`):** Dual-table textured/shaded primitive templates. Signed record count = `payload_bytes / 16`. Only the first two coordinate words are sign-extended; all six are scaled `× 256`, followed by two unchecked unsigned word indices into `lookup_table` and `g_menuModelSprites` (up to 16 entries), expanded to **32 bytes** in memory.
* **`lixx` (`0x7878696C`):** End-of-stream sentinel (`payload_bytes = 0`).
