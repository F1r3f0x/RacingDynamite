# Reconstructed Windows Data Structures (`IGN_WIN.EXE`)

This catalogue documents the verified C data structures, record strides, and member byte offsets used across the **69 active Windows pure C modules** listed in [`decomp/modules.json`](../../decomp/modules.json) (target `IGN_WIN.EXE`, image base `0x00400000`). Many layouts carry compile-time `sizeof`/`offsetof` assertions in [`decomp/include/`](../../decomp/include).

> **Note:** Legacy unlinked DOS (`MAINDOS.EXE`) reference files and declarations (`fx.c`, `fx.h`, `geputget.c`, `getsurf.c`, `getsurf.h`, `globals.c`, `main.c`, and leftover DOS declarations in `main.h` and `geputget.h`) as well as invented clean-room SDL2 prototype structs (`Camera3D`, `Mat4`, `WheelPhysics`, duplicate prototype `VehicleState`) have been removed so `decomp/` retains only Windows (`IGN_WIN.EXE`) structures and declarations.

---

## 1. Per-Racer & Per-Player Runtime Arrays

### 1.1 Racer State Block (`g_pGameRacerStates`, VA `0x005DAFFC`, stride `0x484C` = 18,508 bytes)

No single C header declares all 18,508 bytes; verified partial views live in [`RaceStandingFields`](../../decomp/include/race.h#L107-L122), [`RaceDynamicsRacerView`](../../decomp/include/race_dynamics_leaves.h#L7-L12), [`RaceCollisionVehicleView`](../../decomp/include/race_collision_capture.h#L6-L13), [`RaceEliminationRacerView`](../../decomp/include/race_elimination.h), [`MenuSyncRacerView`](../../decomp/include/menu.h#L546-L593), and `RaceSoundRacerView` ([`race_sound_init.c`](../../decomp/src/race_sound_init.c#L21-L29)).

| Offset | Size | Type | Verified Role / Consumers |
| :--- | ---: | :--- | :--- |
| `0x0000` | 8 | `double` | World position X (`racer_0008`..`000c` hold Y words in sync packet) |
| `0x0008` | 8 | `double` | World position Y (elevation; `RaceDynamicsRacerView.y`) |
| `0x0010` | 8 | `double` | World position Z |
| `0x0018..0x002F` | 24 | `double[3]` | Linear velocity / delta (X, Y, Z) |
| `0x0030..0x0047` | 24 | `double[3]` | Traction / acceleration vector (X, Y, Z) |
| `0x0048..0x0087` | 64 | `double[8]` | Rear (`0x48`/`0x50`) and front (`0x68`/`0x70`) axle positions & velocities (`0x48`/`0x50` also feed spatial engine sound coordinates) |
| `0x0088..0x00A7` | 32 | `double[4]` | Angular drag & wheel orientation terms (`0x90`, `0xA0` synced in Type 5 packet) |
| `0x00B0..0x00C7` | 24 | `double[3]` | Filtered steering/wheel state (`0xB0` filtered by `Race_UpdateCameraSmoothing`; `0xB8`/`0xC0` synced) |
| `0x00F8` | 8 | `double` | Heading yaw angle (radians) |
| `0x0100` | 8 | `double` | Longitudinal pitch angle (radians) |
| `0x0108` | 8 | `double` | Pitch/roll angular rate or tilt (synced in `MenuRaceStatePacket`) |
| `0x0110` | 8 | `double` | Chassis roll angle (radians; synced in `MenuRaceStatePacket`) |
| `0x0118` | 8 | `double` | Longitudinal speed / steering metric (`race_ai_control.c`) |
| `0x0120` | 8 | `double` | Ground contact elevation Y (`RaceDynamicsRacerView.ground_y`) |
| `0x0128` | 8 | `double` | Rear ground elevation Y |
| `0x0150..0x015F` | 16 | `int32_t[4]` | Per-wheel surface hit material/ID |
| `0x0170..0x026F` | 256 | `int32_t[64]` | 4 wheels × 16 ints surface query cache |
| `0x0270` | 4 | `int32_t` | `airborne` flag (`1` = off ground; cleared by `Race_HandleVehicleLanding`) |
| `0x0274` | 4 | `int32_t` | Landing impact word (`opaque274`) |
| `0x0278` | 4 | `int32_t` | `landing_impact` event flag |
| `0x027C` | 4 | `int32_t` | Current transmission gear |
| `0x0280` | 8 | `double` | Gear/speed display value |
| `0x0288` | 8 | `double` | RPM/curve lookup input (`* 2`, clamped `1..199`, in `Race_UpdateEngineVoice`) |
| `0x0290` | 8 | `double` | Smoothed engine RPM |
| `0x0298..0x029F` | 8 | `int32_t[2]` | Throttle / brake input words |
| `0x02F8` | 4 | `int32_t` | Handbrake / brake state word (written `10` by vehicle-camera updater) |
| `0x033C` | 4 | `int32_t` | Active chassis surface material |
| `0x0344..0x0350` | 16 | `int32_t[4]` | Sector checkpoint pass flags & next checkpoint index |
| `0x0354..0x035C` | 12 | `int32_t[3]` | Wreck / crash / elimination state flags (`0x354` = `alternate_height` in collision capture) |
| `0x0364` | 4 | `int32_t` | Current track road-sequence section index |
| `0x0368..0x036C` | 8 | `int32_t[2]` | Target road section & surface node indices |
| `0x0374` | 4 | `int32_t` | Completed laps (`completed_laps`; cleared on player departure event `102`) |
| `0x0378` | 4 | `int32_t` | Quarter-node progress gate (`quarter_node_progress_gate`) |
| `0x039C` | 4 | `int32_t` | Current race standing rank (`current_standing_rank`) |
| `0x03A0` | 4 | `int32_t` | Finish order group (byte `+0xC2` in Type 5 sync packet) |
| `0x03A4` | 8 | `double` | Race/finish time snapshot (unaligned `race_time_snapshot_low`/`high`; synced in Type 5) |
| `0x03BC..0x03D3` | 24 | `double[3]` | Lap split times |
| `0x0528` | 4 | `int32_t` | `has_quit_or_finished` (`1` = finished/quit; byte `+0xC3` in Type 5) |
| `0x0534` | 8 | `double` | Turbo charge (`100.0` = full in `race_ai_control.c`) |
| `0x053C` | 4 | `int32_t` | Turbo active flag (byte `+0xC1` in Type 5) |
| `0x0540` | 4 | `int32_t` | Turbo flash timer |
| `0x0554..0x0560` | 16 | `int32_t[4]` | Suspension override, damage flag, detached wheel mask, wreck debris flag (`0x560` byte `+0xC4` in Type 5) |
| `0x0580` | 4 | `int32_t` | Wrong-way warning timer (clamped `<= 120` on increase; see [race-wrong-way.md](../ports/race-wrong-way.md)) |
| `0x0584..0x0593` | 16 | `double[2]` | Chassis roll/pitch visual spring states |
| `0x05A8` | 4 | `uint32_t` | Synced word in `MenuRaceStatePacket` (`+0xAC`) |
| `0x05AC..0x05B3` | 8 | `int32_t[2]` | Front/rear axle longitudinal offsets |
| `0x05D4..0x0604` | — | `int32_t` | Finish (`0x5D4`), turn-warning (`0x5F8`), and podium (`0x604`) banner flags |
| `0x0608` | 4 | `int32_t` | `race_progress_adjustment` (standings tie/progress contribution) |
| `0x060C` | 8 | `double` | Elimination / water-splash accumulator |
| `0x0640..0x064F` | 16 | `double[2]` | Collision velocity X/Z (`RaceCollisionVehicleView`) |
| `0x0650..0x0657` | 8 | `int32_t[2]` | Engine audio voice handles (`00_A`, `01_A`) |
| `0x0658..0x0977` | 800 | `uint8_t[4][200]` | Copied `ENGINE.INF` tables (`+0x658` pitch0, `+0x720` vol0, `+0x7E8` pitch1, `+0x8B0` vol1) |
| `0x0978..0x097F` | 8 | `int32_t[2]` | Surface audio voice handles (skid/roll) |
| `0x099C..0x4843` | ~16 KB | opaque | Internal collision/mesh/geometry scratch & tail buffers (active code accesses `0x99C`, `0x9A8`, `0x9B0`, `0x4830`, `0x4834`, `0x483C`) |
| `0x4844` | 4 | `int32_t` | Synced network command word (`MenuSyncRacerView.field_4844`) |
| `0x4848` | 4 | `int32_t` | `tracking_gate` (nonzero skips `Race_UpdateCameraTracking`) |

---

### 1.2 Per-Racer Physics & Dynamics Block (`g_pVehicleCameraStates`, VA `0x00563D54`, stride `0x1D0` = 464 bytes)

Despite its historical global name, this 464-byte array holds **per-racer physics, steering, transform points, and collision contact scratch** (verified in [`RaceDynamicsCameraView`](../../decomp/include/race_dynamics_leaves.h#L14-L20), [`RaceCollisionCameraView`](../../decomp/include/race_collision_capture.h#L14), and [`MenuSyncCameraView`](../../decomp/include/menu.h#L594-L641)).

| Offset | Size | Type | Verified Field |
| :--- | ---: | :--- | :--- |
| `0x000..0x027` | 40 | opaque | Prefix (`opaque0`) |
| `0x028` | 8 | `double` | Heading/tracking `angle` (synced in Type 5) |
| `0x030` | 8 | `double` | Synced `field_0030` |
| `0x038..0x067` | 48 | `uint32_t[]` | Previous/current synced pairs (`0x38`/`0x40`, `0x50`/`0x58`) |
| `0x068`, `0x070` | 16 | `double[2]` | Position `x`, `z` (`RaceDynamicsCameraView`) |
| `0x078`, `0x080` | 16 | `double[2]` | `velocity_x`, `velocity_z` |
| `0x098` | 8 | `double` | Scalar speed checked by AI braking & recovery (`race_ai_control.c`) |
| `0x0A8` | 1–4 | `MenuSyncFlag` | State flag byte (`+0xC5` in Type 5 sync packet) |
| `0x0AC` | 8 | `double` | Smoothed steering output (`Race_UpdateCameraSmoothing`) |
| `0x0C4..0x0CB` | 8 | `uint32_t[2]` | Synced word pair |
| `0x0D4` | 1–4 | `MenuSyncFlag` | Camera/control mode flag (byte `+0xC0` in Type 5; written by vehicle-camera updater) |
| `0x0F0..0x12F` | 64 | `double[8]` | `local_x[4]` (`0x0F0`), `local_z[4]` (`0x110`) wheel/corner offsets |
| `0x138..0x177` | 64 | `RaceDynamicsPoint[4]` | `unscaled[4]` rotated X/Z pairs (`Race_TransformFourPoints`, RVA `0x0FEE0`) |
| `0x178..0x1B7` | 64 | `RaceDynamicsPoint[4]` | `scaled[4]` rotated & scaled X/Z pairs |
| `0x1B8..0x1CF` | 24 | `double[3]` | Collision `impact`, `contact_x`, `contact_z` (synced in Type 5) |

---

### 1.3 Chase Camera Config (`ChaseCameraConfig`, `g_pVehicleConfigs`, VA `0x005DAFF4`, stride `0xC8` = 200 bytes)

Packed layout declared as [`ChaseCameraConfig`](../../decomp/include/race_structures.h) with compile-time `sizeof`/`offsetof` assertions. Per-viewport/vehicle chase camera parameters and damped eye/target state (see [`decomp/src/race_chase_camera.c`](../../decomp/src/race_chase_camera.c)):
`cam_height` (`0x00`), `camera_yaw` (`0x08`), `camera_pitch` (`0x28`), `chase_cam_dist_factor` (`0x30`), `cam_param1`/`2` (`0x38`/`0x3C`), `pitch_offset` (`0x48`), `chase_target_height` (`0x50`), `chase_camera_distance` (`0x54`), `viewport_h`/`w` (`0x58`/`0x5C`), `camera_fov_preset` (`0x64`), `yaw_lag_angle`/`pitch_lag_angle` (`0x68`/`0x70`), `target_pos` (`0x78..0x8F`), `cam_pos` (`0x90..0xA7`), `vehicle_yaw`/`pitch` (`0xA8`/`0xB0`), `camera_yaw_desired` (`0xB8`), `elevation_smooth_offset` (`0xC0`).

### 1.4 AI Tuning & Spline Tracking (`RacerAiStats`, `g_pRacerStats`, VA `0x0063A018`, stride `0x7C` = 124 bytes)

Packed layout declared as [`RacerAiStats`](../../decomp/include/race_structures.h) with compile-time `sizeof`/`offsetof` assertions. Allocated by [`Race_LoadTrackSplines`](../../decomp/src/track_spline_load.c#L113-L140) (VA `0x00414E40`) and consumed by [`decomp/src/race_ai_control.c`](../../decomp/src/race_ai_control.c):

| Offset | Size | Type | Meaning |
| :--- | ---: | :--- | :--- |
| `0x00..0x2F` | 48 | `double[6]` | Copied from `g_trackSplineModelTuning[model].values[0..5]` (`values[0]` scaled by `0.7` tier 1, `0.4` tiers 2/3) |
| `0x38..0x47` | 16 | `double[2]` | Copied from `values[6..7]` (`curveinflu`/`slopeinflu` weights) |
| `0x48` | 4 | `int32_t` | Truncated `values[8]` (`sight` lookahead) |
| `0x54` | 4 | `int32_t` | Last requested throttle output |
| `0x58` | 8 | `double` | Lateral track progress across active road segment |
| `0x60` | 4 | `int32_t` | Recovery/stuck counter |
| `0x64` | 2 | `int16_t` | Selected fork rail (`0` or `1`) |
| `0x66` | 2 | `int16_t` | Active AI decision-point mode |
| `0x68` | 4 | `int32_t` | Previous absolute section index |
| `0x6C` | 8 | `double` | Random roll sample (`[0, 1)`) for fork choice |
| `0x74` | 8 | `double` | Smoothed AI steering command |

### 1.5 Player & Viewport Slot (`GamePlayerDescriptor`, `g_pGamePlayers`, VA `0x00552FFC`, stride `0x4C` = 76 bytes)

Packed layout declared as [`GamePlayerDescriptor`](../../decomp/include/race_structures.h) with compile-time `sizeof`/`offsetof` assertions. Populated by `Race_LoadSavedSettings` ([`decomp/src/race.c`](../../decomp/src/race.c#L2348-L2380)):
- `+0x00` `int32_t`: `car_model_id` (from `ign_win.btz` `+0x1C`)
- `+0x04` `int32_t`: `controller_kind` (`1` = AI, else human/network; from `+0x15F`)
- `+0x08` `int32_t`: `input_device` (from `+0x123`)
- `+0x0C` `int32_t`: `status_or_points` (from `+0x48`)
- `+0x10..0x17`: `racer_icon_idx` / state words
- `+0x18` `int32_t`: `control_mode` (transmission/mode; from `+0x12B`)
- `+0x1C..0x23` `uint8_t[8]`: Active keyboard scan-code bindings (Mirror mode swaps bytes `0x1C`/`0x1D`)
- `+0x2C..0x3B` `int32_t[4]`: Viewport clip bounds (`vp_x1`, `vp_y1`, `vp_x2`, `vp_y2`)
- `+0x3C..0x4B` `char[16]`: NUL-terminated driver name (from `ign_win.btz` `+0x6C`)

---

## 2. Track, Surface & Spatial Raycasting

| Struct | Size | Header | Key Fields / Notes |
| :--- | ---: | :--- | :--- |
| `MenuSpatialRaycastCell` | 12 B | [`menu_spatial_raycast.h`](../../decomp/include/menu_spatial_raycast.h#L15-L19) | `positive`, `negative` pointers (disk: `table2_offset`, `table1_offset`), `uint16_t negative_count` (`+8`), `positive_count` (`+10`). |
| `MenuSpatialRaycastResult` | 64 B | [`menu_spatial_raycast.h`](../../decomp/include/menu_spatial_raycast.h#L7-L13) | `kind` (`+0`, `-1` on miss), `normal_x/y/z` (`+4..+15`), `LisaObjectVertex vertices[3]` (`+16..+51`), `owner` (`+52`), `option_b` (`+56`), `option_a` (`+60`). |
| `MenuSpatialRaycastScratch` | 88 B | [`menu_spatial_raycast.h`](../../decomp/include/menu_spatial_raycast.h#L20-L30) | `selected`, `kind`, `translation`, `vertices[3]`, `owner`, `option_b/a`, `score`, `query_z/x`, `cursor`, `cell`. |
| `SrfHeader` / `SrfTriangle` | 36 B / 24 B | [srf.md](../formats/srf.md) | 9-word header; 2D half-triangle (`x_base`, `z_base`, `slope1`, `slope2`, `flags_dz`, `poly_offset`, `v_ptr`). |
| `PlcObject` | 20 B | [plc.md](../formats/plc.md) | `submesh_offset`, `model_type` (12-bit archetype + 20-bit flags), `pos_x/y/z`. |
| `TrackSplineNode` | 75 B | [`track_spline_load.h`](../../decomp/include/track_spline_load.h#L7-L13) | `kind` (`+0`), `tag` (`+1`), `x/y/z` (`+2..13`), `end_x/y/z` (`+14..25`), `inset_x/z`, `end_inset_x/z` (`+26..41`), `float heading[8]` (`+42..73`), `split` (`+74`). |
| `TrackSplineModelTuning` | 72 B | [`track_spline_load.h`](../../decomp/include/track_spline_load.h#L20) | 9 `double` AI tuning values (`g_trackSplineModelTuning[11]`). |
| `RaceRoadPlacementIndex` | 12 B | [`race_road_sequence.h`](../../decomp/include/race_road_sequence.h) | Maps `.PLC` placements to ordered road sections. |
| `RaceCheckpointRecord` | 152 B | [`race_checkpoint_collision.h`](../../decomp/include/race_checkpoint_collision.h) | Split/timing gate geometry, position `double[3]`, mass/inertia, animation timer/ticks. |
| `PosKeyframe` | 24 B | [pos.md](../formats/pos.md) | 3 position deltas (`pos_x/y/z`) + 3 rotation parameters in tenths of a degree (`rot_x/y/z`). |

---

## 3. Lisa3D Scene, Rasterizer & DirectDraw Surfaces

| Struct | Size | Header | Key Fields / Notes |
| :--- | ---: | :--- | :--- |
| `LisaCamera` | 168 B | [`lisa3d.h`](../../decomp/include/lisa3d.h#L15-L34) | `double position[3]`, `LisaCameraAngle rotation[3]`, `double zoom` (`+0x30`), `render_pass_options[9]` (`+0x58` detail mode), `transformed_vertex_count` (`+0x5C`), `visible_object_count` (`+0x60`), `depth_command_count` (`+0x68`), `projection_scale_x/y` (`+0x80`/`0x84`), `depth_bias` (`+0x88`), `screen_center_x/y` (`+0x9C`/`0xA0`), `projection_mode` (`+0xA4`). |
| `LisaSpatialObject` | 42 B | [`lisa3d.h`](../../decomp/include/lisa3d.h) | Live scene object entry in `g_lisaSpatialObjects`; `position_x/y/z` (`+12/+16/+20`), `int16_t option_a` (`+30`), `option_b` (`+32`). |
| `LisaObjectDescriptor` | 32 B | [`lisa3d.h`](../../decomp/include/lisa3d.h) | Animated/dynamic object pose descriptor (`object` pointer, `position_x/y/z`, `parameter_x/y/z` in tenths of a degree). |
| `MshPolygon` | 44 B | [msh_tri.md](../formats/msh_tri.md) | `header` (low byte opcode), `vi0..vi2`, fixed-point `tu0..tv2`, texture page byte offset `extra`. |
| `MenuRasterContext` | 32 B | [`raster_context.h`](../../decomp/include/raster_context.h) | Framebuffer, pitch, clip bounds, and command list pointers passed to rasterizer execution. |
| `LisaRasterClearCommand` / `Textured` / `Composited` | 12 / 36 / 40 B | [`lisa3d.h`](../../decomp/include/lisa3d.h#L49-L98) | Depth-bucket linked command packets (`LisaRasterQuadCommand`, point/line/billboard packets also declared in `lisa3d.h`). |
| `GfxTriangle*` / `GfxSprite*` | 8–116 B | [`renderer.h`](../../decomp/include/renderer.h) | Span edge records (12 B), edge step state (32 B), textured packet (60 B), transformed sprite scratch (116 B). |
| `GfxSurfaceRecord` | 48 B | [`surface.h`](../../decomp/include/surface.h) | DirectDraw wrapper: `active`, `restore_marker`, `locked` (`+8`), `lock_mode` (`+12`), `read_pixels` (`+16`), `write_pixels` (`+20`), `pitch_bytes` (`+24`), `width` (`+28`), `height` (`+32`), `bit_depth` (`+36`), `storage_kind`, `LPDIRECTDRAWSURFACE surface` (`+44`). |

---

## 4. Memory Pools & Graphics Resource Library

| Struct | Size | Header | Key Fields / Notes |
| :--- | ---: | :--- | :--- |
| `MemAllocationRecord` | 8 B | [`mem.h`](../../decomp/include/mem.h#L13-L16) | `void *pointer`, `unsigned int size`. |
| `MemAllocationPage` | 256 B | [`mem.h`](../../decomp/include/mem.h#L18-L20) | `MemAllocationRecord *blocks[64]` (`16` records per block). |
| `MemPool` | 320 B | [`mem.h`](../../decomp/include/mem.h#L22-L25) | `char name[64]`, `MemAllocationPage *pages[64]` (256 pools in `g_memPools`). |
| `GfxSpriteHandle` / `Descriptor` | 12 B / 64 B | [`geputget.h`](../../decomp/include/geputget.h) | Sprite handle indirection and pixel/ownership descriptor. |
| `GfxSpritePackingNode` / `Bucket` | 24 B / 8 B | [`geputget.h`](../../decomp/include/geputget.h) | 257-bucket sprite page packer nodes. |
| `FontSlot` | 1,600 B | [`geputget.h`](../../decomp/include/geputget.h) | `.LFT` v100 runtime slot (30 slots in `g_fonts`; metadata, 224 glyph handles/widths, alignment). |
| `GfxPrimitiveDescriptorView` | 60 B | [`graphics_primitive_descriptor.h`](../../decomp/include/graphics_primitive_descriptor.h) | Graphics library primitive template/instance layout. |
| `GfxNamedPrimitiveDescriptor` | 77 B | [`graphics_chunk_parser_views.h`](../../decomp/include/graphics_chunk_parser_views.h#L26-L31) | 37-byte default prefix + `owned_name` (`+37`) + `owned_parameters` (`+41`) + 32-byte tail. |
| `GfxSecondaryDescriptor` | 44 B | [`graphics_chunk_parser_views.h`](../../decomp/include/graphics_chunk_parser_views.h#L8-L13) | Secondary resource record (`opaque_prefix[6]`, `opaque24`, `opaque36`, `opaque40`). |
| `GfxPrimitiveKind1Parameters` | 36 B | [`graphics_chunk_parser_views.h`](../../decomp/include/graphics_chunk_parser_views.h#L14-L24) | Kind-1 vertex/parameter array container. |
| `ChunkInputNode` / `TextureNode` | 12 B / 36 B | [`chunk_input.h`](../../decomp/include/chunk_input.h) | Resource chunk parser linked list nodes. |

---

## 5. Menu UI, Script Player & Persistent Settings

| Struct | Size | Header / Source | Key Fields / Notes |
| :--- | ---: | :--- | :--- |
| `MenuPersistentSettings` | `0x597` (1,431 B) | [`menu_settings.h`](../../decomp/include/menu_settings.h) | Packed `ign_win.btz` layout (see [btz.md](../formats/btz.md)). |
| `MenuTrackRecord` | 60 B | [`menu_settings.h`](../../decomp/include/menu_settings.h#L14-L17) | `char names[5][4]` (`+0`), `MenuRecordTime times[5]` (`+20`, 5 doubles). |
| `MenuPageRuntime` | `0x372` (882 B) | [`menu_runtime.h`](../../decomp/include/menu_runtime.h) | Active menu page runtime state. |
| `MenuWidgetSpriteRequest` | 32 B | [`menu_runtime.h`](../../decomp/include/menu_runtime.h) | Widget sprite draw/refresh request. |
| `MenuBackgroundNode` | 24 B | [`menu.h`](../../decomp/include/menu.h) | `x`, `x_end` (`+4`), `y` (`+8`), `field_c`, `flags` (`+0x10`), `next` (`+0x14`). |
| `MenuCdpStream` | 34 B | [`menu.h`](../../decomp/include/menu.h) | Runtime `.CDP` playback state (see [cdp.md](../formats/cdp.md)). |
| `MenuScriptFrame` / `TextureRecord` / `QuadPacket` | 12 / 28 / 36 B | [`menu.h`](../../decomp/include/menu.h) | Expanded `.PFM` `li00`/`li02`/`li03` script records (see [pfm_psq.md](../formats/pfm_psq.md)). |
| `MenuConfig` pools | 24 / 28 / 22 / 24 B | [`windows_menu_configuration.md`](windows_menu_configuration.md) | 145 pages (24 B), 505 items (28 B), 108 editors (22 B), 2,052 visuals (24 B) across 6 languages. |

---

## 6. Race VFX, Particles, HUD & Ghost Recording

| Struct | Size | Header | Key Fields / Notes |
| :--- | ---: | :--- | :--- |
| `SceneryParticle` | 100 B | [`scenery_particle.h`](../../decomp/include/scenery_particle.h) | `type`, fixed-point `pos_x/y/z` (`× 1024`), `vel_x/y/z`, `drag`, `gravity`, `rot_x/y/z`, `life` (`+0x50`). 200 slots in `g_SceneryParticles`. |
| `RaceNotification` | 120 B | [`race.h`](../../decomp/include/race.h#L17-L24) | `active`, `char text[100]`, `duration_ticks`, `y_offset`, `elapsed_ticks`, `target_player` (`-1` = all). 5 slots max. |
| `RaceGhostSaveImage` | `0x49D4C` (302,412 B) | [`race_ghost_save.h`](../../decomp/include/race_ghost_save.h) | Packed `.GST` file image (see [gst.md](../formats/gst.md)). |
| `RaceCaptureRecord` | 14 B | [`race_collision_capture.h`](../../decomp/include/race_collision_capture.h#L17) | Seven `int16_t`: `x`, `y`, `z`, `pitch`, `heading`, `roll`, `progress`. |
| `RaceEnvironmentalSource` / `SceneryParticleSource` / `DopplerSource` | 12 / 16 / 8 B | [`race_scene_init.c`](../../decomp/src/race_scene_init.c#L28-L33), [`race_doppler_update.h`](../../decomp/include/race_doppler_update.h) | Per-object environmental, weather-particle, and doppler emitters. |
| `RaceSkidGeneratedMesh` / `RaceLightningMesh` | 196 / 652 B | [`race_vehicle_effects.h`](../../decomp/include/race_vehicle_effects.h), [`race_particle_palette.h`](../../decomp/include/race_particle_palette.h) | Dynamic skidmark and lightning geometry buffers. |

---

## 7. Audio, DirectInput & DirectPlay Networking

| Struct | Size | Header / Source | Key Fields / Notes |
| :--- | ---: | :--- | :--- |
| `SoundRequest` | 32 B | [`audio.h`](../../decomp/include/audio.h#L14-L23) | `bank_index`, `group_index`, `sample_index`, `loop_remaining`, `volume`, `frequency`, `priority_bias`, `retention_mode`. |
| `SoundSample` | 96 B | [`audio.h`](../../decomp/include/audio.h#L25-L35) | `data`, `length`, `loop_start` (`+8`), `loop_length` (`+12`), `uint8_t envelope[64]`, `bits_per_sample`, `sample_rate`, `chunk_reciprocal`, `envelope_shift`. |
| `SoundVoice` | 36 B | [`audio.h`](../../decomp/include/audio.h#L37-L47) | `sample`, `position_int`, `position_frac`, `volume`, `frequency`, `loop_remaining`, `priority_bias`, `retention_mode`, `next_active`. |
| `SoundVoicePool` | 10,252 B | [`audio.h`](../../decomp/include/audio.h#L49-L55) | `active_head`, `SoundVoice voices[256]`, `free_stack[256]`, `free_count`, `master_volume`. |
| `AudioMixerBinding` / `Scratch` / `RowCursor` | 12 / 32 / 20 B | [`audio.h`](../../decomp/include/audio.h#L57-L80) | Fixed-point software mixer state (`volume_table`, `sample_rate`, `master_volume`, per-chunk step/cursor). |
| `SoundInitConfig` | 12 B | [`audio.h`](../../decomp/include/audio.h) | `channels` (100), `latency_ticks` (5 menu / 10 race), `max_voices` (2 menu / 6 race). |
| `JoystickDeviceState` | 68 B | [`joystick.h`](../../decomp/include/joystick.h) | Calibrated DirectInput/WinMM joystick state. |
| `NetworkCaps` / `PlayerRecord` / `SessionDesc` / `LocalState` | 40 / 100 / 80 / 200 B | [`network.h`](../../decomp/include/network.h) | DirectPlay 2a wrappers and session/player arrays (`23` remote slots). |
| `MenuLobbySettingsPacket` | 244 B | [`menu.c`](../../decomp/src/menu.c#L15172-L15182) | Type `6` wire broadcast (see [misc_formats.md](../formats/misc_formats.md)). |
| `MenuLobbyPlayerPacket` | 28 B (27 B wire) | [`menu.c`](../../decomp/src/menu.c#L15177-L15180) | Type `7` client reply (first 27 bytes transmitted). |
| `MenuRaceStatePacket` | 198 B | [`menu.h`](../../decomp/include/menu.h#L642-L700) | Type `5` in-race sync packet (`player_index`, `command`, `event`, racer/camera fields, 6 flag bytes). |
