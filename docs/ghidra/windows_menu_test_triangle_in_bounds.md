# Windows Menu: Menu_TestTriangleInBounds (0x00402170)

## Binary Provenance

- **Executable**: `Ignition/Ignition/IGN_WIN.EXE`
- **SHA-256**: `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`
- **Virtual Address**: `0x00402170`
- **Relative Virtual Address (RVA)**: `0x2170`
- **Byte Size**: `148` bytes
- **FPO Record**: `(148, 0, 6, 5132)` -> 148 bytes, 0 locals, 6 parameters (24 bytes), 4 saved registers (`ebx`, `esi`, `edi`, `ebp`), flags 5132
- **SHA-256 Digest**: `6296986a6ece4c874acccbbe48fb516275b5c65ba1c75010d16d7718c5b3b38b`
- **Fidelity**: `EXACT`

## Architecture & Subsystem Role

`Menu_TestTriangleInBounds` (`0x00402170`) is a geometric test helper used by `Menu_CountMatchingTriangles` (`0x004020E0`) and `Menu_CollectMatchingTriangles` (`0x00402050`) during menu item group setup (`Menu_AddItemGroup` @ `0x00401A50`).
It tests whether all three 2D vertices of a polygon record belong to the requested depth layer and lie within the inclusive 2D bounding box `[x_min, x_max] x [y_min, y_max]`.

### Polygon Record Layout (Stride 44 bytes / 11 32-bit words)
- `offset 0x10` (`poly[4]`): `v0.x`
- `offset 0x14` (`poly[5]`): `v0.y`
- `offset 0x18` (`poly[6]`): `v1.x`
- `offset 0x1C` (`poly[7]`): `v1.y`
- `offset 0x20` (`poly[8]`): `v2.x`
- `offset 0x24` (`poly[9]`): `v2.y`
- `offset 0x28` (`poly[10]`): `layer`

### Behavior
1. Calls `Menu_TestPointInBounds(poly[10], poly[4], poly[5], target_layer, x_min, y_min, x_max, y_max)`. If `0`, returns `0`.
2. Calls `Menu_TestPointInBounds(poly[10], poly[6], poly[7], target_layer, x_min, y_min, x_max, y_max)`. If `0`, returns `0`.
3. Calls `Menu_TestPointInBounds(poly[10], poly[8], poly[9], target_layer, x_min, y_min, x_max, y_max)`. If `0`, returns `0`.
4. Returns `1` if all three vertices pass.

### Signature

```c
int32_t Menu_TestTriangleInBounds(
    const int32_t *poly,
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
  - `poly`: pointer to 44-byte polygon record
  - `target_layer`: required layer depth value
  - `x_min`: inclusive minimum X bound
  - `y_min`: inclusive minimum Y bound
  - `x_max`: inclusive maximum X bound
  - `y_max`: inclusive maximum Y bound
- Return value: `1` if all three vertices lie in bounds on the matching layer; `0` otherwise.
