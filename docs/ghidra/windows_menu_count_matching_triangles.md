# Windows Menu: Menu_CountMatchingTriangles (0x004020E0)

## Binary Provenance

- **Executable**: `Ignition/Ignition/IGN_WIN.EXE`
- **SHA-256**: `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`
- **Virtual Address**: `0x004020E0`
- **Relative Virtual Address (RVA)**: `0x20E0`
- **Byte Size**: `133` bytes
- **FPO Record**: `(133, 1, 7, 5142)` -> 133 bytes, 1 local (4 bytes), 7 parameters (28 bytes), 4 saved registers (`ebx`, `esi`, `edi`, `ebp`), flags 5142
- **SHA-256 Digest**: `a7f2019d5bfde03443e7f30c168f531d3f3eb18c1d015b0427952cec52c20c3c`
- **Fidelity**: `EXACT`

## Architecture & Subsystem Role

`Menu_CountMatchingTriangles` (`0x004020E0`) is the measurement phase (Pass 1) of the menu / obstacle item matching pipeline (`Menu_AddItemGroup` @ `0x00401A50`).
It iterates through an input model polygon stream (`msh_data`), tests each valid polygon with `Menu_TestTriangleInBounds` (`0x00402170`), and for every match increments the byte counter by `4` (the size of a pointer).
The resulting total is used to allocate the array of item pointers via `malloc((total & ~3) + 8)`.

### Behavior
1. Reads `total = msh_data[1]`. If `total <= 0`, returns the input accumulator `count` unchanged.
2. Locates polygon records at `msh_data + msh_data[0] * 3 + 2`.
3. For each polygon (stride 44 bytes = 11 words):
   - Reads low byte tag: `tag = *poly & 0xFF`.
   - If `tag < 0x11` or `tag == 0x14`, scanning terminates immediately.
   - Calls `Menu_TestTriangleInBounds(poly, target_layer, x_min, y_min, x_max, y_max)`.
   - If `1`, adds `4` to `count`.
4. Returns the updated byte count `count` in `EAX`.

### Signature

```c
int32_t Menu_CountMatchingTriangles(
    int32_t count,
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
  - `count`: byte accumulator (incremented by 4 for each matching triangle)
  - `msh_data`: model/mesh definition stream
  - `target_layer`: required layer depth value
  - `x_min`: inclusive minimum X bound
  - `y_min`: inclusive minimum Y bound
  - `x_max`: inclusive maximum X bound
  - `y_max`: inclusive maximum Y bound
- Return value: updated byte count `count`
