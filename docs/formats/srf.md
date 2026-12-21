# Ignition (1997) `.SRF` Surface & Collision Format

## Overview

`.SRF` files (`LEVELS/<TRACK>/<TRACK>.SRF`) store the precomputed 2D spatial collision grid and projected half-triangle records used for track surface raycasting and elevation queries. In `IGN_WIN.EXE` (`decomp/modules.json`), `.SRF` loading, serialization, and raycasting live in [`decomp/src/menu.c`](../../decomp/src/menu.c) and [`decomp/include/menu_spatial_raycast.h`](../../decomp/include/menu_spatial_raycast.h) (`decomp/src/surface.c` is the DirectDraw surface module, while `decomp/include/getsurf.h` and `decomp/src/getsurf.c` are unlinked DOS reference files):

* **`Menu_LoadSpatialGrid` (VA `0x00412670`):** Called during race load stage 3 in [`decomp/src/race.c`](../../decomp/src/race.c#L2608) with `g_lisaSpatialObjects`.
* **`Menu_SaveSpatialGrid` (VA `0x004127C0`) & `Menu_BuildSpatialGrid` (VA `0x004129D0`):** Precomputation routines retained in `IGN_WIN.EXE`. (`Race_InitSceneAndCars` at VA `0x0041B470` still formats `"LEVELS\\%s%s.SRF"` into an unused local buffer left over from pre-baked `.SRF` generation.)
* **`Menu_RaycastSpatialGrid` (VA `0x00412FC0`):** Queries the loaded spatial grid and publishes the 64-byte `MenuSpatialRaycastResult` (VA `0x004C53E0`).

For verified Windows behavioral details of the spatial grid builder, raycast selection, and triangle height evaluation, see:

* [Spatial index construction](../ghidra/windows_menu_spatial_grid.md)
* [Finding a surface](../ghidra/windows_menu_spatial_raycast_state.md)
* [Spatial slopes](../ghidra/windows_menu_div16.md) and [triangle height](../ghidra/windows_menu_spatial_height_state.md)

---

## 1. Header Structure (36 bytes = `9 × int32_t`)

| Offset | Type | Field | Typical Value | Description |
| :--- | :--- | :--- | :--- | :--- |
| `0x00` | `int32_t` | `grid_cells_x` | `200` | Grid cells along X axis. |
| `0x04` | `int32_t` | `grid_cells_z` | `200` | Grid cells along Z axis. |
| `0x08` | `int32_t` | `cell_size_z` | `512` | World dimension of one grid cell in Z. |
| `0x0C` | `int32_t` | `cell_size_x` | `512` | World dimension of one grid cell in X. |
| `0x10` | `int32_t` | `grid_stride_x` | `101` | Spatial index grid dimension X. |
| `0x14` | `int32_t` | `grid_stride_z` | `101` | Spatial index grid dimension Z. |
| `0x18` | `int32_t` | `triangle_count` | Level-dependent | Number of 24-byte `SrfTriangle` records. |
| `0x1C` | `int32_t` | `table1_count` | Level-dependent | Primary index buffer count (`dz > 0` half-triangles). |
| `0x20` | `int32_t` | `table2_count` | Level-dependent | Secondary index buffer count (`dz < 0` half-triangles). |

### Exact File Size Formula

```text
file_size = 36
          + (101 * 101 * 12)
          + (triangle_count * 24)
          + (table1_count * 4)
          + (table2_count * 4)
```

| Track | File Size (bytes) | Triangles | Table 1 | Table 2 | Formula Check |
| :--- | ---: | ---: | ---: | ---: | :--- |
| **Austria** | 503,368 | 12,462 | 10,122 | 10,336 | Exact |
| **Brazil** | 466,996 | 11,074 | 9,750 | 9,943 | Exact |
| **Canada** | 388,152 | 8,752 | 6,905 | 7,009 | Exact |
| **Carib** | 584,988 | 15,126 | 12,298 | 12,581 | Exact |
| **Iceland** | 407,684 | 9,266 | 7,803 | 7,910 | Exact |
| **Japan** | 494,128 | 12,427 | 9,163 | 9,195 | Exact |
| **USA** | 409,552 | 9,685 | 6,840 | 6,826 | Exact |

---

## 2. Data Sections

### Spatial Grid Index Table (Offset `0x24`, 122,412 bytes)

Contains `101 × 101 = 10,201` packed 12-byte `SrfCell` entries:

| Offset | Type | Field | Description |
| :--- | :--- | :--- | :--- |
| `0x00` | `int32_t` | `table2_offset` | Byte offset into `table2` (`table2` holds negative-`dz` half-triangles; divide by 4 for element index). |
| `0x04` | `int32_t` | `table1_offset` | Byte offset into `table1` (`table1` holds positive-`dz` half-triangles; divide by 4 for element index). |
| `0x08` | `int16_t` | `table1_count` | Number of `table1` entries overlapping this cell. |
| `0x0A` | `int16_t` | `table2_count` | Number of `table2` entries overlapping this cell. |

### Surface Half-Triangle Table (`triangle_count × 24` bytes)

Each `SrfTriangle` record (`#pragma pack(push, 1)` in [`getsurf.h`](../../decomp/include/getsurf.h#L31-L39)) describes a **2D XZ-projected half-triangle** rather than raw vertex elevations:

| Offset | Type | Field | Description |
| :--- | :--- | :--- | :--- |
| `0x00` | `int32_t` | `x_base` | Base apex world X coordinate. |
| `0x04` | `int32_t` | `z_base` | Base apex world Z coordinate. |
| `0x08` | `int32_t` | `slope1` | Signed 16.16 fixed-point first edge slope (`dx1 / dz`). |
| `0x0C` | `int32_t` | `slope2` | Signed 16.16 fixed-point second edge slope (`dx2 / dz`). |
| `0x10` | `int16_t` | `flags_dz` | Signed Z span (`dz`); sign separates `table1` (positive) from `table2` (negative). |
| `0x12` | `int16_t` | `poly_offset` | Polygon offset/index within the owning `.MSH` submesh (`SurfacePolyTri`). |
| `0x14` | `int32_t` | `v_ptr` | Byte offset into the runtime scene object array (42-byte stride on disk). |

### Primary & Secondary Index Tables (`table1`, `table2`)

* `table1` (`table1_count × 4` bytes): Byte offsets into the `SrfTriangle` array (`/ 24` gives the triangle index) for half-triangles with `dz > 0`.
* `table2` (`table2_count × 4` bytes): Byte offsets into the `SrfTriangle` array for half-triangles with `dz < 0`.

At load time, the engine patches relative offsets in place into live pointers: `table1`/`table2` entries become `SrfTriangle *` pointers, and `v_ptr` resolves against the loaded scene `SurfaceObject` array (42-byte stride).

---

## 3. Surface Raycast & Elevation Resolution

The `.SRF` file itself does not store vertex Y heights or face normals. During a raycast at world `(qx, qy, qz)`:

1. **Grid cell lookup**: World `(qx, qz)` coordinates are centered by adding half the grid span (`50 × 512 = 25,600`, or `grid_stride / 2` cells) before indexing `cell_z * grid_stride_x + cell_x`.
2. **2D half-triangle containment**: The raycaster scans the cell's positive-`dz` list (`table1`) and negative-`dz` list (`table2`), testing inclusive signed 16.16 edge bounds (`slope1`, `slope2`) relative to `(x_base, z_base)` and `flags_dz`.
3. **3D plane height evaluation**: For each candidate hit, `Menu_ComputeSpatialTriangleHeight` fetches the owning 42-byte `LisaSpatialObject` (`v_ptr`) and polygon (`poly_offset`), adds the object world translation to the three `.MSH` vertices, and evaluates surface elevation `Y` on that triangle plane.
4. **Result publication**: The winning hit fills the 64-byte (`16 × int32_t`) `MenuSpatialRaycastResult` struct (VA `0x004C53E0`) in [`menu_spatial_raycast.h`](../../decomp/include/menu_spatial_raycast.h#L7-L13): `kind` (`-1` on miss), `normal_x/y/z`, `vertices[3]`, `owner` (`const LisaSpatialObject *`), `option_b`, and `option_a`. See [windows_menu_spatial_raycast_state.md](../ghidra/windows_menu_spatial_raycast_state.md) for tie-breaking priorities and stale-field behavior on misses.
