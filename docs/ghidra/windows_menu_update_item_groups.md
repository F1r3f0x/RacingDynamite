# Windows Menu: Menu_UpdateItemGroups (0x00401F00)

## Binary Provenance

- **Executable**: `Ignition/Ignition/IGN_WIN.EXE`
- **SHA-256**: `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`
- **Virtual Address**: `0x00401F00`
- **Relative Virtual Address (RVA)**: `0x1F00`
- **Byte Size**: `333` bytes
- **FPO Record**: `(333, 5, 0, 5142)` -> 333 bytes, 5 locals (20 bytes), 0 parameters, 4 saved registers (`ebx`, `esi`, `edi`, `ebp`), flags 5142
- **SHA-256 Digest**: `3bf68682a703179bceef27b89f0fbd7cf1c0a07c67bc6030f580dac142ecbb11`
- **Fidelity**: `EXACT`

## Architecture & Subsystem Role

`Menu_UpdateItemGroups` (`0x00401F00`) is the per-frame animation and position updater for menu item groups (`g_menuGroups` @ `0x0047C044`, `g_menuGroupCount` @ `0x0047C048`).
Invoked during menu frame processing (e.g. from `0x00434252`), it traverses every active group and animates its constituent items along defined coordinate and layer paths.

### Behavior
1. Checks `g_menuGroupCount`. If `<= 0`, returns immediately.
2. For each group `g` from `0` to `g_menuGroupCount - 1`:
   - Retrieves `group = g_menuGroups[g]`.
   - If `group->count > 0`:
     - For each item `item_idx` from `0` to `group->count - 1`:
       - Computes previous step: `prev_step = (group->prev_index + item_idx) % group->count`.
       - Computes current step: `curr_step = (group->current_index + item_idx) % group->count`.
       - Retrieves layer delta: `d_layer = group->layers[curr_step] - group->layers[prev_step]`.
       - Retrieves coordinate deltas:
         - `dx = group->coords[curr_step * 2] - group->coords[prev_step * 2]`
         - `dy = group->coords[curr_step * 2 + 1] - group->coords[prev_step * 2 + 1]`
       - Traverses null-terminated triangle pointer list at `group->items[item_idx]`:
         - For each polygon `poly`:
           - Updates layer: `poly[10] += d_layer` (offset `0x28`)
           - Updates vertex 0: `poly[4] += dx` (offset `0x10`), `poly[5] += dy` (offset `0x14`)
           - Updates vertex 1: `poly[6] += dx` (offset `0x18`), `poly[7] += dy` (offset `0x1c`)
           - Updates vertex 2: `poly[8] += dx` (offset `0x20`), `poly[9] += dy` (offset `0x24`)
   - Advances animation indices:
     - `group->prev_index = group->current_index`
     - `group->current_index++`

### Signature

```c
void Menu_UpdateItemGroups(void);
```

### Parameters & Calling Convention
- Calling convention: `__cdecl`
- Parameters: none (`void`)
- Return value: none (`void`)
- Globals:
  - `g_menuGroups` (`0x0047C044`, read)
  - `g_menuGroupCount` (`0x0047C048`, read)

## Native update schedule

The identity-first Ghidra read covers 110 instructions and the direct call at
0x434252 in the routine at 0x434190. The original reloads the group table on
every item and reloads the live item count at the loop boundary. Its two
signed divides use the same current count. It updates the layer first, then
the three x coordinates and then the three y coordinates. Each coordinate
write reloads the triangle pointer from the same slot. An aliased write can
therefore change the destination of the next write. The final index copy and
increment use separate table reads, and the outer comparison rereads the
global group count.

Whole-owner C trials with explicit loop reloads and volatile triangle slots
produced 350, 404 and 386 bytes. The symbolic inline implementation keeps
the native access order, both signed divides and the 20-byte frame. The
complete 333-byte body matches after resolving the original data operands.
The FPO check authenticates the 22-byte prologue, five local words and four
saved registers. The linked placement check covers the four immediately
following triangle helpers and their original INT3 gaps.

The complete menu owner renumbers eight private binary64 labels. The four
matching consumers retain identical code and zero-addend DIR32 sites. The
compiled read-only offsets and values agree across both builds and with
the authenticated original cells. The page-frame centisecond cell retains
the same offset, value and original FADD sites as documented in the
[item group evidence](windows_menu_add_item_group.md).

| Consumer RVA | Revised labels | Original VAs |
|---|---|---|
| 0x3DF0 | `$T28481`, `$T28483` | 0x479110, 0x479128 |
| 0x4380 | `$T28482` | 0x479140 |
| 0x9FB0 | `$T28529` | 0x479200 |
| 0xC520 | `$T28704`, `$T28705` | 0x479278, 0x479280 |
| 0x115B0 | `$T28654`, `$T28655` | 0x4793A8, 0x4793C0 |
