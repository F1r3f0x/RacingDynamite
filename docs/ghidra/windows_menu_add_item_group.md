# Windows Menu: Menu_AddItemGroup (0x00401A50)

## Binary Provenance

- **Executable**: `Ignition/Ignition/IGN_WIN.EXE`
- **SHA-256**: `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`
- **Virtual Address**: `0x00401A50`
- **Relative Virtual Address (RVA)**: `0x1A50`
- **Byte Size**: `1078` bytes
- **FPO Record**: `(1078, 5, 2, 5145)` -> 1078 bytes, 5 locals (20 bytes), 2 parameters (8 bytes), 4 saved registers (`ebx`, `esi`, `edi`, `ebp`), flags 5145
- **SHA-256 Digest**: `efc03a4d902daec3bea395f62ad10149f168abcac7dbe9d2addb32f03c84f494`
- **Fidelity**: `EXACT`

## Architecture & Subsystem Role

`Menu_AddItemGroup` (`0x00401A50`) is the orchestrator for registering animated menu item groups and obstacle models into `g_menuGroups` (`0x0047C044`).
Called during menu scene setup (e.g. at `0x004200C5`), it integrates all helper routines across the menu group pipeline:
- `Menu_CountGroupItems` (`0x00401E90`)
- `Menu_CountMatchingTriangles` (`0x004020E0`)
- `Menu_CollectMatchingTriangles` (`0x00402050`)
- Standard CRT memory management (`malloc` / `free`)

### Behavior
1. Expands outer group array `g_menuGroups` by allocating `(g_menuGroupCount + 1) * sizeof(MenuItemGroup *)`, copying existing group pointers, and freeing the superseded array.
2. Allocates a new 24-byte `MenuItemGroup` and registers it at `g_menuGroups[g_menuGroupCount]`.
3. Calls `Menu_CountGroupItems(msh_data)` to determine group capacity `count`.
4. Allocates group sub-buffers:
   - `group->items`: array of pointer lists (`count * sizeof(void *)` bytes)
   - `group->coords`: array of (x, y) coordinate pairs (`count * 8` bytes)
   - `group->layers`: array of layer depths (`count * sizeof(int32_t)` bytes)
   - Initializes `group->count = 0`, `group->current_index = 1`, `group->prev_index = 0`.
5. Iterates through the polygon stream in `msh_data` (stride 44 bytes), stopping when low byte tag `< 0x11` or `== 0x14`:
   - Quantizes vertex 0 coordinates and layer depth:
     - `coords[i * 2] = poly[4] & ~0x3FFF`
     - `coords[i * 2 + 1] = poly[5] & ~0x3FFF`
     - `layers[i] = poly[10] & ~0xFFFF`
   - Increments `group->count`.
6. Guard: if `group->count <= 0`, exits immediately without incrementing `g_menuGroupCount`.
7. For each item `item_idx` from `0` to `group->count - 1`:
   - Checks if coordinates and layer match any preceding item `0 .. item_idx - 1` in the group.
   - Pass 1 (when not duplicate): scans catalog `g_menuModelEntries` (`0x0063C5C0`, terminated by `-1`), calling `Menu_CountMatchingTriangles` on matching entries (`entry->msh_data != NULL && entry->filter_tag == filter_tag`) within bounds `[x_min, x_min + 0x4000]`, `[y_min, y_min + 0x4000]`.
   - Allocates polygon pointer buffer: `malloc(((total_size >> 2) * 4) + 8)`.
   - Pass 2 (when not duplicate): scans catalog `g_menuModelEntries` again, collecting matching polygon pointers via `Menu_CollectMatchingTriangles`.
   - Places trailing `NULL` sentinel at returned output pointer.
8. Increments `g_menuGroupCount` (`0x0047C048`).

### Signature

```c
void Menu_AddItemGroup(const int32_t *msh_data, int32_t filter_tag);
```

### Parameters & Calling Convention
- Calling convention: `__cdecl`
- Parameters:
  - `msh_data`: model definition stream defining items and initial geometry
  - `filter_tag`: filter ID matched against `entry->filter_tag` in model catalog
- Return value: none (`void`)

### Data Structures & Globals

```c
typedef struct MenuModelEntry {
    int32_t field_0;
    const int32_t *msh_data; /* offset 0x04 */
    int32_t filter_tag;      /* offset 0x08 */
} MenuModelEntry;
```

| Address | Type | Name | Description |
|---|---|---|---|
| `0x0047C044` | `MenuItemGroup ** volatile` | `g_menuGroups` | Array of active menu group pointers |
| `0x0047C048` | `volatile int32_t` | `g_menuGroupCount` | Active menu group count |
| `0x0063C5C0` | `MenuModelEntry ** volatile` | `g_menuModelEntries` | Null-or-(-1)-terminated model catalog |

## Active group during construction

After allocating each of the three group buffers, the original reloads the
published table and count and stores the returned pointer in the selected
group. The stores are at VAs 0x401AFB, 0x401B17 and 0x401B31. The polygon
loop addresses the destination coordinates and layers by polygon index.
It fetches the group separately for each component and again for the
count increment at 0x401C1A.

The duplicate scans compare layers before accessing the coordinate pairs.
Each accepted model reloads the current group's bounds for the count or
collection call. Both catalog walks stop at the minus-one sentinel or a
byte offset of 0x61A80 (100,000 slots). After allocating an item's output,
the original publishes the pointer, reloads it through the group and
performs the second duplicate scan. The final group-count increment runs
only after at least one item completes. These accesses are expressed in
the complete menu C owner. The compiled instruction schedule still differs.

The original has 21 absolute operands for the group table and 22 for its
count. The complete VC4.2 build has 22 and 23 respectively, up from four
and five. Its 1,113 bytes still differ from the original 1,078-byte extent.
A paired Wine run used the real game allocator and triangle helpers for
192 mesh cases, comparing 230 constructed groups and 646 selected triangle
pointers by their position in the input mesh. The boundary case supplied
matching models in slots 99,999 and 100,000. Only the former contributed.
In a separate 48-case emulator fixture, publishing a replacement group
during buffer allocation or changing its bounds in the counting callback
distinguished the rebuilt routine from its predecessor in 24 cases. All
48 rebuilt group states and observed child-call arguments agreed with
the original in that fixture.

## Native instruction and frame recovery

A read-only, identity-first Ghidra inspection and the authenticated PE
agree on the 1,078-byte extent and direct call at 0x4200C5. The original
reads both mesh header words before testing the polygon count. Both catalog
passes load y and x for the upper bounds, then reread y and x for the lower
bounds. They fetch the active layer and model pointer after those reads.
Duplicate checks step through the previous layers and continue after
marking a duplicate.

The best complete-owner C trial with repeated coordinate loads still
produced 1,090 bytes and a 24-byte frame. Symbolic inline assembly retains
the two distinct catalog passes, their reload order, the unchecked bounds,
and the native five-word local frame. The group and model offsets refer to
their existing types. All 1,078 bytes match after verified relocations.

The original FPO row describes a 25-byte prologue, five DWORD locals,
two argument words and four saved registers. The menu-frame gate checks
these fields against the matching body and the original debug overlay.
The production linker binds the fields in its COFF copy and checks the
linked entry RVAs and INT3 gaps through Menu_UpdateItemGroups.

The complete owner renumbers eight private binary64 labels. The four already
matching callers retain identical code and zero-addend DIR32 sites. The
unchanged read-only section offsets and full eight-byte values agree before
and after the edit and with the original operands.

| Source caller RVA | New COFF labels | Original VAs |
|---|---|---|
| 0x3DF0 | `$T28499`, `$T28501` | 0x479110, 0x479128 |
| 0x4380 | `$T28500` | 0x479140 |
| 0xC520 | `$T28722`, `$T28723` | 0x479278, 0x479280 |
| 0x115B0 | `$T28672`, `$T28673` | 0x4793A8, 0x4793C0 |

The centisecond value for the differing page-frame routine keeps the same
read-only section offset (400) and binary64 value. The old and new owners
refer to it as `$T28565` and `$T28547` respectively. Two original FADD sites
at 0x40ABBF and 0x40AD56 still identify 0x479200. The CDP check verifies that
cell and the notification zero at 0x479140.
