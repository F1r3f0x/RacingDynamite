# Ignition (1997) Track Architecture, World Bounds & Real-Time Editor Feasibility

This document summarizes how *Ignition*'s race tracks work in the reconstructed pure C/C++20 port (`IGN_WIN.EXE`), complete measured dimensions for all 7 retail circuits, what limits and controls world bounds, and the feasibility and architecture of a real-time track editor built on top of the Enhanced Edition.

For detailed binary specs of individual files, see the format docs in [`docs/formats/`](formats) ([`msh_tri.md`](formats/msh_tri.md), [`plc.md`](formats/plc.md), [`tri.md`](formats/tri.md), [`srf.md`](formats/srf.md), [`pos.md`](formats/pos.md), [`tex_tab.md`](formats/tex_tab.md), [`col.md`](formats/col.md), [`pan.md`](formats/pan.md), and [`gst.md`](formats/gst.md)).

---

## 1. Overview & Retail Track Inventory

*Ignition*'s tracks are **not** tile maps or heightmaps—they are **sliced 3D polygon worlds** (5,340–11,294 triangles per circuit) paired with pre-baked spatial lookup tables and load-time graph/collision derivation.

### Scale Reference

Physics conversion uses **`1 unit = 0.04596 m`** (`~21.76 units/m`; see [`port/core/src/race/vehicles.cpp`](../port/core/src/race/vehicles.cpp)):

- **Car 0 (Cooper) chassis:** `66 × 37` units (`~3.03 m × 1.70 m`) — `X: [-30, 36]`, `Y: [-17, 12]`, `Z: [-19, 18]`
- **Car 8 (Truck) chassis:** `124 × 49` units (`~5.70 m × 2.25 m`) — `X: [-86, 38]`, `Z: [-24, 25]`
- **Default world box:** `51,200 × 51,200` units (`±25,600`, shifted by `+25,600` on load ≈ **`2.35 km × 2.35 km`**)

### Measured Retail Track Geometry & Complexity

Measured directly from the retail `LEVELS/<TRACK>/<TRACK>.{PLC,MSH,SRF}` assets using the exact recentering and greedy sequencing logic from [`port/core/src/race/road.cpp`](../port/core/src/race/road.cpp) and racer-space elevation (`plc.y - v.y`, matching [`recovery.cpp`](../port/core/src/race/recovery.cpp)):

| Track | `.PLC` Objects | Road Chunks (`tag < 50`) | Vertices | Polygons | All-Mesh XZ Span (units) | Drivable XZ Span (units) | % of `51,200²` Area (Drivable) | Seq Sections | Mainline Lap Length | Alt Forks | Drivable Y Range (`span`) |
| :--- | ---: | ---: | ---: | ---: | :---: | :---: | ---: | ---: | :---: | :---: | :---: |
| **Canada** | 282 | 198 | 6,952 | 6,258 | `13,024 × 10,096` | `10,411 × 9,064` | 3.6% | 179 | `45,837 u` (~2.11 km) | `4,999 u` | `-253 .. +610` (`863`) |
| **USA** | 223 | 171 | 5,987 | 6,702 | `9,830 × 8,611` | `6,946 × 7,211` | 1.9% | 143 | `35,369 u` (~1.63 km) | `7,813 u` | `-41 .. +1,240` (`1,281`) |
| **Carib** | 343 | 233 | 10,732 | 10,826 | `18,658 × 17,143` | `12,411 × 11,573` | 5.5% | 209 | `51,207 u` (~2.35 km) | `6,813 u` | `-1,877 .. -1,128` (`749`) |
| **Brazil** | 315 | 227 | 7,032 | 6,271 | **`21,992 × 17,142`** | `13,382 × 12,890` | 6.6% | 208 | `59,822 u` (~2.75 km) | `6,851 u` | `-2,044 .. +706` (**`2,750`**) |
| **Austria** | 321 | 254 | 8,140 | 8,085 | `15,334 × 16,857` | **`13,796 × 15,913`** | **8.4%** | 206 | `61,040 u` (~2.81 km) | **`16,172 u`** | `-1,409 .. +266` (`1,675`) |
| **Iceland** | 247 | 194 | 5,331 | 5,340 | `16,463 × 13,042` | `13,595 × 10,037` | 5.2% | 178 | `49,424 u` (~2.27 km) | `7,469 u` | `-733 .. +752` (`1,485`) |
| **Japan** | 451 | 265 | 11,561 | 11,294 | `12,122 × 17,102` | `9,278 × 12,801` | 4.5% | 242 | **`70,443 u` (~3.24 km)** | `4,161 u` | `-728 .. -63` (`665`) |

Notable extremes:
- **Largest total footprint (with scenery):** **Brazil** (`21,992 × 17,142` units — 43% × 33% of the `51,200 × 51,200` world box).
- **Largest drivable footprint:** **Austria** (`13,796 × 15,913` units — **8.4%** of the available area), with the longest *combined* road network (`~77,212 u` including shortcuts).
- **Longest single-lap mainline:** **Japan** (`70,443 u` ≈ `3.24 km` / `~1,067` Cooper car-lengths).
- **Largest elevation drop:** **Brazil** (`2,750` drivable units ≈ `126 m`; `6,092` units including background peaks).

Even without extending the default `51,200 × 51,200` box, more than **11× the drivable area of Austria** is already unused. On very large tracks, the **1,500 spatial-object / 1,500 road-section cap** is hit long before the horizontal world bounds.

---

## 2. How Ignition Race Tracks Work (6-Layer Architecture)

Every retail track lives under `LEVELS/<TRACK>/` and spans the centered `51,200 × 51,200` integer grid (`±25,600`, shifted by `+25,600` on load). Every `.PLC` object in the 7 retail tracks points to a unique submesh offset in `.MSH`.

### Layer 1: Geometry & Placements (`.MSH` + `.PLC`)

- **`.MSH`** ([`msh_tri.md`](formats/msh_tri.md), [`track_formats.cpp`](../port/core/src/formats/track_formats.cpp)): Concatenated submeshes of `int32` local `(X, Y, Z)` vertices and 44-byte triangle records:
  - `header & 0xFF`: LISA3D polygon opcode (`0x11` opaque textured, `0x12`/`0x16` color-key cutout, `0x13`/`0x17` `.SHD` alpha/shadow blend, `0x15` shaded/culled).
  - `header >> 16`: **Surface Material ID** driving grip, skid marks, dirt/water spray, overpass elevation state, off-road wrecking, and wall collisions.
  - 3 vertex indices, 16-bit fixed-point UVs, and the byte offset of the 64 KiB texture page in `.TEX`.
- **`.PLC`** ([`plc.md`](formats/plc.md), [`scene.cpp`](../port/core/src/race/scene.cpp)): 20-byte object records `(submesh_offset, model_type, pos_x, pos_y, pos_z)`. On load, `unpack_plc_segments()` splits `model_type` into four fields:
  - **Bits `0..11` (Archetype / Tag):**
    - `0..9`: Road chunks (`0` = start/finish, `1` = direction chunk, `2` = main road, `3` = fork start, `4`/`5` = primary/alternate split rails, `6` = fork merge, `7` = paired jump/bridge, `8` = off-sequence auxiliary road).
    - `50`: Static world/overpass chunks (`< 100` are eligible for surface and wall queries).
    - `150..199`: Knockable physics obstacles (`150`/`154` light props, `152` heavy, `153` medium).
    - `200`: Static scenery.
    - `250`: Animated UV/texture-cycling group markers (waterfalls, lava, neon; see `bind_texture_groups()` in [`scene.cpp`](../port/core/src/race/scene.cpp)).
    - `300..349`: Hazard/trigger meshes & emitters (trains, boulders, tornadoes, crushers, geysers, lava; see `terrain_event()` in [`ground.cpp`](../port/core/src/race/ground.cpp)).
    - `350..359`: Environmental emitters (smoke, steam, mist; `354` attaches lens-flare billboards).
    - `400..499`: 3D positional ambient sound emitters (`tag - 400` indexes `LEVELS/<TRACK>/SOUND/`).
  - **Bits `12..15` (`visibility_region`):** Overpass/tunnel visibility layer used for culling and collision filtering.
  - **Bits `16..23` (`terrain_class`):** Per-chunk chase-camera height override (`1..10` dips camera lower, `11..20` raises camera overhead; see [`decomp/src/race_chase_camera.c`](../decomp/src/race_chase_camera.c)).
  - **Bits `24..31`:** HUD road-sign warning icon (hairpin, jump, fork, hazard; see [`port/core/src/race/hud.cpp`](../port/core/src/race/hud.cpp)).

### Layer 2: Load-Time Road Sequencing

`.PLC` stores no explicit next-chunk pointer. Instead, `TrackData::build_road_sequence()` ([`port/core/src/race/road.cpp`](../port/core/src/race/road.cpp)):

1. Recenters every placement with `tag <= 50` onto the centroid of its drivable polygons (3-tier material fallback) and rewrites its `.MSH` vertices in place.
2. Starts at `tag == 0 → tag == 1` and **greedily chains the nearest unvisited road chunk** (`2`, `3`, `7`, `9`) using a distance metric with **`2×` vertical Y weighting** so bridges/overpasses do not cross-link.
3. Expands fork branches (`3 → 4..6` primary rail, `3 → 5..6` alternate rail) and paired jumps (`7 → 7`), then closes back to `tag == 0`.

This derived sequence drives:
- **Starting grid** (`tag == 0` origin + heading toward `tag == 1`, [`vehicles.cpp`](../port/core/src/race/vehicles.cpp)).
- **Lap counting** (4 sequential quarter-track gates + `count - 1 → 0` finish crossing, [`ground.cpp`](../port/core/src/race/ground.cpp)).
- **Wreck / off-road recovery** (respawns 2 road sections ahead, [`recovery.cpp`](../port/core/src/race/recovery.cpp)).
- **Wrong-way detection** and **chase-camera heading lookahead**.

### Layer 3: Surface Raycasting (`.SRF`) & Auto-Derived Wall Collision

- **Ground elevation & material (`.SRF`):** [`srf.md`](formats/srf.md) and `RaceWorldState::raycast()` ([`ground.cpp`](../port/core/src/race/ground.cpp)) use a precomputed `101 × 101` XZ grid (`512`-unit cells) of 24-byte XZ-projected half-triangles (`SrfTriangle`, 16.16 fixed-point slopes) pointing back to `(lisa_object_slot, poly_offset)`. At **72 Hz**, each car casts 4 wheel rays against `.SRF`, fetches the owning `.MSH` polygon's 3D vertices to compute exact plane height and normal, and interprets `header >> 16`:
  - `0..29`: Drivable surfaces (`g_physicsGroundGrip[30]` in [`decomp/src/race_physics_tick.c`](../decomp/src/race_physics_tick.c) — asphalt, dirt, mud, snow, ice, water spray; `10..19` toggle `raised_terrain` for bridges/overpasses).
  - `> 40` (`40..79`): Off-road / out-of-bounds (`> 5` grounded ticks or all-wheel miss wrecks the car; [`recovery.cpp`](../port/core/src/race/recovery.cpp)).
  - `>= 80` (`0x50+`): Impassable barrier / wall trigger.
- **Auto-derived wall collision (no wall file on disk):** When a wheel hits a barrier material (`>= 80`), `RacerPhysics::collect_edges()` ([`ground.cpp`](../port/core/src/race/ground.cpp)) gathers nearby drivable triangles (`mat < 40`, `100`, `101`, or `110..131` when `raised_terrain` is set), **cancels reversed edges shared between adjacent triangles (endpoints within `16` units)**, and uses the remaining **unpaired open mesh edges** as 2D rebound walls.

### Layer 4: AI Waypoint Spline (`.TRI`)

Although `.TRI` files use 500-byte records (exporter metadata), `IGN_WIN.EXE` and `TrackData::build_splines()` ([`tri.md`](formats/tri.md), [`road.cpp`](../port/core/src/race/road.cpp)) read **only 6 bytes per road chunk**:

1. `tag` (1 byte — surface grip hint for AI braking)
2. `rail0_vertex` & `rail1_vertex` (`int16` × 2 — left and right road-boundary vertex indices in the chunk's `.MSH`)
3. `split` (1 byte — `0` single span, `1`/`2` splits into two parallel gates joined at the midpoint)

At runtime, `decide_ai()` ([`port/core/src/race/ai.cpp`](../port/core/src/race/ai.cpp)) casts 2D sightlines across up to 6 lookahead gates (inset by `18.0` units) to pick apexes, braking speed from curvature/slope, passing maneuvers, and turbo triggers.

### Layer 5: Animations, Textures & Lookup Tables

- **`.POS`** ([`pos.md`](formats/pos.md)): Cyclic 36 Hz keyframe animations (`pos` + `rot` deltas) for trains, boats, ski lifts, planes, boulders, and windmills.
- **`.TEX`, `.COL`, `.TAB`, `.SHD`, `.PAN`, `.PIC`** ([`tex_tab.md`](formats/tex_tab.md), [`col.md`](formats/col.md), [`pan.md`](formats/pan.md)): ~16 headerless 64 KiB (`256×256`, 8-bit paletted) texture pages, 256-color RGB palette, 64 KiB shading LUT, 64 KiB alpha/shadow LUT, panorama sky/blend LUT, and loading screen image.
- **`LEVELS/<TRACK>/SOUND/`**: Numbered ambient `.WAV`/`.PAT` samples referenced by `400..499` `.PLC` emitters and weather audio.

### Layer 6: Hardcoded Per-Track (`0..6`) Dependencies

Several behaviors are keyed directly to retail `track.index` (`0..6`) rather than stored inside track files:

- **Track roster & bounds:** `track_index < 7` and `names[7]` in [`port/core/src/race/startup.cpp`](../port/core/src/race/startup.cpp).
- **Wall-collection vertical limits & track-specific physics fixes:** `limits[7] = {350, 350, 200, 450, 350, 350, 125}`, Japan bridge/overpass sections `194..200`, and Iceland tag `300` lava cube in [`port/core/src/race/ground.cpp`](../port/core/src/race/ground.cpp).
- **Weather type & active section ranges:** Canada rain + lightning, USA wind/tornado, Austria snow in [`port/core/src/race/scene.cpp`](../port/core/src/race/scene.cpp) and [`decomp/src/race_weather_bounds.c`](../decomp/src/race_weather_bounds.c).
- **AI overrides:** Fork probabilities, speed limits, no-turbo zones, and stuck-recovery zones in [`port/core/src/race/ai.cpp`](../port/core/src/race/ai.cpp).
- **Visual & audio tables:** Texture-animation tick intervals (`rd_texture_tick` in [`port/particle_c.py`](../port/particle_c.py)), Enhanced sky background palette index `kTrackBg[7]` in [`port/enhanced/src/gl_race_renderer.cpp`](../port/enhanced/src/gl_race_renderer.cpp), `CARIB` square visibility scan `projection_mode = 25` in [`scene.cpp`](../port/core/src/race/scene.cpp), `g_TrackFlybyCameras[7]` in [`decomp/src/race.c`](../decomp/src/race.c), and USA tornado bounce sound (`track.index == 1`) in [`port/core/src/race/sound.cpp`](../port/core/src/race/sound.cpp).

---

## 3. World Bounds & Scaling Limits

Extending bounds past `51,200 × 51,200` is straightforward in the native port (tracks larger than `51,200 × 51,200` will not load in unmodified 1997 `IGN_WIN.EXE`).

### Already Dynamic

- **LISA3D spatial grid:** `LisaSystem::init_spatial_grid(width, height, count)` ([`lisa_grid.cpp`](../port/core/src/gfx/lisa/lisa_grid.cpp)) and `collect_candidates()` ([`lisa_camera.cpp`](../port/core/src/gfx/lisa/lisa_camera.cpp)) dynamically allocate `columns × rows` of 256-unit cells for arbitrary dimensions and object counts.
- **`.SRF` surface collision grid:** Stores `grid_cells_x/z`, `cell_size_x/z`, and `grid_stride_x/z` in its 36-byte header and uses `int32` world coordinates ([`track_formats.cpp`](../port/core/src/formats/track_formats.cpp), [`ground.cpp`](../port/core/src/race/ground.cpp)).
- **Physics & Enhanced GPU renderer:** Racer coordinates are `f64`, and [`port/enhanced/src/lisa_projection.cpp`](../port/enhanced/src/lisa_projection.cpp) uses camera-relative 64-bit projection (avoiding the legacy 32-bit overflow in [`lisa_transform.cpp`](../port/core/src/gfx/lisa/lisa_transform.cpp)).

### Hardcoded Constants to Parameterize

1. **`51,200` size & `+25,600` origin shift:**
   - `init_spatial_grid(51200, 51200, 1500)` in [`port/core/src/race/scene.cpp`](../port/core/src/race/scene.cpp).
   - `+25600` centering offset in [`scene.cpp`](../port/core/src/race/scene.cpp), [`road.cpp`](../port/core/src/race/road.cpp), [`recovery.cpp`](../port/core/src/race/recovery.cpp), [`weather.cpp`](../port/core/src/race/weather.cpp), and [`replay.cpp`](../port/core/src/race/replay.cpp).
   - Generated/decomp helpers: `rd_grid_position` ([`decomp/src/race_vehicle_setup.c`](../decomp/src/race_vehicle_setup.c)), `rd_track_centroid` ([`decomp/src/menu.c`](../decomp/src/menu.c)), and `g_raceCheckpointHorizontalLimit = 51200.0` ([`decomp/src/race.c`](../decomp/src/race.c)).
2. **Vertical reset ceiling (`Y > 1800`):**
   - [`port/core/src/race/driving.cpp`](../port/core/src/race/driving.cpp) forcibly triggers `reset_vehicle()` whenever `r.pos_y > 1800` (all 7 retail tracks stay below `+1,240` and dip to `-2,044`).
3. **Object & road-section caps (`1,500`):**
   - `limit = 1500` in [`road.cpp`](../port/core/src/race/road.cpp) and `1500` `LisaSpatialObject` slots in [`scene.cpp`](../port/core/src/race/scene.cpp) (~920+ slots are consumed by cars, 700 skid marks, 200 particles, and weather, leaving ~500–550 `.PLC` slots on vanilla caps). Both are backed by `std::vector` and can be raised directly (e.g., `4,096`–`8,192`).

To keep Original Edition bit-for-bit identical, any `port/core/` parameterization should live behind a config struct defaulting to `{world_size = 51200, world_offset = 25600, max_objects = 1500, max_height = 1800}`.

### Subtle Numeric Ceilings Beyond `51,200`

| Ceiling | Threshold | Cause & Source | Mitigation |
| :--- | :--- | :--- | :--- |
| **Ambient 3D audio distance wrap** | `46,340` u | `(int32_t)((uint32_t)dx * dx + (uint32_t)dz * dz)` before `sqrt` overflows `2³¹` ([`port/voices.py`](../port/voices.py), [`decomp/src/race.c`](../decomp/src/race.c)) | Compute squared distance in `int64_t` / `double`. |
| **Legacy `.GST` ghost coordinates** | `±32,767` u (`65,535²`) | `RaceCaptureRecord` stores `x, y, z` as `int16_t` ([`gst.md`](formats/gst.md)) | Use a 32-bit ghost format under `enhanced_ghosts/`. |
| **Particle fixed-point packing** | `~2,097,151` u (`~96 km²`) | `int32_t(pos * 1024)` ([`particles.cpp`](../port/core/src/race/particles.cpp), [`weather.cpp`](../port/core/src/race/weather.cpp)) | Store relative or 64-bit particle positions. |
| **Uniform grid memory** | Practically free to `200k–500k` u | `51,200²` uses ~282 KB total; `204,800²` (4× per axis, 16× area ≈ `9.4 km × 9.4 km`) uses ~2.56 MB (`LisaSystem::cells_`) + ~1.93 MB (`.SRF` cell headers) ≈ **4.5 MB** | Use larger cell sizes (e.g., `1024`) only if scaling past `500k` u. |

---

## 4. Real-Time Track Editor Feasibility & Design

Building a real-time track editor with instant “drive what you edit” playback is **very feasible** on this codebase:

1. **Fast `.SRF` rebuilds (~1–2 ms):** `IGN_WIN.EXE` retains `Menu_BuildSpatialGrid` / `Menu_SaveSpatialGrid` ([`decomp/src/menu.c`](../decomp/src/menu.c)), and `save_srf_file()` already exists in [`track_formats.cpp`](../port/core/src/formats/track_formats.cpp). Inverting the original 1997 nested loop (stamping each half-triangle only into the `512 × 512` cells overlapping its XZ AABB instead of scanning all `10,201 × 12,000` pairs) makes `.SRF` generation `O(triangles)`—fast enough for interactive dragging or instant Edit → Play transitions.
2. **Zero-bake walls & minimal AI splines:** Wall boundaries are auto-derived from open drivable edges (`collect_edges()`), and `.TRI` needs only `tag`, `rail0_vertex`, `rail1_vertex`, and `split` per road chunk—all known automatically by a spline/ribbon road generator.
3. **Tiny scene budget & existing GPU stack:** Uploading ~10,000 triangles to OpenGL takes microseconds. `port/enhanced/` already provides the OpenGL 3.3 Core race renderer ([`gl_race_renderer.cpp`](../port/enhanced/src/gl_race_renderer.cpp)), UI renderer ([`gl_ui_renderer.cpp`](../port/enhanced/src/gl_ui_renderer.cpp)), and unified profile sidecars (`enhanced_save.json`, `enhanced_ghosts/`; see [`enhanced_edition_plan.md`](enhanced_edition_plan.md)). `LisaSystem` already supports runtime object/mesh updates (`set_dynamic_object_mesh`, `update_object_spatial_grid` in [`lisa_grid.cpp`](../port/core/src/gfx/lisa/lisa_grid.cpp)).

### Feasibility Tiers

| Tier | Scope | Feasibility |
| :--- | :--- | :--- |
| **Tier 1: Spline Ribbon + Prop Editor with Instant Playtest** *(recommended)* | Closed 3D spline + forks; width, banking, elevation, material painting, terrain skirts, camera height overrides, road signs, obstacles, hazards, `.POS` paths, ambient sounds, borrowing a retail theme's `.TEX`/`.COL`/`.TAB`/`.SHD` and reusable prop library. Hotkey drops a car + AI directly onto the track. | **High** — maps 1:1 to native formats; exported tracks can even run in original `IGN_WIN.EXE` within vanilla caps. |
| **Tier 2: Live Editing *While* Cars Drive** | Tweaking elevations, materials, props, camera overrides, or `.POS` paths live while physics runs (rebuilding `.SRF` in ~1 ms and invalidating `RacerPhysics::edge_x`/`edge_z`). | **Medium–High** — clean for geometry/material/prop edits; adding/deleting road chunks mid-race requires remapping `racer.road_section_index`. |
| **Tier 3: Retail Track Editing & Custom Palettes/LUTs** | Repainting materials, moving/adding props, hazards, animations, signs, cameras, vertex-sculpting retail chunks, and generating custom `.COL`/`.TAB`/`.SHD`/`.TEX` via [`decomp/src/color.c`](../decomp/src/color.c). | **Medium** — prop/material/vertex edits are clean; arbitrary road re-routing on retail tracks is awkward because terrain skirts are baked into each chunk. |

### Key Engine Invariants for an Editor

1. **Exact seam vertex sharing (`< 16` units):** `collect_edges()` ([`ground.cpp`](../port/core/src/race/ground.cpp)) only cancels interior edges whose reversed endpoints match within `16` units. Any T-junction or gap between adjacent chunks becomes an **invisible wall across the road**. A spline generator must emit identical seam vertices between chunk `i` and chunk `i + 1`.
2. **Continuous road-chaining validation:** Because `build_road_sequence()` greedily chains nearest centroids (`2×` Y weight), tight hairpins or close overpasses can mis-chain. The editor should run `build_road_sequence()` continuously on edit and visualize the resolved graph plus warnings whenever the loop breaks or shortcuts.
3. **Object & bounds budget:** Target ≤`500–550` `.PLC` objects and `51,200 × 51,200` bounds (with `Y ≤ 1,800`) if targeting unmodified `rd_core` / `IGN_WIN.EXE` compatibility; lift those caps via config only for Enhanced-only tracks.
4. **Zero-core-touch vs. full custom metadata:**
   - *Zero-core-touch (`IGN_WIN.EXE`-compatible):* Each custom track selects a base retail theme (`0..6`) and serves compiled files via an `IFileSystem` overlay in `port/enhanced/`, keeping custom listings/records in `enhanced_save.json`.
   - *Enhanced-only metadata:* Add a `<TRACK>.json` sidecar for custom weather zones, flyby cameras, sky colors, AI fork weights, and extended world bounds when lifting the `track.index < 7` guards.

---

## 5. In-Game Dear ImGui Track Viewer & Editor (WIP) (`racing_dynamite`)

> **Status: Work in Progress (WIP).** Core track viewing, retail editing, geometry/material/gizmo tools, spline track creation, instant 36 Hz playtest, and non-destructive overlay saving are functional and tested. Expanded `.POS` animation authoring and additional QoL polish remain in progress.

The native port ships a 3-phase Dear ImGui **Track Viewer & Editor (WIP)** built into `racing_dynamite` (accessible from the Pre-Game Main Menu via **TRACK EDITOR (WIP)** or `--mode editor`), sharing `rd_mod_tools_core` (headless) and `rd_mod_tools` (ImGui + OpenGL 3.3) with standalone `racing_dynamite_tools`:

- **Window & Isolation**: Attaches to `UiHost`'s existing OpenGL 3.3 context via `ImGuiHost::attach()`, restores strict GL state hygiene on exit, and returns to the Pre-Game Main Menu. ImGui never initializes during **Play Original** or **Play Enhanced** gameplay.
- **Phase 1 — Viewer & Overlays**: Free-Fly / Orbit / Top-Down camera (`1`/`2`/`3`, `F` focus), ray picking against `.PLC` AABBs and `.MSH` triangles, `.TEX`/`.COL` texture page thumbnails, seam-gap & world-bounds diagnostics, and 3D overlays (road sequence graph, `.TRI` AI spline rails & inset corridors, auto-derived `collect_edges()` open walls, `.SRF` `512 × 512` grid & material map, `.PLC` archetype boxes, `.POS` keyframe paths).
- **Phase 2 — Retail Track Editor, Fast `.SRF` Rebuild & Playtest**: Raw un-recentered `EditableTrackDocument`, undo/redo (`Ctrl+Z` / `Ctrl+Y`), 3D Translate Gizmo, prop palette (`Ctrl+D` / `Del`), polygon material/opcode/UV painter, vertex sculpt with **Seam-Lock**, **Geometry Tool (`Geo`)** (multi-face selection with `Shift+LMB`, 3D Translate Gizmo for moving entire face groups + `Move Faces -> 3D Cursor`, `Ctrl+C`/`Ctrl+V`/`Ctrl+D` face copy/paste/duplicate, quick `Drop Rect Face` (`R`) + interactive `Grab Verts` 3D Vertex Translate Gizmo and magnetic screen-space snapping, Auto-Bridge Gap with exact `< 16u` seam stitching and optional side walls, 3D Cursor primitives `Road Quad` / `Ramp` / `Box / Wall`, click-to-plot `Triangles` / `Quads` / `Quad Strip` with live 3D preview, plus `Flip Winding`, `Subdivide (1->4)`, `Delete Polygon`, and `Weld Vertex`), `.TRI`/`.POS` editors, `O(triangles)` `.SRF` builder matching `Menu_BuildSpatialGrid` + `scene.cpp` slot numbering, atomic saves to `<profile>/tracks/<id>/`, Enhanced Edition `TrackOverlayVfs` (`enhanced.json` `track_overrides`, **F2 → Custom Tracks**, `--track-overlay DIR`), and instant in-editor playtest (`F5`) with isolated driving keyboard input.
- **Phase 3 — Spline Ribbon Creator**: Parametric closed 3D Catmull-Rom mainline, forks (`3/4/5/6`), paired jumps (`7`), verges/barriers/skirts, theme props, starter templates (Oval, Figure-8 Overpass, Forked Circuit), bit-identical seam vertex sharing, live re-compilation, playtest (`F5`), and bake-to-editable conversion.
- **In-Editor QoL & Documentation**: Dockable **Tool Guide** panel (follows the active tool or any tool/button middle-clicked by the user), hover tooltips across toolbar and Inspector controls, full searchable in-app **Track Editor Manual** (`F2` / `Help -> Editor Manual` / `? Manual`), Pick Filter (`All` / `Props` / `Road`), full-geometry hover/selection highlighting, MMB 3D Crosshair across all placeable tools, visual deduplicated Prop Palette previews, and 3D **Translate / Rotate / Scale** gizmos (`4`/`5`/`6`) for placements, selected face groups, and individual vertices.

### Overlay Directory Format (`<profile>/tracks/<id>/`)

```text
<profile>/tracks/<id>/
  track.json     # schema_version=1, id, display_name, base_track (0..6), source
  spline.json    # optional parametric spline project (source == "spline_project")
  <BASE>.PLC
  <BASE>.MSH
  <BASE>.SRF
  <BASE>.TRI
  <BASE>.POS
```

All untouched files (`.TEX`, `.COL`, `.TAB`, `.SHD`, `.PAN`, `.PIC`, `SOUND/*`, `CARS/*`) pass through transparently to the read-only retail data folder. Overlays are automatically bypassed in **Play Original**, LAN multiplayer, and retail `.GST` ghost trials.

### Pending Editor Enhancements

- **`.POS` Animation Authoring**:
  - Keyframe rotation controls (`rot_x`, `rot_y`, `rot_z` in tenths of a degree) in the Inspector.
  - Waypoint / spline multi-tick path generator (smoothly interpolate `N` per-tick 36 Hz frames between control points so custom animated props move at controllable speeds).
  - Live viewport frame scrubbing (preview the prop at the Inspector's selected `Frame` slider position).
  - `Delete .POS Track` button (undoable removal of an animation track from a placement).
