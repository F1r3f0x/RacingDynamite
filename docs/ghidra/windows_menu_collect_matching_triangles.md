# Windows Menu: Menu_CollectMatchingTriangles (0x00402050)

## Binary Provenance

- **Executable**: `Ignition/Ignition/IGN_WIN.EXE`
- **SHA-256**: `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`
- **Virtual Address**: `0x00402050`
- **Relative Virtual Address (RVA)**: `0x2050`
- **Byte Size**: `135` bytes
- **FPO Record**: `(135, 1, 7, 5142)` -> 135 bytes, 1 local (4 bytes), 7 parameters (28 bytes), 4 saved registers (`ebx`, `esi`, `edi`, `ebp`), flags 5142
- **SHA-256 Digest**: `e16577d4183bdcbb81d8f1d8e249d53fc60049c8facef763b163cf943adc6553`
- **Fidelity**: `EXACT`

## Architecture & Subsystem Role

`Menu_CollectMatchingTriangles` (`0x00402050`) is the collection phase (Pass 2) of the menu / obstacle item matching pipeline (`Menu_AddItemGroup` @ `0x00401A50`).
Following the byte size calculation performed by `Menu_CountMatchingTriangles` (`0x004020E0`) and buffer allocation (`malloc`), `Menu_CollectMatchingTriangles` iterates through the model polygon stream (`msh_data`), tests each valid polygon with `Menu_TestTriangleInBounds` (`0x00402170`), and stores the address of each matching polygon into `out_ptrs`, advancing the pointer by 4 bytes.
Upon return in `Menu_AddItemGroup`, the caller places a trailing `NULL` at the returned pointer.

### Behavior
1. Reads `total = msh_data[1]`. If `total <= 0`, returns the input pointer `out_ptrs` unchanged.
2. Locates polygon records at `msh_data + msh_data[0] * 3 + 2`.
3. For each polygon (stride 44 bytes = 11 words):
   - Reads low byte tag: `tag = *poly & 0xFF`.
   - If `tag < 0x11` or `tag == 0x14`, scanning terminates immediately and the current `out_ptrs` is returned.
   - Calls `Menu_TestTriangleInBounds(poly, target_layer, x_min, y_min, x_max, y_max)`.
   - If `1`, stores `poly` into `*out_ptrs` and advances `out_ptrs++`.
4. Returns the updated output pointer `out_ptrs` in `EAX`.

### Signature

```c
const int32_t **Menu_CollectMatchingTriangles(
    const int32_t **out_ptrs,
    const int32_t *msh_data,
    int32_t target_layer,
    int32_t x_min,
    int32_t y_min,
    int32_t x_max,
    int32_t y_max
);
```

### Parameters & Calling Convention
- Calling convention: `__cdecl`
- Parameters:
  - `out_ptrs`: destination pointer array buffer
  - `msh_data`: model/mesh definition stream
  - `target_layer`: required layer depth value
  - `x_min`: inclusive minimum X bound
  - `y_min`: inclusive minimum Y bound
  - `x_max`: inclusive maximum X bound
  - `y_max`: inclusive maximum Y bound
- Return value: updated output pointer `out_ptrs`
