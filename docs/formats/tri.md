# Ignition (1997) `.TRI` Track Spline & Road Index Format

## Overview

`.TRI` files (`LEVELS/<TRACK>/<TRACK>.TRI`) store 500-byte road-chunk records paired with `.PLC` object indices. They supply the road boundary vertex indices and fork-split directives consumed by [`Race_LoadTrackSplines`](../../decomp/src/track_spline_load.c) (VA `0x00414E40`) to build 75-byte runtime `TrackSplineNode` entries.

---

## 1. File Header & Retail Disc Inventory

| Offset | Type | Field | Description |
| :--- | :--- | :--- | :--- |
| `0x0000` | `uint32_t` | `road_chunk_count` | Exporter road-chunk count (does **not** equal `.PLC` object count; ignored by `IGN_WIN.EXE`). |
| `0x0004` | `TriChunk[]` | `records` | Array of 500-byte records (`(file_size - 4) / 500`). |

| Track | File Size (bytes) | Header `road_chunk_count` | `.TRI` Records | `.PLC` Objects |
| :--- | ---: | ---: | ---: | ---: |
| `AUSTRIA` | 160,504 | 305 | 321 | 321 |
| `BRAZIL` | 157,504 | 231 | 315 | 315 |
| `CANADA` | 141,004 | 247 | 282 | 282 |
| `CARIB` | 171,504 | 285 | 343 | 343 |
| `ICELAND` | 116,504 | 341 | **233** | **247** |
| `JAPAN` | 225,504 | 341 | 451 | 451 |
| `USA` | 111,504 | 214 | 223 | 223 |

`Race_LoadTrackSplines` ignores the 4-byte header word entirely. It allocates `g_pActivePLC[0] * 500 + 4` bytes, populates `g_trackSplineTriLookup[i] = data + 4 + i * 500`, and calls `File_ReadAt` for that size. On Iceland, it requests `123,504` bytes and reads all `116,504` bytes present on disc; referenced road chunks stay below index `233`.

---

## 2. Record Layout (`TriChunk` — 500 bytes)

Only **6 bytes** of each 500-byte record are read by `IGN_WIN.EXE` at runtime. The remaining bytes contain non-zero exporter/editor data across all 7 retail tracks (up to offset `499`).

| Record Offset | Type | Size | Runtime Usage | Description |
| :--- | :--- | ---: | :--- | :--- |
| `+0x000` (`0`) | `uint8_t` | 1 | Read (`EMIT_NODE`) | Road surface/segment code, copied to `TrackSplineNode.tag`. |
| `+0x001` (`1`) | `int16_t` | 2 | Read (`EMIT_NODE`) | Submesh vertex index for rail 0 (left road boundary). |
| `+0x003..0x016` | `uint8_t[20]` | 20 | Ignored | Non-zero exporter coordinates/metadata associated with rail 0. |
| `+0x017` (`23`) | `int16_t` | 2 | Read (`EMIT_NODE`) | Submesh vertex index for rail 1 (right road boundary). |
| `+0x019..0x06C` | `uint8_t[84]` | 84 | Ignored | Non-zero exporter coordinates and binary64 normal/plane doubles. |
| `+0x06D` (`109`) | `int8_t` | 1 | Read (`EMIT_NODE`) | Fork/split directive copied to `TrackSplineNode.split` (`0` = single span, `1` = split midpoint on rail 0, `2` = split midpoint on rail 1). |
| `+0x06E..0x1F3` | `uint8_t[390]` | 390 | Ignored | Remaining non-zero exporter/collision metadata through byte `499`. |

---

## 3. Runtime `TrackSplineNode` Construction

In [`decomp/src/track_spline_load.c`](../../decomp/src/track_spline_load.c#L64-L93), for each referenced road chunk:

1. World translation is read from `.PLC` (`g_pActivePLC + index * 5 + 3`), and submesh vertices from `.MSH` (`g_pActiveMSH + g_pActivePLC[index * 5 + 1]`).
2. Rail 0 (`left_vertex`) and rail 1 (`right_vertex`) coordinates are transformed into the `51,200 × 51,200` spatial grid by adding `+0x6400` (`25,600`) to X and Z.
3. If `split == 1` or `split == 2`, the engine emits **two** 75-byte `TrackSplineNode` entries joined at the midpoint between rail 0 and rail 1.
4. A second pass computes eight `float` headings (`heading[8]`) and four inset coordinates (radius `18.0`). See [`TrackSplineNode`](../../decomp/include/track_spline_load.h#L7-L13) and [Windows spline helpers](../ports/menu-spline-helpers.md).
