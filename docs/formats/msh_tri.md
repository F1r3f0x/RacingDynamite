# Ignition (1997) 3D Mesh & Triangle Formats (`.MSH`, `.TRI`)

## 1. Track & Car Mesh Format (`.MSH`)

Runtime 3D geometry for tracks, vehicles, and the menu car preview is stored in `.MSH` files:

* **Tracks (`LEVELS/<TRACK>/<TRACK>.MSH`):** 300,908 to 639,276 bytes on the retail disc.
* **Vehicles (`CARS/CARS.MSH`, 83,228 bytes):** Loaded alongside track meshes by [`Race_LoadMeshFiles`](../../decomp/src/track_placements.c#L75-L117) (VA `0x00419BD0`).
* **Menu preview (`BALTAZAR/DATA/MENUCAR.MSH`, 82,876 bytes):** Loaded by [`Menu_InitSceneResources`](../../decomp/src/menu.c) alongside `MENUCAR.PLC` and `MENUCAR.TEX`.

For the separate graphics-library mesh importers (text, legacy binary Format 3, and Autodesk `.3DS` Format 4), see [legacy_meshes.md](legacy_meshes.md).

### Binary Layout

`.MSH` files consist of concatenated submesh blocks addressed by `PlcObject.submesh_offset` (measured in 4-byte DWORDs; multiply by 4 for byte offset):

| Field | Type | Size | Description |
| :--- | :--- | :--- | :--- |
| `vertex_count` | `int32_t` | 4 bytes | Number of 3D vertices in this submesh. |
| `polygon_count` | `int32_t` | 4 bytes | Number of 44-byte polygon records following vertices. |
| `vertices[]` | `int32_t[3]` | `12 × vertex_count` | Local `(X, Y, Z)` integer coordinates. |
| `polygons[]` | `MshPolygon` | `44 × polygon_count` | Stream of 44-byte polygon records. |

### Polygon Record Layout (`MshPolygon` — 44 bytes / `11 × uint32_t`)

Each polygon starts with an opcode byte dispatched by the Lisa3D scene polygon handler in [`decomp/src/lisa3d.c`](../../decomp/src/lisa3d.c):

| Offset | Type | Field | Description |
| :--- | :--- | :--- | :--- |
| `0x00` | `uint32_t` | `header` | Low byte = polygon opcode (`0x11`, `0x12`, `0x13`, `0x15`, `0x16`, `0x17`); upper 24 bits = flags / shading metadata. |
| `0x04` | `uint32_t` | `vi0` | Vertex 0 index in submesh vertex array. |
| `0x08` | `uint32_t` | `vi1` | Vertex 1 index in submesh vertex array. |
| `0x0C` | `uint32_t` | `vi2` | Vertex 2 index in submesh vertex array. |
| `0x10` | `int32_t` | `tu0` | Vertex 0 U coordinate (fixed-point: `/ 65536.0` for `[0, 1]`, `/ 256.0` for texel `[0, 255]`). |
| `0x14` | `int32_t` | `tv0` | Vertex 0 V coordinate (same scale). |
| `0x18` | `int32_t` | `tu1` | Vertex 1 U coordinate. |
| `0x1C` | `int32_t` | `tv1` | Vertex 1 V coordinate. |
| `0x20` | `int32_t` | `tu2` | Vertex 2 U coordinate. |
| `0x24` | `int32_t` | `tv2` | Vertex 2 V coordinate. |
| `0x28` | `uint32_t` | `extra` | Byte offset of the 64 KB texture page within `.TEX` (`page_index * 65536`). |

### Common Polygon Opcodes & Verified Windows Handlers

* `0x11`: Standard opaque textured triangle.
* `0x12` / `0x16`: Color-key 0 transparent cutout textured triangle.
* `0x13` / `0x17`: Lookup/shadow or `.SHD` alpha-blend textured triangle (falls back to cutout depending on archetype mask).
* `0x15`: Shaded/culled textured triangle.

Verified Windows Lisa3D packet emitters are documented in:

* [Textured polygon batch, RVA `0x4BB90`](../lisa_batch_port.md)
* [Scene polygon handler selection](../ports/lisa-scene-handler-selection.md)
* [Indexed triangle producers](../ports/lisa-indexed-triangles.md)
* [Shadow-triangle producer](../ports/lisa-shadow-triangle.md)
* [Lookup-triangle depth blending](../ports/lisa-depth-blend.md)

When instantiated via `.PLC` in [`Race_InitSceneAndCars`](../../decomp/src/race_scene_init.c), local coordinates are offset by `(pos_x + 25600, pos_y, pos_z + 25600)`.

---

## 2. Road Chunk Index Format (`.TRI`)

`.TRI` files (`LEVELS/<TRACK>/<TRACK>.TRI`) contain a 4-byte `road_chunk_count` header (ignored by `IGN_WIN.EXE`) followed by fixed **500-byte** road-chunk records. See [tri.md](tri.md) for the verified Windows loader (`Race_LoadTrackSplines`, VA `0x00414E40`), full 7-track table (including Iceland's `233` `.TRI` records vs. `247` `.PLC` objects), and the breakdown of the 6 runtime-consumed bytes versus exporter metadata.
