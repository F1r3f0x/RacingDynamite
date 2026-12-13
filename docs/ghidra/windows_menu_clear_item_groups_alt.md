# Windows Menu: Menu_ClearItemGroupsAlt (0x00401950)

## Binary Provenance

- **Executable**: `Ignition/Ignition/IGN_WIN.EXE`
- **SHA-256**: `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`
- **Virtual Address**: `0x00401950`
- **Relative Virtual Address (RVA)**: `0x1950`
- **Byte Size**: `243` bytes
- **FPO Record**: `(243, 0, 0, 5131)` -> 243 bytes, 0 locals, 0 parameters, 4 saved registers (`ebx`, `esi`, `edi`, `ebp`), flags 5131
- **SHA-256 Digest**: `f497d4ad1e65df881d3854735723307335084360a10d879d1e5d0822c12a8d2d`
- **Fidelity**: `EXACT`

## Architecture & Subsystem Role

`Menu_ClearItemGroupsAlt` (`0x00401950`) is an identical duplicate instance of `Menu_ClearItemGroups` (`0x00401850`), called at `0x00420942` during menu teardown/reinitialization in the original MSVC compilation.
Both instances perform identical operations on the global group array `g_menuGroups` (`0x0047C044`) and count `g_menuGroupCount` (`0x0047C048`):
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

### Signature

```c
void Menu_ClearItemGroupsAlt(void);
```

### Parameters & Calling Convention
- Calling convention: `__cdecl`
- Parameters: `void`
- Return value: `void`

### Global Dependencies

| Address | Type | Name | Description |
|---|---|---|---|
| `0x0047C044` | `MenuItemGroup ** volatile` | `g_menuGroups` | Pointer to dynamically allocated array of group pointers |
| `0x0047C048` | `volatile int32_t` | `g_menuGroupCount` | Number of active menu item groups |
