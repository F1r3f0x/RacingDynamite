# Windows Menu: Menu_ClearItemGroups (0x00401850)

## Binary Provenance

- **Executable**: `Ignition/Ignition/IGN_WIN.EXE`
- **SHA-256**: `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`
- **Virtual Address**: `0x00401850`
- **Relative Virtual Address (RVA)**: `0x1850`
- **Byte Size**: `243` bytes
- **FPO Record**: `(243, 0, 0, 5131)` -> 243 bytes, 0 locals, 0 parameters, 4 saved registers (`ebx`, `esi`, `edi`, `ebp`), flags 5131
- **SHA-256 Digest**: `7a9f4818dbe039cf216b416123b67b48cd445c6f9a87df90ea8a097d3c31188c`
- **Fidelity**: `EXACT`

## Architecture & Subsystem Role

`Menu_ClearItemGroups` (`0x00401850`) teardown routine releases the active menu item group array `g_menuGroups` and resets `g_menuGroupCount`.
It handles:
1. Null/empty guard check: if `g_menuGroupCount == 0` or `g_menuGroups == NULL`, resets count to 0 and exits.
2. Iterates across all `g_menuGroupCount` group structures:
   - For each group `g_menuGroups[i]`:
     - Loops across `group->count` sub-items:
       - Frees non-null sub-item data allocations: `free(group->items[j])`.
     - Frees coordinate buffer `group->coords` (`group + 0x0C`).
     - Frees layer depth buffer `group->layers` (`group + 0x10`).
     - Frees the group structure itself: `free(group)`.
3. Frees the outer group pointer array: `free(g_menuGroups)`.
4. Resets `g_menuGroups = NULL` and `g_menuGroupCount = 0`.

Note: Identical duplicate code exists at `0x00401950` (`f497d4ad1e65df881d3854735723307335084360a10d879d1e5d0822c12a8d2d`), resulting from duplicate static linkage or header inline expansion in the original MSVC build.

### Signature

```c
void Menu_ClearItemGroups(void);
```

### Parameters & Calling Convention
- Calling convention: `__cdecl`
- Parameters: `void`

### Data Structures

```c
typedef struct MenuItemGroup {
    int32_t count;          /* offset 0x00: number of sub-items */
    int32_t current_index;  /* offset 0x04 */
    int32_t prev_index;     /* offset 0x08 */
    void *coords;           /* offset 0x0C: (x, y) coordinate pairs */
    void *layers;           /* offset 0x10: layer depth indices */
    void **items;           /* offset 0x14: array of sub-item pointers */
} MenuItemGroup;
```

### Global Dependencies

| Address | Type | Name | Description |
|---|---|---|---|
| `0x0047C044` | `MenuItemGroup ** volatile` | `g_menuGroups` | Pointer to dynamically allocated array of group pointers |
| `0x0047C048` | `volatile int32_t` | `g_menuGroupCount` | Number of active menu item groups |

## Complete VC4.2 instruction comparison

The two original entries reload the volatile group table before reading the
group count, testing each item, fetching a non-null item for release, and
obtaining the coordinate, layer and group pointers. In the first entry,
0x401889 reads the group's count and 0x40189A tests the indexed item.
The outer table guard has already run at this point. Neither access has
an intervening null check for the group or its items table. A non-null
item is fetched again at 0x4018AB before the call to free. The individual
items table itself is left allocated. A zero group count preserves the
outer table pointer. A negative count with a non-null table reaches the
outer release directly. The alternate entry repeats this sequence at
addresses 0x100 bytes higher.

Ordinary C pointer expressions through the volatile global retain these
loads. Separate locals hold a buffer allocation and the final group to
release. Each complete 243-byte function and its references match the
corresponding original after relocation.

Across 400 paired calls to the two entries, an emulated allocator observer
records 3,486 releases and 31,910 ordered accesses to the group fixtures
and published globals. The release order also agrees with the independent
walk of each fixture. A separate Wine run exercises the actual CRT heap,
malloc and free in each image for 256 cleanup cases. It compares the
returned group-table and count state, including zero and negative counts.
