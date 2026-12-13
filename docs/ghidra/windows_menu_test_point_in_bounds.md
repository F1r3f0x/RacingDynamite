# Windows Menu: Menu_TestPointInBounds (0x00402210)

## Binary Provenance

- **Executable**: `Ignition/Ignition/IGN_WIN.EXE`
- **SHA-256**: `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`
- **Virtual Address**: `0x00402210`
- **Relative Virtual Address (RVA)**: `0x2210`
- **Byte Size**: `64` bytes
- **FPO Record**: `(64, 0, 8, 0)` -> 64 bytes, 0 locals, 8 parameters (32 bytes), flags 0
- **SHA-256 Digest**: `5844395130c4720155e2cce9d7fd62d6a80cdcd27a0e8ba56e5761d7224b6e75`
- **Fidelity**: `EXACT`

## Architecture & Subsystem Role

`Menu_TestPointInBounds` (`0x00402210`) is a leaf geometric test helper used by `Menu_TestTriangleInBounds` (`0x00402170`) during menu item group setup (`Menu_AddItemGroup` @ `0x00401A50`).
It evaluates whether a given 2D vertex `(x, y)` on a specified depth layer matches a target layer and falls within a 2D inclusive axis-aligned bounding box `[x_min, x_max] x [y_min, y_max]`.

### Behavior
1. Layer check: if `layer != target_layer`, returns `0` immediately.
2. X bounds check: if `x < x_min` or `x > x_max`, returns `0`.
3. Y bounds check: if `y < y_min` or `y > y_max`, returns `0`.
4. If all tests pass, returns `1`.

### Signature

```c
int32_t Menu_TestPointInBounds(
    int32_t layer,
    int32_t x,
    int32_t y,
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
  - `layer`: layer depth value of the candidate point
  - `x`: X coordinate of the candidate point
  - `y`: Y coordinate of the candidate point
  - `target_layer`: required layer depth value
  - `x_min`: inclusive minimum X bound
  - `y_min`: inclusive minimum Y bound
  - `x_max`: inclusive maximum X bound
  - `y_max`: inclusive maximum Y bound
- Return value: `1` if the point matches the target layer and lies within the inclusive bounding box; `0` otherwise.
