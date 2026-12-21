# Ignition (1997) `.PLC` Placed Objects Format

## Overview

`.PLC` files (`LEVELS/<TRACK>/<TRACK>.PLC`, `CARS/CARS.PLC`, and `BALTAZAR/DATA/MENUCAR.PLC`) list placed 3D submesh instances, their archetype/flag DWORDs, and their local-to-world placement coordinates.

---

## 1. File Structure

| Offset | Type | Field | Description |
| :--- | :--- | :--- | :--- |
| `0x00` | `uint32_t` | `object_count` | Number of 20-byte `PlcObject` records in the file. |
| `0x04` | `PlcObject[]` | `objects` | Array of `object_count` placed object records. |

Exact file size: `4 + object_count * 20` bytes.

### Retail Disc Inventory (All 9 `.PLC` Files)

| File | Size (bytes) | Object Count | Paired `.TRI` Records | Notes |
| :--- | ---: | ---: | ---: | :--- |
| `BALTAZAR/DATA/MENUCAR.PLC` | 224 | 11 | — | Selectable vehicles in 3D menu preview. |
| `CARS/CARS.PLC` | 1,104 | 55 | — | 11 vehicles × 5 submeshes (chassis + 4 wheels/parts). |
| `LEVELS/AUSTRIA/AUSTRIA.PLC` | 6,424 | 321 | 321 | Exact 1:1 count. |
| `LEVELS/BRAZIL/BRAZIL.PLC` | 6,304 | 315 | 315 | Exact 1:1 count. |
| `LEVELS/CANADA/CANADA.PLC` | 5,644 | 282 | 282 | Exact 1:1 count. |
| `LEVELS/CARIB/CARIB.PLC` | 6,864 | 343 | 343 | Exact 1:1 count. |
| `LEVELS/ICELAND/ICELAND.PLC` | 4,944 | 247 | 233 | `ICELAND.PLC` has 14 more entries than `ICELAND.TRI`. |
| `LEVELS/JAPAN/JAPAN.PLC` | 9,024 | 451 | 451 | Exact 1:1 count. |
| `LEVELS/USA/USA.PLC` | 4,464 | 223 | 223 | Exact 1:1 count. |

---

## 2. Object Record Layout (`PlcObject` — 20 bytes)

```c
typedef struct {
    int32_t submesh_offset; /* 0x00: DWORD offset into paired .MSH (multiply by 4 for bytes) */
    int32_t model_type;     /* 0x04: Packed archetype ID (bits 0..11) + flags (bits 12..31) */
    int32_t pos_x;          /* 0x08: World X position (+25600 / 0x6400 grid offset applied on load) */
    int32_t pos_y;          /* 0x0C: World Y elevation */
    int32_t pos_z;          /* 0x10: World Z position (+25600 / 0x6400 grid offset applied on load) */
} PlcObject;
```

---

## 3. Windows Loading & `model_type` Bitfield Unpacking

1. **Loading ([`Race_LoadTrackPlacements`](../../decomp/src/track_placements.c), VA `0x00419A90`):** Reads `<TRACK>.PLC` into `g_pActivePLC` and `CARS\CARS.PLC` into `g_trackCarsPlacements` using `g_raceMemoryPool`.
2. **Segment attribute unpacking ([`Race_InitTrackSegments`](../ghidra/windows_race_init_track_segments.md), VA `0x0041B360`):** Allocates `g_TrackSegmentTable` (`count × 3 × int32_t`) and splits each record's `model_type` DWORD in place before masking it down to 12 bits:
   * `g_TrackSegmentTable[i * 3 + 0] = (model_type >> 12) & 0x0F` (bits `12..15`)
   * `g_TrackSegmentTable[i * 3 + 1] = (model_type >> 16) & 0xFF` (bits `16..23`)
   * `g_TrackSegmentTable[i * 3 + 2] = (model_type >> 24) & 0xFF` (bits `24..31`)
   * `plc->objects[i].model_type &= 0x0FFF` (leaves only the 12-bit archetype ID)
3. **Model group registration ([`Race_InitTrackModelGroups`](../../decomp/src/track_placements.c#L123-L141), VA `0x00420090`):** Registers submeshes whose masked archetype equals `250`.
4. **Scene instantiation ([`Race_InitSceneAndCars`](../../decomp/src/race_scene_init.c), VA `0x0041B470`):**
   * Adds **`+25,600` (`0x6400`)** to `pos_x` and `pos_z` to center tracks inside the `51,200 × 51,200` Lisa3D spatial grid.
   * **Pass 1:** Always places core static geometry (`tag < 100`).
   * **Pass 2:** Places higher archetypes, gating `150..199` (animated/dynamic props), `300..349` (interactive elements such as bridges/ramps), `357`, and animated `350`/`351` (when `.POS` entry `!= -1`) on `g_raceSceneryDetailEnabled`. Archetype `354` (`0x162`) marks boost pads; `400..499` are collidable roadside obstacles.

The most common non-zero high-bit masks seen in the retail `.PLC` files are `0x1000` (166×), `0x2000` (99×), `0x20000` (76×), `0x3000000` (62×), `0x50000` (62×), `0x3000` (56×), `0x30000` (48×), `0x4050000` (33×), `0x10000` (32×), `0x40000` (32×), and `0xA000000` (30×).
