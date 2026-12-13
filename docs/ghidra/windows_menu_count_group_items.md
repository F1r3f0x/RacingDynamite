# Windows Menu: Menu_CountGroupItems (0x00401E90)

## Binary Provenance

- **Executable**: `Ignition/Ignition/IGN_WIN.EXE`
- **SHA-256**: `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`
- **Virtual Address**: `0x00401E90`
- **Relative Virtual Address (RVA)**: `0x1E90`
- **Byte Size**: `110` bytes
- **FPO Record**: `(110, 0, 1, 525)` -> 110 bytes, 0 locals, 1 parameter (4 bytes), 2 saved registers (`ebx`, `esi`), flags 525
- **SHA-256 Digest**: `28442adb0e8b84aa9d459f2617121a03b0ea6158ada61db81852e0acc1e07450`
- **Fidelity**: `EXACT`

## Architecture & Subsystem Role

`Menu_CountGroupItems` (`0x00401E90`) is a helper for menu / obstacle item group construction (`Menu_AddItemGroup` @ `0x00401A50`).
It performs two key duties:
1. Resets the header state fields of the current menu item group slot (`g_menuGroups[g_menuGroupCount]`):
   - `group->count = 0`
   - `group->current_index = 1`
   - `group->prev_index = 0`
2. Reads the input model/mesh polygon definition stream `msh_data`:
   - `total = msh_data[1]` (total number of candidate records)
   - If `total <= 0`, immediately returns `0`.
   - Computes the starting record pointer at `msh_data + msh_data[0] * 3 + 2`.
   - Iterates through consecutive records of stride `0x2C` (44 bytes = 11 dwords):
     - Reads the low byte of the record header: `tag = *record & 0xFF`.
     - Valid tags must be `>= 0x11` (17) and `!= 0x14` (20). If `tag < 0x11` or `tag == 0x14`, scanning terminates.
     - Advances to next record (+44 bytes) and increments the eligible count.
   - Returns the eligible item count in `EAX` for subsequent buffer allocations (`items`, `coords`, `layers`).

### Signature

```c
int32_t Menu_CountGroupItems(const int32_t *msh_data);
```

### Parameters & Calling Convention
- Calling convention: `__cdecl`
- Parameters: `const int32_t *msh_data` (pointer to model/mesh data stream)
- Return value: `int32_t` (number of eligible consecutive items)

### Global Dependencies

| Address | Type | Name | Description |
|---|---|---|---|
| `0x0047C044` | `MenuItemGroup ** volatile` | `g_menuGroups` | Pointer to array of group pointers |
| `0x0047C048` | `volatile int32_t` | `g_menuGroupCount` | Current group index / count |
