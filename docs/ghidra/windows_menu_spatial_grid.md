# Windows Menu Spatial Grid Subsystem and Widget Element Renderer

## Overview

This document records the reverse engineering and verified C89 reconstruction of eight routines in the `IGN_WIN.EXE` spatial grid and widget subsystems:

1. `Menu_FreeSpatialGrid` (`0x004127A0`, RVA `0x127A0`, 31 bytes)
2. `Menu_RegisterSpatialTreeNodes` (`0x00412D30`, RVA `0x12D30`, 55 bytes)
3. `Menu_LoadSpatialGrid` (`0x00412670`, RVA `0x12670`, 302 bytes)
4. `Menu_BuildSpatialGrid` (`0x004129D0`, RVA `0x129D0`, 373 bytes)
5. `Menu_DrawWidgetElement` (`0x00411960`, RVA `0x11960`, 419 bytes)
6. `Menu_EmitSpatialTreeNodeTriangles` (`0x00412D70`, RVA `0x12D70`, 585 bytes)
7. `Menu_PopulateSpatialGridCell` (`0x00412B50`, RVA `0x12B50`, 477 bytes)
8. `Menu_SaveSpatialGrid` (`0x004127C0`, RVA `0x127C0`, 524 bytes)

---

## 1. `Menu_FreeSpatialGrid` (`0x004127A0`, RVA `0x127A0`)

### Binary Provenance & Signature
- **VA**: `0x004127A0` (RVA `0x127A0`)
- **Size**: `31` bytes (`0x004127A0..0x004127BF`)
- **FPO**: `(31, 0, 0, 0)`
- **Instruction SHA-256**: `ad824fd39c43d14d3754561ce7dbda5cc1702438647159c0440c14c21037b524`
- **Calling Convention**: `__cdecl` (`void Menu_FreeSpatialGrid(void)`)

### Behavior & Data Layout
- Reads `g_menuSpatialGridBuffer` (`0x004937BC`).
- When non-NULL, frees the buffer from pool `0` via `Mem_Free(0, g_menuSpatialGridBuffer)` (`0x0045B000`) and clears `g_menuSpatialGridBuffer = NULL`.

---

## 2. `Menu_RegisterSpatialTreeNodes` (`0x00412D30`, RVA `0x12D30`)

### Binary Provenance & Signature
- **VA**: `0x00412D30` (RVA `0x12D30`)
- **Size**: `55` bytes (`0x00412D30..0x00412D67`)
- **FPO**: `(55, 0, 1, 257)`
- **Instruction SHA-256**: `ed1d41dd7cff0976bd37d2270645e1d823d122c7d0b5af569372fd19b47a29f3`
- **Calling Convention**: `__cdecl` (`void Menu_RegisterSpatialTreeNodes(void *node)`)

### Behavior & Data Layout
- Recursively traverses child pointer at `*(void **)((uint8_t *)node + 0x26)` when non-NULL.
- Checks the signed 16-bit tag at `*(int16_t *)((uint8_t *)node + 0x1E)`. When `< 100`, registers the node via `Menu_EmitSpatialTreeNodeTriangles(*(int32_t *)((uint8_t *)node + 0x04), *(int32_t *)((uint8_t *)node + 0x0C), *(int32_t *)((uint8_t *)node + 0x10), *(int32_t *)((uint8_t *)node + 0x14), node)`.

---

## 3. `Menu_LoadSpatialGrid` (`0x00412670`, RVA `0x12670`)

### Binary Provenance & Signature
- **VA**: `0x00412670` (RVA `0x12670`)
- **Size**: `302` bytes (`0x00412670..0x0041279E`)
- **FPO**: `(302, 1, 2, 5131)`
- **Instruction SHA-256**: `7dbd6f1f07db467b8987bcddeb596fa70b97c85673bd20861ae6e7b553f151db`
- **Calling Convention**: `__cdecl` (`int32_t Menu_LoadSpatialGrid(const char *filename, int32_t base_offset)`)

### Behavior & Data Layout
- Loads `raw = (int32_t *)File_LoadToMemory(filename)` (`0x004574A0`) and stores `g_menuSpatialGridBuffer = raw` (`0x004937BC`).
- Unpacks the 9-dword header (`0x24` bytes):
  - `g_menuSpatialGridWidth = raw[0]` (`0x004C53B4`)
  - `g_menuSpatialGridHeight = raw[1]` (`0x004C53D0`)
  - `g_menuSpatialGridCellH = raw[2]` (`0x004C53C8`)
  - `g_menuSpatialGridCellW = raw[3]` (`0x004C53B8`)
  - `g_menuSpatialGridCols = raw[4]` (`0x004C53CC`)
  - `g_menuSpatialGridRows = raw[5]` (`0x004C53B0`)
  - `node_count = raw[6]`
  - `count_a = raw[7]`
  - `count_b = raw[8]`
- Computes interior table base addresses:
  - `g_menuSpatialGridCells = raw + 9` (`0x004C53D4`)
  - `g_menuSpatialGridNodes = raw + 9 + (g_menuSpatialGridCols * g_menuSpatialGridRows) * 3` (`0x004C53A8`)
  - `g_menuSpatialGridPtrsA = g_menuSpatialGridNodes + node_count * 6` (`0x004C53A4`)
  - `g_menuSpatialGridPtrsB = g_menuSpatialGridPtrsA + count_a` (`0x004C53C0`)
- Relocates offsets in place:
  - For each of the `g_menuSpatialGridCols * g_menuSpatialGridRows` 12-byte cells: adds `(int32_t)g_menuSpatialGridPtrsB` to `cell[0]` and `(int32_t)g_menuSpatialGridPtrsA` to `cell[1]`.
  - For each of the `node_count` 24-byte node records: adds `base_offset` to `node[5]`.
  - For each of the `count_a + count_b` pointer entries starting at `g_menuSpatialGridPtrsA`: adds `(int32_t)g_menuSpatialGridNodes`.
- Returns `1`.

### Stage-three loading in the C port

[Race_LoadStage3](../../decomp/src/race.c) passes the Lisa object base to
[the loader](../../decomp/src/menu.c). The loader publishes the file
pointer before touching its header. A null file result faults at the first
header read. On a valid file, the first cell count uses the published
column count and the row value read from the header. Later iterations
reload both dimensions. Address arithmetic wraps at 32 bits and the
three loops test signed counts. The first two cell words refer to the B
and A lists in that order. The node offsets in the two lists are then
relocated in one pass.

[The comparison](../../tests/pos_cycle/surface_grid.py) checks the header,
relocation order, changed pointers and counts, arithmetic wrap and faults
partway through each pass. [The native check](../../tests/pos_cycle/grid.c)
loads a small two-cell file, checks the resulting addresses and frees the
pool buffer. The file reader is controlled in the comparison. It does not
establish recovery from a missing file or validate arbitrary corrupt grids.

### Loader globals and pointer updates

The stage loader calls this routine at VA `0x418CE6`. The following original instructions first publish each field. The complete menu object has a named DIR32 operand for each destination.

| Global | Original VA | First store VA |
|---|---|---|
| `g_menuSpatialGridWidth` | `0x4C53B4` | `0x41268B` |
| `g_menuSpatialGridHeight` | `0x4C53D0` | `0x412694` |
| `g_menuSpatialGridRows` | `0x4C53B0` | `0x4126BB` |
| `g_menuSpatialGridNodes` | `0x4C53A8` | `0x4126E5` |
| `g_menuSpatialGridPtrsA` | `0x4C53A4` | `0x4126F3` |
| `g_menuSpatialGridPtrsB` | `0x4C53C0` | `0x4126FE` |

The first cell count uses the row count from the file header and the current global column count. Each completed cell triggers a fresh read of both dimensions at `0x412738` and `0x41273D`. Each field update keeps the address it read through the corresponding store. The next field then fetches its own base pointer. Node and pointer-list updates follow the same rule. VC4.2 still emits a different instruction sequence for the complete loader.

The nine recovered globals share the existing zero-filled data region with the four previously placed grid fields. The builder at VA `0x4129D0` also stores the node cursor to `0x4C53AC` at `0x412A6E`, the A cursor to `0x4C53BC` at `0x412AB5`, and the B cursor to `0x4C53C4` at `0x412AE1`. The thirteen DWORDs occupy consecutive addresses from `0x4C53A4` through `0x4C53D4`.

---

## 4. `Menu_BuildSpatialGrid` (`0x004129D0`, RVA `0x129D0`)

### Binary Provenance & Signature
- **VA**: `0x004129D0` (RVA `0x129D0`)
- **Size**: `373` bytes (`0x004129D0..0x00412B45`)
- **FPO**: `(373, 0, 6, 5132)`
- **Instruction SHA-256**: `07dd45259b96a5746e89e829d50b75c63f941497fa887571212cf20c05986a4d`
- **Calling Convention**: `__cdecl` (`int32_t Menu_BuildSpatialGrid(void **roots, int32_t grid_h, int32_t grid_w, int32_t tile_size, int32_t cell_w, int32_t cell_h)`)

### Behavior & Data Layout
- Stores grid parameters and computes cell counts:
  - `g_menuSpatialGridWidth = grid_w` (`0x004C53B4`)
  - `g_menuSpatialGridHeight = grid_h` (`0x004C53D0`)
  - `g_menuSpatialGridCellW = cell_w` (`0x004C53B8`)
  - `g_menuSpatialGridCellH = cell_h` (`0x004C53C8`)
  - `g_menuSpatialGridCols = (grid_h * tile_size) / cell_w + 1` (`0x004C53CC`)
  - `g_menuSpatialGridRows = (grid_w * tile_size) / cell_h + 1` (`0x004C53B0`)
- Allocates `g_menuSpatialGridCells = malloc(g_menuSpatialGridCols * g_menuSpatialGridRows * 12)` (`0x004C53D4`) and `g_menuSpatialGridNodes = malloc(0x249F00)` (`0x004C53A8`), returning `0` on failure.
- Initializes `g_menuSpatialGridNodesCur = g_menuSpatialGridNodes` (`0x004C53AC`) and calls `Menu_RegisterSpatialTreeNodes(roots[i])` for each non-NULL entry in `roots[0 .. grid_h * grid_w - 1]`.
- Allocates `g_menuSpatialGridPtrsA = malloc(0x124F80)` (`0x004C53A4`, cursor `g_menuSpatialGridPtrsACur` at `0x004C53BC`) and `g_menuSpatialGridPtrsB = malloc(0x124F80)` (`0x004C53C0`, cursor `g_menuSpatialGridPtrsBCur` at `0x004C53C4`), returning `0` on failure.
- Iterates `row` (`0 .. g_menuSpatialGridRows - 1`) and `col` (`0 .. g_menuSpatialGridCols - 1`), invoking `Menu_PopulateSpatialGridCell(g_menuSpatialGridCells + (row * g_menuSpatialGridCols + col) * 3, col * g_menuSpatialGridCellW, row * g_menuSpatialGridCellH)`.
- Returns `1`.


### Behavioral review

The C builder preserves the original dimension stores, wrapped 32-bit size
arithmetic and signed divisions. A divide fault occurs after the four input
fields are published. A fault in the row division also leaves the computed
column count visible. Allocation writes each result into its global before
checking for failure. A null allocation returns zero and leaves earlier
allocations and cursor publications in place. The node cursor is set before
root traversal. The A cursor is set before the B allocation, and the B
pointer and initial row count are read, in that order, before publishing the
B cursor. Root traversal skips null entries and uses the signed wrapped
root count. Cell traversal reloads the bounds and fetches the live height,
cell base, width and column count in original order for each call.

The [differential fixture](../../tests/menu_spatial_build/contract.py)
compares allocation arguments, root and cell calls, ordered accesses,
partial state on faults, and the cdecl return and preserved registers.
It models the allocator and child calls, including a registration that changes
a later root and a population call that changes the cell base and dimensions.
The [native fixture](../../tests/menu_spatial_cell/caller.c) uses the real
CRT allocation and production registration, triangle emission and cell routines.
It checks both halves of a triangle in a two-by-two grid. Removing the last
root from the traversal fails the native check and changes the emulated
results. The original image scan found no direct call to the builder. The
[review](../../tracking/behavior/0x129d0.json) bounds coverage to these cases
and excludes fault recovery, allocator internals, capacity safety, serialization
and gameplay call coverage.

---

## 5. `Menu_DrawWidgetElement` (`0x00411960`, RVA `0x11960`)

### Binary Provenance & Signature
- **VA**: `0x00411960` (RVA `0x11960`)
- **Size**: `419` bytes (`0x00411960..0x00411B03`)
- **FPO**: `(419, 0, 2, 775)`
- **Instruction SHA-256**: `9e4645a1d5447aef588d80f7b27250287d69ae48a7149a9ffef8b4c4c4c0549e`
- **Calling Convention**: `__cdecl` (`void Menu_DrawWidgetElement(const void *element, GfxSpriteHandle *sprite_handle)`)

### Behavior & Data Layout
- Checks `element != NULL`; early returns on NULL.
- When `*(int32_t *)(elem + 0x00) != 0`, computes screen-space coordinates from signed 16-bit offsets `(sx, sy)` at `+0x04` and `+0x06`:
  - If `g_menuWidgetScaleMode != 0`:
    `y = (sy * g_menuWidgetScreenH) / 0x960 + (g_menuWidgetScreenH * g_menuWidgetCenterFlag) / 2;`
    `x = (sx * g_menuWidgetScreenW) / 0xC80 + (g_menuWidgetCenterFlag * g_menuWidgetScreenW) / 2;`
  - Otherwise:
    `y = (g_menuWidgetScreenH * g_menuWidgetCenterFlag) / 2 + sy;`
    `x = (g_menuWidgetCenterFlag * g_menuWidgetScreenW) / 2 + sx;`
  - Dispatches `Menu_DrawSpriteAlt(sprite_handle, x, y)` (`0x00411B10`).
- Checks text string pointer `text = *(const char **)(elem + 0x0E)`:
  - If non-NULL, computes text position `(x, y)` from signed 16-bit offsets `(tx, ty)` at `+0x12` and `+0x14` using the same scaling/centering logic.
  - Temporarily swaps `g_spriteRenderLookup` (`0x0063F2D8`) with `(uint32_t)g_pGameColorLookup` (`0x00525E64`).
  - Resolves font ID `font_id = g_menuWidgetFontTable[*(int16_t *)(elem + 0x16)]`.
  - Dispatches `Font_DrawText(text, font_id, x, y)` (`0x00456660`).
  - Restores original `g_spriteRenderLookup`.

---

## Reviewed triangle and cell writes

The [emitter](../../decomp/src/menu.c) sorts vertices by signed Z using
strict comparisons. It skips halves whose two Z coordinates are equal.
Each 24-byte record contains a signed 16-bit span and a 16-bit triangle
offset measured in words from the mesh base. Both fields truncate.
A difference of 65,536 becomes a stored zero, even though the emitter
took the positive path. The long edge is calculated again for the second
half. If the long-edge division fails while emitting the first half,
both coordinates and one slope can already be in memory.

The [emitter comparison](../../tests/menu_spatial_emit/contract.py)
uses all six vertex permutations, checks ordered accesses and models
signed 16.16 division on both sides. It also redirects the destination
and changes the polygon count during traversal. The
[native registration test](../../tests/menu_spatial_emit/caller.c) uses
the real [slope helper](windows_menu_div16.md#behavioral-review).
The [emitter review](../../tracking/behavior/0x12d70.json) covers one
recursive child with a tag of 99 and a skipped parent tagged 100.

The cell builder puts positive spans in the forward list and zero or
negative spans in the reverse list. It clears the reverse count before
either pointer and clears the forward count last. On a match, it sets
the first pointer if needed and increments the 16-bit count before
appending the node. A failed append can leave that count incremented.
For a positive span with a nonnegative left slope starting before the
cell, the left edge uses origin Z minus cell Z. With origin (4, −3),
unit slope and cell Z of zero, that gives X of 1.

The [cell comparison](../../tests/menu_spatial_cell/contract.py)
covers that signed difference, inclusive bounds, wrapped products, count
rollover, failed stores and changes to the list cursors. The
[native builder](../../tests/menu_spatial_cell/caller.c) assigns both
halves of one triangle to the first cell of a two-by-two grid. The
[cell review](../../tracking/behavior/0x12b50.json) excludes capacity
safety, allocation failure, file serialization and general track coverage.

## 6. `Menu_EmitSpatialTreeNodeTriangles` (`0x00412D70`, RVA `0x12D70`)

### Binary Provenance & Signature
- **VA**: `0x00412D70` (RVA `0x12D70`)
- **Size**: `585` bytes (`0x00412D70..0x00412FB9`)
- **FPO**: `(585, 2, 5, 5153)`
- **Instruction SHA-256**: `643b2b1b8c4766af412d425265b36fc5e8f51d5044b117aa88a612b60ab2e626`
- **Calling Convention**: `__cdecl` (`void Menu_EmitSpatialTreeNodeTriangles(int32_t mesh_addr, int32_t offset_x, int32_t offset_y, int32_t offset_z, void *owner_node)`)

### Behavior & Data Layout
- Reads vertex count `vert_count = *(int32_t *)(mesh + 0)` and triangle count `tri_count = *(int32_t *)(mesh + 4)`.
- Vertex array starts at `mesh + 8` (12 bytes per vertex: `x, y, z` as `int32_t`).
- Triangle records start at `mesh + 8 + vert_count * 12` (44 bytes = `0x2C` per triangle: 3 vertex indices at `+4, +8, +12`).
- For each triangle:
  - Sorts 3 vertices `v_top, v_mid, v_bot` in ascending Z order (`v[2]`).
  - Emits upper half-triangle if `v_top[2] != v_mid[2]`:
    - `out[0] = v_top[0] + offset_x`, `out[1] = v_top[2] + offset_z`
    - Slopes `Menu_Div16(v_mid[0] - v_top[0], v_mid[2] - v_top[2])` and `Menu_Div16(v_bot[0] - v_top[0], v_bot[2] - v_top[2])` ordered into `out[2] <= out[3]`
    - `((int16_t *)out)[8] = (int16_t)(v_mid[2] - v_top[2])` (positive `dy`)
    - `((int16_t *)out)[9] = (int16_t)((tri_ptr - mesh) >> 2)`
    - `out[5] = (int32_t)owner_node`
    - Advances `g_menuSpatialGridNodesCur += 6`.
  - Emits lower half-triangle if `v_mid[2] != v_bot[2]`:
    - `out[0] = v_bot[0] + offset_x`, `out[1] = v_bot[2] + offset_z`
    - Slopes `Menu_Div16(v_bot[0] - v_mid[0], v_bot[2] - v_mid[2])` and `Menu_Div16(v_bot[0] - v_top[0], v_bot[2] - v_top[2])` ordered into `out[2] >= out[3]`
    - `((int16_t *)out)[8] = (int16_t)(v_mid[2] - v_bot[2])` (negative `dy`)
    - `((int16_t *)out)[9] = (int16_t)((tri_ptr - mesh) >> 2)`
    - `out[5] = (int32_t)owner_node`
    - Advances `g_menuSpatialGridNodesCur += 6`.

---

## 7. `Menu_PopulateSpatialGridCell` (`0x00412B50`, RVA `0x12B50`)

### Binary Provenance & Signature
- **VA**: `0x00412B50` (RVA `0x12B50`)
- **Size**: `477` bytes (`0x00412B50..0x00412D2D`)
- **FPO**: `(477, 1, 3, 5156)`
- **Instruction SHA-256**: `2b6ea933d59ff0c297a3073c8ee3a9be91d38ae1cf770d3d7d940164eadc8039`
- **Calling Convention**: `__cdecl` (`void Menu_PopulateSpatialGridCell(int32_t *cell, int32_t x, int32_t y)`)

### Behavior & Data Layout
- Clears cell fields in order, starting with `((int16_t *)cell)[4] = 0` (count A), then `cell[0] = 0`, `cell[1] = 0`, and `((int16_t *)cell)[5] = 0` (count B).
- Scans `node` in `[g_menuSpatialGridNodes, g_menuSpatialGridNodesCur)` (step by 6 dwords):
  - If `dy16 = ((int16_t *)node)[8] > 0`: tests upper half-triangle bounds against `[x, x + g_menuSpatialGridCellW]` and `[y, y + g_menuSpatialGridCellH]`. When overlapping, initializes `cell[0] = g_menuSpatialGridPtrsBCur` on first match, increments `((int16_t *)cell)[5]`, appends `node` pointer to `*g_menuSpatialGridPtrsBCur++`.
  - If `dy16 <= 0`: tests lower half-triangle bounds against `[x, x + g_menuSpatialGridCellW]` and `[y, y + g_menuSpatialGridCellH]`. When overlapping, initializes `cell[1] = g_menuSpatialGridPtrsACur` on first match, increments `((int16_t *)cell)[4]`, appends `node` pointer to `*g_menuSpatialGridPtrsACur++`.

---

## 8. `Menu_SaveSpatialGrid` (`0x004127C0`, RVA `0x127C0`)

### Binary Provenance & Signature
- **VA**: `0x004127C0` (RVA `0x127C0`)
- **Size**: `524` bytes (`0x004127C0..0x004129CC`)
- **FPO**: `(524, 3, 2, 5127)`
- **Instruction SHA-256**: `67a3e8a810105adb3413c7f45ec50965077f635c9128ad3b5bfb917f99988049`
- **Calling Convention**: `__cdecl` (`int32_t Menu_SaveSpatialGrid(const char *filename, int32_t base_offset)`)

### Behavior & Data Layout
- Allocates serialization buffer `buf = (int32_t *)malloc(0x1E8480)` (`2,000,000` bytes).
- Computes element counts:
  - `node_count = (g_menuSpatialGridNodesCur - g_menuSpatialGridNodes) / 6`
  - `count_a = g_menuSpatialGridPtrsACur - g_menuSpatialGridPtrsA`
  - `count_b = g_menuSpatialGridPtrsBCur - g_menuSpatialGridPtrsB`
- Writes 9-dword header: width, height, cell height, cell width, cols, rows, node count, count A, count B.
- Serializes cell records (`cols * rows * 3` dwords), node records (`node_count * 6` dwords), and pointer arrays (`count_a` + `count_b` dwords).
- Converts absolute pointers back into relative base offsets:
  - `cell[0] -= g_menuSpatialGridPtrsB`, `cell[1] -= g_menuSpatialGridPtrsA`
  - `node[5] -= base_offset`
  - `ptr[i] -= g_menuSpatialGridNodes`
- Writes the serialized stream via `File_Write(filename, buf, total_bytes)` (`0x00457590`).
- Frees `buf` and returns `1`.

### Behavioral review of the serializer

The [C serializer](../../decomp/src/menu.c) writes the nine-word header and
copies the cells, triangle records, A list and B list before changing any
offsets in the copy. It rebases cell words against B and A in that order,
including zero pointers. It subtracts the supplied base from each triangle
owner and the live node base from each list word. The output size comes from
the rebase pass. Both cell loops read the live grid dimensions. The two list
copies use separate positive counts, while the last pass uses their wrapped
signed sum. A negative count in one list can shorten the written file.

The 2,000,000-byte allocation is unchecked. A null result faults on the
first header store. After the file writer returns, the serializer frees the
buffer and returns one even if the writer reported an open or short-write
error. The [differential comparison](../../tests/menu_spatial_save/contract.py)
checks the serialized bytes, call and memory-access order, wrapped products,
changing cell dimensions and partial copies at guard pages. Its file and
allocator responses are controlled. The [native caller](../../tests/menu_spatial_save/caller.c)
builds a two-by-two grid from one triangle, checks every file word and tests
a failed open. Reversing the owner offset fails the file check.
The [review](../../tracking/behavior/0x127c0.json) records the covered cases.
The authenticated code scan found no direct call to the serializer. These
controls cover the file format and its write path, with capacity, malformed
grids and gameplay coverage outside their scope.

---

## Verification

All eight routines compile cleanly in the Windows validation DLL (`build/decomp/windows/mem_validation.dll`) and pass 25 differential emulation trials each in `tools/verify_menu.py` against `IGN_WIN.EXE`.

## Complete Windows comparison

The grid loader's original caller at VA `0x418ce6` is in the stage-three
race loader. The native symbolic implementation keeps the header writes
in order, rereads the live cell dimensions, and performs the three
relocation passes on the loaded storage. The grid builder keeps the
signed divisions and all four allocation-failure exits, without adding
cleanup on those exits. It registers the non-null roots and then populates
cells in the original order. The prior pinned C build emits 299 and 391 bytes. The revised complete
owner reproduces the 302-byte loader and the 373-byte builder after
verifying their relocations.

The original prologues are 11 and 12 bytes, and both save four registers.
The loader has one local DWORD. Production link verification checks the
two-byte gap after the loader and the 11-byte gap after the builder.

The same rebuild renumbers eight private binary64 literals. Their
original operands and full initializers bind the new names as follows.

| VC++ 4.2 symbol | Original VA |
| --- | --- |
| `$T28431` | `0x479110` |
| `$T28433` | `0x479128` |
| `$T28432` | `0x479140` |
| `$T28604` | `0x479278` |
| `$T28606` | `0x479280` |
| `$T28554` | `0x4793a8` |
| `$T28555` | `0x4793c0` |
| `$T28469` | `0x479200` |

## Serialization and grid construction span

The authenticated PE decodes completely at RVAs `0x127c0`, `0x12b50`,
and `0x12d70`. Ghidra identifies the target but has no function objects
for these three entries. The decoded original builder calls cell
population at VA `0x412b20`, and the registration routine calls triangle
emission at VA `0x412d5d`. The inventoried code scan found no direct
serializer call.

The previous pinned C bodies emitted 544, 503, and 484 bytes. The symbolic
bodies reproduce the 524-byte serializer, 477-byte cell population
routine, and 585-byte triangle emitter. They retain the native
copy-before-rebase sequence, signed fixed-point cell tests, vertex
sort, and partial node publications. The decoded unwind boundaries
agree with the original FPO records. Their prologues are seven, 36, and
33 bytes, and each saves four registers.

The production check covers the complete original relative entry order
from the grid loader through the raycast, including seven gaps with 37
original INT3 bytes. All eight routines match separately after relocation.
Their combined span is 3,342 bytes, including padding. Absolute address
placement and executable equality remain open.

The revised complete owner's compiled binary64 initializers retain
the eight existing original bindings under new private symbols.

| VC++ 4.2 symbol | Original VA |
| --- | --- |
| `$T28358` | `0x479110` |
| `$T28360` | `0x479128` |
| `$T28359` | `0x479140` |
| `$T28531` | `0x479278` |
| `$T28533` | `0x479280` |
| `$T28481` | `0x4793a8` |
| `$T28482` | `0x4793c0` |
| `$T28396` | `0x479200` |
