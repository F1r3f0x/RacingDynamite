# Windows Menu Track Centroid Calculator

## Overview

This document records the authentic binary analysis and C89 reconstruction of `Menu_ComputeTrackCentroid` (`0x00415EE0`, RVA `0x15EE0`) located in `menu.c` of `IGN_WIN.EXE`.

The current production definition is assembly-free C under the
[behavioral spline-helper contract](../ports/menu-spline-helpers.md). It counts
index occurrences rather than proving geometric boundary membership, retains
the first 50 selected triangles and first 50 matched vertices, and averages
wrapped integer sums. The native caller span and fault/alias limits are stated
there; GCC and instruction-matching evidence below is historical.

---

## 1. Binary Provenance and Classification

- **Virtual Address**: `0x00415EE0` (RVA `0x15EE0`)
- **Code Size**: 447 bytes
- **FPO Data**: `(447, 0, 0, 5141)`
  - Frame pointer omitted, 0 bytes locals, 0 bytes params, 4 saved registers (`ebx`, `esi`, `edi`, `ebp`)
- **SHA-256**: `b8105e434db67f8c83926d4afea969a5cc079b9de20ef50deb8222a403798e74`
- **Calling Convention**: `cdecl`
- **Signature**: `void Menu_ComputeTrackCentroid(void)`
- **Classification**: `game` (track loading, model vertex filtering, centroid calculation)

---

## 2. Global Variable Context and Memory Layout

The routine interacts with contiguous global buffers in `.data`:
| Virtual Address | Symbol Name | Type | Description |
|---|---|---|---|
| `0x00639B20` | `g_pTrackVertexCoords` | `const int32_t *` | Array of 3D vertex coordinates (stride 12 bytes: X, Y, Z) |
| `0x00639B24` | `g_pTrackModelHeader` | `const int32_t *` | Pointer to track header `[num_vertices, num_triangles]` |
| `0x00639B28` | `g_FilteredTrianglesCursor` | `int32_t *` | Write cursor into `g_FilteredTriangles` |
| `0x00639B2C` | `g_pTrackWorldCoords` | `const int32_t *` | World base offset `[world_x, world_y, world_z]` |
| `0x00639B40` | `g_FilteredTriangles` | `int32_t[50]` | Buffer of filtered road/track triangle indices (up to 50) |
| `0x00639C10` | `g_AverageTrackPositionX` | `int32_t` | Computed average track X center coordinate |
| `0x00639C14` | `g_NumMatchedVertices` | `int32_t` | Count of boundary/road matched vertices |
| `0x00639C18` | `g_AverageTrackPositionZ` | `int32_t` | Computed average track Z center coordinate |
| `0x00639F40` | `g_MatchedVerticesCursor` | `int32_t *` | Write cursor into `g_MatchedVertices` |
| `0x00639F50` | `g_MatchedVertices` | `int32_t[50]` | Buffer of matched vertex indices (up to 50) |
| `0x0063A020` | `g_NumFilteredTriangles` | `int32_t` | Count of filtered triangles |
| `0x0063A164` | `g_pTrackTriangles` | `const void *` | Array of 44-byte track triangle descriptors |

---

## 3. Algorithm Walkthrough

The routine executes three sequential computational passes:

1. **Triangle Surface Filtering**:
   - Inspects up to `header[1]` triangles from `g_pTrackTriangles`.
   - Reads triangle flag word at offset `+0`. Extracts high 16-bit type `(flag >> 16)`.
   - If `type < 40`, computes remainder modulo 10.
   - Rejects special non-road surface types where remainder is 5, 6, or 7.
   - For valid road triangles, records the triangle index into `g_FilteredTriangles` up to a maximum capacity of 50.

2. **Vertex Connectivity Matching**:
   - For each vertex `v_idx` in `0 <= v_idx < header[0]`:
     - Counts how many times `v_idx` appears as an index in the filtered triangle set (`verts[1]`, `verts[2]`, `verts[3]`).
     - Keeps `match_count == 1 || match_count == 2` as an incidence heuristic; repeated indices count separately and no geometric perimeter test is made.
     - Records `v_idx` into `g_MatchedVertices` up to a maximum capacity of 50.

3. **Centroid Coordinate Accumulation and Division**:
   - Clears `g_AverageTrackPositionX` and `g_AverageTrackPositionZ` to 0.
   - For each vertex in `g_MatchedVertices`:
     - Computes world-relative coordinates:
       - `sum_x += world[0] + vertex[0] + 0x6400` (where `0x6400` = 25600 fixed bias).
       - `sum_z += world[2] + vertex[2] + 0x6400`.
   - If `num_matched > 0`, divides `sum_x` and `sum_z` by `num_matched` via signed integer division (`idiv`) and stores the resulting averages in `g_AverageTrackPositionX` and `g_AverageTrackPositionZ`.

---

## 4. Verification Evidence

- **Compilation**: Compiled cleanly with GCC under `-m32 -std=c89 -pedantic-errors -Wall -Wextra -Werror -O2 -fno-inline -fno-optimize-sibling-calls -fno-ipa-icf -fno-builtin-fprintf`.
- **Differential Emulation**: 25 randomized differential trials against authentic `IGN_WIN.EXE` in Unicorn 32-bit x86 emulation across diverse vertex/triangle counts, edge configurations, coordinate ranges, and boundary conditions.
- **Register & State Preservation**: Verified identical preservation of callee-saved registers (`ebx`, `esi`, `edi`, `ebp`), exact stack cleanup, and matching buffer outputs for both `g_FilteredTriangles` and `g_MatchedVertices`.

## Historical source-built instruction matching

The pinned C owner previously emitted 426 bytes. The symbolic schedule
compares all 447 original bytes after relocation. The first store
publishes the filtered-triangle buffer before the original four
register saves. The full check binds the original FPO record
`(447, 0, 0, 5141)` and preserves the incidence filter, traversal order,
and signed averages. Ghidra identifies three calls from Track_LoadSplines
at VAs `0x4151a6`, `0x415311`, and `0x4157f4`.

The linked centroid, one-byte debug point stub and spline lookup now
retain their original relative order and both gaps, totaling 16 INT3
bytes. Their absolute placement remains open.
