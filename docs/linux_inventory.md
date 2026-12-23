# Linux behavior inventory

Phases 7 and 8 are complete on Linux x86-64 (see
[Phase 8 closure](#multiplayer-native-sdl-devices-compiler-sweep-and-phase-7-8-closure-batch-6b)).
ARM work (Phase 9) is deferred. Current inventory: **803 functions:
498 verified, 254 partial, 51 missing** (zero live-reachable missing
functions). The Windows conversion count
does not measure Linux completeness. Run `python -B tools/linux_inventory.py`
for the function inventory. It joins all reconstructed RVAs from the tracked
Windows records to portable review locations. A directory indicates a subsystem
to inspect. An address mention is a search hint only. Neither counts as a pass.
A missing helper means no equivalent was found in its subsystem. It may be
unused in ordinary play. Confirm reachability before treating it as a player
defect. For absent functions the review location is where integration belongs.
Test names resolve to `port/tests/replay_NAME.py`. Names ending in `.cpp`
are native test files in `port/tests/`. A related test exercises the
subsystem and may cover only a subset of each routine.

## Inventory summary by status and module

`python -B tools/linux_inventory.py` maps all **803** reconstructed Windows
functions across **68** active C modules:

| Status | Count | Meaning for 1:1 Linux parity |
| :--- | ---: | :--- |
| **`verified`** | **498** | Reused directly from `decomp/src/` or ported to `port/` and verified differentially against Windows `IGN_WIN.EXE` within documented scope. |
| **`partial`** | **254** | Working native Linux implementation exists in `port/` and executes in live gameplay, with documented partial differential scope (for example: Win32/DirectX/DirectSound/DirectPlay/CRT boundary differences, unexercised error paths, or multi-step wrappers verified via integration rather than isolated unit harnesses). |
| **`missing`** | **51** | No native equivalent needed in `port/`; **0 live-reachable gameplay functions**. Every one of the 51 functions has been audited as non-gameplay / dead / Win32-only (grouped below). |
| **Total** | **803** | `802` game functions + `1` thunk (`349` separate CRT functions are tracked outside the 803). |

### Audit of the 51 `missing` functions (zero live-reachable gameplay gaps)

- **Win32 DirectPlay session-picker dialog & callbacks (`7` in `network`)**: `Network_GetConstantTwo`, `Network_DialogCloseSession`, `Network_DialogEnableControl`, `Network_DialogFreeListItems`, `Network_DialogProviderCallback`, `Network_DialogEnumerateSessions`, `Network_DialogSessionCallback`.
- **Win32 DirectSound / CD-DA driver stubs (`4` in `audio`)**: `Audio_NoopCD`, `Audio_EjectCD`, `Audio_LockDirectSoundBuffer`, `Audio_UnlockDirectSoundBuffer`.
- **Offline spatial-tree builders, debug overlays & AI spline dumper (`12` in `menu`)**: `Menu_Noop`, `Menu_BuildSpatialGrid`, `Menu_PopulateSpatialGridCell`, `Menu_RegisterSpatialTreeNodes`, `Menu_EmitSpatialTreeNodeTriangles`, `Menu_DrawDebugInt`, `Menu_DrawDebugFloat`, `Menu_DrawDebugTrackRadar`, `Menu_DrawDebugRacerBars`, `Menu_DrawDebugCrosshair`, `Menu_DrawDebugPointStub`, `Menu_DumpAISplineLists`.
- **Uninstalled Win32 sprite callback stubs (`5` in `graphics_dispatch`)**: `Gfx_UninstalledSpriteCallback1`..`4`, `Gfx_InstallSpriteDispatch`.
- **Unused legacy/named primitive & lightmap-bake helpers and zero/void stubs (`15` in `graphics_resources` + `1` in `graphics_table_walk`)**: `Gfx_InitPrimitiveState`, `Gfx_AllocTrackedBytes`, `Gfx_FreePrimitiveBytes`, `Gfx_EnablePrimitiveControl`, `Gfx_FormatPrimitiveNameList`, `Gfx_PrimitiveNameListOpNative`, `Gfx_TickNamedPrimitivePrefix`, `Gfx_CopyNamedPrimitiveByStem`, `Gfx_LegacyNamedPrimitiveOpNative`, `Gfx_ResourceReturnZero`, `Gfx_ResourceReturnVoid`, `Gfx_ResourceNoopTwoArg`, `Gfx_FindOrAllocKeyedRecord`, `Gfx_FindKeyedRecord`, `Gfx_BakeResourceLightmaps`, `Gfx_FreeTrackedBytes`.
- **Unused chunk resource loaders (`3` in `chunk_input`)**: `ChunkInput_LoadResources`, `ChunkInput_FreeTextures`, `ChunkInput_ParseResourceEntries`.
- **Dead stubs / unused OS wrappers (`4`)**: `Lisa_ReturnZeroStubA`, `Lisa_ReturnZeroStubB` (`lisa3d`), `File_Rename` (`file`), `Mem_RegisterSecondaryHandle` (`mem`).

### Per-module breakdown (68 modules)

| Module | Total | Verified | Partial | Missing |
| :--- | ---: | ---: | ---: | ---: |
| `audio` | 67 | 37 | 26 | 4 |
| `audio_voice_mixer` | 4 | 3 | 1 | 0 |
| `chunk_input` | 9 | 6 | 0 | 3 |
| `color` | 14 | 12 | 2 | 0 |
| `file` | 9 | 0 | 8 | 1 |
| `font` | 7 | 5 | 2 | 0 |
| `game_state` | 1 | 0 | 1 | 0 |
| `graphics_dispatch` | 34 | 28 | 1 | 5 |
| `graphics_id_list` | 1 | 1 | 0 | 0 |
| `graphics_mesh_reader` | 6 | 4 | 2 | 0 |
| `graphics_resources` | 102 | 66 | 21 | 15 |
| `graphics_sine` | 3 | 3 | 0 | 0 |
| `graphics_sprite` | 1 | 1 | 0 | 0 |
| `graphics_table_walk` | 2 | 1 | 0 | 1 |
| `graphics_text_mesh` | 2 | 1 | 1 | 0 |
| `input` | 18 | 7 | 11 | 0 |
| `joystick` | 3 | 0 | 3 | 0 |
| `lisa3d` | 105 | 69 | 34 | 2 |
| `lisa_object_visibility` | 1 | 1 | 0 | 0 |
| `lisa_palette_filters` | 2 | 2 | 0 | 0 |
| `log` | 4 | 0 | 4 | 0 |
| `math3d` | 6 | 6 | 0 | 0 |
| `mem` | 19 | 1 | 17 | 1 |
| `menu` | 114 | 83 | 19 | 12 |
| `network` | 16 | 0 | 9 | 7 |
| `network_transport` | 4 | 0 | 4 | 0 |
| `platform` | 19 | 9 | 10 | 0 |
| `pos_animation` | 2 | 2 | 0 | 0 |
| `race` | 102 | 80 | 22 | 0 |
| `race_ai_control` | 1 | 0 | 1 | 0 |
| `race_ai_setup` | 1 | 1 | 0 | 0 |
| `race_chase_camera` | 1 | 1 | 0 | 0 |
| `race_collision_coordinator` | 1 | 0 | 1 | 0 |
| `race_collision_leaf` | 1 | 0 | 1 | 0 |
| `race_countdown` | 1 | 0 | 1 | 0 |
| `race_dynamics` | 2 | 1 | 1 | 0 |
| `race_easing` | 1 | 1 | 0 | 0 |
| `race_ghost_motion` | 2 | 0 | 2 | 0 |
| `race_ghost_save` | 1 | 0 | 1 | 0 |
| `race_ground_query` | 1 | 0 | 1 | 0 |
| `race_hud_load` | 2 | 2 | 0 | 0 |
| `race_midpoint` | 1 | 1 | 0 | 0 |
| `race_physics_tick` | 1 | 0 | 1 | 0 |
| `race_player_hud` | 1 | 0 | 1 | 0 |
| `race_results_helpers` | 2 | 1 | 1 | 0 |
| `race_results_ui` | 1 | 0 | 1 | 0 |
| `race_road_sequence` | 1 | 1 | 0 | 0 |
| `race_scene_init` | 1 | 0 | 1 | 0 |
| `race_sound_init` | 1 | 0 | 1 | 0 |
| `race_state_reset` | 1 | 0 | 1 | 0 |
| `race_teardown` | 2 | 2 | 0 | 0 |
| `race_torque_builder` | 1 | 1 | 0 | 0 |
| `race_vehicle_contacts` | 1 | 0 | 1 | 0 |
| `race_vehicle_effects` | 1 | 0 | 1 | 0 |
| `race_vehicle_setup` | 1 | 0 | 1 | 0 |
| `race_vehicle_wreck` | 1 | 1 | 0 | 0 |
| `race_weather_bounds` | 1 | 1 | 0 | 0 |
| `race_viewport` | 1 | 0 | 1 | 0 |
| `random` | 1 | 1 | 0 | 0 |
| `renderer` | 44 | 12 | 32 | 0 |
| `resources` | 1 | 1 | 0 | 0 |
| `scalar_math` | 5 | 4 | 1 | 0 |
| `screenshot` | 1 | 0 | 1 | 0 |
| `surface` | 23 | 22 | 1 | 0 |
| `track_placements` | 3 | 3 | 0 | 0 |
| `track_spline_load` | 1 | 1 | 0 | 0 |
| `vector_math` | 12 | 12 | 0 | 0 |
| `weather_init` | 1 | 0 | 1 | 0 |
| **Total (68 modules)** | **803** | **498** | **254** | **51** |

See [soft_ext80.md](soft_ext80.md) for the portable software 80-bit extended-precision math architecture and ARM64 readiness.

## Graphics and input startup

The [platform adapter](../port/game_time.py) compiles Game_InitSubsystems
and Game_ShutdownSubsystems with the backend selector, graphics open,
rebuild, palette and shutdown dispatchers and the two native sprite lifecycle
functions from [graphics_dispatch.c](../decomp/src/graphics_dispatch.c).
The [subsystem replay](../port/tests/replay_subsystems.py) compares 664
cases against the Windows executable. It checks callback order, return
values, palette pointer and initialization flag, including rejected backends,
failed installation callbacks and nonzero negative results. Input
shutdown still runs after graphics shutdown fails. The two native sprite
functions also run directly without service substitutions.

The [engine](../port/core/src/engine.cpp) opens the 640 × 480 surface
before initializing input. Entering the menu rebuilds at 320 × 200.
Subsequent resolution changes update the primary and backbuffer records.
The [camera tests](../port/tests/test_phase7_camera.cpp) check failed
opens and rebuilds, retry, shutdown and changes during a paused race.
A rejected display request leaves all records inactive. SDL retains the
last successful texture. The startup trace checks that pitch is zero
on the unlocked primary record. After each successful rebuild the engine
uploads the frame palette through Gfx_SetPaletteNative. The [display
replay](../port/tests/replay_display_keys.py) checks 146 Windows weather
and split-screen palettes and exercises paused resolution changes with rain.
It also compares four resized Linux frames with the same modes selected
before startup.

The [mode replay](../port/tests/replay_surface_modes.py) checks the
14 surface callback assignments against the Windows installer. The
[adapter](../port/surface_ops.py) binds the original assignments to typed
methods on each engine. It reuses the C record writes, attachment loops,
palette initialization and shutdown bank walk. The Windows open and
rebuild comparisons use the existing instrumented Win32 and DirectDraw
services. The 96 cases check all 26 records, display request counts,
return values, palette presence and RGB values at 640 × 480 × 8.
They cover zero and nonzero fullscreen flags, counts from −1 through 6,
and successful and rejected SetDisplayMode calls. The hardware-independent
surface flag is separate from the SDL window's fullscreen setting.

The primary is already active when a count of five or more is rejected
during creation. The pitch stays zero until the first lock. Fullscreen
rebuild releases the previous palette before requesting a display mode.
Open keeps it until the replacement palette is created. The 228 shutdown
cases compare palette ownership, active fields and retained interfaces
across all three banks. The native callback leaves the fullscreen chain
to the driver. Linux then clears its owned buffers at engine shutdown.
The comparison excludes platform window management, arbitrary COM failures,
changes to settings inside driver callbacks and physical input devices.

## Menu scene lifetime

Language selection draws on black. When the animated menu starts,
[scene setup](../port/core/src/menu/models.cpp) loads the backdrop and car
assets together. The [C adapter](../port/menu_preview.py) extracts the
initial camera, descriptor poses and first matching car lookup from
`menu.c`. The placement file determines descriptor order. An unknown
car ID uses the first descriptor.

The [scene replay](../port/tests/replay_menu_scene.py) runs the Windows
model allocation thunk and scene initializer with retail files. It checks
the 11-slot allocation, camera, mesh offsets, computed radii, poses and
13 lookup results across three Linux engine lifecycles. It substitutes
file and allocation services and skips the Windows backdrop, mip and
raster calls. Separate [backdrop](../port/tests/replay_backdrop.py) and
[menu frame](../port/tests/replay_menu_frames.py) comparisons cover the
1,124-frame loop and 880 complete menu frames. This covers working retail
assets at the 320 × 200 menu resolution. Linux owns the descriptors in
the scene and allocates them when the scene loads. CRT startup order and
allocation failures are outside the comparison.

Starting a race releases the animated background, model rotations,
scene sampling counter and preview sprite. Panel artwork stays available
for loading, pause and results. Engine shutdown releases the panel data,
fonts and sprite atlas. The [panel replay](../port/tests/replay_menu_panels.py)
compares six successful file opens, from empty to oversized, with the
Windows fixed-size read and free. It checks all 256 remap entries and
202 complete panel layers. A missing file still reports a load error.

## Lisa spatial grid and object lifetime

The [grid replay](../port/tests/replay_grid.py) compares 7,680 operations
on 256 grids with Windows. It compares the return value, descriptor slot
and state, the fields of each packed object and the order of the cell
chains after each operation. Five additional pools check allocation
order and exhaustion, including the 11 menu and 1,500 race slots.

The [mesh adapter](../port/lisa_scene.py) extracts both radius loops from
`lisa3d.c`. Creation sums the X and Y squares first. Replacement sums X
and Z first. The tests include unaligned meshes, zero vertices, explicit
radii, signed extremes and a wrapped distance estimate. Linux validates
the byte span before handing vertices to C.

[Grid placement](../port/core/src/gfx/lisa/lisa_grid.cpp) divides signed
coordinates by 256 and checks the resulting linear index. Updates check
inclusive world limits before a cell change. Detached pose changes need
no cell. Removal uses the stored pose and preserves the link. Returning
a detached slot preserves the descriptor and object until reuse.

Verification covers successful grid allocation at game dimensions,
valid descriptors and nonfaulting cell indices. Linux still rejects
out-of-storage accesses, linked or duplicate returns and malformed
meshes. It resets cached scene lists when replacing a grid. Windows
allocator failures, arbitrary pointer aliasing and stale handles after
reuse are outside this comparison.

## Lisa camera and visibility

The [matrix adapter](../port/object_matrix.py) extracts the Windows viewport
calibration, target orientation, visibility tables and perspective rejection
test from `lisa3d.c`. The [Linux collector](../port/core/src/gfx/lisa/lisa_camera.cpp)
walks grid handles in place of Windows pointers. It bounds grid accesses,
wraps angles outside the lookup table and rejects zero-depth divisions.

The [camera replay](../port/tests/replay_lisa_camera.py) checks all five
viewport outputs and all three angles against Windows in 1,029 cases.
These include fractional displacements, coincident targets, retained yaw,
and signed word limits. Windows negates an integer before converting to
double, which affects pitch at the negative limit.

Another 3,888 comparisons cover all 36 × 36 pitch and yaw buckets in
orthographic, perspective template and square scans. They compare candidate
counts and ordered object IDs in a 40 × 40 grid with region filters, stale
heads and stale children. The separate frustum routine `Lisa_CullObjects`
and the full race viewport routine remain partial.

## Animated scenery

The [POS adapter](../port/pos_frames.py) uses the preparation and playback
loops from pos_animation.c. The [keyframe replay](../port/tests/replay_pos.py)
compares 22,447 frames in 73 streams with Windows, including positions,
rotations and cursor changes at loop boundaries. A separate failure case
checks that a rejected grid move logs the error and advances the cursor.
The [scene replay](../port/tests/replay_scene.py) exercises the live grid.
The [clock replay](../port/tests/replay_game_time.py) compares playback counts
and both accumulator values in 216 cases, including millisecond wraparound.
Linux runs this 36 Hz loop after particle updates and before rendering.

## Race settings and grid lifetime

The [settings adapter](../port/race_settings.py) uses Race_SaveSettings from
race_teardown.c. Local races outside championship mode shuffle driver slots
when more than one racer participates. The [settings replay](../port/tests/replay_race_settings.py)
checks the saved order, screen size, resolution and next random seed against
288 Windows saves. The SDL profile callback handles the file write.
The [championship test](../port/tests/test_phase7_camera.cpp) checks the
advanced stage and order at fade-out and teardown, with the surface grid
released between saves and reloaded on restart. Linux releases the grid's
owned vectors in place of freeing one relocated Windows allocation.

The same adapter reads the teardown sequence from race_teardown.c.
The [teardown replay](../port/tests/replay_teardown.py) checks 23 calls,
including nine instrument font slots, and both Windows buffer clears.
It also exercises six live pause exits across three resolutions and both
view counts. The profile callback runs once inside Race_SaveSettings and
again after font and texture cleanup. Only the first write shuffles slots.
Finishing through the results fade adds an earlier Race_SaveSettings call.

Linux submits the palette with each cleared frame and releases the race
raster tables, spline storage and texture groups through their owning
containers. The championship test checks their lifetime across saves and
reload. The comparison covers the orchestration and observable resource
lifetime. DirectDraw handle internals, Windows allocation addresses and
the leaked item pointer arrays are outside this comparison.

## Track surface queries

The [surface adapter](../port/spatial_query.py) takes both signed span
tests, the height quotient and candidate scoring from menu.c. Linux checks
serialized references, decodes vertices and writes the selected normal,
translated triangle and object fields in race/ground.cpp.
The [surface replay](../port/tests/replay_surface.py) checks all 16 output
words for 29,139 queries across seven tracks, including 17,392 overlapping
hits, edge probes and extreme vertical positions. It requires both Windows
span routines and the height helper to run on each track.

The replay also runs Menu_LoadSpatialGrid and Menu_SaveSpatialGrid in
sequence, setting the three build cursors to the loaded table ends. All
3,254,868 bytes of the seven retail grids match the Windows File_Write
payloads and the input files. The [Linux codec](../port/core/src/formats/track_formats.cpp)
keeps object and cell offsets and converts the two node lists to indices.
The serializer returns bytes to its caller. There is no known retail save
call site. Building new grids from meshes remains open.

## Vehicle camera setup and view selection

The [viewport adapter](../port/viewport_c.py) compiles the vehicle camera
initializer from race.c. Linux supplies storage for a stable roster of one
to eight racers. The [setup replay](../port/tests/replay_view_setup.py)
compares every byte of each 200-byte record, six global camera values
and the reset flag with Windows. It checks the records again after calling
Race_UpdateIntroCamera for every active slot at seven times, including
both sides of the strict 30 and 120 boundaries. All 252 cases use the
game's 53-bit precision. This excludes Windows pool accounting, allocation
failure and roster changes during allocation.

The intro helper is verified in isolation. No gameplay caller was identified,
so Linux does not schedule it. The same replay compares 24 rendered camera
poses using different driver positions and independent rear-view switches.
The primary view follows the leader. The secondary view follows driver two.
Large cancelling pitch terms distinguish the original addition orders.
Race_RenderViewportFrame remains partial because these tests cover only
part of the frame, including neither the debug controls nor every HUD path.

## Finish camera and leader selection

The [viewport adapter](../port/viewport_c.py) now uses the C orbit, zoom
and flyby calculations. The second split view uses pose zero during a fixed
flyby. The [finish replay](../port/tests/replay_flyby.py) compares 42 poses
and 1,504 updates through the Linux finish-camera selection path.

The [leader adapter](../port/results_c.py) uses Race_UpdateLeader from race.c.
Verification covers stable rosters up to eight racers with an explicit prior
word. The replay compares the returned rank, leader index and debounce timer
for 284 updates across 196 cases including ties, signed wrap, disqualified
racers, pursuit mode and repeated switches. The original reads an incoming
stack word when no rank qualifies. Linux passes zero in live races. The
viewport resets the leader and camera angle on that path, but the unused
timer may differ for other incoming words. Tests exercise several prior words
directly. Changing the roster during a call, aliasing global storage and
invalid Windows pointers are outside this comparison.

## First review of all 803 functions

The initial review found 583 partial correspondences, 211 missing equivalents
and nine unverified mappings. These counts include stubs and platform-specific
helpers. They cannot estimate playability or the percentage of work left.
The inventory now fails on a missing review or a nonexistent review path.

The counts track function dispositions. A synchronized player path adds
coverage to each function it exercises. A partial row changes to verified
when its documented behavior has an equivalent native path and sufficient
comparison evidence. For example, Canada Time Trial now matches both
results exits and save files. Race_UpdateResultsUi still has open visual
and mode branches, and Race_SaveGhostAndStandings still has open
progression and file-error branches. The player-path evidence is recorded
under [completion evidence](#completion-evidence).

[Game_InitGame](../decomp/src/platform.c#L370) sets state 2 before resource
loading. Game_InitState then sets state 1 even with no media, before the
dispatcher can enter the CD prompt. Linux compiles that C initializer with
per-engine fields and device callbacks. [Startup replay](../port/tests/replay_startup.py)
compares eight initializations against Windows with the two device calls
intercepted, including the final camera shake word. The separate prompt
routine remains missing if state 2 is dispatched independently. The file
backend checks insertion, replacement and removal on status queries. A
replacement with an identical track layout and no intervening removal
cannot be distinguished from the same disc.

The [transition adapter](../port/wave_c.py)
compiles the C gradient builder and both C wave routines. The first wave
initializes a shared immutable table. The [wave replay](../port/tests/replay_wave.py)
compares all 324,000 gradient bytes and every pixel of 141 menu frames.
For race waves, it compares full framebuffer checksums for all 306 steps
from −1 through 100 across 320×200, 640×480 and 800×600. The race reference
runs the reviewed C body under VC4.2 with the live x87 precision setting.
Its synthetic 640×480 checkpoint also matches the recorded checksum from
the original bytes. Pool allocation, Menu_UpdateAudio and the calling
timers are separate.

On a local race exit Linux resets navigation to the language root and
restarts the backdrop. As in Windows, a queued Enter confirms the saved
language on the first control poll. The main menu opens on row zero with
timer 0x004BE5A8 set to 0.01. Restarts and next rounds stay in the race.
The Linux --no-intro switch on a fresh launch still skips the opening wave.

The [clock replay](../port/tests/replay_menu_clock.py) checks the Enter edge
from Windows Menu_Tick with load_settings cleared, then feeds it to the
initialized Windows preview and language callback for all six languages.
The native test checks the same page, depth, selection and timer, a black
first frame and a visible menu after 50 steps of 16 ms. The replay compares
56 timer updates and wave arguments (the latter rounded to six decimals).
The [pause replay](../port/tests/replay_pause.py) follows a live quit
through main menu, race mode, car choice and a new race. The Windows
comparison substitutes file, audio and scene services. Linux keeps profile
values in memory across the return, so an external edit of the settings
file during a race remains outside this coverage.

## Foundation and asset handling

[Memory pools](../port/core/src/foundation/memory_pool.cpp) implement a
single callback pass. Windows can register a second pass and has a dedicated
fatal allocation path. The [file service](../port/core/src/foundation/vfs_file.cpp)
reads complete files through the virtual filesystem. Native profile replacement
and ghost removal use application-specific file operations. The general Windows
rename and delete services have no corresponding file-service methods.

[3DS and text mesh parsing](../port/core/src/formats/menu_3d_formats.cpp)
has synthetic coverage. Resource-list parsing, allocation and texture teardown
in the Windows chunk loader still need a consumer audit. The [lighting replay](../port/tests/replay_lightmap.py)
compares the six [C lighting routines](../port/lightmap_c.py) with the Windows
image across 307 cases. It checks complete buffers for RGB expansion,
clearing, quantization, modulation and light accumulation, including negative
strides, overlapping inputs and outputs, saturation and untouched padding.
Triangle setup compares every vertex and UV byte, including a near tie in
edge selection. The mesh stores floating-point positions. Linux keeps the
outputs in caller-owned arrays and rejects invalid mesh indices. The native
modulator guards invalid dimensions. The replay covers valid surfaces only.
The Windows resource manager defaults to baking disabled. End-to-end
resource baking remains open.

## What the native build uses

The [port plan](portable_cpp_plan.md) chose a separate C++20 core.
[The native build](../port/CMakeLists.txt) compiles that core and its backends.
The Windows reconstruction provides reference behavior. Completing a C routine
does not automatically connect it to the native game.

Run the read-only source probe from the checkout with
`python ../run-build-scratch.py -- python -B tools/linux_c_reuse.py`.
It compiles each unchanged C translation unit owning a reconstructed function
into a temporary object and lists either the first error or undefined symbols.
It does not link or execute those objects.

On x86-64 Linux with Clang, 5 of 68 compiled unchanged. These were
`color`, `random`, `race_torque_builder`, `scalar_math` and `vector_math`.
Of the others, 53 first failed layout assertions, 9 lacked headers and
`game_state` had an incompatible declaration for `memset`. One shared
header can block many files. These counts say nothing about how many
individual routines require changes.

For example, [menu layout checks](../decomp/include/menu_runtime.h) assume
32-bit offsets. [Surface code](../decomp/src/surface.c) uses DirectDraw.
[The torque builder](../decomp/src/race_torque_builder.c) compiles independently.
For any direct reuse, compare the Linux object with the original before
switching the call site. Keep the Windows build and its evidence intact.

## Direct C reuse

The last column identifies original C sources compiled into the native build,
including selected functions extracted and adapted for portable data layouts.
Inclusion alone says nothing about runtime coverage.
Both build paths compile C separately so the Windows compatibility headers
stay out of the C++ system include path.

| Source | Native caller | Evidence |
|---|---|---|
| [menu.c](../decomp/src/menu.c) | [Settings](../port/core/src/menu/settings.cpp) and [controls](../port/core/src/menu/controls.cpp) | [The adapter](../port/menu_reset.py) supplies per-engine storage, unaligned writes via memcpy and a file deletion recorder. [Reset replay](../port/tests/replay_reset.py) compares all 1,431 bytes, the Escape flag and ordered filenames with Windows across 320 cases. The callback comparison stops at File_Delete. |
| [race.c](../decomp/src/race.c) | [Live ghost recording](../port/core/src/race/replay.cpp) | [The adapter](../port/ghost_capture.py) supplies the racer, capture array and cursor to Race_CaptureGhostFrame. [Capture replay](../port/tests/replay_capture.py) checks 512 Windows poses and 48 cases covering skipped writes, unordered time and cursor wrap. A full buffer disables further recording. |
| [menu.c](../decomp/src/menu.c) | [Panel drawing](../port/core/src/gfx/menu_panel.cpp) | [The adapter](../port/menu_panels.py) compiles the original node traversal, joins, fills and color remapping. The glyph loop uses native-width addresses. [Panel replay](../port/tests/replay_menu_panels.py) compares 202 complete indexed layers against Windows, including nonzero backgrounds, reversed node order and borders crossing scanlines. |
| [font.c](../decomp/src/font.c) and [menu.c](../decomp/src/menu.c) | [Font system](../port/core/src/gfx/font_system.cpp) | [The adapter](../port/font_scan.py) extracts the slot lifecycle, LFT parser, menu spacing, width and aligned glyph loops. It uses bounded strings, preserves signed character offsets inside the slot array and passes 32-bit atlas IDs to the renderer. |
| [input.c](../decomp/src/input.c) | [pause.cpp](../port/core/src/race/pause.cpp) | [The joystick adapter](../port/race_joystick.py) extracts the pause and retry branches. [Controller replay](../port/tests/replay_race_joystick.py) checks selection, latches, prompts, music mode, screen clearing and credit decisions. Linux handles CD playback and framebuffer storage. |
| [race_viewport.c](../decomp/src/race_viewport.c) | [camera.cpp](../port/core/src/race/camera.cpp) and [engine.cpp](../port/core/src/engine.cpp) | [The adapter](../port/viewport_c.py) extracts parts of the viewport routine, replacing Windows memory offsets with named fields. [Video modes](../port/tests/replay_video_modes.py) compares the resulting projection, fills and divider with Windows. The full routine remains partial. |
| [race.c](../decomp/src/race.c) | [particle_c.py](../port/particle_c.py) and [particles.cpp](../port/core/src/race/particles.cpp) | [Publisher replay](../port/tests/replay_publisher.py) checks all eleven particle types across 300 visibility and slot decisions, 192 tire smoke cases and 48 combined dispatches. [Dirt](../port/tests/replay_dirt.py) compares 2,760 updates including the forced effects flag and last wheel contact. [Landing](../port/tests/replay_landing.py) checks 120 puffs across eleven car models. |
| [race.c](../decomp/src/race.c) | [particles.cpp](../port/core/src/race/particles.cpp) | [The generator](../port/obstacle_math.py) extracts the source loop body for one stable placement at a time. [Hazards](../port/tests/replay_hazards.py) checks 212 Windows cases including ignored kinds, timer wrap, 111 smoke sprites and 66 sparks. In 50 cases both particles must arrive in order. The comparison covers the fields used by Linux, clocks and random state. [Smoke](../port/tests/replay_smoke.py) follows sprite motion and mesh size for 600 steps. The full scenery update remains partial. |
| [race.c](../decomp/src/race.c) | [checkpoints.cpp](../port/core/src/race/checkpoints.cpp) | [obstacles](../port/tests/replay_obstacles.py) compares 592 impacts, 740 misses and subsequent flight against the original. [The build step](../port/obstacle_math.py) selects the contact, flight, bounce and marker code along with the polygon, sign, impulse and reflection bodies, using thread-local contact storage. The [direct replay](../port/tests/replay_collision_math.py) checks contact slots, centers and angles with both Clang and GCC on x86-64. |
| [race.c](../decomp/src/race.c) | [collisions.cpp](../port/core/src/race/collisions.cpp) | [pair_effects](../port/tests/replay_pair_effects.py) checks 864 admitted fragments, random state and 594 sound requests in 378 cases across empty pools and pools filled with smoke or wrecks. The [adapter](../port/core/src/race/impact_adapter.h) presents two vehicles to the original emitter. Linux publishes the six packets in order. The emitter leaves the last five unused words of each packet untouched, so the comparison covers the first 20 words consumed by the flying part updater. |
| [race_torque_builder.c](../decomp/src/race_torque_builder.c) | [vehicles.cpp](../port/core/src/race/vehicles.cpp) | [vehicles](../port/tests/replay_vehicles.py) compares 125,400 integer torque samples over 19 starting grids at each of two x87 precisions. This covers the shipped curves used by those grids. |
| [scalar_math.c](../decomp/src/scalar_math.c) | [scalar_math.cpp](../port/core/src/math/scalar_math.cpp) | [math](../port/tests/replay_math.py) compares all five routines for 515 finite inputs at `0x027f`, and confirms `Math_SignInt`, `Math_SignDouble`, `Math_NormalizeAngleDegrees`, and `Math_WrapRange` also match all 515 inputs at `0x037f` ([log](../build/live-session/math-precision-review/replay-math-final.log)). `Math_NormalizeAngleRadians` stays partial for multi-period inputs under `0x037f`. The native wrapper retains a guard against nonpositive ranges. The [sign adapter](../port/core/include/rd/core/math/sign.h) preserves the Windows unordered comparison. |
| [vector_math.c](../decomp/src/vector_math.c) | [vec3.cpp](../port/core/src/math/vec3.cpp) | All 12 vector routines are verified within their caller scope (`math3d.c` and `graphics_resources.c` startup/lightmap paths at `0x027f`, zero live race callers). All 515 cases match Windows bit for bit at `0x027f`, and `ScaleDiv`, `ScaleMul`, `Subtract`, and `Add` also match all 515 cases at `0x037f` ([probe](../build/live-session/math-precision-review/probe.log), [log](../build/live-session/math-precision-review/replay-math-final.log)). |
| [lisa_palette_filters.c](../decomp/src/lisa_palette_filters.c) | [lisa_mips.py](../port/lisa_mips.py) and [lisa_textures.cpp](../port/core/src/gfx/lisa/lisa_textures.cpp) | `rd_lisa_mips` now calls the compiled C `Lisa_ConvertPaletteRGB24ToRGB32` and `Lisa_SelectTextureFilter` directly. [palette_filters](../port/tests/replay_palette_filters.py) compares three palette conversions (disjoint, in-place overlap, and preserved byte 3) and four filter dispatches (distances 0–3 on retail Austria textures) byte for byte against Windows `0x447f10` and `0x447f40` ([log](../build/live-session/math-precision-review/replay-palette-filters.log)). |
| [color.c](../decomp/src/color.c) | [color.cpp](../port/core/src/gfx/color.cpp) | [color](../port/tests/replay_color.py) compares 605,648 output bytes using the menu palette and its reverse, including all 65,536 entries of a blend table. [intro](../port/tests/replay_intro.py) exercises the native movie fades. |
| [random.c](../decomp/src/random.c) | [random.cpp](../port/core/src/foundation/random.cpp) | [Foundation tests](../port/tests/test_phase4_formats.cpp) interleave two callers for 4,096 draws. The C function owns the 14-bit mask and scaling. Linux supplies the 15-bit CRT generator and exposes the range diagnostic to the caller. |

The color adapters initialize the shared square table once. They serialize
palette classification and retain the unwritten band entries in each game
context. A fully populated 256-entry band can lack a terminator. The Linux
fallback walks bounded storage for this case. Out-of-range blend weights
also use bounded lookup, and zero scanline divisors retain the Linux guard.
The Windows comparison covers valid table inputs. The native graphics tests
exercise all-white bands, separate contexts and the zero divisor.

### Menu composition

The [loading replay](../port/tests/replay_menu_loading.py) runs Windows
Menu_InitMenuData up to its first Menu_FlipScreen with retail MENU.COL,
MENU.TAB and SMALL.LFT. The language table begins at message 46. Both
menu entry and intro confirmation display that language's text at y=94
centered on x=160 using font 7. Linux then presents a cleared frame in
the menu palette before starting the intro with the black palette.
The test compares every indexed pixel and palette byte of the loading
labels in six languages. It checks 30 Linux presentations including a
change of language before confirmation. It does not time file reads or
verify display hardware, the Windows audio pump or settings-file selection.

The [menu adapter](../port/menu_widgets.py) extracts Menu_DrawSprite,
Menu_DrawSpriteTransformed and the two preview scale calculations from
menu.c. Linux registers flags, the logo and the car selection image in the
sprite atlas. Page sprites use the MENU.TAB lookup. The intermediate text
layer uses the foreground index lookup and the C Race_ShadeBlit composites
it onto the frame.

Menu_DrawPageFrame resets the three confirmation selections to No when a
different page is drawn. Linux now runs that C rule at draw time so the
selections are already correct when the settings file is written. An active
confirmation keeps its selection. A live default Championship launch exposed
the three different words. The settings and race-start replays now use the
original stores when checking the full saved image.
[Settings replay](../port/tests/replay_settings.py)
[Race-start replay](../port/tests/replay_race_start.py)

The [frame replay](../port/tests/replay_menu_frames.py) compares 240 sprite
dispatches with the Windows routines, including negative coordinates,
32-bit wrap, scale and rotation. Verification of these two wrappers ends at
Gfx_DrawDispatch. The replay also runs the original Menu_DrawPageFrame
and compares all 64,000 indexed pixels in 880 cases. These cover the four
language flags, all six localization tables, selection changes, both name
editors, key capture and conflicts, locked and unlocked courses, animated
track previews, records, credits and lobbies. Both sides receive the same profile,
page state and backdrop. Sprite handles are preloaded. The replay sets the
redraw flag on lobby entry and retains the prior layer on later lobby ticks.
This isolates composition from navigation, animation timing, file
loading, palette presentation and audio. The car pages have a separate replay.
The model replay checks the full logo and banner over five moving
frames. The backdrop replay checks the main menu shading bounds.

### Menu layer lifetime

The [menu renderer](../port/core/src/menu/draw.cpp) keeps the indexed panel
layer between calls. The [widget adapter](../port/menu_widgets.py) extracts
the page key redraw condition from Menu_ProcessPageKey. Key actions,
editing, conflict expiry, cheat codes, credit changes and credit dismissal
can request another draw. A new page or a released scene invalidates the
layer. The script, preview sprites, car geometry, shade rectangle and lobby
roster still update independently. Menu_DrawPageBackground polls the mixer
on a redraw. Menu_RenderScriptPlayerFrame polls it when advancing the script.

The [cache replay](../port/tests/replay_page_cache.py) compares 458 complete
indexed frames across both players' name and key editors. The Windows
control poll supplies the editor mode, draft and redraw request. Menu_Tick
advances each duplicate-key warning through expiry. Windows redraws 117
layers and retains 341. The replay compares mixer call counts after the
initial language transition, including the preview poll and flip. Both
renderers use the same backdrop and profile image. It does not compare
device latency, asynchronous lobby changes or the PCM waveform.

The [preview adapter](../port/menu_preview.py) extracts the C car draw order,
zoom, rotation and centers from Menu_DrawPageFrame. The model replay checks
the resulting passes and compares animated banner and exposed track pixels
with the Windows sprite rasterizer.

[Car selection](../port/tests/replay_car_frames.py) compares 468 complete
320×200 frames for both players, six languages, all eleven models and
slides in both directions. The Windows page and car routines choose the
visible object, angle, camera position and framebuffer offset for 1,740
passes. A separate Windows image initializes Lisa with a replacement
allocator and loads the original MENUCAR placements, meshes and textures.
It executes Menu_DrawCarModel through spatial update, mesh projection,
triangle selection and rasterization before reading the Linux command list.
The comparison checks all 129,847 triangles in 1,716 nonempty passes and
the complete indexed frames. Both sides receive the same backdrop and page
state. This does not compare palette presentation or live race geometry.

Linux now extracts the displacement, camera arithmetic and single rotation
wrap from Menu_DrawCarModel. Projection stays at (160, 100). The visible
part of each displaced target is copied through a reusable 64,000-byte
buffer. Moving the projection center instead changed a pixel at (88, 154)
on the first language's player-one page with car 6 and timer 379.
The menu keeps the initial depth bias of 44. Applying the race viewport
calculation reduced this to 24 and changed 1,053 pixels in the first case.

The [matrix adapter](../port/object_matrix.py) extracts the shared camera
and rotated-object calculations from lisa3d.c. It keeps the x87 intermediate
products at double precision and rounds at the original single-precision
stores. [Projection replay](../port/tests/replay_projection.py) compares
6,144 two-object scenes and 393,216 projected vertices at each of the
Windows control words 0x027f and 0x037f. It checks all nine camera entries,
angle normalization, submesh offsets and integer X, Y and depth. The cases
include negative zoom, a fractional camera position, depth clamping,
unrotated and rotated meshes, and projection scales 300 and 301 on opposite
sides of the panorama switch. Verification covers valid mesh streams.
Linux checks bounds before rendering and retains native handles.

The same adapter now extracts Lisa_BuildVisibilityMatrix. The
[track replay](../port/tests/replay_track_frames.py) compares all nine
fixed-point entries for 5,392 rotations at each Windows precision. This
includes the full ten-degree pitch and yaw grid and 4,096 fractional
rotations with roll. For each of seven courses the replay creates the
placement grid independently on Windows and Linux, then renders 36 poses
in both affine and perspective modes. It also draws both players’ views onto one
buffer in all four split layouts with finish timer values 119.5, 120 and
121. The Windows viewport routine supplies both clip rectangles, centers
and region filters. Only the primary view drops its filter at 120.
Across 672 passes the replay compares candidate counts, 25,824 ordered
visible objects, 113,369 triangle commands and every indexed pixel at
320×200. This covers static placements and one texture level. Moving
racers and HUD composition still need integrated pixel comparisons.

A clipped Canada triangle exposed a difference at (19, 142). The Windows
opaque perspective loop at 0x453FA2 retains the high V byte in bits 16–23
after a full block. The short-span path masks it out at 0x454098. The
[native regression](../port/tests/test_phase5b_raster.cpp) replaces the
texture with a column ramp and checks the pixel and full frame hash.

The [vehicle pose adapter](../port/vehicle_pose.py) extracts the live body,
wheel and shadow calculations from Race_UpdateVehicleObjects. In live races
the shadow uses the 1.1-scaled body bounds and an additional factor of 1.2
on Z. The four corners change order after setup. A grid crossing publishes
the body first, then wheels, the model 7 attachment and finally the shadow.
The [vehicle replay](../port/tests/replay_vehicle_pose.py) runs the Windows
spatial routines on linked parts for all 11 models. It compares 1,408
updates including cell crossings, ground limits and shadow fallbacks.
It checks descriptor values, links between parts, wheel vertices and the
bound shadow vertices. Verification of Lisa_MoveDynamicObject and
Lisa_UpdateObjectSpatialGrid covers valid in-grid placement and linked
movement. Linux rejects invalid handles and positions outside allocated
cells. The parent routine remains partial for suppressed updates.

[Vehicle frames](../port/tests/replay_vehicle_frames.py) runs the Windows
road, placement, vehicle setup, spatial update, scene and raster routines.
The two sides use the same scripted poses and cameras at 12 road positions
per track with perspective off and on. All 11 cars on all seven tracks
give 7,392 comparisons of candidate counts, ordered visible objects,
command counts and indexed pixels. Each frame must include every vehicle
part in the visible list and a car texture command. The original 1,848
frames use the default 320×200 Lisa camera. Another 5,544 use Windows
race settings across 320×200, 640×480 and 800×600. Each resolution
covers all four screen sizes in solo mode and both split-screen passes.
A further 672 frames use a six-car field with two remote drivers on all
seven tracks. Both comparisons use low detail and isolate each pass before
the HUD, weather and split divider. Live physics and automatic camera
motion still require comparison together.

[Race_InitSceneAndCars](../decomp/src/race_scene_init.c) supplies the
14-word mesh for each remote name through [vehicle_pose.py](../port/vehicle_pose.py).
The names share a 256×10 strip of sheet 8, centered every 24 pixels.
Windows uses the PAN table for these fixed-size sprites and the SHD
table for perspective-scaled sprites. The frame test checks the full
sheet against Windows Font_DrawText, then the visible object order,
command counts and all pixels. Blanking the name sheet must change
visible pixels for each track and display mode. The test supplies the
reference descriptors and player names. Paired engine tests check that
only remote humans receive labels, and exercise removal during a wreck
or submersion and republication when driving resumes. Both states zero
the speed reading. A rolling car retains its name. The host also updates
the chase camera during a network pause.

Linux now compiles the [midpoint calculation](../decomp/src/race_midpoint.c)
and the final motion calculations from the Windows physics coordinator
through [game_time.py](../port/game_time.py). Each frame snapshots the
previous axle displacements before physics runs. A road reset clears both
displacements. [Timing replay](../port/tests/replay_game_time.py) compares
both components bit for bit across 1,024 inputs in eight racer slots.
[Coordinator replay](../port/tests/replay_coordinator.py) checks 972 motion
updates with integration isolated. The full coordinator remains partial.

The chase camera runs after vehicle placement and before visual effects.
The original C body angle calculations now run on each whole visual tick.
[Lean replay](../port/tests/replay_lean.py) covers frames with zero, one
and multiple updates, both with and without spin.

[Driver updates](../port/core/src/race/driving.cpp) now process placement,
camera and wheel effects for each car before advancing the ghost. The
original vehicle effects dispatcher calls the Linux skid routine followed
by the three C emitters. Wrecked, submerged and rolling cars skip all four.
The combined test intercepts skid updates and pool insertion to inspect
the order, random state and up to 13 packets. The skid routine itself
remains partial. At the game's 53-bit startup precision the initial
vertical dirt velocity at speed 15 is 2,048. The old fixture ran at
extended precision and expected 2,047.

Particle selection is verified for valid game types and the original
200-slot priority table. The leader and second view use strict distances
of 3,500 and 2,500 respectively. Only prompt value 1 overrides the distance
check before the finish timer reaches 120. A full pool replaces the first
lowest-priority entry only when the incoming priority is higher. Linux
stores typed particles and copies the selected entry by value. The scope
excludes overlapping Windows memory buffers, stale unused scratch words
and changes to the active car during an emitter call.

The [platform adapter](../port/game_time.py) compiles Game_SetDisplayResolution
and the original graphics error string. The [platform replay](../port/tests/replay_game_time.py)
checks 30 Windows combinations of mode, rebuild return and prior error flag.
It compares the return value, rebuild count, dimensions, depth, backbuffer
count, error flag and message. The engine requests a mode at startup, race
entry, resolution changes and return to the loading or menu screen. The
[camera tests](../port/tests/test_phase7_camera.cpp) reject unannounced
frame sizes and exercise failed startup and paused mode changes.
The original driver and device timing remain outside this comparison.

The [layout adapter](../port/hud_layout.py) extracts the display dimensions,
camera scales and depth bias from Race_ConfigureScreenResolution and the
player rectangle calculations from Race_InitGraphicsScene. Only the two
displayed slots are needed. The split gutter shortens both rectangles by
one pixel. Projection centers stay at the screen quarters.

The [animation clock](../port/menu_preview.py) uses Menu_GetDeltaTime from
menu.c. The [clock replay](../port/tests/replay_preview_clock.py) checks
2,920 binary64 results and stored timestamps against the Windows function,
including unchanged time, long frames and signed rollover. Linux shares
one delta across the intro, model rotation, menu backdrop, transitions
and music polling. The engine clamps backwards animation time to zero.
The raw C result is preserved for comparison. The camera test checks both
clocks on return from a time trial.

The [input clock](../port/menu_preview.py) uses Menu_GetVehiclePreviewDeltaTime
and the polling loop of Menu_UpdateVehiclePreview. The clock replay
compares the binary64 result, next timestamp, remaining delay, step index
and fraction with Windows for 819 cases. It records the index and fraction
at every poll and after the loop, including cases where no poll runs.
It also exercises released and held presses. The separate car replay
covers mesh projection.

The [binding replay](../port/tests/replay_bindings.py) calls Windows
Menu_ProcessControls directly for 11,504 polls across both drivers, eight
slots and all 256 scans. It checks all 16 saved bytes, capture mode,
conflict timer, input delay and pending edges with a second key on the
same frame. The [adapter](../port/menu_widgets.py) uses both C scan tables
and the conflict loop from Menu_ProcessPageKey. A conflict continues the
scan and sets the delay. Reserved and accepted keys end the poll, leaving
higher scans pending. A successful binding preserves a prior conflict
until its timer expires.

The [C adapter](../port/menu_preview.py) also uses Menu_SaveVehiclePreviewState.
The clock replay compares all 38 saved fields in 80 Windows snapshots across
16 route depths. The [input test](../port/tests/test_phase6_input.cpp)
changes a parent page default while its child is open and checks that Back
restores the selection captured on entry. Linux represents pages by index.
The full Windows callback sequence remains outside this comparison.

The name editor uses the Menu_ProcessControls scan table and edit branch.
On confirmation, only bytes up to and including the first zero are copied.
The [menu replay](../port/tests/replay_menu.py) compares all 15 bytes of
both custom names and the second driver slot after cancellation, replacement,
deletion, space, punctuation and keypad input. The Menu_DrawPageFrame
prologue changes an empty first player name or second driver slot to a
space followed by a zero. The second player's custom name is separate
and can remain empty. The [profile replay](../port/tests/replay_settings.py)
checks all three cases before drawing and after one and six frames.

### Screen corners

[Game_InitResources](../decomp/src/platform.c) reads four 20×20 tiles from
column 236 of N_SYSGFX.PIC. [Linux](../port/core/src/menu/draw.cpp) draws
these through the menu or track lookup after the foreground. The language
selector remains black outside the selection artwork. Full-size single
views and the merged view use the border. Separate views and smaller
viewports omit it. [Backdrop replay](../port/tests/replay_backdrop.py)
compares all four corners at seven menu ticks and checks all 1,124 backdrop
frames independently. [Video modes](../port/tests/replay_video_modes.py)
checks the opaque pattern and Windows draw calls in 24 race layouts.
The [board test](../port/tests/replay_boards.py) includes the border over
the long localized bottom prompt. Attract-mode timing and the transition
into a merged viewport still require separate comparison.

### Chase camera

The [chase adapter](../port/chase_camera.py) compiles the update from
[race_chase_camera.c](../decomp/src/race_chase_camera.c). The caller
selects a valid racer and road link. The adapter replaces the packed
record accesses and paired word copies with native fields. It preserves
the forward and rear targets, smoothing, terrain adjustment, spin and
wreck branches and distance calculation. The native distance update keeps
the extended intermediate until truncation, matching the live Windows
chase routine at control word `0x037f`. With zero lookahead a distance of
500 becomes 489. Rounding that intermediate to binary64 made it 490.

[Camera replay](../port/tests/replay_camera.py) checks 726 individual cases
and 1,500 consecutive camera updates from Canada, with one solo view and
two split views. After a shared checkpoint the Windows and Linux cameras
each keep their own state. The replay checks distance, shake and 17
floating-point values per update. Linux supplies the racer and road
inputs, so the comparison verifies the camera calculation independently
of physics and initial grid setup at the observed precision. It excludes
invalid road references, aliasing of Windows records and alternate
floating-point control modes. The corrected distance calculation also
passes the 260-frame synchronized launch comparison.
[Chase replay after the correction](../build/live-session/opening-camera-corrected/comparison.json)

Returning a wrecked car to the road clears its stored chase terrain
offset. The Windows reset writes zero at configuration offset `0xc0`.
The native reset now makes the same store. A retained offset of about
`-0.105786` previously produced the first height difference for racer
index 3 on its recovery frame at 55.345 seconds. That difference became
visible when the results camera selected the car at 62.513 seconds.
[Camera history before the reset fix](../build/live-session/results-composition/racer-three-chase-divergence.json)
After the reset fix, camera position and angles stay within the replay's
tolerances across all 2,878 frames through the first Pursue result.
[Recovered camera and results replay](../build/live-session/results-composition/pursue-final/comparison.json)

### Starting grid arrows

The [viewport adapter](../port/viewport_c.py) extracts the shared countdown
condition from both Windows view passes. Each pass places its own arrow
at the initial car position and removes it after rasterization, before the
HUD and the other player's pass. [Arrow replay](../port/tests/replay_grid_arrows.py)
checks the placement, rendering and removal sequence at 36 timer values
in both solo and split mode. The Windows harness models Lisa's link flag.
The Linux check uses live Canada assets and verifies visible changes,
clipping, repeatability, cleanup and already-linked arrows in 36 views.
These checks do not compare the arrow pixels to Windows.

### Race instruments

The [HUD adapter](../port/hud_layout.py) reads the layout selector from
race_scene_init.c, the three sprite and text tables from race.c and the
coordinate records and clock branches from race.c and race_player_hud.c.
[Readout replay](../port/tests/replay_hud_readouts.py) checks all 24 valid
selector inputs, 540 table entries and 768 ordered clock, label and rank
sequences against Windows. During countdown the total and first lap rows
show dashes. Later rows still show available splits. The replay substitutes
whole seconds for the Windows time formatter. The [dial replay](../port/tests/replay_dial.py)
checks conversion separately. Layout verification covers normal settings.
The HUD uses the reconstructed C for camera shake, needle geometry and
speed digits, gear movement, turbo warnings, power bar packets and countdown
panel selection. The instrument replay compares 828 complete overlays across
24 layouts, including patterned backgrounds and rendered Canada race scenes.
It checks camera shake for each player, pause and network flags, the 270°
needle stop, and the final random seed, gear level and warning timer. Both
renderers receive the same background and Windows sprite descriptors. The
test checks composition, including the PAN table lookup and visible
notifications. It silences countdown sound. [Instrument replay](../port/tests/replay_hud_pixels.py)

The turbo bar keeps the charge division and top-edge subtraction at the
original x87 precision until the integer conversion. A charge just above
8.4 in the compact layout can put the top edge just below an integer row.
Rounding the intermediate to binary64 drops that row. The instrument replay
now checks values immediately below, at and above the row boundaries in
each layout.
[Failing boundary before the correction](../build/live-session/pursue-split-results/hud-pixels-before.log) ·
[Verified HUD replays](../build/live-session/pursue-split-results/hud-pixels-after.log)

The motion replay checks 336 instrument position and random seed cases
using the extended precision observed in live races. The dial replay checks
300 needle and speed conversions, including angles approaching the 270°
stop, with separate coverage for the clock formatter. The panel replay
checks 816 updates, including the warning timer
freeze in paused mode 2 and negative warning states. Asset allocation, live
wreck sequences and the full HUD draw remain partial.
[Motion replay](../port/tests/replay_hud_motion.py)
[Dial replay](../port/tests/replay_dial.py)
[Panel replay](../port/tests/replay_panels.py)

### Race results at native resolution

The [finish HUD replay](../port/tests/replay_finish_hud.py) compares 70
viewport timer transitions and 320 draw, sound and effect states. The
Windows executable increments the finished drivers’ panel scales when the
finish timer equals zero. The [Linux adapter](../port/finish_hud.py) includes
zero in that condition because the reconstructed viewport C excludes it.
The original HUD updates six effect positions per player without dispatching
additional sprites. The test checks the resulting random seed and compares
opaque pixels on three Canada frames with forced first, second and third
places. It also runs the Windows sprite renderer on the retail images and
compares every pixel over a fixed background at all 25 steps for each
place. Mixed audio and full moving race frames still need comparison.

The [scoreboard](../port/core/src/race/results.cpp) places the heading at
the top, spaces the six rows by 25 or 40 pixels and selects the bottom
prompt from a 320- or 640-pixel-wide layer. The results viewport expands
to full size even when the player selected a smaller race view. Awards
use the active screen height for trophy and text positions. Split-screen
trophies use half scale at 320×200 and full scale at higher resolutions.

The [results artwork replay](../port/tests/replay_results_art.py) runs
Windows through the first shade call with the game fonts, menu tiles,
rank badges, car pictures and both prompt sizes. It compares all 153,600
bytes of each of 96 layers across six languages, including two and six
finishers, host and client prompts, Pursue and championship completion.
Two additional layers compare both time trial finishing orders. The
[sprite harness](../port/tests/replay_pause_pixels.py) keeps the signed
advance of the first Spanish completion glyph even though it has no
drawable width. The tests supply sprite descriptors, allocation and string
formatting. They inject race state and do not check network synchronization.

The [C adapter](../port/results_c.py) reads the title and prompt tables
from both results sources and extracts the row positions and totals sort.
Windows builds every rank panel before the final car finishes. Its trial
layer contains both cars before the ghost row becomes visible. The
[trial test](../port/tests/test_phase7_camera.cpp) checks the visible strip
separately with a constant shade table. The partial totals fixture also
exercises the slot-zero overlap in [race_ghost_scores.h](../decomp/include/race_ghost_scores.h).
Only the display scratch table uses that word. Normal championship
advancement assigns places to all remaining drivers first.

[Board replay](../port/tests/replay_boards.py) compares 108 rank badges,
108 portraits and opaque output pixels at Windows destinations over 18 boards.
It also checks every pixel of 72 intermediate frames using synthetic layers and
ordered Windows shade calls, so overlapping writes are visible. The Linux
renderer uses the C banner and row passes after composing the complete layer.
[Results replay](../port/tests/replay_results.py) compares 144 reveal updates
from the C visual effects routine and exercises both local Pursue exits.
The engine advances the results row reveal and the Game Over animation on
whole visual ticks. The viewport advances the finish timer after those
ticks, so its first results draw can have a reveal width of zero. A
controlled Windows finish records a zero-width first draw followed by
10-pixel increments on successive visual ticks. In the synchronized
Canada Pursue replay, moving the reveal to that clock removes all 41
pixel differences on the first results frame. With the camera reset
correction, 381 of 449 results frames and 2,809 of all 2,878 frames
matched byte for byte. That replay still differed by 760 indexed pixels
in 69 frames. The [later recovery fixes](#canada-pursue-indexed-playback-and-results)
close those differences.
[Original reveal clock](../build/live-session/results-composition/windows-board-clock/summary.json)
[Composition comparison](../build/live-session/results-composition/pursue-final/comparison.json)
[Remaining pixel differences](../build/live-session/results-composition/pursue-final/remaining-pixel-differences.json)

The [viewport adapter](../port/viewport_c.py) compiles the results condition
from [race_viewport.c](../decomp/src/race_viewport.c). The replay checks
1,152 cases with different timer values, deltas, trial limits and independent
driver finish flags. Windows requires exactly 1 for each local finish flag.
The debug camera stays inactive in this comparison.

The [resize replay](../port/tests/replay_results_resize.py) checks the first
two results frames for all 18 combinations of reduced size, resolution and
solo or split play. [Results UI](../decomp/src/race_results_ui.c) expands
a reduced view after rendering the race. [Linux](../port/core/src/engine.cpp)
restores the palette, clears the frame and refreshes the raster tables
before drawing the board. The first frame matches the Windows surface clear,
shade calls and divider with the independently rendered Windows layer
and system corner sprites at Windows coordinates. The test then compares
the resized and full-size Linux runs with identical preceding framebuffer
bytes. Canada retains pixels outside the scene's raster writes. At 320×200
in solo play, all 23 differences between the unseeded second frames come
from those preceding pixels. A local Windows probe seeds the finish and
then supplies two different pixel patterns on later full-size results
frames. The scene preserves both supplied values at 29 shared pixel
locations. The first-frame comparison stubs device calls. Full Windows
3D scene parity after the resize remains open.
[Native framebuffer history](../build/live-session/results-resize-history/native.json)
[Original framebuffer probe](../build/live-session/results-resize-history/windows/frames.ndjson)
[Resize replay](../build/live-session/results-resize-history/resize-replay.log)
[Split awards](../port/tests/replay_split_awards.py) checks 16 badges and
12 trophy positions. [Retry](../port/tests/replay_retry.py) compares the
game-over sprite across 45 poses. [Awards](../port/tests/replay_awards.py)
checks solo completion, profile reload and output dimensions. The Windows
layout harness substitutes font services. Compare full text pixels, the
award animation and the transition into results separately.

### Pause and confirmation screens

[The pause build step](../port/pause_c.py) compiles Race_DrawPauseMenu,
Race_DrawConfirmDialog and their original strings from race.c. The Linux
renderer consumes the panel batches, font slots, alignment, credits and
shading rectangle in order. The confirmation uses one centered line in a
320×34 region starting 15 rows above screen center. The French CD label
retains its trailing space. Restart availability depends on credits,
network mode, trial state, attract mode and results page.

[Layout replay](../port/tests/replay_pause_layout.py) compares 1,332 layouts
against the executable with deterministic font widths across six languages
and three resolutions. [Pause replay](../port/tests/replay_pause.py) checks
navigation, credit use and the region that changes between the two
prompts on the same paused scene.

[Pause pixels](../port/tests/replay_pause_pixels.py) runs the Windows font,
sprite, panel and shade routines with the retail font data, credit icon and
Canada palette lookup. The Linux comparison enters an actual race and
renders the scene while paused. It checks a new LISA scene pass and no
physics steps on each paused dispatch, then supplies the rendered
background to the Windows overlay. All 108 cases compare the complete
320×100 temporary layer and the whole composited screen, including pixels
outside the shaded region. The test covers all six languages, three
resolutions, both prompts and four pause selections.

The local [Windows dispatcher](../decomp/src/game_state.c) redraws the race
viewport before composing the pause menu. Linux now follows that order
and keeps the scene's rendering side effects during a pause. The paired
live retest at countdowns 149.184 and 148.968 still differs at 4,547
indexed pixels using the same track palette. Full 3D scene and weather
palette timing remain open.
[Live paused grid after redraw](../build/live-session/paired-paused-grid-redraw/replay.log)

The [text replay](../port/tests/replay_text.py) compares widths, diagnostics,
return values and ordered sprite handles and coordinates against both Windows
text scans. It checks 2,104 cases with 22,908 draws, including all 19 fonts,
fixed and proportional spacing, alignment, embedded terminators, all 255
nonzero byte values, and changes to metrics and text during a draw. With
extended x87 precision an absent proportional space at height 20 advances
six pixels. Rounding the product to binary64 first would advance seven.
Signed indices can access the slot header and the previous slot. Linux
returns zero for reads before slot zero. Verification covers valid slot
indices, reads within the font table and changes within the supplied string
extent. It excludes arbitrary stack changes and alternate x87 precision modes.
The comparison stops at sprite dispatch. Pause pixels tests the rasterizer.

The [font replay](../port/tests/replay_fonts.py) compares all 30 slot records,
diagnostics, ordered sprite descriptors and releases after 42 Windows calls.
It covers the 19 retail LFT files, slot exhaustion, reuse, shutdown, restart,
a missing file and invalid signatures and versions. MINI.LFT and SMALL.LFT
store signed widths of −6 and −14 for lowercase j. The descriptor retains
the source offset for these glyphs. Unload clears the active flag but leaves
metrics and handle IDs intact. Initialization resets six fields per slot.

Parser and unload verification covers independent, complete file buffers and
active slots. Linux bounds pixel reads and skips duplicate releases of inactive
slots. The replay substitutes file services, atlas IDs and the Windows process
cleanup registry. The native graphics tests exercise the real Linux atlas
and short buffers. Initialization and shutdown remain partial at the
platform boundary. The stage-one replay also runs Font_Load and Font_Parse
inside the Windows HUD loader. Linux opens the nine retail instruments
through the DOS path resolver. The comparison checks every selected slot,
all metrics, glyph presence and widths, and each missing file. The native
loader releases the source buffer when the call returns.

The [startup adapter](../port/font_scan.py) reads the system asset names
from resources.c. The [font replay](../port/tests/replay_fonts.py) runs
Game_InitFonts against Windows with 30 different font ID assignments,
success and all 11 single-file failures. It compares ordered requests and
both spacing fields in all 30 slots. Failed picture and palette reads stop
immediately. Font loading attempts all eight files before checking IDs.
For invalid IDs Linux reports the first failure without writing before the
font table. Game_InitFonts verification covers load requests, valid slot
writes and failure selection. Windows process termination, logging and
out-of-bounds writes are excluded.

Game_InitResources remains partial. Its lookup loop and system sprite
descriptors run from platform.c with the dimensions from race.c. The replay
checks all 65,536 lookup entries, four corners and the cursor against Windows.
Linux prepares the assets on first menu or loading-screen use. It retains
N_SYSGFX.PIC and the decoded N_SYSG_2.PIC pixels until shutdown for the
loading screen, results and podium. The [race startup replay](../port/tests/replay_race_start.py)
checks the Linux diagnostics for missing system pictures, palette and fonts.

Windows keeps eight system fonts across race transitions. Menu_InitMenuData
sets proportional advances and zero extra spacing for slots 0 through 9.
The first two small instruments inherit those settings. All nine instrument
fonts load in order at race startup and remain available during mode changes.

[Native Spanish pause replay](../port/tests/replay_sdl_pause.py) covers
three highlighted rows and both prompts at each resolution. It checks
opaque colors directly and verifies that the five overlays admit a common
background value at each translucent pixel. It also checks the restored
screen after cancelling. Live 3D rendering remains a separate comparison.

### Effect sizes across display modes

The [layout adapter](../port/hud_layout.py) extracts the two projection
factors and flare dimensions from Race_InitGraphicsScene. They depend on
the full display dimensions even in split mode. The Japan lens flares
share a mesh whose last two words change in place. Smoke reads the
current scales each tick. An orbiting sprite keeps its initial dimensions
until it expires. Snow reads the scales when it rebuilds the faces.

[Smoke replay](../port/tests/replay_smoke.py) compares 600 Windows smoke
updates across three resolutions. It also checks the dimensions of snow,
orbiting sprites and all 17 Japan lens flares while cycling display modes.
The replay measures the visible footprint of a smoke puff on the Canada
grid separately. The latter check compares Linux frames with and without
the effect. It does not establish Windows pixel parity for these effects.

### Lightning in Canada

[Particle shapes](../port/tests/replay_shapes.py) compares 1,872 updates
with the Windows executable. The test checks the first and last pool slots
in three display modes. It follows smoke, flares, points, dirt and orbiting
sprites through removal, comparing the full mesh, object position, angles
and motion. Large horizontal speeds distinguish smoke's wrapping integer
drag from the floating-point product used by flares, points and dirt.
The orbit test follows two moving cars through negative angles and both
turn boundaries. [Water replay](../port/tests/replay_water.py) compares
all 372 panel meshes and their animation counters, including the final
frame before removal.

[Fragment replay](../port/tests/replay_fragments.py) compares 90 flying
part updates and 25 smoke emissions. An additional 96 updates cover normal
and fiery debris, empty and full pools, 32 admitted trails, 16 rejected
trails and eight sound requests. Rejecting a trail must skip the extra
random draw. These checks cover valid game packets, stable scene storage
and the original texture rectangles. The Windows renderer calls are
intercepted. They leave final compositing, mixed audio and the enclosing
scenery loop open.

[The weather build step](../port/weather_c.py) compiles the original C palette
fade, resolution palette branch and particle routines for types 1, 2, 4,
5, 6, 8, 9 and 11 from race.c. Linux supplies the random
stream, scene slots, spatial grid, sound requests and palette storage.
The same build step compiles [the C weather bounds routine](../decomp/src/race_weather_bounds.c),
with the racer section and per-view flags supplied by the engine. The
dispatcher updates the two local view flags after physics, camera and
vehicle effects, even for a wrecked local racer. All 32,340 differential
cases match the original flags across tracks, weather types, section
boundaries, and solo and split-screen views. The comparison uses independent,
stable state fields. Live Canada, USA and Austria runs reach peak weather
and clear it on leaving the affected sections.
[Bounds replay](../build/live-session/pursue-render-divergence/weather-replay.log) ·
[Live passes](../build/live-session/pursue-render-divergence/weather-live.log)

`RaceWeather::advance` now keeps the three cell-origin operations
(`pos_x * 0.001`, `pos_y - 200.0`, `pos_z * 0.001`) in x87 extended precision
before truncating to integers, matching `IGN_WIN.EXE` at
`0x434fb8..0x434ff1`. At `pos_y = 3.0000000000000004`, binary64 subtraction
rounds to `-197.0` while x87 `fsub` followed by `__ftol` truncates
`-196.999999999999999556` to `-196`. That 1-unit shift moved all nine rain
meshes on view 1 of split-screen Canada Pursue frame 1588 (`t=51904`).
[Weather cell replay](../build/live-session/pursue-keyboard/weather-replay.log)
checks 256 extended-precision boundary inputs at `0x037f` (with matching Clang
and GCC Release results on `24000, 3.0000000000000004, 29000` -> `23000 -196 28000`).
[Recovery replay](../build/live-session/pursue-keyboard/recovery-replay.log) ·
[Smoke replay](../build/live-session/pursue-keyboard/smoke-replay.log) ·
[Release CTest](../build/live-session/pursue-keyboard/phase7-clang-ctest.log)

[Weather replay](../port/tests/replay_weather.py) compares all 768 output
bytes in 72 direct Windows fades with no mask, a mixed mask and a full mask.
[Display key replay](../port/tests/replay_display_keys.py) covers every rain
face count from zero through 100. The fade verdict covers the game's finite
inputs and distinct, aligned buffers. It excludes invalid pointers, aliasing
and changes to the floating-point control word. Palette restoration still
has a separate raster context binding to review.

Weather geometry and sound now advance inside each visual tick, before
the corresponding scenery tick consumes the shared random stream. A
rendered frame can contain two visual ticks. In the synchronized Canada
Single Race, the frame at 14.206 seconds used to consume 61 random draws
on Linux and 58 on Windows. The mismatch changed the lift given to two
checkpoints struck at 21.878 seconds. One of them then struck the
third racer early. With weather on the visual clock, the random seeds
and checkpoint states agree across the 547 sampled frames from 10.006 to
25.294 seconds, comparing checkpoint coordinates to 0.000001.
[Original and native checkpoint comparison](../build/live-session/full-single-race/step-diagnostics/checkpoint-comparison-weather.json)

[Lightning replay](../port/tests/replay_lightning.py) compares 28 decisions
and 600 ticks against the original, including the bolt, eight sparks, four
smoke sprites, poses, mesh bytes, random state and palette. It includes
split-screen and disabled obstacles. The comparison intercepts rendering,
audio and particle publication. Final pixels, mixed sound and simultaneous
strikes remain open.

[Strike replay](../port/tests/replay_strikes.py) compares 4,557 ground probes
including 1,412 hits with the original executable. Windows reads the bolt’s
20-byte faces at 44-byte intervals, including values from adjacent static
tables. Linux decodes the first ten records in bounds and supplies the
remaining indices and external vertices explicitly. The test compares the
first triangle returned, checks the previous material and vertical limits,
and exercises visibility, spin onset and expiry in the native scene.
Compare the visible list and query order over a full live race next.

### Verified function scope

[Race_ShadeBlit](../port/shade_c.py) uses the C loop from race.c on Linux.
It widens the two row addresses and sign-extends the original 32-bit
offsets for native pointers. The direct C column includes this adapted body. The verified scope is valid indexed surface rectangles
inside allocated memory, including the in-place traversal order. The
[shade replay](../port/tests/replay_shade.py) compares the entire backing
store after 26 Windows calls, covering all 65,536 color pairs, empty
regions, overlapping source, destination and lookup data, and signed and
zero strides. The loading replay covers both calls from the original
progress routine. Faults and addresses wrapping outside the allocated
surface are outside the native interface.

[Race_DrawLoadingScreen and Race_DrawLoadingProgress](../port/shade_c.py)
share the original localized strings, title blending, label placement,
restoration loop and progress split. Linux supplies font callbacks, a
64,000-byte layer, the picture, corner sprites, cursor and video output.
Windows clears a larger scratch allocation. The visible region is 320×200.

The [loading replay](../port/tests/replay_loading.py) runs the Windows screen
routine, including its font, sprite, panel and palette calls, and continues
from that state through all 18 subsequent updates. The harness supplies
retail assets and sprite handles, replaces CRT services and captures the
palette and presentation calls. It compares the two initial presentations
and every subsequent frame and palette, 840 in total across the seven tracks
and six languages. It also compares the complete two-strip layer. Verification
covers the visible loading sequence. It excludes time spent in each stage,
file failures and the first live race frame.

The same test checks road, transparency, vehicle, spline and grid availability
at each progress update from 34 through 100. The [startup replay](../port/tests/replay_race_start.py)
checks the published stage sequence 2, 3, 0 across all tracks and four modes.
The car loops start before scene setup. The mixer holds their cursors until
loading finishes. The scenery voices start in stage three. The full stage
entries remain partial because vehicle configuration and scenery construction
still combine work performed by separate Windows calls.

[Lisa_FindNearestRGB24](../decomp/src/lisa3d.c) is verified for the RGB cube
built by its only game caller, Lisa_LoadOrCreateShadingTable. The
[RGB lookup replay](../port/tests/replay_rgb_cube.py) runs the original
Windows loop with a cache miss and compares the Linux output from
[LisaTextures](../port/core/src/gfx/lisa/lisa_textures.cpp). It checks all
262,144 colors on each of seven retail tracks and a synthetic palette with
ties, totaling 2,097,152 indices. Cache names agree after removing the
Windows current-directory prefix. The replay also compares Windows reads
of 262,143, 262,144 and 262,145 bytes with real Linux cache files. A short
read regenerates the table. A full read leaves any trailing bytes alone.
SDL stores these tables under the active profile's levels directory. Runs
without a profile generate them in memory.

The [mipmap adapter](../port/lisa_mips.py) uses the C checksum, palette packing,
tile traversal, both filters and expanded strip interpolation. Linux owns
the output buffers and resolves repeated page references on lookup. The
[texture replay](../port/tests/replay_mips.py) runs Lisa_GenerateMipmaps in
the Windows image and compares all five mip slots, sixteen expansion slots
and the scene reset flag. It uses all seven track banks at the race setting
of three levels and separate cases for zero, one, two, four and five levels.
These cover one-pixel tiles, incomplete tile rows and columns, and expansion
through a full 256 by 256 page. The Windows allocation bookkeeping and
private progress delay are outside this comparison.

The [stage-one replay](../port/tests/replay_asset_order.py) runs the original
Race_LoadTrackAssets with its placement, mesh, texture and HUD loaders intact.
It supplies file services, allocations, sprite handles and display callbacks.
All seven courses agree on the order of 44 requests from COL through POKAL.PIC.
The replay also fails each request in turn on Canada. Windows logs an error
and exits. Linux reports the file path, releases newly acquired font handles
and leaves the next stage unpublished. The test checks the font and sprite
counts after each HUD failure. Display rebuild failures remain outside this
comparison, so Race_LoadTrackAssets remains partial.

The [HUD adapter](../port/hud_load.py) extracts file order, names and handle
destinations from race_hud_load.c. After POS and before 30 percent progress,
Linux loads IGNITION.FNT, nine instrument fonts, four panel images, three
sign sheets and the trophy sheet. The [scene test](../port/tests/test_phase7_scene.cpp)
compares the bitmap font and every decoded sheet with the retail files.
Layout changes select the resident sign sheet and font group. Stage three
builds the league trophies and releases their source sheet. The standalone
ghost viewer skips race HUD loading. The Windows failure checks cover missing
files and failed font loads, excluding allocation failures and damaged data.

The [bitmap adapter](../port/bitmap_hud.py) uses Menu_DrawHUDText from
menu.c with the IGNITION.FNT buffer and explicit Linux memory limits.
The earlier inventory missed the C++ writer in formats/fonts.cpp. It
skipped pixels for negative mapped indices. The C loop reads both indices
as signed bytes, advances by signed width plus spacing and wraps row and
color arithmetic. The [bitmap replay](../port/tests/replay_bitmap_hud.py)
checks the retail byte map, embedded terminators, negative indices with
positive widths, wrapped origins and color addition. Verification covers
valid font buffers and positive pitches. Linux bounds accesses to each
buffer and limits row traversal to the declared height.

The same replay runs the Windows coordinate and telemetry callers and
compares the resulting pixels at three race resolutions. It supplies CRT
formatting for the Windows calls, so rounding at decimal ties remains open.
The [scene probe](../port/tests/test_phase7_scene.cpp) enables coordinates
on each course and checks the live framebuffer. The renderer draws them
after the player HUDs and before the transition wave. The flag starts off.
The debug camera controls remain unverified. The reconstructed viewport
calls Race_DrawDebugCoords but has no call to Race_DrawTelemetryOverlay.
Linux keeps telemetry callable separately without enabling it in races.

The [texture adapter](../port/texture_pages.py) takes the general sheet names,
both pass orders and page rounding from race.c. Linux measures each file
once per sizing pass and stores the eight sheets separately. Windows queries
some lengths twice on the same open handle. Only the track read requests
its rounded size. The [scene tests](../port/tests/test_phase7_scene.cpp)
check shorter and longer second reads, all padded sheets, both mesh files,
car placements and reuse through stages two and three. The loading buffers
are released by stage three. Verification covers retail files and missing
paths. It excludes allocator failures, invalid asset formats, zero-length
sheets and changes between length queries on one open handle.

Linux reuses [Color_FindNearestColor](../decomp/src/color.c) with the C
squares table initialized. The caller supplies multiples of four from 0
through 252 and the palette contains byte channels. Every difference fits
the table, and the squared distance is at most 195,075, below the initial
threshold 0x7f000000. Both searches visit all 256 entries in order, reject
equal or greater partial distances and keep the first minimum. The Windows
fallback to a prior stack value cannot occur with these inputs. Invalid
pointers and arbitrary signed channel values are outside this scope.

[Random_GetUnitFloat](../decomp/src/random.c) is verified for the game’s
Windows CRT input domain on x86-64 Linux with Clang. The
[unit random replay](../port/tests/replay_unit_random.py) calls the
authenticated Windows function and real CRT. It compares 131,132 draws
with the Linux wrapper and race-world caller, including both halves of
the seed word and 12 x87 precision and rounding combinations at the edges.
The comparison checks the CRT return before masking, the next seed,
the exact single-precision result, one CRT call and no range warnings.

All 32,768 possible CRT returns occur. The mask yields 16,384 distinct
results, all exactly representable after multiplication by 2⁻¹⁴. The
[seed recurrence](ghidra/windows_crt_random.md) uses the same unsigned
32-bit arithmetic on Linux. The replay samples the seed space and covers
the full return domain. Draw order throughout an entire race remains a
separate integration check.

Race effects, weather and random race music consume `Random_GetUnitFloat`.
Menu music and AI fork selection use the full 15-bit CRT result. The seed
belongs to the world. The [weather](../port/tests/replay_weather.py),
[AI](../port/tests/replay_ai.py), [music](../port/tests/replay_music.py),
[environment](../port/tests/replay_environment.py) and
[skid](../port/tests/replay_skids.py) comparisons exercise those call sites.

The [environment adapter](../port/particle_c.py) uses the original C
emission gate, timer, draw order and sprite packet arithmetic for each
validated placement. [Linux](../port/core/src/race/particles.cpp) walks
the sources in order and publishes each packet into the live particle pool.
The original frame pointers become sprite frame indices. The
[environment replay](../port/tests/replay_environment.py) matches
timers, random state and packet fields in 1,296 Windows cases, including
336 emissions. The [smoke replay](../port/tests/replay_smoke.py) matches
600 subsequent position, frame and mesh updates. This verifies stable
source records and valid placement coordinates. The injected Windows
callback mutations that change source addresses or kinds during a draw
are outside the native interface.
[Environment results](../build/live-session/time-trial-render-divergence/environment-replay.log)
[Smoke results](../build/live-session/time-trial-render-divergence/smoke-replay.log)

## Lisa 3D rendering

The Linux renderer combines packet variants and edge walkers. The scene and
Lisa replays sample fixed cameras across seven courses. They leave other
camera poses, clipping boundaries and packet combinations open. The [raster adapter](../port/lisa_raster.py)
uses the original point handlers and transformed quad routine. The earlier
inventory missed the existing opcode 7 implementation in draw_affine.
Both scene sprites and menu backdrop packets reach that function. Linux
resolves the texture and lookup pages before dispatch and keeps each pair
of triangles in local storage.

The [command adapter](../port/lisa_raster.py) compiles the
Lisa_ExecuteRasterCommands switch and Race_ExecuteRasterCommands wrapper.
The [Linux dispatcher](../port/core/src/gfx/lisa/lisa_raster_prim.cpp)
supplies either scene indices or a contiguous packet span. Both stop at
the end of the list or the first rejected command. The packet replay
compares 153 lists against the Windows wrapper, including the empty list,
every jump table entry from 0 through 22 and unsupported entries between
valid packets. It compares handler groups and return codes. Linux rejects
out-of-range indices and opcodes outside the table. The comparison covers
valid packet storage and clipping rectangles. It excludes native pointer
identity, scratch globals and writes that alias the command list.

Race_SceneReset now submits a single zero-color, zero-shade command after
the race surface is ready. The engine repeats the rasterizer bridge call
after clearing, including during resolution changes and results expansion.
The [packet replay](../port/tests/replay_raster_packets.py) compares 192
full frames across the three resolutions for reset, immediate points,
immediate flat lines and horizontal mirroring. It also compares the 40
bytes of backing storage and fixed clipping bounds for the three packet
operations. The flat line retains its previous shading word at offset 32
and clears offset 36. Linux keeps this storage per Lisa system. Verification
uses a supplied previous packet and excludes aliasing with scene vertices.
The mirror uses the selected player rectangle with exclusive right and
bottom edges. Odd widths preserve the middle pixel. These three standalone
helpers are callable, with no new gameplay triggers. No direct callers
were found for the [line or point](ghidra/windows_race_immediate_raster.md),
and mirror reachability remains open.

The [packet replay](../port/tests/replay_raster_packets.py) compares 128
clipped frames containing 16,384 point commands, including signed extremes,
fractional edge pixels and destination-dependent lookups. It checks both
triangle calls for each of 768 transformed quads, including wrapped origins
and negative scales. It compares full frames for the 256 ordinary transforms.
For the other 512 it stops at triangle submission because the inputs exceed
the rasterizer's normal coordinate range. The composited triangle routine
remains partial.

The same replay compares the five Windows point and line emitters on
1,600 inputs. It checks rejection at the depth thresholds, packet length
and contents, material bias at 100 and saturation at bucket 5,999.
The Linux scene reader supplies validated vertices in polygon order.
Linux owns the draw list and uses a shade table identifier in place of
a 32-bit address. The comparison covers valid bucket indices. Windows
writes below the array on an unbiased negative bucket while Linux
retains its lower bound of zero.

The scene adapter also compiles the two indexed triangle emitters, shadow
emitter, two billboard emitters and four calls into the shared depth blend
routine. The packet replay checks 14,400 polygons against Windows. It
uses the live extended precision for billboard calculations and 53-bit
precision for the other emitters in this fixture. It checks culling, depth
buckets, packet strides, texture offsets, shade and transparency selection,
UVs, interpolated depths
and untouched words. Tests cover both winding directions, material ranges,
the perspective override in header 0x004D, and depths on either side of
480 and 720. The shadow material bias is 76 buckets. The indexed and
blended routines use 92, with a further 80 for the biased blend calls.
The scene reader validates vertex indices and resolves Windows pointers
as offsets or lookup identifiers. The comparison excludes overlapping
packet and input storage.

For opaque batches Linux compiles Lisa_SelectScenePolygonHandlers and
shares the bounds, winding, mip area and perspective depth calculations
from Lisa_EmitAdaptivePerspectiveBatch. The other six handlers use the
same kernel with the selected mode flags. The default and mip-only
handlers stay affine. Regular perspective and default extended handlers
select at most mip 2. Adaptive handlers can reach mip 3 and select tiled
strips on an expanded finest level. Adaptive extended runs keep the
80-bucket bias and perspective eligibility for following opcode 17s.

The replay checks 12,288 selections and polygons against all seven Windows
entries, including both camera counters, signed depth split, clip and
winding rejection, material bias, UVs, depth interpolation, mip pages
and expanded strip offsets. Another 2,304 Windows continuations check
the same output after a bounds or winding rejection. The native mixed
sheet test exercises a 17, 21, 17 sequence, including a rejected 21.
Verification covers final dispatch and emitted commands for valid meshes
and boolean texture modes. Linux reads one validated record per iteration.
It omits Windows scratch writes, intermediate dispatch stores and lookahead
beyond the mesh. Invalid expanded tile coordinates fail the scene.

The rasterizer setup adapter compiles the original signed dimension gate,
15,002 fixed-point reciprocals, 600 row offsets, three pairs of width
steps, perspective steps, binary32 reciprocals and projection scale.
The race and menu wrappers both return 1 even on rejected sizes and share
the same compiled bridge. The packet replay compares all numeric outputs
and return values with the three Windows entry points across 99 calls.
It covers resizes, oversized requests retaining the last tables, zero and
negative dimensions and signed wrap. The native direct initialization API
still rejects nonpositive dimensions. Drawing requires a valid framebuffer
and clip. The comparison excludes writable callback lists, x87 control
word publication and allocation failures. The two Windows address
publishers, two workspace callbacks and span dispatch remain partial.
Linux uses direct indices and native span storage.

The clear adapter uses the original row geometry and shade calculation
with a bounded 64 KiB lookup page and a byte fill for unaligned rows.
The replay checks complete frames for every clip width from 16 through
320 with valid shade indices. Native tests cover a narrower clip where
the Windows block loop would underflow. The command cursor is private
to Windows and is excluded from the comparison.

The flat, shaded and lookup triangle commands compile the original C
setup, both lookup edge initializers and the shaded and lookup row loops.
Linux keeps the packed fixed-point views, uses a per-call 600-row buffer
for shading and resolves destination offsets against the clipped frame.
The flat span stores use a byte fill to support unaligned addresses.
The [packet replay](../port/tests/replay_raster_packets.py) compares all
pixels for 5,382 commands across 828 frames. The cases cover 320×200,
640×480, 800×600 and the 1400×600 raster limit, including tied vertices,
the lookup slope cutoff, inverted and clipped edges, overlapping draws
and the 15,000-row height gate. Verification is for valid lookup pages
and nonfaulting packets. Linux retains the zero slope fallback on lookup
division overflow. The comparison excludes Windows scratch addresses,
aliasing between the lookup page and framebuffer, and processor faults.

The three line handlers reuse the C clipping, interpolation and drawing
loops. The replay compares all pixels in 384 Windows frames containing
14,976 flat, shaded and lookup lines. Cases include reversed endpoints,
one-pixel clips, overlapping lines and both horizontal and vertical edges.
Lookup pages are resolved before the draw. The comparison uses 16-bit
shade values and excludes aliasing between the frame and the lookup page.

### Scene sampling and depth ordering

The [C adapter](../port/lisa_scene.py) reuses the scene counter, memory
sampler and depth chain traversal from `lisa3d.c`. Menu car previews and
each live race viewport consume the same CRT stream as AI and weather.
Passes 1 through 9 each use 160 draws. Passes 10 through 99 each use
eight. The next pass leaves the seed alone. Creating new mip levels
restarts this schedule. The independent replay viewer does not advance
the live race seed.

The [scene replay](../port/tests/replay_scene_tail.py) compares clip
bounds, seed, counter and signed-byte checksum on 4,200 Windows passes
across 20 seeds, including a restart with two zero-filled mip planes.
The live [arrow tests](../port/tests/replay_grid_arrows.py) check seed
advancement around each viewport render. The sampler comparison covers
valid regions and matching input bytes. Linux uses zero bytes for the
cleared buckets and Windows texture pointers. The diagnostic checksum
can differ with populated pointer tables or reordered allocations.
The number of random draws is independent of the sampled bytes.

The [music replay](../port/tests/replay_music.py) runs the Windows sampler
for the observed car-preview passes between the menu and race music draws.
With seed 1 and 156 preview passes the next CRT value is 29,617. Masking
to 14 bits selects track 7 on the eight-track disc.

Seventeen depth lists with 66,169 commands compare packet order and
clearing of all 6,000 buckets, including empty lists and long chains.
Linux uses one-based links and a sized output vector. The comparison
excludes aliased Windows buffers. The replay also finds all eight stop
slots in the Windows dispatch table. In 32 two-mesh cases it checks
that a stop skips the rest of that mesh, still draws the next mesh,
and preserves the packet order when flattening is deferred to a later
pass. Linux implements the stop as a loop exit. The full scene entry
remains partial.

The version banner and two zero stubs have no identified gameplay effect.

## Behavior review

Record individual reviews in [REVIEWS](../tools/linux_inventory.py). Use
**unreviewed** while correspondence is unknown, **missing** for absent behavior,
**partial** for known gaps, **unverified** for implemented behavior awaiting
comparison, and **verified** only with a scoped comparison to the original.
One routine may participate in multiple behaviors. Keep the narrower results
below separate from whole-function credit.

| Phase | Player behavior | State | Portable code | Evidence and remaining check |
|---|---|---|---|---|
| 7 | Flags stay black until confirmation | Partial | menu/draw.cpp | pages checks a 160-tick wait and compares playback after immediate and delayed confirmation |
| 7 | Movie decoding and menu scene playback | Partial | menu/intro.cpp, menu/backdrop.cpp | cdp, intro, backdrop, menu_clock, intro_palettes. Compare device output timing and file-load duration |
| 7 | Enter, C, Enter changes either default name to PLC and Escape cancels | Verified | menu/controls.cpp | menu compares both names to the original input routine |
| 7 | Key editor and device selection | Partial | menu/controls.cpp | menu compares reserved keys and cross-player conflicts. Verify labels and physical calibration |
| 7 | Course locks and car availability | Partial | menu/settings.cpp, menu/controls.cpp | widgets, pages, models, race_start, awards, split_awards. All seven titles remain visible. Locked rows use font 4 and navigation skips them. sdl_courses checks each seeded tier. Earned novice and Amateur wins check the first two unlocks through native profile reload. |
| 7 | Restore defaults and clear ghost | Callbacks verified | menu/controls.cpp | Yes and No return to Settings. profile_reset checks both prompts through SDL. |
| 7 | Display hotkeys during race and pause | Partial | race/pause.cpp, race/camera.cpp | display_keys compares 6,912 Windows cases, including the finish timer and held keys. sdl --display-keys checks live dimensions and saved preferences. display_keys compares 146 resolution palettes and paused solo and split hotkeys. Compare device timing. |
| 7 | Resolution and viewport size | Partial | race/camera.cpp | video_modes checks all 24 HUD choices, dimensions and viewport edges at live Windows precision, plus 48 section visibility cases and 48 pixel comparisons of the sky strip, orbit fills and split divider. vehicle_frames compares one and six moving cars across all modes. Compare full races under live control |
| 7 | Perspective and mipmapping | Partial | race/scene.cpp | video_modes changes both switches through the menu, checks the saved fields and reloads all four combinations at each resolution. Frame 400 differs in all four cases. lisa checks 896,000 Windows raster pixels from Linux commands. Compare original command selection at matching poses. |
| 7 | Track smoke, spurs and drops | Partial | race/particles.cpp | environment compares 1,296 source cases with Windows, including 336 emitted packets. Compare on-track visibility and animation |
| 7 | Menu sound | Partial | engine.cpp | sound and intro check selection, movement, rejection and silent language input. Compare timing against original output |
| 7 | Skid and tire smoke switches | Partial | race/particles.cpp | skids checks 164 paired-axle cases. skid_audio checks 336 voice decisions. Compare live trajectories and rendered marks |
| 7 | Wreck vibration and instrument clipping | Partial | race/hud.cpp, port/hud_motion.py | hud_motion compares 336 Windows anchor and seed combinations including independent dial motion, signed zero and pause. hud_pixels compares complete instrument overlays during seeded single-player and split-screen shake with pause and network flags. Compare live wreck sequences and full scene composition. |
| 7 | Pursue progress bar and elimination flashes | Partial | race/camera.cpp, hud.cpp, particles.cpp, timing.cpp | progress compares 234 rendered strips using Windows sprite descriptors, draw calls and timer steps. It covers both player slots, all 25 sprites and three resolution modes. opening_clock matches the solo and split-screen Canada opening including the live HUD. elimination checks trail emissions and a Canada race. Compare complete HUD frames during wrecks and finishes. |
| 7 | Pause and retry controls | Partial | race/pause.cpp | results compares 2,688 Windows keyboard cases. race_joystick compares 2,116 polls and checks the live credit debit, retry countdown and fade. The live retry can still be changed to Quit before the fade. results_retry drives both Pursue keyboard exits in independent sessions. Compare physical controllers and the remaining race modes. |
| 7 | Localized pause, HUD and results | Partial | race/pause.cpp, hud.cpp, results.cpp | pause_pixels verifies pause and both prompts on the same redrawn scene background. Compare full HUD and results text, palettes and live timing. |
| 7 | Human driving, AI, collision and recovery | Partial | race/driving.cpp, ai.cpp, collisions.cpp | driving, ai, walls, pairs, recovery. Compare complete race trajectories |
| 7 | Championship, Single Race, Pursue and Time Trial | Partial | race/results.cpp, replay.cpp | opening_clock covers normal menu entry in all four modes. Solo Canada Single Race and novice Championship check completion and records. A synchronized Pro cup matches all nine attempts. The synchronized Canada Time Trial quit matches the original profile and ghost files. Canada split-screen Pursue matches the results board under computer control, and [both keyboard exits](#split-screen-pursue-retry-and-quit) match the fade and saved profile in SDL. Later cup wins, the remaining Time Trial courses and human-controlled split-screen finishes still need live comparisons. |
| 7 | Animated obstacles and reflected motion | Partial | race/checkpoints.cpp | checkpoints checks 1,188 marker emissions over two cycles and the disabled setting. obstacles compares 12,994 ticks at Windows startup precision with Linux terrain samples and controlled axle motion. It checks yaw rate, impact, flight, bounce and settling. It includes three headings, separation, the height cutoff, wrecked, submerged and rolling cars, retained impulse and random state. Compare live axle history, sound and terrain queries independently. |
| 7 | Moving sound sources | Partial | race/sound.cpp | scenery_sound compares 2,240 volume results against Windows and checks 208 live loops across 14 course setups. The original updates volume only. Compare final mixed audio through an entire race. |
| 7 | Crash damage and impact effects | Partial | race/collisions.cpp, race/recovery.cpp | pairs, fragments, recovery and water cover contact and recovery. pair_effects compares heavy impact debris and collision voice volumes, including the strict 15-unit threshold. contact_effects checks 960 landing and wall cases and 792 sound requests. strikes checks bolt contacts. Compare live contact timing. |
| 7 | Race messages | Partial | race/hud.cpp | The [notification replay](../port/tests/replay_notifications.py) compares 604 insertion results and text draws and 328 full queue snapshots. The [HUD replay](../port/tests/replay_hud_pixels.py) compares visible messages in all 24 layouts. Live network event ordering remains open. |
| 7 | Alternate views and telemetry | Partial | race/camera.cpp | views and flyby cover view selection and leaders. The [intro camera](ports/transition-wave.md#intro-camera) has no established game caller. raster_packets checks the mirror routine separately. Live mirror and telemetry callers remain unknown. bitmap_hud checks coordinate and telemetry draws. |
| 7 | Time trial recording | Partial | race/replay.cpp | opening_clock compares independent starts with matching controls and frame times. capture verifies each field in 134 live poses. profile completes three laps in SDL and compares its GST to the Windows save routine on the same poses. Compare the complete synchronized driving trajectory. |
| 7 | Network play | Partial | backends/headless/tcp_transport.cpp | Compare sustained cross-machine driving and disconnect handling |
| 8 | Launch without music and recover playback | Partial | port/apps/racing_dynamite/main.cpp | sdl_media checks native startup without a TOC, insertion, track 7 playback state, removal, recovery, close and relaunch. Compare physical device output and poll timing. |
| 8 | F12 screenshots | Partial | port/apps/racing_dynamite/main.cpp | screenshot and sdl --display-keys compare all bytes at three resolutions with the Windows writer. Linux saves in the profile directory and skips occupied names. |
| 8 | Native profile and ghost restart | Partial | apps/racing_dynamite/main.cpp | sdl --high-resolution edits both names and starts two 800×600 races across a process restart. profile checks seeded tier, retail ghost reload, ghost-save bytes and timestamps. Each build completes a Canada trial and loads the other build's ghost. profile_reset checks both confirmation choices, seven deletions and restart. [Split-screen Pursue](#split-screen-pursue-retry-and-quit) matches both saved profiles after the results exits. Compare completed live trial retries on the remaining courses. |
| 8 | Native window, input and audio | Partial | backends/sdl3 | presentation and sdl_pause check software SDL against F12 at 18 resolution and window combinations for a ghost trial and a Spanish championship. sdl_flags compares Windows language frames on software and OpenGL. Compare hardware output, controller handling and mixed sound. See sdl, joystick, menu_joystick, music and sound. |

## Completion evidence

For each scenario use the same initial profile, disc, clock and inputs on
Windows and Linux. Record the first divergent event, compare indexed pixels
and palette before presentation, then compare the final window, audio and
persisted files. Test exit and relaunch. Keep fresh, earned and fully unlocked
profiles separate. AI completion and injected results are useful controls.
Require independent session comparisons before closing either phase.

### Fresh SDL profiles and video settings

On private Xwayland, the live language page matches the Windows flag images
with the black background at five window sizes on software and OpenGL.
The SDL startup replay checks the language page before confirmation and
samples the active intro after confirming. The same run edits both names
with SDL keyboard events, saves 800×600 and returns from the race to the
320×200 menu. A fresh process reopens that profile, starts at 800×600 and
writes both edited names into the settings at race entry.
[Live flags replay](../build/live-session/phase8-fresh-profile/sdl_flags.log)
[Names and resolution across restart](../build/live-session/phase8-fresh-profile/sdl-full-intro-high-resolution.log)
[Fresh SDL regression after recovery changes](../build/live-session/pursue-render-divergence/sdl-fresh-regression.log)

On the untouched profile, the upward course wrap stops at Yodel Peaks.
A seeded novice second place keeps that limit. Seeded wins extend the wrap
to Cape Thor and then Tokyo Bullet. These six SDL starts check the track
palette and every saved settings byte at race entry. The live Championship
progression cases below separately cover unlocks earned by completing cups.
[Course selection replay](../build/live-session/phase8-fresh-profile/sdl_courses.log)

The [SDL profile](../port/apps/racing_dynamite/profile.hpp) implements
the live ghost deletion used by the original [File_Delete](../decomp/src/file.c).
The two reset replays cover confirmation order, all seven saved ghosts,
unrelated files, a repeated reset with the files absent, and restart.
Windows returns a CRT error code and the menu discards it. SDL reports
filesystem failures other than an absent file through the profile error path.
[Ghost reset replays](../build/live-session/pursue-split-reset/profile-reset.log)

The Spanish pause replay checks six window sizes at each game resolution
and checks the pause and confirmation overlays on a fixed race scene.
The headless video replay reloads the four combinations of mipmapping and
perspective from disk at each resolution. Both toggles change the
rendered pixels at the same simulated frame. It also checks solo and
split-screen viewport layouts. Complete race and HUD composition against
independent Windows captures and physical display behavior remain open.
[Spanish pause window replay](../build/live-session/phase8-fresh-profile/sdl_pause.log)
[Render and viewport replay](../build/live-session/phase8-fresh-profile/video_modes.log)

### Live default Championship start

The authenticated Windows executable ran from a fresh profile on private
Xwayland with the CDEmu disc bound to Wine. It started a six-car Championship
and returned through Pause and Quit. The native SDL app started the same
default race from a fresh profile and also returned to the menu. After
correcting the three confirmation defaults, all 1,431 bytes written at the
start of the race agreed. The native debug socket now supplies a single-frame
snapshot of the menu, intro, surface and racer state for these checks.
[Windows report](../build/game-smoke/dc97dabcc16c5c3beac117e02f0369f095f67df3/cc9ac94f03f04fa989848250de4584aa/result.json)
[Native replay log](../build/live-session/native-matched/replay.log)


The first live comparison measured different keyboard streams. With Num Lock
active on the private display, Wine added scan code 69 alongside the Return
events. The Windows menu consumed that extra event to skip the intro or dismiss
the idle screen. SDL received only the intended Return transitions. Clearing
Num Lock and sending literal keys on each private display gave both builds
the same six-Return route into the default Championship, the same 1,431-byte
settings file and a return through Pause and Quit. This comparison covers the
skipped intro. Full-race trajectories and captured audio remain open.
[Windows input trace with Num Lock active](../build/live-session/intro-edges-bd021348/frames.ndjson)
[Windows input trace with Num Lock inactive](../build/live-session/intro-edges-9f9e6240/frames.ndjson)
[Windows literal route](../build/game-smoke/cf701741b557cf35945f7ce63a0abd8cc4d93ea7/380aacc7ae3c4af79ec3ab35d75fdcd4/result.json)
[SDL literal route](../build/live-session/native-literal-route/replay-verified.log)

The first paired live drive held Up from the countdown to 1.7 seconds
after the first observed green on each build. The six-car starting grid
position offsets at the sample nearest countdown 150 were 3.29–3.39 world
units. After green, the player position separations at 0.1, 0.5, 1.0 and
1.5 seconds were 0.85, 9.24, 15.72 and 14.28 world units. Both samples
show the player in second gear and track section 2 at 1.5 seconds. Both
sessions wrote the same 1,431 settings bytes and returned through Pause
and Quit. The Windows observer and SDL snapshot have different sampling
cadences. The position comparisons interpolate on the race clock, so
the first simulation frame that diverges remains open.
[Windows drive report](../build/game-smoke/68f5d6673dfb29277ad50ca91dab9a3ddad64c32/0b87ede03c844baf8c763650032f2aca/result.json)
[Windows race samples](../build/game-smoke/68f5d6673dfb29277ad50ca91dab9a3ddad64c32/0b87ede03c844baf8c763650032f2aca/race-samples.ndjson)
[SDL comparison log](../build/live-session/matched-acceleration/replay.log)
[SDL race samples](../build/live-session/matched-acceleration/sdl.ndjson)

[Race_StepPhysicsFrame](../decomp/src/race_collision_coordinator.c) runs
contact, integration and position publication throughout the countdown.
Linux had skipped horizontal integration, collision passes and position
publication until green. The Linux coordinator now runs those passes for
every physics step. The reused C conversion from physics coordinates to
world position contributes most of the grid correction. The driving
replay checks the Windows position after two physics steps and the small
drift while the car waits for green.

With those passes restored, the six live grid offsets fell below 0.00006
world units. The paired position separations at 0.1, 0.5, 1.0 and 1.5
seconds after green were 0.25, 0.72, 7.30 and 5.52 world units. Isolating
the remaining differences requires comparing physics steps with the same
input and timer samples.
[Updated SDL comparison log](../build/live-session/countdown-physics/replay.log)
[Updated SDL race samples](../build/live-session/countdown-physics/sdl.ndjson)

The [opening-clock replay](../port/tests/replay_opening_clock.py) captures
completed Windows updates at Race_RenderViewportFrame and supplies the
same timestamps and throttle commands to the native Championship. The
Windows race used x87 control word `0x037f`, which keeps 64 significand
bits in intermediates. The first different step count in 261 recorded
frames was at 1.428 seconds after green. Windows had processed 504 half
steps and Linux had processed 503. At that update the first player's
positions were 9.23 world units apart. Both recorded race clocks read the
same timestamp.
[Frame comparison](../build/live-session/opening-clock-before/comparison.json)
[Windows frames](../build/live-session/opening-clock-before/frames.ndjson)
[Linux frames](../build/live-session/opening-clock-before/native.ndjson)

The Linux timer now keeps the scaled timestamp in extended precision for
the subtraction, as the Windows timer does, while storing the clock
accumulator as binary64. It also keeps the pause conversion in extended
precision before truncating to milliseconds. After the change, the 261
matched frames agree on every physics-step count. The largest position
difference across all six racers is below 0.00007 world units, within the
native trace's rounding. The frames cover the entire countdown and about
1.7 seconds of acceleration in the default Canada race. A separate SDL
session with its own clock measured an 8.65 world-unit player position
difference at 1.5 seconds against the earlier Windows smoke sample.
In the breakpoint reference, the race clock advanced in 28 ms intervals
after green. The SDL samples advanced in 32–33 ms intervals.
[Corrected frame comparison](../build/live-session/opening-clock-after/comparison.json)
[Independently timed SDL replay](../build/live-session/extended-timer-sdl/replay.log)

SDL now wakes early when the existing race timer can accept its next
sample before the normal 16 ms polling interval. The final millisecond
uses the same active clock that supplies the game timer. In the live
software-renderer run, 191 observed countdown intervals and all 59
post-green intervals were 28 ms. The session saved the same 1,431 settings
bytes and returned through Pause and Quit. Host scheduling can still
delay a wakeup.
[Live deadline replay](../build/live-session/race-deadline-final-ms/replay.log)
[SDL precise delay](https://wiki.libsdl.org/SDL3/SDL_DelayPrecise)

With synchronized Windows observations and independent host clocks,
both launches shared 60 race-relative timestamps. The first step-count
difference was at 1.064 seconds. Windows had processed 477 half steps
and SDL had processed 478. The original Windows timer and half-step
coordinator reproduced all 683 captured Windows step counts using its
timestamps and all 260 SDL step counts using the SDL timestamps. This
explains the step-count difference between the live sessions. The
same-clock replay above remains the position comparison for identical
timer samples.
[Independent launch comparison](../build/live-session/race-deadline-full-clock/replay.log)
[Original routines on both schedules](../build/live-session/race-deadline-full-clock/timer-origin.log)

The paused starting-grid comparison captures each executable's own
indexed frame through F12. The sessions wrote identical settings and
track palettes, with the same visible pause menu layout. Of 64,000
indexed pixels, 4,573 differ in the paired captures. The original paused
at countdown 149.184 and SDL paused at 148.464. All six racer positions
were within 0.00069 world units at capture. The difference count includes
the effects of the independent pause times and scene rendering.
[Windows grid metadata](../build/game-smoke/67a36bc198558c4c52f36a231e160b0df630a89b/2ac60827fb014ab6a5081f80ecb1c5ba/paused-grid.json)
[SDL grid comparison](../build/live-session/paired-paused-grid/replay.log)

The live camera check measured the same projection, visibility region,
2,402 transformed vertices, 108 visible objects and 330 depth commands.
The camera height differed by about 0.10 world units, and the pitch
differed by 0.31 camera angle units. In a separate replay of 260 updates
using the Windows timestamps, the chase positions and angles agreed
within the precision of the native trace. The Windows chase entry and
viewport both recorded x87 control word `0x037f`.
[Independent camera comparison](../build/live-session/paused-grid-camera/replay.log)
[Matched chase comparison](../build/live-session/opening-camera-baseline/comparison.json)

The post-viewport indexed framebuffer capture compares 261 opening-race
frames at the same recorded timestamps. The baseline has 28 byte-exact
frames. The first difference is 12 pixels at countdown 5.04, and the
largest difference is 42 of 64,000 pixels at countdown 26.208. Physics
step counts and chase poses still agree within trace precision.
[Synchronized framebuffer baseline](../build/live-session/opening-indexed-baseline/comparison.json)

The native race viewport now preserves the previous indexed contents
during active play and clears the surface on pause, as in the Windows
viewport. With the same Windows reference, 216 of 261 frames match
byte for byte. The remaining 45 include differences during the
opening transition and later in the countdown. The largest difference
remains 42 pixels. The pause replay matches the overlay at all three
game resolutions.
[Synchronized framebuffer replay](../build/live-session/opening-indexed-retained/comparison.json)

Keeping extended precision through the race wave's gradient row
conversion brings the same replay to 225 exact frames. The largest
remaining difference is 18 pixels at countdown 26.208. The differences
at the symmetric wave edges are gone. The remaining differences are
localized inside the scene during the reveal and near the lower-right
part of the viewport later in the countdown.
[Race wave checksums](../build/live-session/opening-indexed-wave-candidate/wave-checks.json)
[Framebuffer replay with extended precision](../build/live-session/opening-indexed-wave-candidate/comparison.json)

The synchronized replay also compares the stored player-one speedometer
angle after the viewport draws. All 261 angles agree within
`5.69e-14` degrees. The first difference after the wave is six indexed
pixels within x 272–284 and y 163–165 at countdown 140.112. The matching
angles narrow this difference to the needle's pixel coordinates or
composition.
[Speedometer and pixel bounds comparison](../build/live-session/opening-indexed-dial/comparison.json)

Using extended precision for the needle coordinates, speed digits and
instrument shake matches the Windows integer conversions. The first
non-wave difference disappears. All 12 remaining mismatched frames
occur during the opening reveal, and the other 249 match byte for byte.
The largest difference remains 18 of 64,000 pixels.
[Synchronized HUD precision replay](../build/live-session/opening-indexed-hud-final/comparison.json)

The projected-vertex capture compares the ordered integer X, Y and depth
values immediately after the Windows transform pass. All 261 vertex
arrays match the Linux arrays exactly, including the 12 frames with
different indexed pixels during the opening reveal. The divergence occurs
after geometry projection.
[Projected vertex comparison](../build/live-session/opening-projected-vertices/comparison.json)

The sprite emitters now keep extended precision through the extent and
depth conversions. At projected depth 3,160, Windows truncates
`depth * 2.8` to 8,847 before the four-bit shift. Binary64 rounded it to
8,848, moving the sprite from depth bucket 552 to 553. This changed the
drawing order of overlapping particles. With the corrected conversion,
all 261 indexed frames match byte for byte in the default 320×200 Canada
Championship replay. All 261 projected vertex arrays still match.
[Exact opening replay](../build/live-session/opening-frame-parity-final/comparison.json)
[Raster packet checks](../build/live-session/opening-billboard-depth/raster-packets-extended.log)

With the full viewport and independently captured clock samples, all
258 opening frames at 640×480 and all 260 at 800×600 match in both
projected vertices and indexed pixels. The Windows first update occurs
73 ms and 83 ms after the race clock starts, respectively. The replay
checks that the first delta equals the elapsed accumulator, then uses
the observed time even when display initialization delays the update.
[640×480 replay](../build/live-session/opening-640x480-indexed-baseline/comparison.json)
[800×600 replay](../build/live-session/opening-800x600-indexed-baseline/comparison.json)

The 320×200 profile with screen size 2 exposes a different issue. The
vertex arrays still match, while up to 3,201 indexed pixels differ in
each frame. The largest differences appear around the clipped edges
and the HUD inside the reduced viewport.
[Reduced viewport baseline](../build/live-session/opening-modes-800x600-baseline/comparison.json)

The viewport size calculation now truncates the scale products at the
precision the live Windows dispatcher uses. For example, the 60% width
at 320×200 truncates to 191 before centering. The reduced viewport no
longer draws the two extra columns. At screen size 3 the same correction
applies to the 83% height. All four 320×200 screen sizes now match in the
opening replay. Reduced viewports also match all indexed frames at
640×480 (size 2) and 800×600 (size 3). Before the scenery clock fix, two
640×480 vertex arrays differed without changing the displayed pixels.
[320×200 size 2](../build/live-session/opening-viewport-screen2/comparison.json)
[320×200 size 3](../build/live-session/opening-viewport-screen3/comparison.json)
[640×480 size 2](../build/live-session/opening-640x480-screen2-strict/comparison.json)
[800×600 size 3](../build/live-session/opening-800x600-screen3-strict/comparison.json)

The scenery clock now compares the extended accumulator against 1.0
before storing it as binary64, as the Windows dispatcher does. The two
640×480 vertex differences at countdown 45 and 171 came from rendering
one 48-vertex object a tick early. The corrected replay matches every
vertex and indexed pixel in all 258 frames. The timing fixture also
matches 396 accumulator, timestamp and callback-count cases against
the Windows dispatcher.
[Scenery clock replay](../build/live-session/opening-640x480-screen2-pos-clock/comparison.json)
[Scenery clock checks](../build/live-session/opening-viewport-pos-clock-tests.log)

The completed Canada Championship opening comparison spans all twelve
solo display profiles, four viewport sizes at each of three resolutions.
All 3,106 sampled updates match in their indexed framebuffer bytes and
ordered projected vertices. Each profile has its own captured Windows
clock and applied settings. The replay checks step counts, racer
positions and chase poses at those same updates.
[Display matrix and individual reports](../build/live-session/opening-race-display-matrix.json)

### Live Single Race openings

The synchronized replay starts each course through the original Single
Race menu, with the minimum unlocked tier required for the selected
course. All seven references use 320×200 with the full viewport. The
table records the first pass before applying the course-specific fixes.

| Course | Exact indexed frames | Exact projected vertex arrays |
| --- | ---: | ---: |
| Canada | 260 / 260 | 260 / 260 |
| USA | 258 / 258 | 258 / 258 |
| Caribbean | 70 / 260 | 0 / 260 |
| Brazil | 181 / 259 | 180 / 259 |
| Austria | 259 / 259 | 259 / 259 |
| Iceland | 232 / 261 | 261 / 261 |
| Japan | 198 / 259 | 198 / 259 |

Half-step counts agree throughout all seven captures. The Caribbean
native projection omits objects from the first update. Iceland's
remaining differences are at most six pixels per frame during the
opening wave. Brazil and Japan also show racer position differences
after green.
[Caribbean comparison](../build/live-session/opening-course-CARIB-baseline/comparison.json)
[Brazil comparison](../build/live-session/opening-course-BRAZIL-baseline/comparison.json)
[Iceland comparison](../build/live-session/opening-course-ICELAND-baseline/comparison.json)
[Japan comparison](../build/live-session/opening-course-JAPAN-baseline/comparison.json)

The Caribbean scene now starts with the 25 × 25-cell visibility scan
from Race_InitSceneAndCars. Its first 173 frames match Windows in both
indexed pixels and projected vertices. The largest remaining frame
difference fell from 1,516 pixels to 719. The scripted vehicle replay
also matches 1,056 moving-car frames and 96 six-car frames using this
visibility mode.
[Caribbean visibility replay](../build/live-session/opening-course-CARIB-visibility/comparison.json)
[Caribbean vehicle frames](../build/live-session/opening-course-CARIB-vehicle-frames.log)

On Iceland, the Windows render packets show that the model 7 attachment
has zero sprite width and height in the first race. Vehicle setup copies
the projection dimensions left by the previous race display setup.
Linux now preserves that order. All 261 Iceland frames match in indexed
pixels and projected vertices. Canada, the USA and Austria still match
across their captured Single Race openings.
[Iceland packet capture](../build/live-session/opening-course-ICELAND-packet-reference/frames.ndjson)
[Iceland opening comparison](../build/live-session/opening-course-ICELAND-attachment/comparison.json)

The opening replay also samples AI decisions at the call to
Race_ApplyVehicleControlSink. Before the motion correction, the first
Caribbean difference was a steering input of +25 on Windows and −4 on
Linux for the second driver. On Japan, the fifth driver chose −2 with
turbo on Windows and −9 on Linux at the first differing countdown
decision. The replay compares the last decision for each driver on
each captured update, including its half-step, recovery counter and
four inputs.
[Caribbean AI baseline](../build/live-session/opening-course-CARIB-ai-baseline/comparison.json)
[Japan AI baseline](../build/live-session/opening-course-JAPAN-ai/comparison.json)

The native motion adapter now keeps the world-coordinate multiplication
in extended precision through the subtraction of the previous position.
Windows stores a small displacement even when the rounded position is
unchanged. This displacement feeds the AI heading and can change the
steering and turbo inputs before green. The coordinator replay checks
the exact displacements in 972 Windows cases at x87 control word
`0x037f`, including stationary inputs.

Caribbean now matches all 262 indexed frames and projected vertex
arrays, and all 79 sampled AI decisions. Brazil matches the recorded
racer trajectories to the trace tolerance and all 78 sampled AI
decisions. Its indexed pixels and projected vertices each match in
251 of 260 frames. Japan matches through the first 222 frames and 77 of
78 sampled AI decisions. Its first position difference is in the player
car at 0.672 seconds after green.
[Caribbean motion replay](../build/live-session/opening-course-CARIB-motion-final/comparison.json)
[Brazil motion replay](../build/live-session/opening-course-BRAZIL-motion-final/comparison.json)
[Japan motion replay](../build/live-session/opening-course-JAPAN-motion-final/comparison.json)

The remaining Japan motion difference began with a 400-unit engine
force error at 0.532 seconds. The sampled speed becomes 91 km/h before
the division by the tier's binary64 value of 1.3. Windows retains the
quotient just below 70 and uses torque entry 69. The native adapter now
keeps the quotient in extended precision through integer conversion.
All 260 indexed frames, projected vertex arrays and 78 sampled AI
decisions in the Japan opening now match. A separate launch with another
recorded clock matches all 259 indexed frames and projected vertex arrays.
[Japan force comparison](../build/live-session/japan-launch-diagnostics/first-difference.json)
[Japan corrected opening](../build/live-session/opening-course-JAPAN-torque-final/comparison.json)
[Japan second launch](../build/live-session/opening-japan-torque-opening-course-JAPAN-baseline/comparison.json)

Brazil's first remaining pixel difference at 1.484 seconds came from
wheel spray. The Windows capture records two type-2 particles published
by Race_SpawnWaterSplashParticles at that update. The Linux visual
tick now calls the original emitter through the C adapter, using
the outer wheel materials and the saved contact surfaces for the
spray countdown. The existing point-particle renderer draws the
packets. The [water replay](../port/tests/replay_water.py) compares 576
Windows cases covering all wet wheel combinations, trigger speed,
airborne state, driver types, saved surfaces and random state.

Both Brazil captures now match in every indexed frame and projected
vertex array, 260 frames in one and 266 in the other. This completes
the sampled Single Race opening comparison at 320×200 on all seven
courses.
[Brazil Windows particle trace](../build/live-session/brazil-effects-diagnostics/windows/frames.ndjson)
[Brazil corrected opening](../build/live-session/opening-course-BRAZIL-water-verified/comparison.json)
[Brazil particle-clock replay](../build/live-session/opening-course-BRAZIL-spray-particle-clock/comparison.json)

### Completed Single Race and records

The original Windows game and the native SDL fixture each started from
the same Canada Single Race profile with car 0 and player name `PL1`.
The capture and fixture switched to computer control after vehicle setup
and restored keyboard control at the first results page. Both builds
completed three laps, placed first and used 50 fade updates to return
to the menu after pressing N.

The builds used different frame schedules for these completed runs.
Windows finished in 146.534 seconds and Linux in 141.664. The
[Single Race replay](../port/tests/replay_single_race.py) checks that each
saved `IGN_WIN.BTZ` contains the correct ranked race and lap times from
its run, with the original driver name and the other courses' tables
preserved. Native SDL runs with dummy video and audio drivers.
[Windows results and menu trace](../build/live-session/full-single-race/windows/drive.json)
[Saved native profile](../build/live-session/full-single-race/native-sdl/IGN_WIN.BTZ)
[SDL replay results](../build/live-session/full-single-race/native-sdl-final.log)

A separate native replay uses the 5,551 original frame timestamps
through the first Windows results page. After correcting the weather
cadence, both builds agree on the clock, physics step counts, lap counters
and when the board opens. The first racer position difference above
0.0001 moves from slot 2 at 25.042 seconds to slot 0 at 112.542 seconds,
where Windows records a height eight units above Linux.
[Before the weather change](../build/live-session/full-single-race/synchronized-comparison.json)
[After the weather change](../build/live-session/full-single-race/step-diagnostics/synchronized-comparison-weather.json)

The road reset now updates the same ground result packet used by later
lightning probes. Reloading a race or returning to the menu preserves
that packet for the next race. At half-step 8503 the latest road reset leaves
material 7. Both builds then return material 301 for the bolt at
`(24794, -134, 26161)` and apply the upward impulse in that half-step.
The wall pass also refreshes the shared visible list when it can reuse
cached clearance segments. Some later probes still see different
visible lists and return different materials.
[Original and native lightning queries](../build/live-session/full-single-race/step-diagnostics/road-reset-lightning-comparison.json)

The full-precision comparison covers 5,552 frames through the first
two results frames. It agrees on the race clock, physics step counts,
lap counters and the board transition. Both 320×200 indexed results
frames match byte for byte. The largest racer position
distance is 0.0001012 world units and the largest camera position
distance is 0.000001188. The first position above 0.0001 is slot 4 at
116.882 seconds. The replay covers Canada with both builds' computer
drivers and the recorded Windows frame schedule.
[Full-precision Single Race comparison](../build/live-session/full-single-race/step-diagnostics/single-race-finish-comparison.json)

### Completed novice Championship

The original Windows game and the native SDL fixture each started from the
same Championship profile with car 0 and name `PL1`. The fixtures selected
computer control after each race setup and restored keyboard control at the
first results page. Both builds completed all three laps on each of the five
novice courses, won each race, kept all three credits and won the cup with
50 points. Confirming the results boards advanced the races and accepting the
award returned to the menu.

The [cup replay](../port/tests/replay_championship_cup.py) checks each run's
points and next starting grid for all six drivers. It compares each course's
saved race and lap records to the times from that session and checks that
other courses' records stay intact each round. Both profiles saved the
Amateur tier and one earned unlock. A fresh native engine loaded the saved
profile, confirmed the language screen, reported eight available cars and
reached the sixth Single Race course. Navigation still skipped the seventh.

The races were completed independently and the lap times and opponent
finishing order differ. Native SDL used dummy video and audio drivers.
Higher tiers and split-screen progression still need completed comparisons.
[Windows race and award events](../build/live-session/full-championship/windows-records/drive.json)
[Original Championship standings trace](../build/live-session/full-championship/windows-records/frames.ndjson)
[Saved original profile](../build/live-session/full-championship/windows-records/race-settings.btz)
[Saved native profile](../build/live-session/full-championship/native-verified/IGN_WIN.BTZ)
[Cup and record comparison](../build/live-session/full-championship/comparison.json)

### Amateur retries and earned Pro unlock

Both builds started with the Windows profile earned by winning the novice
cup and kept the starter car. The Amateur course order is Brazil,
Caribbean, Canada, Austria, USA and Iceland. The driver must place in the
top three to advance. Retrying after a lower finish consumes one credit,
keeps the grid and carried points, and saves any new race and lap records.
The replay checks those effects against each attempt's finish and the next
saved profile.

Windows advanced past Brazil, spent all three credits on Caribbean and
returned to the menu with Amateur still selected. Linux retried Austria
and USA once each, completed the six rounds and won a points tie at 42.
The next native engine loaded its earned Pro profile, reported nine
available cars, and could select all seven Single Race courses. The native
app also loaded that profile on Xwayland, wrapped to Tokyo Bullet in the
course menu and started the race. Its paused 320×200 frame matched the
software SDL window at six sizes. The original controlled award
comparisons cover the Pro unlock fields.

In a second pair of runs, both builds selected the Mustang through the
menu, spent all three credits and returned to the menu after Game Over.
Windows advanced one round and Linux advanced three. The saved profiles
kept the Amateur tier and the native reload still offered six courses and
eight cars.

Both builds also completed all six rounds with the Porsche. Windows placed
second with 38 points and kept Amateur. Linux placed first with 49 points
after spending one retry credit and saved Pro again. The original accepted
a byte-for-byte copy of the Linux starter-car Pro profile and reached green
at Yodel Peaks with six drivers. These independent sessions used computer
control after vehicle setup. A winning Amateur run in the original,
completed Pro and Mirror cups, and split-screen progression need live
comparisons.
[Windows retry and game-over events](../build/live-session/full-championship/amateur-starter-gameover-windows/drive.json)
[Native retry and award log](../build/live-session/full-championship/amateur-retries-native-0.log)
[Native Pro profile](../build/live-session/full-championship/amateur-retries-native-0/IGN_WIN.BTZ)
[Tokyo Bullet and window comparison](../build/live-session/full-championship/earned-pro-window.log)
[Native pause screenshot](../build/live-session/full-championship/earned-pro-tokyo-bullet.tga)
[Attempt, points and record comparison](../build/live-session/full-championship/amateur-retries-comparison.json)
[Mustang Game Over comparison](../build/live-session/full-championship/amateur-gameover-comparison.json)
[Completed Porsche cups and podiums](../build/live-session/full-championship/amateur-full-cup-comparison.json)
[Original Pro start from the native save](../build/live-session/full-championship/earned-pro-start-windows/drive.json)
[Settings saved by the original at Pro startup](../build/live-session/full-championship/earned-pro-start-windows/race-settings.btz)
[Original award and split-screen regression](../build/live-session/full-championship/amateur-awards-regression.log)

### First Pro progression comparison

Both builds started from the same native-earned Pro profile with car 0.
The original placed sixth on the first two Yodel Peaks attempts, then
qualified third. It advanced through five courses before Game Over at
Snake Island. Linux finished sixth, sixth, fifth and sixth at Yodel Peaks
and exhausted its credits there. Both saved their own race and lap records,
preserved the entry grid and carried points through retries, and retained
Pro at Game Over. The native reload still offered seven courses and nine
cars.

The attempts used the computer driver and independent frame schedules.
[Original Pro events](../build/live-session/full-championship/pro-windows/drive.json)
[Native Pro results and reload](../build/live-session/full-championship/pro-native.log)
[Pro attempts, standings and records](../build/live-session/full-championship/pro-first-comparison.json)

### Pro Yodel Peaks retries with matching race clocks

The native Championship replay before the wall edge-product change
reproduces the earlier results with its default 28 ms clock. It places
sixth, sixth, fifth and sixth at Yodel
Peaks. Credits, records and the reloaded Pro profile pass the existing
checks. The current report matches the previous report in full.
[Current default-clock replay](../build/live-session/pro-yodel-qualification/retry-after-wall-angle.json)

A second run uses the original absolute race start clock for each of the
first three attempts, with the same 28 ms increments. The native process
stays open between races and writes its own retry profiles. All 1,431
starting settings bytes match at each start. All 563 shared running
frames agree on the race clock and physics half-step count. Each driver
advances its results screens on its own schedule.

Both builds finish sixth on the first two attempts and match the player's
lap times in both. On the first attempt all six finishing places agree.
On the third attempt the first two player lap times agree, then Linux
finishes in 173.992 seconds in fourth place and Windows finishes in
174.832 seconds in third. Linux finishes fifth on its remaining attempt
using its own clock origin. The records and profile checks pass after
Game Over and relaunch.

The first position differences above 0.0001 in the sampled frames occur
at 172.872, 84.168 and 96.264 seconds, respectively. Those are sampled
threshold crossings. The replay leaves the preceding source of each
difference open.
[Synchronized attempt log](../build/live-session/pro-yodel-qualification/synchronized-profile.log)
[Places, lap times and saved results](../build/live-session/pro-yodel-qualification/synchronized-results.json)
[Frame and starting-profile comparison](../build/live-session/pro-yodel-qualification/synchronized-frames-comparison.json)
[Clock synchronization probe](../build/live-session/pro-yodel-qualification/capture-synchronized-retries.gdb)

After the wall edge-product change, a new same-clock run matches all six
finish positions and all player lap times on the first two attempts. On
the first retry, all 1,110 densely sampled frames match position, velocity
and yaw for all six racers. The third attempt still first diverges at
75.544 seconds. Linux finishes fifth in 173.236 seconds on that attempt,
compared with fourth in 173.992 seconds before the change and third in
174.832 seconds on Windows. Linux returns to the menu after exhausting
its credits. The saved profile and records checks pass.
[Updated attempt results](../build/live-session/pro-yodel-retry-drift/product-results.json)
[Updated dense frame comparison](../build/live-session/pro-yodel-retry-drift/product-dense-comparison.json)

With the suspension fallback change, both sampled retry windows match
all six racers' positions, velocities and yaw across 2,218 frames. In
the third attempt's sparse comparison, the first position difference
above 0.0001 is slot 1 at 101.304 seconds. Linux finishes fifth in 174.552
seconds and exhausts its credits. Windows still qualifies in third in
174.832 seconds. The saved settings and records checks pass.
[Dense retry comparison after the fallback change](../build/live-session/pro-yodel-qualifier-inputs/fallback-dense.json)
[Full attempt samples](../build/live-session/pro-yodel-qualifier-inputs/fallback-cup-frames.json)
[Standing and records after the fallback change](../build/live-session/pro-yodel-qualifier-inputs/fallback-cup-results.json)

The same-clock SDL replay after the crush steering fix matches the
positions, velocities, yaw and random state across 500 consecutive
frames from 94.444 through 108.416 seconds on the qualifying retry. All
109 sampled AI control packets and 143 sampled slot 1 integrator outputs
match. The first two lap times still agree. Linux finishes fifth in
174.888 seconds and the original
qualifies third in 174.832 seconds. The saved race and lap records match
each build's results. Linux exhausts its credits at Yodel Peaks.

All three starting profiles agree byte for byte. The qualifying retry
matches every sampled position through 151.704 seconds. Slot 4 differs
by 35.465 world units at the next sample at 152.712 seconds. The first
retry still matches at 146.664 seconds and differs in slot 1 at 147.672.

The opening-turn replay now observes the grid before its first physics
half-step. The old fixed sample fell during the countdown, when contact
integration can already move opponents. The replay passes all seven
opening turns, three full laps for each Canada opponent, and all 296
Windows control checks.

[Synchronized SDL replay](../build/live-session/pro-yodel-late-qualifier/crush-steering-native.log)
[Dense frame comparison](../build/live-session/pro-yodel-late-qualifier/crush-steering-frame-comparison.json)
[AI control comparison](../build/live-session/pro-yodel-late-qualifier/crush-steering-ai-comparison.json)
[Integrator comparison](../build/live-session/pro-yodel-late-qualifier/crush-steering-dynamics-comparison.json)
[Standings and saved records](../build/live-session/pro-yodel-late-qualifier/crush-steering-cup-results.json)
[Sparse attempt comparison](../build/live-session/pro-yodel-late-qualifier/crush-steering-sparse-comparison.json)
[Next divergence windows](../build/live-session/pro-yodel-late-qualifier/crush-steering-next-boundaries.json)
[Opening turns and full Canada race](../build/live-session/pro-yodel-late-qualifier/crush-steering-opening-replay-final.log)

With the ordered scenery query, both final-lap windows match all 146
frames on pose and random state. All 183 original pre-results pose
samples match on the qualifying attempt. Linux qualifies third in
174.832 seconds with the same three lap times as Windows. The first
SDL run accepted the boards immediately on arrival. Two opponents
exchanged fifth and sixth place while the original capture remained on
the first board, so the next race used a different carried grid.

The SDL fixture can now replay the original result-board input clocks.
Using them reproduces all nine sampled Yodel Peaks board transitions
and their standings. Brazil starts with a byte-identical profile and
matches the sampled poses through 125.496 seconds. Slot 4 differs by
29.093 world units at the next sample, 126.504 seconds. Linux finishes
fourth in 171.724 seconds and the original qualifies third in 172.956.
Linux qualifies on its Brazil retry, advances through Cape Thor, and
runs out of credits at Gold Rush. Windows advances through five courses
before Game Over at Snake Island. The comparator verifies each run's
carried scores, saved starting grids, and race and lap records. The
profile regression also passes restart, name edits, and reciprocal
Time Trial ghost loading.

[Final-lap replay](../build/live-session/pro-yodel-final-lap/candidate-frame-comparison.json)
[Initial cup results](../build/live-session/pro-yodel-final-lap/candidate-cup-results.json)
[Replayed board clocks and standings](../build/live-session/pro-yodel-final-lap/board-clock-transitions.json)
[Cup frame and starting profile comparison](../build/live-session/pro-yodel-final-lap/board-clock-comparison.json)
[Cup results and saved records](../build/live-session/pro-yodel-final-lap/board-clock-cup-results.json)
[Profile and Time Trial replay](../build/live-session/pro-yodel-final-lap/profile-regression.log)

After the spline inset correction, the synchronized Pro cup matches the
Windows results on all nine attempts. Both builds qualify on the same
five courses, exhaust their credits at Snake Island, and return to the
menu with the earned tier preserved. All 54 finishing places, each
player lap and total time, and the six standings totals agree. All nine
starting BTZ files and the final 1,431-byte BTZ match byte for byte.

All 61 dense Brazil frames match position, velocity, yaw and random
state. The three recorded AI decisions agree on lookahead and integer
controls. The live dynamics packet on half-step 9528 retains a
`2.78e-17` roll difference. Across the full cup, 1,419 of 1,444 sampled
poses match exactly. The largest measured position difference is
`9.38e-6` world units on the first Yodel Peaks retry. This run used a
starter car, the earned Pro profile, the original clocks and results
input timing, and the SDL computer-driver fixture.

[Complete Pro cup and standings](../build/live-session/pro-brazil-final-lap/patched-cup-results.json)
[Cup pose and starting profile comparison](../build/live-session/pro-brazil-final-lap/patched-cup-comparison.json)
[Final BTZ comparison](../build/live-session/pro-brazil-final-lap/patched-final-profile-comparison.json)
[Dense Brazil replay](../build/live-session/pro-brazil-final-lap/patched-frame-comparison.json)
[AI decision replay](../build/live-session/pro-brazil-final-lap/patched-ai-comparison.json)
[Live and same-input dynamics comparison](../build/live-session/pro-brazil-final-lap/patched-dynamics-comparison.json)
[SDL fixture log](../build/live-session/pro-brazil-final-lap/patched.log)

### Wreck return, skid continuity and easing

The [vehicle adapter](../port/vehicle_pose.py) compiles the original recovery
easing lookup with its complete 201-entry table. The x87 index calculation
retains the product until truncation. The [recovery replay](../port/tests/replay_recovery.py)
compares 801 binary64 results at thresholds and interior fractions from zero
through one. It also compares 82 moving wreck updates and 80 rolling wreck
updates. The lookups operate on the valid recovery fraction range.

Road reset clears the rendered front-wheel steering, powertrain RPM
and forced-skid timer, and deactivates both skid trails. The tachometer
keeps its current angle for the next smoothing update. The previous
skid anchors persist and orient the corners when a new skid starts.
Wreck recovery relinks the body, four wheels, shadow
and optional attachment in that order. The cell list inserts at its
head, making the shadow appear before the wheels in the restored scene.
These changes follow the Windows [road reset and moving wreck](../decomp/src/race.c)
and [water recovery](../decomp/src/race_vehicle_wreck.c) paths.
[Recovery and skid comparisons](../build/live-session/pursue-render-divergence/skid-recovery-final.log)
[Reset state regression](../build/live-session/pursue-split-reset/reset-tests.log)

### Synchronized Pro Yodel Peaks and recovery state

The two builds started the first Yodel Peaks attempt with the same earned
Pro profile and starter car. The native replay used all 7,104 recorded
Windows frame timestamps and switched player one to computer control after
the first race frame. Both race clocks and physics half-step counts agree
through the first original results frame.

The rolling wreck return now computes height and yaw in the original order
with extended intermediates. The original multiplies the displacement by
the update index before applying the 0.025 scale. This aligns the sampled
height at 42.140 seconds and yaw at 42.588 seconds exactly. The road reset
clears steering and drift mode while retaining lateral velocity until the
next integration updates it. In half-step 3508 the original and corrected
native caller pass `-3.6457841742195773` to the integrator, and the previous
native caller passed zero.
[Same-profile frame capture](../build/live-session/pro-yodel/windows/frames.ndjson)
[Exact recovery and reset comparison](../build/live-session/pro-yodel/recovery-exact.json)
[Recovery and contact regressions](../build/live-session/pro-yodel/final-regression.log)
[Native CTest results](../build/live-session/pro-yodel/ctest-final.log)
[Canada results frame regression](../build/live-session/pro-yodel/canada-results-check.log)

Before the wall angle change below, the racer position difference exceeded
0.0001 world units at about 136.6 seconds. The recorded sample matches all
338 wall calls and 904 integrator calls replayed with identical inputs.
Of the 1,096 sampled AI decisions between 124 and 154.2 seconds, 1,081
match. At 152.292 seconds the original
chooses steering 7 for racer 1 and Linux chooses 8 after their poses have
diverged. Both finish the sampled attempt in sixth. Linux opens the results
page at 189.168 seconds and the original at 193.340.
[Matched wall inputs and outputs](../build/live-session/pro-yodel/wall-same-input-matched.json)
[Matched integration inputs and outputs](../build/live-session/pro-yodel/integrator-same-input.json)
[AI decision comparison](../build/live-session/pro-yodel/ai-controls.json)
[Full first-attempt comparison](../build/live-session/pro-yodel/final-synchronized.json)

A separate capture around 104.244 seconds finds an earlier wall query
difference for racer slot 2. The two live integrator inputs agree on yaw
rate and horizontal velocity at native half-step 7906. The wall segment
lists agree. At the next half-step the yaw rate and both horizontal
velocity components differ. Replaying the same original vehicle packet and
wall segments through both builds reproduces those three differences and
an impact difference in one of 81 wall queries. All hit and miss decisions
agree, including 33 hits.
[Live boundary comparison](../build/live-session/pro-yodel-upstream/wall-live-boundary.json)
[Same-input wall comparison before the change](../build/live-session/pro-yodel-upstream/wall-same-input.json)

The two contact points and their center agree exactly in the failing query.
The angle passed to the response differs by one binary64 step. Feeding the
existing response identical inputs matches the original on all five sampled
racer 2 contacts. Evaluating the wall angle with `atan2l` before storing it
as binary64 made all 81 calls match and kept the 338 reference calls
exact with Clang and GCC. At that point, one of 306 calls from a separate
clock schedule still differed. The edge-product change below closes that
case.
[Response boundary comparison](../build/live-session/pro-yodel-upstream/response-boundary.json)
[Exact wall queries after the change](../build/live-session/pro-yodel-upstream/wall-angle-atan2l.json)
[Compiler replay check](../build/live-session/pro-yodel-upstream/wall-angle-compiler-check.log)
[Independent-clock result](../build/live-session/pro-yodel-upstream/wall-angle-independent-clock.json)

In the 7,104-frame Yodel Peaks replay the first full-precision position
difference above 0.0001 moves from 136.584 to 139.804 seconds. The results
page still opens at 189.168 seconds in Linux and 193.340 in the original.
The comparison covers the first attempt. Qualification on the third
attempt needs a separate run.
The two Canada results frames still match byte for byte. The wall, pair,
collision math, and integration replays pass, as do all 17 CMake tests.
[Synchronized first attempt after the change](../build/live-session/pro-yodel-upstream/synchronized-wall-angle.json)
[Full-precision trace comparison](../build/live-session/pro-yodel-upstream/synchronized-wall-angle-precision.json)
[Canada results frame check](../build/live-session/pro-yodel-upstream/canada-wall-angle-pixel-check.log)
[Collision regressions](../build/live-session/pro-yodel-upstream/wall-angle-regression.log)
[Native CTest](../build/live-session/pro-yodel-upstream/wall-angle-ctest.log)

Reproduce the native first attempt from the checkout after building
`rd_camera_tests`. The [recorded input](../build/live-session/pro-yodel/first-input.txt)
includes the initial clock and each subsequent Windows frame timestamp.

```sh
python ../run-build-scratch.py -- sh -ec '
  proof=build/live-session/pro-yodel
  ninja -C port/build-san -j6 rd_camera_tests
  port/build-san/rd_camera_tests --opening-clock --settings-in "$proof/windows/starting-settings.btz" \
    --computer-driver < "$proof/first-input.txt"
'
```

### Wall edge products on the Pro retries

The dense replay joins 2,218 frames across the two Yodel Peaks retries.
The repeated Windows runs have identical racer positions on all 473
overlapping observations. With the previous Linux adapter, the first
retry's slot 4 yaw differs at 61.320 seconds. On the second retry, slot 2
first differs in Z velocity and position at 75.544 seconds.
[Dense retry comparison](../build/live-session/pro-yodel-retry-drift/dense-comparison.json)

At 61.320 seconds the wall query passes one contact coordinate one binary64
step away from the Windows value, changing the angle sent to the collision
response. The response matches in four calls with identical inputs, and
the integrator matches in all 145 same-input calls sampled from this retry.
The original stores each edge product after extended-precision
evaluation. Doing the same in the native adapter closes the difference
in the 32-call retry sample and the remaining one in the 306-call capture.
Clang and GCC also preserve the exact results for the 81- and 338-call
reference samples. The wall finder is verified for those 757 queries.
The collision and dynamics regressions and all 17 native CMake tests pass.
Both Canada results frames remain byte-identical.
[Contact points and response inputs](../build/live-session/pro-yodel-retry-drift/response-boundary.json)
[Identical-input integrator replay](../build/live-session/pro-yodel-retry-drift/dynamics-comparison.json)
[Retry wall queries](../build/live-session/pro-yodel-retry-drift/product-32.json)
[Independent-clock wall queries](../build/live-session/pro-yodel-retry-drift/product-306.json)
[Reference wall queries at 104 seconds](../build/live-session/pro-yodel-retry-drift/product-81.json)
[Reference wall queries at 134–154 seconds](../build/live-session/pro-yodel-retry-drift/product-338.json)
[Collision and dynamics regressions](../build/live-session/pro-yodel-retry-drift/product-regressions.log)
[Native CMake tests](../build/live-session/pro-yodel-retry-drift/product-ctest.log)
[Canada results frames](../build/live-session/pro-yodel-retry-drift/canada-product-check.log)

### Pitch input on the qualifying Pro attempt

On the qualifying Yodel Peaks attempt, the input pitch for racer slot 2
first differs at half-step 5808, at 75.096 seconds. The first observed
integration difference in Z is one binary64 step at half-step 5839, at
75.544 seconds. Replaying the native packet at that half-step with just
the Windows pitch substituted reproduces the exact Windows Z output.
The pitch difference entered before the integrator.

Both the integrator and motion publication match their checked fields in
all 866 same-input calls covering slots 2 and 3.
[Live and same-input integration comparisons](../build/live-session/pro-yodel-qualifier-inputs/dynamics-comparison.json)
[Pitch substitution](../build/live-session/pro-yodel-qualifier-inputs/pitch-boundary.json)
[Motion publication comparison](../build/live-session/pro-yodel-qualifier-inputs/motion-comparison.json)

All 536 wheel samples match on coordinates, height and footprint scale.
At the two different tilt updates, the native solver still produced the
same differing angles after substituting the Windows wheel heights.
The preceding fallback ground totals used binary64 subtraction after each
wheel in the native adapter. The original holds the sum in extended
precision until the four subtractions finish. Carrying that total into
the next half-step reproduces both Windows angles exactly at 75.096 and
77.280 seconds with Clang and GCC.

The native dynamics test now checks the rounding case with synthetic
heights. The suspension, terrain contact and dynamics replays pass.
All 17 CMake tests pass, and both Canada results frames retain their
previous bytes.
[Wheel coordinate and height replay](../build/live-session/pro-yodel-qualifier-inputs/wheel-math-after.json)
[Controlled fallback comparison](../build/live-session/pro-yodel-qualifier-inputs/fallback-comparison.json)
[Compiler comparison](../build/live-session/pro-yodel-qualifier-inputs/fallback-compiler-check.log)
[Regression log](../build/live-session/pro-yodel-qualifier-inputs/fallback-regressions.log)
[Native CMake tests](../build/live-session/pro-yodel-qualifier-inputs/fallback-ctest.log)
[Canada results frames](../build/live-session/pro-yodel-qualifier-inputs/canada-fallback-check.log)

### Opponent steering after a crush

On the third Pro Yodel Peaks attempt, the 500-frame comparison first
shows a pose difference at 100.324 seconds. All 143 same-input dynamics
replays match their sampled outputs. The first difference in an input
used by the integrator is slot 1's steering on half-step 7623. The live
controller had requested `+1` in Windows and `-1` in Linux at 100.296
seconds, the first different control in 109 joined decisions. The
original's crush timer is 14 at that decision, inside the Pro reversal
window of 14.4 ticks. The native AI used a timer that the test fixture
could set. It now reads `crushed_ticks`, the field already advanced by
the live collision and terrain updates. The native AI test checks both
sides of the novice reversal threshold. All 17 CMake tests pass. The
course and successive field replays match 9,390 and 6,825 Windows AI
decisions respectively across the seven courses. Both Canada results
frames retain their previous bytes.

[Dense frame comparison](../build/live-session/pro-yodel-late-qualifier/frame-comparison.json)
[Same-input dynamics](../build/live-session/pro-yodel-late-qualifier/dynamics-comparison.json)
[Original and native control decisions](../build/live-session/pro-yodel-late-qualifier/ai-comparison.json)
[Original crush timer trace](../build/live-session/pro-yodel-late-qualifier/windows-transform/frames.ndjson)
[Course replay](../build/live-session/pro-yodel-late-qualifier/crush-steering-course-replay.log)
[Successive field replay](../build/live-session/pro-yodel-late-qualifier/crush-steering-field-replay.log)
[CMake tests with SDL](../build/live-session/pro-yodel-late-qualifier/crush-steering-sdl-ctest.log)
[Canada results frames](../build/live-session/pro-yodel-late-qualifier/canada-crush-steering-check.log)

### Rolling hazards in the final lap

Both remaining late Yodel Peaks windows start with matching motion. On
the first retry, slot 1 diverges at 147.168 seconds. On the next retry,
slot 4 diverges at 152.040 seconds. The 137 dynamics packets that run in
both builds produce matching outputs. Windows starts the tumble on
half-steps 10997 and 11347 respectively, before Linux starts it.

The two original hazard queries hit boulders that are 196 and 192 units
away vertically. Their positions agree with Linux. In each query a prior
visible object has already passed the 190-unit height check. Windows
retains that result as it traverses the remaining visible objects and
keeps the last footprint hit. The Linux adapter now uses the same
orthographic candidate order and per-query height flag. A synthetic
scene checks the result with the earlier object present, absent and
later in the list. The leaf also shares the existing decoder for the
lightning mesh, which uses shorter triangle records. The hazard replay
compares 2,962 probes across seven courses using the candidate order
emitted by Linux and checks 24 placed hazards through native terrain
reactions. All 17 CMake tests pass. Both Canada results frames retain
their previous bytes.

[Original and native frame comparison](../build/live-session/pro-yodel-final-lap/frame-comparison.json)
[Original and native hazard query comparison](../build/live-session/pro-yodel-final-lap/hazard-comparison.json)
[Dynamics replay](../build/live-session/pro-yodel-final-lap/dynamics-comparison.json)
[Hazard and weather replays](../build/live-session/pro-yodel-final-lap/hazard-and-weather-final.log)
[CMake tests with SDL](../build/live-session/pro-yodel-final-lap/hazard-lightning-ctest.log)
[Canada results frames](../build/live-session/pro-yodel-final-lap/canada-lightning-check.log)

### Brazil spline inset precision

Both Brazil runs start from the same saved grid. Across 61 frames the
first pose difference is slot 4 at 125.888 seconds, after matching
through half-step 9464. Each of the 123 dynamics calls matches given
the original inputs. On half-step 9465 the steering input has already
changed from `0.044` in Windows to `-0.004` in Linux. Neither a wall nor
another car contacts the affected opponent in this window.

At the preceding decision the retail controller accepts the six-section
lookahead and requests throttle 51 and steering 11. The old Linux spline
inset rounded the right endpoint of section 28 to Z 31081. The retail
loader at control word `0x037f` truncates it to 31080. That is enough to
change which side of the sightline the endpoint lies on. The port now
keeps the trigonometric result, radius product and coordinate sum in
extended precision through the integer conversion. All 17 native tests
pass, and both Canada results frames retain their previous bytes.

[Dense frame comparison](../build/live-session/pro-brazil-final-lap/frame-comparison.json)
[Same-input dynamics](../build/live-session/pro-brazil-final-lap/dynamics-comparison.json)
[Original AI decisions and spline nodes](../build/live-session/pro-brazil-final-lap/windows-ai/frames.ndjson)
[Sightline comparison at the matching pose](../build/live-session/pro-brazil-final-lap/lookahead-boundary.json)
[Spline and AI replays](../build/live-session/pro-brazil-final-lap/spline-ai-geometry-replay.log)
[CMake tests with SDL](../build/live-session/pro-brazil-final-lap/spline-ctest.log)
[Canada results frames](../build/live-session/pro-brazil-final-lap/canada-spline-check.log)

### Longer synchronized starts

The replay holds acceleration for at least 8.5 seconds after green.
Windows and Linux agree on the physics half-step counts and all sampled
AI decisions in each run. The first rendering differences occur several
seconds into these runs.

| Course | Seconds after green | Exact indexed frames | Exact vertex arrays | First pixel difference |
| --- | ---: | ---: | ---: | ---: |
| Canada | 8.512 | 433 / 503 | 423 / 503 | 4.396 s |
| Brazil | 8.512 | 492 / 503 | 486 / 503 | 5.600 s |
| Japan | 8.596 | 472 / 506 | 454 / 506 | 5.572 s |

At Canada's first differing frame, a camera height difference of
0.00000259 world units moves the fixed-point height fraction from
1,253 to 1,254. Substituting the Windows camera pose restores exact
indexed pixels and projected vertices in the first six affected vertex
frames. The source of the camera drift remains open.
[Canada extended replay](../build/live-session/drive-CANADA-8500-replay/comparison.json)
[Canada camera substitution](../build/live-session/drive-CANADA-8500-replay/camera-override.json)
[Brazil extended replay](../build/live-session/drive-BRAZIL-8500-replay/comparison.json)
[Japan extended replay](../build/live-session/drive-JAPAN-8500/comparison.json)

### Local split-screen openings

Both builds select local Multiplayer and start Single Race through
the menus. The Windows replay records the throttle of both keyboard
drivers and the projected vertices of both views in draw order.
The physics half-step counts, racer positions and sampled AI decisions
agree in all three captures.

| Course and display | Exact indexed frames | Exact right and left view arrays |
| --- | ---: | ---: |
| Canada, 320×200, full | 262 / 262 | 262 / 262, 262 / 262 |
| Canada, 640×480, size 2 | 261 / 261 | 261 / 261, 261 / 261 |
| Caribbean, 800×600, full | 258 / 258 | 258 / 258, 258 / 258 |

In the first Caribbean comparison, the left view differed by two pixels
on a rear wheel during the opening wave. A second capture reproduced
the projected vertex discrepancy with matching camera parameters and
matrices. The wheel pose and mesh also matched in a separate capture.
The shared C object rotation now retains the x87 precision and
accumulation order of the two Windows projection paths through the
integer conversion. At the affected pose a coefficient just below
85653 rounds up in binary64. The native renderer test checks the
captured vertex, and the synchronized replay now matches both views
throughout the capture.
[Canada 320×200 split replay](../build/live-session/split-CANADA-320-verified/comparison.json)
[Canada 640×480 split replay](../build/live-session/split-CANADA-640-verified/comparison.json)
[Caribbean 800×600 split replay](../build/live-session/split-CARIB-800-projection-fixed/comparison.json)
[Original Caribbean difference](../build/live-session/split-CARIB-full-800/comparison.json)
[Camera and vertex comparison before the fix](../build/live-session/split-CARIB-wheel/projection-compare.json)
[Wheel pose and mesh comparison](../build/live-session/split-CARIB-wheel/pose-mesh.json)

### Time Trial and Pursue openings

Both builds start these races through the normal Canada menu route.
Racer positions and physics half-step counts agree for each captured
frame. The Time Trial at 640×480 starts with an empty ghost slot and
each build records 129 samples at the same updates. Pursue keeps all
six racers active throughout both captures. The sampled AI decisions
match in solo and split-screen play. With the same saved Moosejaw
Falls ghost installed in both profiles, the Time Trial records another
125 samples at identical updates. The saved opponent is active for
62 frames in the Linux trace.

| Mode and display | Exact indexed frames | Exact projected arrays | Exact AI decisions |
| --- | ---: | ---: | ---: |
| Time Trial, 320×200 | 260 / 260 | 260 / 260 | |
| Time Trial, 640×480 | 260 / 260 | 260 / 260 | |
| Time Trial with saved ghost, 320×200 | 260 / 260 | 260 / 260 | |
| Pursue solo, 320×200 | 260 / 260 | 260 / 260 | 78 / 78 |
| Pursue split-screen, 320×200 | 260 / 260 | 260 / 260 per view | 63 / 63 |

[320×200 Time Trial](../build/live-session/mode-time-trial-CANADA/comparison.json)
[640×480 Time Trial](../build/live-session/mode-time-trial-CANADA-640/comparison.json)
[Time Trial with saved ghost](../build/live-session/mode-time-trial-CANADA-ghost-verified/comparison.json)
[Solo Pursue](../build/live-session/mode-pursue-CANADA-strict/comparison.json)
[Split-screen Pursue](../build/live-session/mode-pursue-CANADA-split/comparison.json)

A separate Pursue run continues to 45.052 seconds after green.
All 1,808 samples have the same physics half-step counts and six
remaining racers. The first racer position difference above 0.0001
occurs at 6.216 seconds. The first AI command difference occurs at
10.192 seconds on racer slot 3, which requests throttle 70 and
steering 7 on Windows and throttle 71 and steering 6 on Linux.
The capture ends before an elimination.
[Sustained Pursue comparison](../build/live-session/mode-pursue-CANADA-45sec/comparison.json)

### Vehicle and wall contact precision

A live Canada Pursue capture supplies both original physics records to
the Linux vehicle contact finder for 3,019 calls. A separate capture
supplies the original physics record and clearance segments for 237 wall
queries. The contact adapters keep the intersection numerators and the
four-point rotation in extended precision through the Windows stores.
The mean keeps the original binary64 spill after summing all contacts.

Both builds choose the same 90 vehicle contacts and 152 wall contacts.
The vehicle contact centers, the post-contact positions and the four
transformed corners agree exactly in these samples. The largest remaining
velocity difference on identical inputs is 7.11e-15 per component.
[Vehicle contact inputs](../build/live-session/pursue-contact-diagnostics/windows/frames.ndjson)
[Vehicle contact comparison](../build/live-session/pursue-contact-diagnostics/pair-transform-corners.json)
[Wall contact inputs](../build/live-session/pursue-contact-diagnostics/windows-walls/frames.ndjson)
[Wall contact comparison](../build/live-session/pursue-contact-diagnostics/wall-transform-corners.json)

The replay still matches indexed frames and projected vertices for all
seven 320×200 Single Race openings, both Canada Pursue openings, and
the Time Trial opening with a saved ghost. In the 45-second Pursue
replay, 583 of 1,378 sampled AI decisions match, up from 568. The first
AI command difference now occurs at 9.660 seconds. The first racer
position difference above 0.0001 occurs at 5.992 seconds.
[Sustained Pursue replay with corrected contacts](../build/live-session/mode-pursue-CANADA-45sec-contact-final/comparison.json)

### Vehicle integration precision

The native adapter runs the existing C integrator with extended precision
between the original binary64 stores. The forward and lateral dot products
spill different operands in the airborne branch. The grounded path retains
the spills for the heading sine and cosine, the yaw and lateral clamps, and
the resistance-limited drift force.

Each comparison starts with the original 464-byte vehicle state and compares
the state after one call. Canada matches 2,152 of 2,154 calls. Caribbean
matches 8,636 of 8,640 calls, including all seven drift calls and all 18
airborne calls. Every sampled position matches exactly. The largest
remaining velocity difference is 3.56e-15 in one component.
[Canada integration comparison](../build/live-session/pursue-contact-diagnostics/windows-integrator-final.json)
[Caribbean integration comparison](../build/live-session/pursue-contact-diagnostics/windows-integrator-CARIB-final.json)

In the 45-second Canada Pursue replay, camera pose stays within trace
tolerance throughout. The first racer position difference above 0.0001
moves to 10.136 seconds, the first differing AI input moves to 16.044
seconds, and 846 of 1,378 sampled AI decisions match. The synchronized
20-second Caribbean race still diverges, with its first racer position
difference above 0.0001 at 6.384 seconds.
[Canada sustained replay with corrected integration](../build/live-session/mode-pursue-CANADA-45sec-integrator-final/comparison.json)
[Caribbean sustained replay with corrected integration](../build/live-session/pursue-contact-diagnostics/carib-integrator-replay/comparison.json)

### Vehicle and wall collision responses

The native C adapter now preserves the saves and extended intermediates
in the original response routines. The vehicle pair saves both impulses
as binary64. The wall response keeps the unrounded impulse for the angular
update and reloads its binary64 copy for the linear velocity writes.

Feeding both builds identical captured inputs reproduces the same hit
decisions in 3,019 vehicle pair calls and 237 wall calls. All positions,
velocity components, yaw rates, impacts, and transformed corners match
exactly for the 90 vehicle contacts and 152 wall contacts.
[Vehicle response comparison](../build/live-session/pursue-contact-diagnostics/pair-response-final.json)
[Wall response comparison](../build/live-session/pursue-contact-diagnostics/wall-response-final.json)

A fresh 33-second Canada Pursue replay matches all 589 contact events
by physics half-step, contact type and racer. Small motion differences
accumulate even with that event sequence. In the original 45-second
replay the first racer position difference above 0.0001 moves to
15.288 seconds and the first AI input difference to 26.712 seconds.
The replay matches 1,042 of 1,378 sampled AI decisions.
[Live contact events](../build/live-session/pursue-contact-diagnostics/contact-event-comparison.json)
[Sustained replay with corrected contact responses](../build/live-session/mode-pursue-CANADA-45sec-response/comparison.json)

### Wheel sampling and footprint scale precision

Live Canada Pursue traces recorded at the race control word (`0x037f`)
show that wheel point transforms, plane-height calculations and the
stored footprint scale at racer offset `0x5cc` keep extended precision
before rounding to binary64. The Linux wheel sampler now routes its
per-wheel transform and plane arithmetic through `project_wheel_point`
and `wheel_plane_height`, truncating the grid lookup X after its
binary64 store and Z directly from the extended register, and storing
the inner numerator and local quotients before adding the plane base
height. Both `sample_wheels` and `resolve_suspension` compute the
footprint scale through `footprint_scale` from the binary64 speed
metric and coordinator constant (`0.004545454545454545` at VA
`0x479a58`) in extended precision before storing binary64. The
existing remote and Japan fallback branches remain unchanged.

The [wheel trace replay](../port/tests/replay_wheel_trace.py) matches
all **23,424** outer-wheel samples in the 8-second Canada capture,
all **29,976** in the first 12 seconds of the 45-second-mode capture,
and all **29,376** in the recapture that also records `racer+0x118`
bit for bit for X, Z and height. On that recapture, `footprint_scale`
matches all **29,376** recorded `(speed, scale)` pairs exactly,
compared with **24,996** for plain binary64. The [Canada contact
replay](../port/tests/replay_contact.py) still matches 117 poses,
including 89 inner passes and 31 material changes. On the
`mode-pursue-CANADA-results-pixels` schedule, full-precision native
logs show the first nonzero vertical difference moves from frame 9
(0.280 s, half-step 20, slot 3) to frame 257 (1.652 s, half-step 520,
slot 5), and the first horizontal difference moves from 5.068 s to
6.356 s. Replaying that full capture now matches **1,836 of 2,878**
indexed frames byte for byte (up from 1,732), moves the first
position difference above 0.0001 from 12.701 s to 26.813 s, eliminates slot 0 in
sixth place at 59.013 s (Windows: 59.153 s), and opens results page 1
3.332 s later on both builds. All 261 strict opening frames match in
positions, pixels and projected vertices.

On the original 45-second input schedule, the first position
difference above 0.0001 moves earlier from 15.288 s (racer 3) to
10.808 s (racer 2, distance `1.09e-4`) and exact AI decisions move
from 1,042 to 976 of 1,378. Pre-wheel `gdb` joins against the live
traces show this is not a wheel-math or footprint-scale error: on
`capture-speed`, native `speed_metric` (`racer+0x118`) already
differs by `-2` ULPs at step 3 (racer 1, 0.060 s during countdown),
and a `+1`-ULP `yaw` difference first appears around step 604–628
during sustained driving and pair contact. Addressing the
`speed_metric` (`rd_publish_motion`) and pair-contact yaw residuals is
deferred to a separate batch. Neither live Canada trace exercised the
inner (`half=1`) raycast path; inner-path coverage relies on the
controlled Canada contact replay.
[Wheel trace report (8 s)](../build/live-session/pursue-velocity-root/wheel-trace-native.json)
[Wheel and scale report (45 s recapture)](../build/live-session/pursue-velocity-root/windows-wheel-trace-45sec/wheel-trace-speed-native.json)
[Diagnosis](../build/live-session/pursue-velocity-root/windows-wheel-trace-45sec/diagnosis.md)
[45-second replay](../build/live-session/pursue-velocity-root/final-45sec/comparison.json)
[Results-pixels replay](../build/live-session/pursue-velocity-root/final-results-pixels/comparison.json)
[Strict opening replay](../build/live-session/pursue-velocity-root/final-opening/comparison.json)

### Suspension tilt and resistance precision

Disassembly of `Race_UpdateVehiclePhysics` (`0x425a6e`–`0x425dda`)
shows that grip averaging, resistance triple products and the
pitch/roll solve keep extended precision at the race control word
(`0x037f`). `port/suspension.py` now preserves those extended
intermediates, keeping `side_a`/`side_b` halves and `span_x`/`span_z`
in `long double`, spilling `sin_pitch` and `sin_roll` to binary64
before clamping, and using `asinl` with the extended roll scale
product.

The [suspension replay](../port/tests/replay_suspension.py) now runs
both `0x027f` and `0x037f`. At `0x037f`, all 2,112 remote cases match
bitwise (previously 249 `resistance` mismatches) and all 2,112 local
cases match bitwise on every algebraic field (previously 402
`resistance` mismatches). The two tilt outputs agree within 1 ULP
against Unicorn's emulated `fpatan` (`asin(1/44)` and `asin(0.6/44)`
agree with 60-digit exact rounding). On the live 720-call countdown
join (steps 1–120 of `build/live-session/integrator-countdown/capture/frames.ndjson`),
the step-1 `pitch` (racer 1) and `roll` (racer 2) input differences
are eliminated completely; the earliest remaining differences match
the integrator's own same-input residuals.

### Integrator x87 trigonometry

A fresh Canada Pursue capture including countdown
(`build/live-session/integrator-countdown/capture/frames.ndjson`,
`step <= 700`) records 4,200 `Race_IntegrateVehicleDynamics` calls
(2,394 countdown, 1,806 green). Against the previous generated
integrator using libm `sinl`/`cosl`/`tanl`/`atanl`/`atan2l`, **4,191
of 4,200** calls matched byte for byte: 8 countdown `drift`-branch
mismatches (starting at step 3, racer 3, `yaw_rate`, delta `1.71e-24`
where `heading - vel_angle` is near `2*pi`) and 1 green
`grounded_grip` mismatch (step 687, racer 3, `vx`/`lateral`, delta
`2.78e-17`). Hardware x87 transcendental range reduction uses a 66-bit
approximation of `pi`, unlike libm's exact reduction.

The native integrator uses shared [x87 trigonometry helpers](../port/core/include/rd/core/math/x87_trig.h)
(`rd_x87_sin`, `rd_x87_cos`, `rd_x87_tan`, `rd_x87_atan`,
`rd_x87_atan2`) guarded by `#if defined(__i386__) || defined(__x86_64__)`
with libm fallbacks elsewhere for deferred ARM compilation. On the
same 4,200 captured packets, **4,200 of 4,200** now match byte for
byte across countdown, green, drift, grip and airborne branches.
`port/tests/test_phase7_dynamics.cpp` adds live spot checks for step
3 racer 3 (`drift`) and step 687 racer 3 (`grounded_grip`).

All component replays pass: dynamics (7,560 steps), collision math
with both Clang and GCC, pairs (540), walls (480), contact (117),
suspension (`0x027f` and `0x037f`), vertical (3,312 + 5,184), all
three wheel traces including the 29,376 recorded `(speed, scale)`
pairs, strict opening (261/261 positions, pixels and vertices), and
SDL3 Release CTest (17/17). On `mode-pursue-CANADA-results-pixels`,
1,836 of 2,878 indexed frames match byte for byte (first pixel diff
at 32.329 s), slot 0 is eliminated in sixth place at 59.125 s
(Windows: 59.153 s, **1 frame / 28 ms apart**), and results page 1
opens 3.332 s later on both builds. Its first position difference
above 0.0001 moves to 14.577 s (racer 1, `1.05e-4`), while the
45-second replay stays at 10.808 s (racer 2) and 976/1,378 exact AI
decisions.
[Countdown integrator capture](../build/live-session/integrator-countdown/capture/frames.ndjson)
[Same-input before](../build/live-session/integrator-countdown/same-input.json)
[Same-input after](../build/live-session/integrator-countdown/same-input-x87.json)
[45-second replay](../build/live-session/integrator-countdown/final-45sec/comparison.json)
[Results-pixels replay](../build/live-session/integrator-countdown/final-results-pixels/comparison.json)
[Strict opening replay](../build/live-session/integrator-countdown/final-opening/comparison.json)

### Motion publication and axle displacements

The [C motion adapter](../port/game_time.py) keeps the transformed axle
coordinates in extended precision until it subtracts their previous
positions. It then stores each coordinate as binary64. It uses the same
x87 sine, cosine and arctangent helpers as the integrator. The front slip
calculation keeps the steering and yaw sum in extended precision until
the subtraction produces the argument for the existing C range wrapper.

The [motion trace replay](../port/tests/replay_motion_trace.py) feeds the
native adapter 6,714 paired inputs and outputs captured from all six racers
in a live Canada Pursue race. All 20 reported fields now match bit for bit
on identical inputs. Each axle displacement field previously differed on
more than 6,700 samples. Speed already matched on all the
recorded inputs. The controlled replay also passes 972 motion and midpoint
cases and 1,944 AI dispatch cases. The strict Pursue opening matches all
260 indexed frames and projected vertex sets. The 45-second and results
replays retain their prior trajectory differences.
[Original motion capture](../build/live-session/motion-publication/windows-registers/frames.ndjson)
[Motion comparison before](../build/live-session/motion-publication/baseline-registers.json)
[Motion comparison after](../build/live-session/motion-publication/candidate-registers.json)
[45-second replay](../build/live-session/motion-publication/candidate-45sec/comparison.json)
[Results replay](../build/live-session/motion-publication/candidate-results/comparison.json)

### First elimination in a live Pursue race

A solo Canada capture holds accelerate for 100 seconds after green in the
original game, then replays the recorded clock and throttle on Linux. The
physics step counts agree through all 3,771 compared frames. Racer motion
first differs by more than 0.0001 at 29.070 seconds. Racer 3 completes its
first lap one update earlier on Windows. Racer 4 completes its first lap
earlier on Linux, reducing the active field from six to five at 58.862
seconds on Linux and 59.170 seconds on Windows. Both elimination frames
have lap counts `[0, 1, 1, 1, 1, 1]`. Linux reports slot 0 as eliminated.
[100-second Pursue comparison](../build/live-session/mode-pursue-CANADA-100sec-lap-comparison/comparison.json)

A second capture records the finish flags, places, timer and rendered camera
at viewport return. Both builds eliminate slot 0 in sixth place. Windows does
so at 61.841 seconds and Linux at 62.709 seconds. Each finish timer reaches
the results threshold 3.332 seconds after its elimination. The first rendered
camera difference above the trace tolerance occurs at the Windows elimination
frame. The direction of the timing gap changes between captures. Lap totals
already differ before the first elimination in both runs. A fresh split-screen
opening also matches all 260 rendered camera poses within trace tolerance.
[Live finish comparison](../build/live-session/mode-pursue-CANADA-finish-comparison/comparison.json)
[Split-screen camera comparison](../build/live-session/mode-pursue-CANADA-split-finish-comparison/comparison.json)

A third capture includes indexed pixels and the results page number. The
first results page opens at 62.485 seconds on Windows and 62.793 seconds on
Linux in the original comparison. Both open 3.332 seconds after their
respective eliminations. Initially 1,732 of the 2,878 synchronized frames
match byte for byte. Both builds show page 1 for 438 paired frames and
each pair differs. The pixel comparison covers both the results panel and
the moving race view behind it.
[Live Pursue results and framebuffer comparison](../build/live-session/mode-pursue-CANADA-results-pixels/comparison-final.json)

### Canada Pursue indexed playback and results

The current native replay matches all 2,878 indexed frames of the solo
320×200 Windows capture, including all 449 on the first results page.
The replay starts from the recorded profile, uses the original clocks
and throttle schedule, and covers the first elimination and results.
The independent windowed reference and both instrumented Windows captures
agree on all 90 sampled framebuffers. Linux also matches the complete
projected vertex lists in those 90 frames without substituting camera data.

The frame at 51.817 seconds had one extra smoke sprite in Linux because
its lifetime rounded up to 40. Later differences came from the ordering
of relinked wreck parts, stale front-wheel steering, and losing the saved
skid anchors at road reset. The earlier comparison matched 2,809 frames.
[Earlier frame comparison](../build/live-session/time-trial-render-divergence/pursue-regression/comparison.json) ·
[Current solo frame comparison](../build/live-session/pursue-render-divergence/native-skid-recovery/comparison.json) ·
[Windows capture agreement](../build/live-session/pursue-render-divergence/retail-capture-comparison.json) ·
[Projected vertices](../build/live-session/pursue-render-divergence/native-verified/comparison.json)

In the separate Y and N replays, both engines take 50 updates to fade.
Y reloads each engine's saved grid and reaches green. N returns to the menu.
The split-screen opening matches all 260 indexed frames and both
projected viewports, plus 63 sampled AI decisions.

A fresh 90-second Windows split-screen drive holds accelerate for both
local players. Its native replay matches all 3,413 indexed frames, all
physics half-step counts and both tachometer angles in every frame.
Racer and camera positions agree within 0.0001 world units. Both runs
keep six racers active throughout.

The previous Linux replay differed by 666 pixels across 28 frames.
The first difference was in player two's left viewport at 83.765 seconds.
All 52 pairs of projected vertex lists and the scenes before player two's
HUD agreed. Windows cleared powertrain RPM on road reset, and the retained
needle angle moved from about 270 to 202.5 degrees on the next HUD draw.
The native reset now clears RPM as well. The replay compares the two
local tachometers independently.
[Y retry](../build/live-session/pursue-render-divergence/retry/comparison.json) ·
[N quit](../build/live-session/pursue-render-divergence/quit/comparison.json) ·
[Split-screen opening](../build/live-session/pursue-render-divergence/split-opening/comparison.json) ·
[Split-screen drive](../build/live-session/pursue-split-reset/replay-split-verified/comparison.json) ·
[Solo regression](../build/live-session/pursue-split-reset/replay-solo-verified/comparison.json) ·
[Previous needle comparison](../build/live-session/pursue-split-reset/baseline-needles.json) ·
[Before and after HUD snapshots](../build/live-session/pursue-split-reset/hud-boundary.json) ·
[Native CTest](../build/live-session/pursue-split-reset/ctest.log)

### Split-screen Pursue through the results board

The 320×200 Canada comparison starts from the same saved profile, selects
split-screen Pursue through the normal menu and gives both local slots
computer control before the grid is built. Both builds use the same 32 ms
race clock schedule. They match all 9,033 indexed frames and both tachometers,
including 501 frames of the results board. All five eliminations occur on
the same updates. The results open at 267.488 race seconds with finishing
places `[1, 4, 6, 3, 5, 2]` in racer-slot order. Both builds merge the two
viewports on the following update. The original Windows capture was repeated
with the viewport mode printed, and its indexed frames matched the first
capture byte for byte.

Before the turbo bar correction the two builds differed in 365 pixels across
73 frames. Each difference was a five-pixel row in the power gauge. The
high-resolution opening replays also match every indexed frame and both
projected viewports for Canada at 640×480 (261 frames) and Snake Island at
800×600 (258 frames).

This comparison covers the computed results and the split-to-merged viewport
transition with computer controllers. The later presentation replays cover
active palettes and frames passed to SDL. Human-controlled split-screen
results, physical output timing and mixed audio remain open.
[Controlled Windows run](../build/live-session/pursue-split-results/windows-layout/drive.json) ·
[Native comparison](../build/live-session/pursue-split-results/native-verified/comparison.json) ·
[Windows viewport change](../build/live-session/pursue-split-results/windows-viewport-transitions.json) ·
[Prior gauge differences](../build/live-session/pursue-split-results/pixel-differences.json) ·
[640×480 opening](../build/live-session/pursue-split-results/split-640/comparison.json) ·
[800×600 opening](../build/live-session/pursue-split-results/split-800/comparison.json) ·
[Native CTest](../build/live-session/pursue-split-results/final-ctest.log)

### Split-screen Pursue retry and quit

The Windows capture presses Y or N on the Canada results board after the
same controlled split-screen race. Linux replays each key one 16 ms host
tick before the corresponding 32 ms viewport update. Both routes match all
50 fade updates. Aligning the first fade frame also aligns the saved grid
shuffle. The quit run confirms both builds enter the fade with the same
random state. Windows enters the menu after one dispatcher update and
automatically opens the main page. Linux also returns to the main page.

On Y, both builds reload the same six racers in the saved order with zero
laps, three credits and grid coordinates within 0.0001 units. The first
grid frame through green takes 5,536 ms in both runs. Grid loading uses the
respective 32 ms dispatcher and 16 ms host cadences.

Both SDL runs write all 1,431 profile bytes exactly as Windows did, including
the shuffled grid. The headless quit export samples the live menu after its
cursor resets, accounting for the extra byte difference at `0x507` in that
export. The SDL fixture compares the file written during teardown using the
application's save callback and dummy video and audio drivers.

These checks cover the Pursue board in `Race_UpdateResultsUi`, the local
confirmation in `Input_ProcessRaceHotkeys`, and the shuffle and profile
writes in `Race_SaveGhostAndStandings`, `Race_SaveSettings` and
`Race_Teardown`. Other mode branches remain open.
[Windows retry capture](../build/live-session/pursue-split-exits/windows-y-full/drive.json) ·
[Windows quit capture](../build/live-session/pursue-split-exits/windows-n-seed/drive.json) ·
[SDL retry](../build/live-session/pursue-split-exits/retry-sdl-comparison.json) ·
[SDL quit](../build/live-session/pursue-split-exits/quit-sdl-comparison.json) ·
[Headless quit export](../build/live-session/pursue-split-exits/quit-headless-comparison.json) ·
[Comparison driver](../build/live-session/pursue-split-exits/compare.py) ·
[Native CTest](../build/live-session/pursue-split-exits/ctest.log)

### Split-screen Pursue fade composition and presentation

At 320×200 the retry and quit replays compare 83 and 88 composed frames.
All 171 indexed surfaces and active 256-color palettes match, including all
50 fade updates for each key. The rebuilt SDL fixture still writes both
profiles byte for byte. The SDL capture reads the frame passed to the backend
with dummy video and audio drivers.

The Windows retry and quit captures also record `Race_PresentScreen`.
The dispatcher normally presents the previous render before drawing the next
viewport. The split-to-merged rebuild at clock 274144 ms clears the surface
before the present. Previously SDL displayed the composed board at clock
274112 ms, producing 63,587 differing indices against the black Windows
frame. The live race tick now refreshes the display before presenting and
submits the frame once per advancing viewport tick. The pause overlay keeps
its own presentation path.

Windows clears both the surface and the palette for the two teardown
presents. Linux previously sent cleared indices with 254 nonblack palette
entries still active. The native adapter now publishes the black palette
before both presents. Six live pause exits check both clears, the palette,
profile writes and audio discard across all three resolutions in solo and
split-screen configurations.
[Retry frames and palette](../build/live-session/pursue-split-presentation/retry-after.json) ·
[Quit frames, palette and presents](../build/live-session/pursue-split-presentation/quit-after.json) ·
[Previous teardown palettes](../build/live-session/pursue-split-presentation/quit-before.json) ·
[Comparison driver](../build/live-session/pursue-split-presentation/compare.py) ·
[Six live exits](../build/live-session/pursue-split-presentation/teardown.log) ·
[Native CTest](../build/live-session/pursue-split-presentation/ctest.log)

After the presentation-order change each route matches all 100 indexed
presents and active palettes at identical dispatcher clocks. That includes
the black merge frame, the last visible fade frame and both teardown clears.
All 88 composed frames and both saved profiles also match in each run. The
seeded resize replay covers solo and split results at all three resolutions.
Independent Xwayland tests verify the paused window and Spanish overlays.
The clock-aligned comparison ends at teardown. The retry loading comparison
below follows the next race by stage. Physical output timing and mixed audio
remain open.
[Retry presents](../build/live-session/pursue-present-order/retry.json) ·
[Quit presents](../build/live-session/pursue-present-order/quit.json) ·
[Clock-aligned comparison driver](../build/live-session/pursue-present-order/compare.py) ·
[Results resize and teardown](../build/live-session/pursue-present-order/results-and-teardown.log) ·
[Window scaling](../build/live-session/pursue-present-order/sdl-window.log) ·
[Spanish SDL pause](../build/live-session/pursue-present-order/sdl-pause.log) ·
[Display keys](../build/live-session/pursue-present-order/display-keys.log) ·
[Native CTest](../build/live-session/pursue-present-order/ctest.log)

### Split-screen Pursue retry loading and grid

Windows leaves stage one pending when the results fade ends and runs the
loader on the next dispatcher update. Linux now leaves the same stage pending
and starts loading on the next host tick. The original probe advances the
dispatcher by 32 ms per update and Linux advances the host clock by 16 ms.
Both publish the same 7, 6 and 7 loading presentations across stages one,
two and three. The before-change capture put the first seven on the same
tick as the two teardown clears.

The 320×200, 640×480 and 800×600 Canada fixtures match all 20 loading
presentations and 174 grid presentations through green, including the index
buffers and palettes. The six positions, ranks and lap counts also agree
for all 174 restarted updates at native trace precision. All three profiles
match byte for byte. The board, fade and teardown match all 100, 99 and 102
presentations respectively. The independent Canada Time Trial replay carries
the previous opponent through the same stage sequence and matches 263
restarted updates, the BTZ profile and the GST ghost.
[320×200 before](../build/live-session/pursue-retry-loading/320-before.json) ·
[320×200 retry](../build/live-session/pursue-retry-loading/320-after.json) ·
[640×480 retry](../build/live-session/pursue-retry-loading/640-after.json) ·
[640×480 results](../build/live-session/pursue-retry-loading/640-results.json) ·
[800×600 retry](../build/live-session/pursue-retry-loading/800-after.json) ·
[800×600 results](../build/live-session/pursue-retry-loading/800-results.json) ·
[Time Trial restart](../build/live-session/pursue-retry-loading/time-trial-verify/comparison.json) ·
[Loading and teardown regressions](../build/live-session/pursue-retry-loading/loading-and-teardown.log) ·
[Native CTest](../build/live-session/pursue-retry-loading/ctest.log) ·
[Comparison driver](../build/live-session/pursue-retry-loading/compare.py)

`Race_PresentScreenThunk` is verified for its single forwarding call on a
configured video surface. Windows tail-jumps to the race presenter. The
native `present_primary_surface` forwards the surface and palette to the
configured output once. The teardown replay checks both forwarding calls
in the full call sequence. The race and pause replays check the dispatched
frames in the corresponding callers. `Race_PresentScreen` remains partial
for the remaining modes, native surface paths and device output.

### Two-keyboard split-screen Pursue

Two Canada split-screen Pursue captures drive both local cars exclusively
with scripted keyboard masks (no AI takeover on either player) from
countdown through both local eliminations and results page 1. The
`windows-130-95` schedule matches all **4,143 / 4,143** indexed frames,
both tachometers, both elimination updates, and the results transition
(`first_difference: null`, largest racer offset `7.03e-5`). The
`windows-105-75` schedule previously differed by 46 pixels on view 1 of
frame 1588 (`t=51904`) due to binary64 rounding of `r.pos_y - 200.0` at
`pos_y = 3.0000000000000004`; after `ef95a6ab` preserves x87 precision in
`RaceWeather::advance`, it matches all **4,208 / 4,208** indexed frames
(`first_difference: null`, largest racer offset `7.06e-5`).

The SDL quit replay on the `windows-130-95` mask (`confirmation_clock =
132128`) matches all **115 / 115** presented surfaces and active palettes
(including the black merge frame at `130464`, the 50-update fade, and both
teardown clears), all **103 / 103** composed results renders captured
immediately after `render_race_frame`, and the saved 1,431-byte
`IGN_WIN.BTZ` byte for byte. An earlier gdb run broke before
`render_race_frame` and reported `0 / 103` renders; moving the capture
breakpoint to `engine.cpp:556` aligns it with `Race_RenderViewportFrame_return`.
[130-95 replay](../build/live-session/pursue-keyboard/native-130-95-after.json) ·
[105-75 replay](../build/live-session/pursue-keyboard/native-105-75-after.json) ·
[Quit comparison](../build/live-session/pursue-keyboard/quit-after.json) ·
[Comparison driver](../build/live-session/pursue-keyboard/compare_quit.py) ·
[ASan/UBSan CTest](../build/live-session/pursue-keyboard/phase8-san-ctest.log)

## Surface, sprite and resource paths

Menu and loading frames pass through the first type-1 buffer before
presentation. [Surface operations](../port/surface_ops.py) compile the
original C bodies as C++ with resident RAM in place of DirectDraw calls.
The [surface replay](../port/tests/replay_surface_ops.py) compares 968
Windows cases with a resident DirectDraw test double. It checks configuration,
inactive surfaces, mode switches, retained pointer slots on unlock, return
values and complete destination bytes for aligned and unaligned copies.
The verified scope covers installed dispatchers, successful driver services,
positive pitches and valid rectangles. Linux clips out-of-bounds patches,
guards empty or sub-word spans and uses alignment-safe word transfers.
The separate [bank replay](../port/tests/replay_surface_banks.py) checks
initialization of the primary, five backbuffers and twenty offscreen records.
It then compares 410 combinations of lost and active masks, two successive
restore passes, palette presence and RGB values, source and destination
rectangles, copied pixels and flip eligibility. Presentation now requires
an active type-1 surface with flip capability. Passing a primary surface
returns zero without sending a frame to the video output.

The Windows test driver supplies synchronous successful calls and a snapshot
for overlapping rectangle copies. The Linux backend keeps indexed RAM and
stores RGB directly. Hardware loss notifications, COM interface replacement,
driver failures, pending asynchronous flips and palette flag bytes are
outside the verified scope.

The clear dispatcher matches. The native clear remains partial because
Windows indexes DWORDs with a byte pitch. The replay compares four Windows
lanes per logical cell to the one byte stored by the indexed Linux backend.
Menu_InitDisplayMode now runs on menu entry, including the return from a
race. It requests a fresh 320 × 200 display, sets the camera center and zoom
and skips the preliminary blank flip on entry. Engine startup still makes
the preceding game resolution request. A failed menu rebuild stops the
tick before publishing an active menu. The menu and intro frames go through
Menu_FlipScreen, which updates audio before copying and presenting the first
type-1 surface. Linux checks the supplied dimensions and buffer lengths
before copying and propagates presentation failures to the engine.

Linux binds the installed sprite callbacks to each engine’s store.
The [sprite replay](../port/tests/replay_sprites.py) compares 336 Windows
viewport configurations and restores, including fixed-point bounds, state
queries, option, reserved and close calls. Linux uses the original C
dispatch, clipping, sprite submission and transform code with native
pointers and alignment-safe pixel access. The replay checks every byte
of 552 direct and 240 transformed draws, including row padding, fractional
positions, narrow spans and clipping. It also compares both triangle
packets per transform before rasterization. This covers packed sprites
and installed callbacks. Oversized standalone images, replacement callbacks
and arbitrary floating-point inputs remain outside this comparison.
Check font spacing and layout separately in localized full-screen captures.

The [sprite atlas](../port/core/src/gfx/sprite_atlas.cpp) uses the original
C table growth, image ID selection, cursor rewind and occupied-slot walk.
Linux stores full native addresses and retains the old allocation if growth
fails. [Table replay](../port/tests/replay_tables.py) compares 2,041 image
operations and 10,205 walks with Windows, including three growth steps,
sparse deletions, overwrites, cursor reuse and out-of-range IDs. The
Windows replay substitutes allocation, name copying and pixel packing.
Both the line and secondary walkers also run against populated registries.

The [packing replay](../port/tests/replay_packing.py) runs the Windows
allocator and packing routines with an emulated heap. It compares 508
successive layouts with the [C adapter](../port/resource_c.py). Checks
cover the page, strip and leaf lists, reverse links, ordered height buckets,
and live pixel offsets. Both paths copy 779,621 bytes from the same row
patterns, including padded and negative strides. Six out-of-range dimension
pairs leave the descriptor and empty tree unchanged. The last release
removes every page and bucket.

The same replay installs the Windows sprite callbacks and runs
Gfx_HandleOpDispatch with the original handle pool, image table and
packing code. It compares 4,255
operations through all 2,000 slots, including exhaustion, replacement,
duplicate release and reuse. The free stack contains one-based slot IDs
on Linux. Releasing a handle clears the image ID and retains its origins.
Each upload clears the name before forwarding the scratch descriptor.

Verification covers valid sprite operations, the 64 KiB alignment used
by the game and ordinary allocation success. Pointer fields and the
allocation header use native width. Linux checks allocation failures and
reserves a bucket before linking its strip. The comparison excludes
allocator faults, aliasing descriptor storage and incidental register
values discarded by callers. Large sprites retain a Linux-owned copy
after the loader releases its source. The image operation remains
partial because Windows leaves oversized pixels in caller storage.

The [descriptor replay](../port/tests/replay_descriptors.py) compares
144 lifetimes through the installed Windows dispatch table and the
[Linux bindings](../port/resource_draw.py). The [resource adapter](../port/resource_c.py)
retains all 16 descriptor fields and widens pointer storage. The replay
checks the fields, row checksums, return values, source independence and
released allocations. It includes named and unnamed images, padded rows,
slot zero, holes, negative IDs and the capacity boundary. A missing ID
can be returned by the direct copy routine while the native wrapper
still returns one.

The renderer borrows the registered name and pixel storage. Copying a
live descriptor clears ownership slots 6 and 7. Creating a descriptor
instead duplicates the name and copies the pixels into tightly packed
rows. The replay deletes the source before reading that owned copy.
As in the legacy and TGA loaders, it replaces the visible name and pixel
pointers before freeing the original allocations through slots 6 and 7.
The comparison covers successful allocations, independent input and
output storage and the callbacks installed by the game. It excludes
faults and the discarded stack read on invalid IDs.

The [resource replay](../port/tests/replay_resources.py) compares 109 file
requests through the Windows path builder and image loaders. It captures
105 sprite payloads and their kind-1 parameter records at registration,
then compares both ID lists across the 50- and 100-entry boundaries.
The file service, allocator and registration callbacks are supplied by the
test. Linux rejects truncated pixel data and paths exceeding the Windows
buffer, and releases empty files. The live menu shares path construction
but retains its PIC decoder. The legacy image loader sign-extends each byte
of the dimensions independently. Indexed TGA pixel offsets use the total
palette bit count divided by eight.

The [format 3 reader](../port/core/src/formats/menu_3d_formats.cpp) reads
an instance count followed by each mesh's vertex and face counts, then its
vertices and variable-length material records. The former Linux fixture had
the face count after the vertices and omitted the instance count. The
[primitive replay](../port/tests/replay_primitives.py) now runs the original
Windows reader and compares five meshes with 3, 49, 50, 4,999 and 5,000
vertices. It checks every position, triangle index, corner UV and material
name. The [C adapter](../port/resource_c.py) uses the original template
selection and fixed-point UV calculations. Linux rejects invalid indices,
truncated strings, unrepresentable UV values and faces that exceed the
preset UV buffer. A vertex count of 50,000 ends import with earlier meshes
intact.

The same replay checks 20 combinations of descriptor selection and cleanup,
including both out-of-range defaults. Verification covers the initialized
fields of all five built-in types, both disposal paths for independent
allocations, malloc and free with null and ordinary inputs, and all initialized
triangle and material slots for capacities 100, 10,000 and 100,000. Addresses
are native width. The replay replaces the Windows CRT heap, verifies its
allocation sizes and checks for leaks. Linux checks allocation failures.
The template replay intercepts registry calls. The live menu and race
renderers use Lisa assets independently of this importer.

With a LegacyMeshImport context, format 3 resolves material names before
loading new images and publishes each completed mesh into the same
[resource owner](../port/core/src/gfx/image_resources.cpp). The first
registered ID is 8. The [registry replay](../port/tests/replay_mesh_registry.py)
runs Windows loading, hash lookup, named registration, mesh publication,
descriptor copying and list growth. It supplies file and heap calls and
replaces the sprite layer. It compares 995 meshes across the first table
expansion, 53 image packets, the three ID lists and eight replacement,
deletion and reuse steps. Linux exposes counted spans. The test serializes
their ends as zero to compare with Windows. Mutating and freeing a copy
must leave the next copy unchanged.

The [standings adapter](../port/standings.py) shares the Windows progress
sort, tied finish group reassignment, early grid fallback and signed ghost
comparison. The [standings replay](../port/tests/replay_standings.py) checks
560 scenarios with one to eight racers, including the quarter gate, signed score
overflow and both sides of the 250-tick threshold. It compares ranks,
finish groups, ghost results and the ordering counter reset. Linux maintains
a separate cumulative tick count for traces.

The [Pursue replay](../port/tests/replay_elimination.py) compares 2,592
Windows decisions across local, host and client roles. It checks retirement,
finish positions, camera and timer changes, both local shake counters,
event ownership and message bytes in all six languages. The host publishes
event 3 and the client waits for it. The [native exchange test](../port/tests/test_phase7_timing.cpp)
passes the actual packets between two worlds with swapped driver slots,
including repeated processing and an invalid index. The Canada run checks all
five eliminations and all six final places.

The replay also compares the sequence and arguments of the original wreck
publication, spatial sound and notification calls, using distinct car centers,
rear axles and heights. The sound uses racer zero's center before finish
state changes. The native exchange test checks one admitted wreck and one
attenuated voice on each peer. The first type 3 particle update removes the
car from the scene. The [trail emitter](../port/particle_c.py) matches 145
published packets and final random states for 64 seeds, including the
optional third particle. Linux selects the frame list by texture ID. The
replay excludes the Windows frame pointer and unused trailing scratch bytes.
Verification covers initialized racers, representable coordinates and valid
language indices. It does not establish audio device latency or delivery
timing across separate machines.

The [race message adapter](../port/race_notices.py) shares the five-slot
insertion, expiry, blink and position calculations with Windows. Verification
covers C strings up to 99 bytes and targets -1, 0 and 1. Linux rejects
longer messages and invalid targets. The replay checks all 600 slot bytes
after each tick, including expiry and reuse. An asymmetric 641-pixel-wide
fixture checks that targeted messages use actual player bounds and the
first player's bottom edge. The renderer clips each message to the active
view. All 720 instrument frames include three messages and require visible
pixel changes during the original notification call. They cover the mini
and small fonts with A and B glyphs over patterned and race backgrounds.
The [sign replay](../port/tests/replay_signs.py) compares 360 direction
timers and tile choices for forward and reverse links and runs both single
and split-screen routes. Timer verification covers finite game angles,
normal deltas and representable integer results.

The [instance registry](../port/core/src/gfx/image_resources.cpp) uses
the reconstructed secondary resource routines for mesh placement. Each
stored record has a 52-byte workspace and a 44-byte payload. Linux uses
aligned doubles when applying translations. A format 3 import with a
placement creates one instance per newly published mesh. Without a position
the transform returns immediately. Later updates add translations and wrap
the three rotation words independently. The registry replay compares 995
placements and two further transforms of every instance with Windows,
including each mesh reference and all pose bytes.

The [instance replay](../port/tests/replay_instances.py) compares 5,050
snapshots through three table expansions, including default reads, nonzero
flags, replacements, sparse walks, deletion, ID reuse and clearing slots.
Verification covers valid independent records, initialized tables, bounded
ID lists and successful allocations. ClearSecondarySlotNative remains
partial. Its Windows growth branch increases capacity without publishing
the allocated table. Linux installs the expanded storage and tests a write
and read at the first new slot.

The [projection replay](../port/tests/replay_resource_projection.py) compares
all 4,096 sine entries and 518 sets of fixed-angle lookups, single and
combined rotation matrices, double-precision point results and four projected
vertices per set. The Windows run selects 53-bit x87 precision. The Linux
[projection generator](../port/resource_projection.py) preserves the original
float stores and the low word of CRT integer conversion at zero and shallow
depth. The mesh registry replay also checks projected triples for every 37th
instance at all three poses with a translated and rotated default camera.
Linux reads registered geometry directly and writes into a caller-owned
vector. DrawResourceInstance remains partial because the comparison stops
at triangle submission. This path does not establish live race or menu
rendering parity.

The [queue replay](../port/tests/replay_resource_queue.py) runs 300 Windows
reset, submission and flush cycles. It compares the ordered corner triples,
atlas page identities and six fixed-point texture coordinates of 422 triangles.
Fixtures cover missing materials, zero and negative depth, depth sum overflow,
reversed and degenerate faces, bucket saturation and ties. Windows material
and sprite lookups use fixture descriptors. The reset comparison covers
the no-op, sentinel, 1,024 logical heads, empty counts and initial cursors.
Linux starts with empty vectors and one-based links. Each packet owns its
projected coordinates and borrows a page from the image registry.

The original scratch layout places links and two control words inside the
bucket array. The replay selects disjoint depth buckets and moves Windows
links to separate storage before flush, preserving the recorded heads, next
links and packet indices. Streams stay below the packet overlap threshold.
Queue and flush remain partial for overlapping writes. The replay runs
the original dispatch and compares all 4,096 pixels after every flush.
The Linux scene walk exercises all 995 mesh instances with a default lens,
checks positive depth and packed page references, and produces an ordered
triangle vector. It also draws this vector into a 640 by 480 framebuffer
and requires visible coverage. The mesh fixture checks coverage locally.
Standalone images and scene lighting setup remain open.

The [draw-list replay](../port/tests/replay_resource_draw.py) compares 600
complete 64 by 64 indexed frames against Windows using the native sprite
dispatch target and a patterned 256 by 256 texture. Cases include empty
batches, multiple groups, clipping, subpixel coordinates and overlapping
triangles. The [packet generator](../port/resource_draw.py) uses the original
header callback and six coordinate and six UV stores. A separate native
pointer preserves the texture page. Verification covers the configured
native target, independent packet storage and immutable requests. Linux
uses counted groups and batches. SpriteDrawListNative remains partial for
a rasterizer that rewrites the active cursor or stride during a batch.
These tests exercise the legacy resource renderer separately from the live
menu and race paths.

The [parameter replay](../port/tests/replay_parameter_copies.py) compares
66 Windows chain walks and 180 copies through registration and retrieval.
It checks individual lengths 1 through 64, untouched odd slots, termination,
and chains of up to five records. It also compares camera scale and center
recalculation for 12 angle and dimension pairs. Kind 3 transfers the old
block to the caller and keeps the replacement in the registry. The test
checks that address change twice for each case. Linux retains the original
node bytes and uses separate native links, so releasing or changing the
input leaves registered copies usable.

Verification covers positive lengths with readable payloads, independent
buffers and valid camera angles. The Windows fixture pads allocations for
the [extra destination slots](ports/parameter-chains.md). Linux explicitly
allocates those slots, releases the copied payloads with their descriptor
and rejects short buffers and cyclic registrations. Publication supports
kind 1 triangles and kinds 2 through 4. Kind 5 publication, arbitrary
packed polygons, reserved-ID writes and Windows alias cases remain open.
Linux reports a missing image and keeps previously published resources in
the import owner. Geometry-only parsing is available without a context.

The [resource color replay](../port/tests/replay_resource_colors.py) checks
the [C adapter](../port/resource_c.py) against Windows at 0x463b00 through
0x463c60. It compares all 599 square entries before and after a repeated
initialization, three complete 32,768-byte cubes including MENU.COL and a
tie-heavy palette, 768 individual lookups, and 36 RGB565 layouts covering
all packed values, odd addresses, row padding and positive, negative and
zero pitches. Linux keeps the square table in the owning call. Verification
assumes valid byte colors, initialized squares and accessible row buffers.
Those inputs always produce a winning palette index. The Windows stale stack
read for a corrupt table is omitted. This exercises the resource color
helpers independently of the outstanding scene baking path.

The [name replay](../port/tests/replay_resource_names.py) compares 94 full
table snapshots, including duplicate keys, signed name bytes, wrapped
collisions and nested growth. Windows increments the count on reinsertion.
After adding and removing 40 names the table has 256 slots, zero live IDs
and a counter of 65. Linux now uses the same C routines.

[ImageResources](../port/core/src/gfx/image_resources.cpp) registers both
legacy and TGA image packets with a per-import named primitive table.
Temporary descriptors own independent default strings and parameter chains.
Registered records copy the borrowed name and packet before the importer
releases its temporary descriptor. Teardown walks occupied named IDs and
removes their hash entries before freeing the tables.

The [registry replay](../port/tests/replay_named.py) runs the original Windows
registration and copy functions with a replacement CRT allocator. It compares
1,033 operations including growth across 1,000 slots, replacement, deletion,
duplicate names, ID reuse, fallback values, null packets, unaligned byte
offsets and multi-packet chains. It checks that releasing each temporary
copy leaves the Windows allocation set unchanged. Linux uses aligned native
pointers and validates packet lengths before replacing a record. The standalone
string and parameter copy return conventions and aliasing behavior remain
partial, as does registration outside the tested ownership model. Stem
lookup, timed removal, legacy registration, non-triangle mesh integration, projection
queues, draw-list callbacks and resource baking remain open. Menu cars
use Lisa with MENUCAR assets.

## Input and sound

Paths starting with `port/` are relative to the repository. Other paths
are relative to `port/core/src/`. Linux polls SDL events and maintains key
history. Test the actual menu actions separately from code matching. Focus
loss clears held keys. Compare audio suspension and device recovery on
focus changes. SDL queues samples without DirectSound buffer locks.

### Keyboard and menu input

The [keyboard adapter](../port/keyboard.py) compiles nine functions or
function bodies from input.c. SDL supplies up to 32 records per poll.
Each engine owns the flags, repeat counters, callback pointers and mirrored
character buffer. The cursor is an offset to keep copies independent.
Menu_ConsumeControlFlag uses the same press bytes as the keyboard and
joystick handlers.

The [keyboard comparison](../port/tests/replay_keyboard.py) checks 1,175
Windows cases. It covers all 256 key indices with four flag values, repeated
reads, key and poll callback order before and after reset, cursor wrap,
mixed-case ASCII matches, returned match positions and clearing the ring.
The [buffered replay](../port/tests/replay_input.py) compares 92 frames of
held, press and repeat flags, elapsed counts and all 64 history bytes.
[Menu codes](../port/tests/replay_codes.py) checks 133 presses and 14 toggles.

Verification applies to masked scan codes, valid menu indices and the game's
ASCII codes. Linux copies the search string to writable storage. Its caller
receives a boolean. The SDL loop polls per frame. The timed callback is
exercised directly in tests. Multimedia timer scheduling and DirectInput
device loss and reacquisition remain outside these checks.

### Race sample banks

The [bank adapter](../port/sample_banks.py) compiles eleven functions from
audio.c. Race effects use bank 0, scenery uses bank 1 and engine groups use
bank 2. The [Windows comparison](../port/tests/replay_sample_banks.py)
checks return status, the addressed slot and sample release order across
939 operations. Verification covers successful allocation, valid store and
lookup indices, replacement, reset and removal, including invalid removal
indices. The Windows allocator stub gives each block a zero-filled page.

Three functions retain partial status. Audio_InitOrResetSampleGroup scans
only the sixteen allocated entries on Linux, avoiding the Windows read
past the group. Audio_AllocSample uses native PCM storage. Audio_FreeSample
releases a reference so a playing voice can finish after slot replacement.
The [native tests](../port/tests/test_phase6_audio.cpp) exercise that lifetime
and the retail samples. Allocation failures and final device output remain
outside this comparison.

### Voice allocation and priority

The [pool adapter](../port/voice_pool.py) runs four bodies from
[audio.c](../decomp/src/audio.c). Audio_InitVoicePool initializes the
256 slots, free stack and master gain. Audio_ReclaimFinishedVoices
unlinks stopped voices except those with retention mode 1. Linux drops
the corresponding sample references and preserves free stack order.
Audio_ProcessVoiceList counts stopped retained voices against the audible
limit and advances virtual cursors through all loop wraps. The audible
mix kernel and device conversion have separate reviews below.

The [Windows mixer replay](../port/tests/replay_audio.py) checks PCM and
ordered voice state across 48 ticks at three rates. Four additional ticks
exercise 256 equal priorities with eight audible voices. The test uses
Windows pool initialization, manually populates the voices from the free
stack and compares every slot allocated before and after stopping 86
voices, including both ends of the list. It covers reclamation and reuse
independently of request validation and handle generation.

Audio_SortVoicesByPriority remains partial. At capacity Windows writes
the list terminator over score zero, promoting slot 8 over slot 0 in
the equal-priority fixture. Linux preserves that score write and keeps
the terminator in a separate native pointer array. Linux also stops
exchanges when all challengers are nonpositive and a negative audible
score would cause Windows to reuse a stale index. Envelope reads beyond
the sample descriptor return zero. The replay excludes corrupted links,
invalid indices and reads outside the descriptor.

### Software mixing and output

The [kernel adapter](../port/mixer_ops.py) builds Audio_MixVoiceIntoBuffer,
Audio_MixVoiceKernel, Audio_MixVoiceChunk and Audio_MixSampleRow from
[audio_voice_mixer.c](../decomp/src/audio_voice_mixer.c). Scratch state is
local to each voice call. Gain indexes are relative to the start of the
volume table. Packed additions read and write two halfwords so a carry
can cross from the first sample into the second even after an odd loop
length. The last unpaired sample uses a single halfword.

The [Windows comparison](../port/tests/replay_mixer.py) calls the original
entry at 0x465dd0 for 120 combinations of output rate, frequency, gain
and looping. It compares one tick of samples and the final integer and
fractional positions, frequency and loop counter. Audio_MixVoiceKernel
remains partial. Linux bounds large division results by the requested
frame count and consumes an overshot loop as an empty chunk. Windows
can fault or use an invalid count. The [native short-loop test](../port/tests/test_phase6_audio.cpp)
checks one Linux tick at 160,000 Hz over a one-byte loop.

Audio_ClearMixerScratchBuffers preserves clean channels and clears each
dirty one independently. Audio_ConvertScratchToOutput handles signed and
unsigned 8-bit and 16-bit mono and stereo. The same comparison checks
448 cases covering all eight flag combinations, offsets, odd lengths,
empty ranges and unaligned destinations with guard bytes. It compares
the result, destination, all three scratch channels and their flags.
The tests use disjoint storage and fixed format fields.

The [pool adapter](../port/voice_pool.py) runs Audio_MixPoolToOutput
once per tick. Short pulls convert the requested frames and queue the
rest using the second range. The [pool replay](../port/tests/replay_audio.py)
splits each of 48 ticks after frame 73 and also exercises contiguous
full-pool ticks. Linux uses signed 16-bit stereo for game output. Host
allocation and release, device scheduling and physical playback remain
outside the software mixer comparisons.

### Menu music and track selection

The [menu audio adapter](../port/menu_audio.py) reuses the CD branches
from Menu_Tick, Menu_PollAndStartCDTrack and Menu_DrawPageFrame. The
[playback replay](../port/tests/replay_music.py) compares 864 schedules
with Windows, including callback order before the preview input poll,
records, language selection, muted playback, missing media and simultaneous
poll and mode changes. The latter can consume two random draws. The
executable resumes polling at intro time 1278 and applies changed track
modes strictly above 1278. The adapter corrects the reconstructed C poll
comparison locally. The Windows checkout remains unchanged.

Another 783 comparisons cover the track maximum and synthetic Right key.
Zero tracks preserve the prior maximum. A positive count caps the selector
at 25 and a saved mode above the maximum queues Right for the next poll.
The [native test](../port/tests/test_phase6_audio.cpp) checks the next
poll and merging with a physical Right press. Menu_Tick and
Menu_DrawPageFrame remain partial. The replay substitutes drive services,
and the Linux adapter rejects invalid file track tables before playback.

### Audio startup and device failure

The [audio adapter](../port/sound_requests.py) binds the C startup,
mix callback and shutdown to engine-owned state. The [Windows sound
comparison](../port/tests/replay_sound_system.py) checks 216 sequences,
including sample bank, device and mixer initialization failures, repeated
initialization and zero, one or four available output buffers. It compares
service order, return values, configuration, generation reset and shutdown.
The replay substitutes the device, bank, voice pool and buffer services.
SDL keeps a stream across menu and race mixer changes. Each Linux pull
supplies one contiguous output span. Driver timing, buffer allocation
faults and DirectSound device internals are outside this comparison.

Audio_InitSoundSystem returns 1 with sound disabled and the initialized
flag still −1 when device opening fails. The menu's result-2 prompt is
unreachable through that path. Linux continues without sound when SDL
audio initialization, stream creation or resume fails. The SDL test uses
an unavailable driver. The headless test follows the silent menu into a
race, checks silence and empty voice slots and reinitializes with audio.
The separate menu result-2 branch remains unimplemented.

The [mixer](../port/core/src/audio/mixer.cpp) uses the original volume
table, virtual voice cursor and high product for envelope lookup. The
replay compares all 32,768 table entries for each voice limit from 2 to
256 and 1,144 arithmetic cases including carries, wraparound and shared
cursor words. The divisor must be nonzero.

### Menu and intro audio

The [menu adapter](../port/menu_audio.py) compiles Menu_PlaySound,
Menu_UpdateAudio, Menu_PollAudio, Menu_FlipScreen, Menu_InitDisplayMode
and the supported Menu_InitAudio paths from menu.c. The [service
replay](../port/tests/replay_menu_io.py) compares 324 Windows sequences
across all three resolution slots, with and without the initial blank
presentation. It checks call order and arguments, camera center and zoom,
the sound configuration, both audio flags, callback results, sample bank
and volume. The replay substitutes the graphics and sound services.
Menu_InitAudio remains partial for the blocking missing soundcard prompt.

The preview poll uses the enabled flag captured at configuration time.
The update before presentation uses the live flag from the effects slider.
SDL refills the queue at menu service points on the simulation thread.
Offline sinks keep their explicit sample clock. Music continues during
effects mute. The replay covers service ordering inside each routine.
It does not measure device latency or prove timing across an entire tick.

The [Windows comparison](../port/tests/replay_menu_audio.py) checks all eight
request fields, the returned handle and disabled playback across 324 calls.
It stops at Audio_PlaySoundRequest. Linux loads the menu bank at entry.
The intro plays slot 3 twice. Both voices stop on skip or completion and
the slot is released. Menu_Tick scales the effects slider by 6553. Race
settings multiply the same slider by ten before Race_InitSoundSystem
multiplies by 655.

The [engine test](../port/tests/test_phase6_audio.cpp) mutes and restores
the intro, skips with a partially consumed mixer tick, and checks bank
teardown and reinitialization. The [SDL test](../port/tests/test_sdl.cpp)
checks that pending PCM leaves the queue. SDL shares one stream for music
and effects. DirectSound buffer selection and physical device latency remain unverified.

The [CD transport replay](../port/tests/replay_cd_transport.py) compares 191
results with the Windows executable at the WinMM boundary. It covers packed
and linear minute/second/frame conversions, formatting, the eight-track
table, disc changes, mute requests, seeks, single tracks, ranges and the
whole-disc command. The [C adapter](../port/cd_transport.py) builds the
original command text and exposes frame numbers to the file backend. Linux
receives numeric track positions directly. Device reply parsing is tested
separately. The disc-change test compares only the minutes field.

The [native audio tests](../port/tests/test_phase6_audio.cpp) check that menu
mute preserves playback position and that unmuting matches uninterrupted
FLAC playback. Track commands remain partial. The Linux engine rejects
out-of-table endpoints and reports backend failures even when a Windows
wrapper ignores the command result. Each table rebuild starts from the
file's absolute lead-out. Whole-disc playback stops there and rejects a
data track as its starting point. Physical disc eject, open and close
semantics and partial WinMM status failures remain outside this comparison.

## Menu and track helpers

The [menu adapter](../port/menu_widgets.py) reads all six localized message
tables and the credit names and cards from menu.c. This also supplies the
key conflict, calibration instructions, car prompts and confirmation questions.
Menu_Tick advances the idle timer at 36 units per second, except during the
intro, language selection and network lobby. At 1,080 units the credits
start. Cards advance every 168 units. The last card remains until the timer
wraps at 3,780. Finishing the movie sets the timer to 1,079.9, including
after a skip. The next key during credits dismisses them without navigating.

The [credits replay](../port/tests/replay_credits.py) compares 96 full
320×200 text and panel layers with Windows. It checks both system sprites
and the prompt blink against the menu shade table over the current backdrop
in columns 20–299 below row 67. It checks three Windows key results and
exercises the idle threshold, wrap, dismissal and subsequent navigation
in the Linux engine. The [intro replay](../port/tests/replay_intro.py)
checks the silent dismissal after a skip.

The [menu clock replay](../port/tests/replay_menu_clock.py) runs the
Windows Menu_Tick with sampled deltas and stubbed device, decoder, palette
and presentation calls. Across 1,434 ticks it compares all three timers,
decode counts, redraw flags, control releases, palette pairs and blend factors. The simulation
step that ends the movie also advances the idle clock. Later steps in the
same tick keep advancing it, including the final fractional step.

The replay checks 175 shading decisions in Menu_DrawPageFrame across all
25 page IDs, including both sides of the intro fade threshold. At exactly 1,080 units the credit layer uses the current
page's shade rectangle, which can be empty. Only after 1,080 does the
credit rectangle apply, with the prompt visible for the first 500 ms of
each 809 ms interval. Linux still draws the local session selector on
page 19 outside credits. The Windows page has no visual table there.
The replay checks the first language's bounds and leaves full frame
composition and integrated audio timing open.

The [records adapter](../port/menu_records.py) packs the 14 default entries
from menu.c into the settings image. It draws the five rows after the page
headings, with the third system font centered on each column. Both C clocks
truncate the fractional part and cap the minutes field at 99. For example,
6,000 seconds appears as `99:60:00`. Linux uses bounded, per-call buffers
and shows dashes for nonfinite values and seconds outside the signed 32-bit
range.

The [record replay](../port/tests/replay_record_layer.py) checks all 840
default bytes, 350 panel and caption layouts and 3,500 formatted strings
against the executable at x87 control word 0x037f. It substitutes the C
runtime formatter using the actual Windows format and integer arguments.
The [pages replay](../port/tests/replay_pages.py) checks pixels within
x 32–287 and y 74–169 for both tables on all seven courses and one custom
profile. It runs Windows panel, font and sprite code with the original
graphics and combines the resulting layer with the tested backdrop. This
covers the visible record rows. It excludes the page headings, other FPU
modes, malformed names and process-global rendering state.

The [widget replay](../port/tests/replay_widgets.py) runs the original
Menu_DrawWidgetElement through Menu_DrawSpriteAlt, stopping at the graphics
and font dispatchers. It compares 1,890 element cases with the C adapter.
Sprite comparisons cover the handle, signed 24.8 position and absent
transform. Text comparisons cover the font table, text identity, position
and active color lookup. The replay also checks the restored lookup and
cases where the sprite callback clears the text or changes the text, scale
mode and lookups. Inputs include null elements, empty visuals, centered
and scaled coordinates, odd dimensions and wrapped products.

The two drawing routines are verified for valid visual records and font
references. Linux resolves the font and captures the lookup when queuing
a caption. The localized text pages have no embedded pictures, so sprite
cases use constructed visuals. Widget handle allocation and replacement
in Menu_RefreshWidgetSprite and the complete page walk remain partial.
These tests do not establish final display scaling or pause menu parity.

The [widget adapter](../port/menu_widgets.py) uses the reconstructed C visual
tables and widget walk for 16 text pages. The widgets replay compares 1,248
cases across all six language tables with the Windows executable. It checks
caption bytes, draw coordinates, fonts and panel measurement inputs, including
key bindings, name editing and CD tracks. It checks panel positions only at
native menu resolution. The Windows frame routine keeps the course shade
rectangle at (0, 59) through (319, 197) for all three unlock counts. The pages
replay checks which rendered rows change and where navigation wraps. The car frame replay covers the banners, selection art and model rasterization.

Menu panels use the original linked list for each drawing batch. The Windows
comparison runs the add, draw and clear routines with only CRT allocation
replaced. Its surfaces cover 320×100, 320×200, 640×480 and 800×600. Windows
uses flat addresses for borders crossing scanlines. Linux preserves these
writes inside the supplied buffer and discards writes beyond either end.
The [panel replay](../port/tests/replay_menu_panels.py) checks 202 lists
including node fields, links, reverse release order and the empty tail
after clearing. The [native fixture](../port/tests/panel_calls.c) includes
the generated C unit and checks each release under sanitizers. Another 384
calls compare spans and 19-row glyphs with Windows. They include both
remap regions, transparent bytes, nonpositive counts, overlapping rows
and signed pitches. Allocation failure, invalid source tiles and writes
outside the native buffer are outside this scope.
The moving backdrop comes from the separate PSQ and PFM player. Keep the
language page black while testing the first frame after language selection.

The [backdrop replay](../port/tests/replay_backdrop.py) runs the original
texture and shade loaders and Menu_LoadModelChunks with file and pool
services supplied by the test. It compares all 29 padded texture pages,
the shade and transparency pages, 1,124 frame descriptors and both buffer
maxima after 2,248 point and command chunks. Identity tables separately
check all 1,597 triangle and 59 quad records plus boundary inputs.
Linux uses the [C adapter](../port/menu_script.py) for the page limit,
transparency table, record expansion, packet fields and sequence cursor.
The scene owns the buffers and validates lengths and indices before use.

The Windows player at 0x40c740 runs its builder, menu raster wrapper and
rasterizer with the audio update stubbed. The replay compares 463,458
commands in order, resolving Windows addresses to page indices, vertex
coordinates, UVs and quad parameters. The sequence and offset and every
indexed pixel match at 1,125 steps, including the loop restart. A separate
stream covers opcodes 11 and 13, absent from the retail sequence.
Verification covers successful loads and 320×200 script playback. It
excludes Windows pool failure behavior, aliasing, invalid pointer access,
audio timing and wall-clock cadence under device load. Native tests reject
truncated groups, negative point indices and missing stream terminators.

The [session replay](../port/tests/replay_session.py) compares all ten
notification slots after each insertion and draw, including replacement
of the last slot, text tails, expiry and reuse. Messages are limited to
255 bytes plus the terminator. The native frame test injects a message
and checks that it disappears after its final draw. No retail caller of
the insertion routine was identified in the reconstructed source.

The Network Game item invokes the Windows screen-mode callback. Windows
toggles fullscreen twice around setup. Linux retains its window and passes
setup to the transport. The six graphics settings use separate value fields.
The [menu replay](../port/tests/replay_menu.py) runs the Windows callback
with a canceled setup dialog and compares the return to the preceding menu.
The session replay checks the reset of all 23 preview slots, the host slot,
selection and retry counters. Host and join routes run with both in-memory and TCP transports.

### Multiplayer lobby and race settings

The [session adapter](../port/menu_session.py) compiles Menu_NetworkLobbyTick,
Menu_SyncMultiplayerTransition and Menu_FilterCarIndex with per-engine
storage. MenuState uses the active transport to poll slots, send the host
roster, exchange car selections and collect the start signal. The host
waits for a peer before accepting Enter. The client swaps the assigned
slot with slot zero when importing driver names, flags, cars and grid order.

The [lobby replay](../port/tests/replay_lobby.py) checks 181 Windows
exchanges with scripted transport callbacks, including poll order, packet
contents, six-tick timing, peer selection, stage and all 1,431 settings
bytes. The Windows test starts with cleared stack scratch. Linux always
zeros unused outgoing name bytes and bounds copies to 14 characters plus
a terminator. The replay checks rejection of 12 malformed or misdirected
client messages separately. The [paired engine test](../port/tests/menu_lobby.hpp)
drives two menus through an in-memory transport to the first loading stage
of the USA track and checks both car mappings. This covers the index swap
through its packet caller. The lobby and transition remain partial.

The [readiness adapter](../port/menu_ready.py) compiles both Windows
readiness checks and their shared helpers. The [replay](../port/tests/replay_ready.py)
compares 634 Windows cases for stable rosters of up to seven remote peers,
including packet order, ready flags, phase changes and retry counter wrap.
Verification covers four-byte messages and empty receives. Linux ignores
invalid sender slots and malformed messages. Private packet scratch and
roster changes inside callbacks are outside this comparison.

The paired test continues through track loading. The host waits while the
client is delayed. The engine draws a localized waiting message, starts
music after load readiness and starts the countdown after start readiness.
The test checks both stages and clocks. Audio output and waiting screen
pixel parity remain unverified.

### Race packets and host events

The [adapter](../port/race_packets.py) compiles Menu_SendRaceState,
Menu_ReceiveRaceState and Game_ProcessNetworkHostEvents from the C sources.
The [packet replay](../port/tests/replay_packets.py) compares 540 exchanges
with the Windows executable. It checks every byte of each outgoing 198-byte
message, receive order, complete racer and physics records, event fields,
quit flags and notification arguments in all six languages. Verification
covers stable peer tables, separate records, full packets and bounded names.
Linux skips malformed packet lengths and invalid quit indices. Callback
mutation of Windows globals and memory aliasing are outside this comparison.

The [race loop](../port/core/src/race/network.cpp) transfers fields between
those records and the Linux world before physics. The paired engine test
checks slot mapping in both directions, countdown commands, continued
simulation under the pause menu, host restart through both loading checks,
and a client quit. Local slot zero accepts controls for a network driver.
The host simulates the computer drivers. Clients predict those drivers
and both sides predict other human players. The paired test checks that a
received position holds for one substep and advances on the next.

The [motion adapter](../port/remote_motion.py) compiles the C functions
Race_UpdateCameraTracking and Race_HandleVehicleLanding. The
[Windows comparison](../port/tests/replay_remote.py) checks position,
airborne state and landing impact across 720 cases, including the exact
five-unit landing threshold and nonzero receive flags. Contact response,
crush recovery, packet delays and complete races still need sustained
comparisons with Windows.

### Linux sessions

The [TCP transport](../port/backends/headless/tcp_transport.cpp) supports
direct IPv4 sessions. Pass `--host 127.0.0.1:31990` on one Linux
process and `--join 127.0.0.1:31990` on the other for local play. The
Network Game item opens the connection. Enter setup on the host first.
The host chooses race settings and starts from the lobby with Enter.
Escape cancels the lobby. No listener opens when starting the application.
Use only trusted peers. The protocol has no authentication or encryption.

The SDL game also offers a keyboard setup dialog when no role is supplied.
The [two-process replay](../port/tests/replay_network_sdl.py) uses two
isolated Xwayland displays. It enters host and join through the dialog,
checks the active race phase and six racers on both sides, holds the
accelerator on both displays, checks both peak speeds and closes
the client and checks the host returns to the menu. The SDL test also
exercises cancellation, address editing and the retry screen. It attaches
and replaces a virtual stick during setup and checks that the replacement
drives the first input slot.

The [audio replay](../port/tests/replay_requests.py) compares the return,
initialization state and device call for Audio_SuspendSound and
Audio_ResumeSound in 32 cases. Linux uses both C bodies. The comparison
intercepts the two DirectSound calls. SDL pauses the stream, discards
stale audio and resumes playback after the dialog. The native test checks
that the queue empties on cancellation and new audio drains afterward.

Setup releases held SDL scans and discards unread events. The core uses
the reset loop from Input_OpenKeyboard to clear key edges, latches and
repeat counters along with the character history. Host, join and cancel
tests inject an extra held key on the same tick as Enter. The keyboard
lifecycle remains partial. SDL retains its window and event source, so
there is no DirectInput object teardown, timed acquisition or second
display recreation around the dialog.

The frame replay includes 114 lobby frames across six languages. Windows
shades the previous layer before drawing the next one. The first empty layer still changes some
background colors through MENU.TAB. The renderer uses the original track table, the 51 by 44 car tiles, centered names, prompts
and position table for one through six human players. Seven or eight use
a Linux fallback with four cars per row. These extra layouts have no
Windows reference in the table. Packet calls are stubbed during pixel
comparisons and tested separately in the paired engine replay.

The [roster adapter](../port/network_roster.py) uses the C enumeration
callback and the stable slot merge from Network_PollPlayers. The
[roster replay](../port/tests/replay_roster.py) compares 640 Windows
polls including reordering, duplicate IDs and inactive slots. It checks
seven simultaneous loopback clients, directed and any-peer receives,
connection loss, cleanup and reopening. The paired engine test repeats
the race exchange and restart over loopback. After injecting a local finish
on each side, it checks that the waiting client ignores both answers,
a host restart reloads both races and holding then releasing host quit
returns both peers to the menu. These checks cover in-memory and loopback
sessions.

The [confirmation replay](../port/tests/replay_confirmation.py) checks
2,592 key combinations against Input_ProcessRaceHotkeys across six languages,
including simultaneous answers and a latched N. Linux compiles the C
confirmation branch for both the results and pause menus. It also compiles
the host counters from Game_StateDispatcher. The replay compares 392
updates against the Windows block at 0x41747a, including fractional deltas
and both counters crossing 30 together. In that case the restart wins.
The engine exchanges packets before reading new network decisions. A held
answer resets its counter to one on each poll. Exact input sampling during
multiple physics steps in a single frame remains open.

Run `replay_confirmation.py`, `replay_roster.py`,
`replay_session.py`, `replay_lobby.py`, `replay_ready.py` and
`replay_packets.py` with rd_input_tests built.

Transport entries remain partial. Linux assigns IDs in connection order,
carries names in lobby packets and frames each payload with RD, version 1
and a big-endian two-byte length. A lost connection ends the session.
Windows provider enumeration, capabilities, system codes, session browser,
DirectPlay compatibility and cross-machine validation
remain open. The seven-client test exercises transport capacity only.

The [track texture adapter](../port/texture_groups.py) compiles the menu
routines that find and update animated track polygons. The native scene
walks placement markers of type 250 and searches the filter-zero track
catalog in object creation order, road first. It validates mesh runs and
stores byte offsets in place of Windows pointers. Repeated markers keep
their position in the sequence but only the first owns a triangle list.
Rebinding clears the vectors and resets group indices. The original
scenery clock from race.c keeps its remainder, even on tracks with no
groups. The Linux world carries this clock across scene replacement.

The [texture replay](../port/tests/replay_textures.py) compares initial
coordinates, layers and ordered lists for 42 groups on the seven courses
at both detail settings. It checks the timer, group indices and entire
track mesh after each of 202 ticks per run, including a rebuild before
tick 182. All 819,946 changed words matched. Native tests cover duplicate
cells, inclusive bounds, period crossings, a full cycle and truncated
records. The comparison covers track meshes, normal allocation and the
observable group reset. Linux releases all list storage, including the
array Windows leaks. The separate teardown callback, a complete race
restart through the menu and the final moving race pixels remain open.

The [spline adapter](../port/spline_c.py) shares the track center calculation
and rail search from menu.c with the Linux [road builder](../port/core/src/race/road.cpp).
The [spline replay](../port/tests/replay_splines.py) runs the original Windows
loader, including its centroid calls. All 1,532 centers match on the seven
tracks. Another 99 cases cover the material filters, vertex incidence, empty
geometry, signed wrapping and both 50-entry limits. The Linux node stores
the center. The original pointer cursors are local to the calculation.

All 5,516 searches match the original section, rail and signed node ID,
including both directions, both rails and wraparound. Linux bounds searches
on malformed all-marker loops. The loader matches both rails across all
1,365 sections at the extended precision observed during live races
(`0x037f`). The 53-bit CRT startup precision (`0x027f`) is a control run
and differs by one unit at 20 inset coordinates. The comparison covers
the shipped files and successful allocations.

The [C adapter](../port/spline_c.py) uses the difficulty branches and nine
model fields from track_spline_load.c. The ninth value converts to integer
zero for every shipped model. The final two doubles in the
[AI state](../port/core/include/rd/core/race/spline_stats.h) are naturally
aligned on Linux. The vehicle test packs them at offsets 108 and 116 for
comparison with the original 124-byte layout.

The [vehicle adapter](../port/vehicle_pose.py) extracts the original C grid
placement from [race_vehicle_setup.c](../decomp/src/race_vehicle_setup.c).
The [grid replay](../port/tests/replay_vehicles.py) checks all eight saved
slots with one driver. The slot affects the initial rank, but only multi-car
grids use it for longitudinal and lateral offsets.

The [opponent replay](../port/tests/replay_opponents.py) runs Windows
Race_SetupAiOpponents and the tuning copy in Race_LoadTrackSplines in
sequence. The Linux [adapter](../port/spline_c.py) compiles the selection,
replacement search, names and rank adjustments from
[race_ai_setup.c](../decomp/src/race_ai_setup.c). All 1,112 rosters
and 6,548 drivers match for models, all 16 name bytes, rank adjustments,
all 124 initial stats bytes and the eleven model-specific passing values.
The replay varies the grid origin and supplies each first car's X coordinate
to the Windows loader. All 1,112 distinct seeds match both the signed
argument to srand and the resulting CRT state. The grid replay separately
checks placement. These are successive setups within a process. Later
random draws during live restarts are outside this loader comparison.
Local and network reservations include duplicates and interleaved AI slots.
The model table survives races within one engine. Independent engines and
failed loads keep their own values. Linux rejects invalid roster sizes,
tiers and models before publishing the grid.

The [field replay](../port/tests/replay_ai_field.py) runs the Windows grid
setup and spline loader, then advances five controllers through the main
rail on each course. It checks the initial seed, 6,825 successive decisions,
and the state after each call, including 105 fork draws from the executable's
CRT. It uses scripted car poses and retains each driver's stats between
sections. Weather, collisions and particle draws are outside this replay.

The [AI replay](../port/tests/replay_ai.py) checks the shared C fork decisions
and speed limits through controller outputs. The 191 cases at startup precision
include braking thresholds. The 105 cases repeated at extended precision omit
those thresholds because x87 can retain a different speed product.
The [course replay](../port/tests/replay_ai_courses.py) adds 9,390 decisions
using real gates and both rails on the seven courses. It covers passing,
braking, recovery, throttle, steering, action, lookahead and random state.
The adapter uses C for steering and passing with corrections to the original
reconstruction based on the executable. The controller stays partial until
live opponent trajectories and shared random draw order are compared.

The ground query consumes saved grids.
Rebuilding grids and exporting spline data are separate missing utilities.

## Progression and menu codes

The [results adapter](../port/results_c.py) compiles the championship
ranking sort and promotion rules from Race_UpdateResultsUi. The [award
replay](../port/tests/replay_awards.py) checks 60 Windows rankings and
promotions and exercises trophy presentation, return and profile reload.
The [menu adapter](../port/menu_widgets.py) uses Menu_ProcessPageKey for
the car list and both player limits, Menu_DrawPageFrame for course locks
and Menu_UpdateCheatCodes for the seven toggles. The profile replay in
replay_codes checks both selectors over 1,089 combinations of tier, bonus
and saved choices. It covers tiers 0 through 3 with and without the bonus,
plus tier 4 without it. Linux caps the combined unlock at four exclusions
removed. Invalid combinations and out-of-bounds Windows stack reads are
excluded. Returning from a race rebuilds the difficulty limit from earned
progress before the next code poll.

The [code replay](../port/tests/replay_codes.py) feeds 133 physical keys
through the Windows and native character queues. It checks both toggles of
each code, the resulting car map, the course count derived from the difficulty
limit, and the requested sample and volume. All 128 flag combinations
are compared for the two car limits, car list, difficulty and both redraw
requests. This verifies Menu_UpdateCheatCodes through its output requests.
Linux forwards both requests to the renderer. The replay also compares 127 camera poses
with orbit and wave enabled. The vehicle replay accepts `--tall` to compare
the modified body vertices against Windows. Check the combined effects in
live split-screen races and after returning to the menu. No consumer for
flags four and six (zero-based) was identified in the reconstructed C.

## Vehicle dynamics and contact geometry

[Collision math](../port/tests/replay_collision_math.py) runs the original
Windows entry points at the game’s 53-bit precision. The native test includes
the generated C to read its private contact arrays. Clang and GCC agree with
Windows for these cases on Linux x86-64.

* The four sign functions match 640 sets of raw input words, including
  signed zeros, subnormals, infinities and both NaN signs. Vehicle contacts
  now call Menu_SignDouble from menu.c. This returns −1 for unordered
  comparisons. Math_SignDouble returns +1 because the Windows comparison
  tests x87 C0 alone. The portable C fallback of −2 was wrong for that case.
  Race_CollisionFloatSignBits uses the float sign bit for nonzero words.
* Race_FindPolygonEdgeContacts matches all 1,286 return values, centers,
  angles and sixteen contact coordinates per case. The two sums accumulate
  in double precision, then round to float before division. Rounding on
  every addition changed 44 X and 60 Z center words in the first 518 cases.
* Race_ReflectVelocityOnNormal matches 512 complete velocity and normal
  packets. Race_SolveCollisionImpulse matches both 52-byte bodies and the
  return code in 512 cases with fractional masses, inertia and spin.

These comparisons cover the numerical outputs for valid storage. They do
not compare exception flags, unmasked floating-point traps or the timing
of contacts in a full race. To repeat with both compilers, run

```sh
python ../run-build-scratch.py -- sh -ec '
  for compiler in clang gcc; do
    CC=$compiler uv run --frozen python -B port/tests/replay_collision_math.py
  done'
```

The [C extraction](../port/obstacle_math.py) compiles the motion integrator,
four-corner transform, pair and wall contact finders and both impulse responses
from [race.c](../decomp/src/race.c). The [shared record](../port/core/include/rd/core/race/contact.h)
keeps the original offsets. Linux uses the bounds order and radius of four
from [vehicle setup](../decomp/src/race_vehicle_setup.c).

* [Dynamics](../port/tests/replay_dynamics.py) compares 105 sequences of 72
  steps at control word 0x027f. It checks position, heading, yaw rate,
  velocities, forces and traction limiting for airborne, grip and drift cases.
* [Pairs](../port/tests/replay_pairs.py) checks both corner sets and 540
  pair results, including 439 contacts and 215 impacts. Each car then hits
  or misses two wall segments using the same state. Of 370 wall contacts
  following a car contact, 94 retained a nonzero pair impact and 84 replaced
  one. The other 192 followed a contact with zero impact.
* [Walls](../port/tests/replay_walls.py) separately checks nine edge lists
  and 480 wall queries, including 299 contacts and 161 impacts.

These comparisons allow 1e-9 absolute error or relative error of 1e-12
for dynamics and 1e-11 for contacts. The six routines pass these bounded
cases. The wall finder also matches the 757 same-input queries above
exactly. The physics coordinator remains partial. The comparisons supply
the bodies and edges and leave contact timing and sustained trajectories
open.

## Wheel contacts and suspension

The [suspension adapter](../port/suspension.py) compiles parts of
[local physics](../decomp/src/race_physics_tick.c) and the
[remote contact handler](../decomp/src/race_vehicle_contacts.c). Both
use the model, ground, style and AI tables from the C sources. Raw wheel
materials select grip. A negative local result retains the previous packet
material for suspension and landing, including the one seeded at road reset.
Remote cars use their four outer heights and their own grip addition order.

The [controlled replay](../port/tests/replay_suspension.py) runs the Windows
routines with supplied wheel packets across eleven models, four tiers and
both controller branches. It checks 2,112 cases per routine, including
cached materials, airborne tilt, wall and elevation flags, grip, traction,
resistance and both signs of the suspension limit. The [Canada replay](../port/tests/replay_contact.py)
separately compares 117 poses using the retail spatial grid. Two differences
from the reconstructed local C are intentional. The executable accepts
the exact suspension limit and uses a fixed lateral span at speed.

Both parent functions remain partial. The tests do not cover complete
multi-car trajectories, every terrain event, or packet timing in a live
network race. The Linux implementation keeps the material from the prior
packet. Other saved geometry fields are outside this comparison.

## Suspension, landing and body lean

The [body adapter](../port/remote_motion.py) runs the vertical step and
acceleration clamp from [race.c](../decomp/src/race.c). It uses an aligned
slot for the active car and a second height for the uniform post-finish
reset. Linux publishes the returned packets under the active racer index.
The [vertical replay](../port/tests/replay_vertical.py) matches 1,155 single
steps and twelve 180-step sequences bit for bit at live x87 precision.
The ride-height comparison uses the extended sum before storing it as
binary64. At a ground height of `2^-55` and a stored Y of 5, the
comparison detects a landing even though the stored ride height is also
5. A recorded-input replay matches Y, vertical velocity, airborne flag
and landing counter in 3,894 calls from a 60-second Canada Pursue run.
Another 5,184 cases
run the original publisher with zero, one or two slots free in a 200-slot
pool. They check all three car heights, damage flags, speed, signal, sound
volume and the first seven words of admitted wreck and water packets.
Material 130 on raised terrain can set both flags. Rejection of a packet
does not suppress damage or clear the car's speed.
[Recorded Windows inputs](../build/live-session/vertical-contacts/windows/frames.ndjson)
[Recorded-input comparison](../build/live-session/vertical-contacts/live-vertical-byte-compare.json)

A local wreck discovered during a contact still completes the current
horizontal and vertical integration. Later half-steps skip the wrecked
driver. The contact sets the damage flag before asking the particle pool
for a slot and preserves speed until the frame's vehicle update. At
53.077 seconds in the synchronized Canada Pursue replay, racer index 3
now settles at ground plus 5 with zero vertical speed on the triggering
half-step. All racer positions stay within 0.0001 through the first
elimination and results. The results camera and indexed frames still
differ.
[Native wreck and vertical trace](../build/live-session/vertical-contacts/native-vertical-candidate.log)
[Pursue results replay](../build/live-session/vertical-contacts/pursue-results-final/comparison.json)

The [awards replay](../port/tests/replay_awards.py) checks the shared
finish-follow flag at offset 0x604, frame resets and the second HUD timer
bank in 60 solo and four split championship transitions. The first bank
advances during award drawing. The [coordinator replay](../port/tests/replay_coordinator.py)
compares the C dispatch decisions with 1,944 Windows cases, including
finished drivers and the handoff at 0x604. The finish flag at 0x528 alone
leaves local physics and pair contacts enabled. Remote prediction stops
for a finished driver. The native dynamics test checks cached controls,
automatic shifting after handoff and contact after finishing. The
[full race replay](../port/tests/replay_full_races.py) checks movement
between the final crossing and results on all seven tracks. Award
animation and full post-finish trajectories still need comparison.

The [lean replay](../port/tests/replay_lean.py) checks 432 body updates
and all 140 bytes of the model 7 attachment across three resolutions.
The C vertex calculations run at placement so network cars can use received
lean. Setup copies the last race projection. The local network driving
path refreshes the final two sprite sizes during Race_ClampBodyAcceleration.
The [frame replay](../port/tests/replay_vehicle_frames.py) explicitly calls
that routine after each display mode change before drawing model 7.

## Contact thresholds and sound timing

The [physics coordinator replay](../tests/race_collision_coordinator/run.py)
executes the original Windows routine at `0x00422680` with controlled contact
results. The [reconstructed coordinator](../decomp/src/race_collision_coordinator.c)
uses inclusive comparisons for the fragment and wall thresholds. At exactly
15 average impact Windows skips the fragment call. At exactly 5 wall impact
it skips the wall sound. The Linux [pair replay](../port/tests/replay_pair_effects.py)
and [contact replay](../port/tests/replay_contact_effects.py) use the original
caller to decide whether those calls happen. This distinction affects the
random stream even if the particle pool is full.

The vertical integrator plays collision sample 3 on landing. When the next
physics step sees landing counter 1, it plays sample 9 before incrementing
the counter. The wall pass can then play sample 3 and clears the shared
impact field. These checks compare voice requests before mixing. Live timing
and final speaker output still require comparison.

### Results controls and retry timing

Linux uses the existing C results key decisions for page changes, credit
spend and retry selection. The results replay compares 2,688 keyboard cases
against Windows. It covers simultaneous arrows, both Enter keys, held-key
latches, qualifying and non-qualifying finishes, split-screen and blocked
retry states. The controller replay compares 2,116 Windows polls. Live tests
drive the results pages, confirm the immediate debit, and keep the board
visible until the original countdown exceeds 20. They check that choosing
Quit during the countdown cancels the retry. Once the fade starts the
results board and trial capture stop. [Results replay](../port/tests/replay_results.py)
[Controller replay](../port/tests/replay_race_joystick.py)

The [live confirmation replay](../port/tests/replay_results_retry.py) starts
solo Canada Pursue in each build from the same profile, holds accelerate
through a natural finish and answers the English Play Again prompt. Both
builds place player one sixth. Both Y and N take 50 fade updates. Y starts
a new countdown with six active racers, zero laps and three credits, and
the new race reaches green. N returns to the menu. Wall-clock durations
include each application's frame cadence and loading time.

The AI races run independently and the retry shuffles each build's grid
with its current random state. The restarted order matches each build's
saved profile. The first restarted positions agree within `0.000049`
when compared by grid slot. The scope covers one course, solo keyboard
input and both choices on results page 1.
[Live retry comparison](../build/live-session/results-retry/retry-final/comparison.json)
[Live quit comparison](../build/live-session/results-retry/quit-final/comparison.json)
[Windows capture driver](../build/live-session/results-retry/capture.py)

### Time-trial ghost save

The Linux trial recorder compiles the original capture routine and the
save routine's best-time comparison, centisecond conversion and pose fill
from the existing C source. The application supplies the recorded poses and
writes the resulting GST through the profile writer. The capture replay
compares all seven words of 512 records and checks the cursor and disabled
flag in 48 cases. The save replay compares the write decisions and complete
file bytes in 12 cases at the live Windows precision, including a tie, a
full capture buffer and an excluded race mode. The save adapter keeps
both time products in extended precision. At this precision the input
`12.34` serializes as `1233`, and Windows replaces a ghost at `1234`.
The previous binary64 arithmetic produced `1234` and skipped that write.
[Capture adapter](../port/ghost_capture.py)
[Capture replay](../port/tests/replay_capture.py)
[Save replay](../port/tests/replay_save_trial.py)
[Centisecond boundary comparison](../build/live-session/full-time-trial/ghost-precision-after.json)

An independent Windows Canada Time Trial uses the existing AI in the local
slot for all three laps, restores keyboard control at results, then saves
on exit. The third lap completes at 150.115 seconds. The saved 302,412-byte
GST contains 11,050 captured poses and a time of 15,011 centiseconds. The
profile replay checks the captured cursor, filled pose tail and time field.
It also loads the original file in a fresh native SDL process and verifies
that it becomes the moving opponent without rewriting the file.

Linux starts from the same original BTZ, keeps car 0 and driver PL1, and
accepts the same N input at results. It completes three laps in 147.520
seconds with 10,863 poses. The Windows save routine produces the same
302,412 bytes when fed the Linux run's poses and time. The test reloads
that file as a moving opponent in a fresh SDL session and checks that the
bytes and timestamp stay unchanged. The two independently driven races
have different lap times and pose streams.
[Live Windows trial](../build/live-session/full-time-trial/windows-run/frames.ndjson)
[Native profile replay](../port/tests/replay_profile.py)
[Same-profile completion and reload](../build/live-session/full-time-trial/profile-same-start-final.log)

The reciprocal opening imports a native three-lap GST into Windows as the
opponent. It matches all 260 indexed frames and projected vertex frames in
the opening replay, including 62 frames with an active ghost opponent.
[Windows replay with native ghost](../build/live-session/full-time-trial/windows-with-native-ghost/comparison.json)

A synchronized Canada replay starts from the original BTZ and uses all
5,679 Windows frame timestamps. The computer controller takes over after
the first race frame. Position, velocity and yaw match on every frame
at the nine significant digits emitted by the native trace. The physics
step counts, three lap crossings at 50.771, 102.067 and 150.115 seconds,
and first results board at 153.447 seconds match. The ghost capture
cursor agrees on each frame and reaches 11,050 poses. This headless
replay ends at the first results board.
[Synchronized Time Trial comparison](../build/live-session/time-trial-synchronized/comparison.json)
[Original clock schedule](../build/live-session/time-trial-synchronized/native-input.txt)
[Legacy capture comparator](../build/live-session/time-trial-synchronized/compare.py)

The SDL fixture extends the same clock schedule through N on the first
input frame after the board appears. Each build completes 50 fade
updates and enters the menu at clock 174923. The original viewport
skips the results UI during the fade. Linux previously published race
and lap records after N, changing 58 bytes of the settings file. With
the same guard, the 1,431-byte BTZ and 302,412-byte GST match Windows
byte for byte. The ghost contains 11,050 poses and reloads as a moving
opponent in a fresh SDL session. This replay covers Canada at 320×200
with dummy SDL video and audio drivers.
[Completed exit and byte comparison](../build/live-session/time-trial-synchronized-exit/comparison.json)
[Clock extraction](../build/live-session/time-trial-synchronized-exit/clock.py)
[Fresh SDL ghost reload](../build/live-session/time-trial-synchronized-exit/candidate/reload.log)
[Native tests](../build/live-session/time-trial-synchronized-exit/candidate/ctest.log)

The independent Canada Y recording finishes in 144.581 seconds and saves
10,652 ghost poses. The SDL replay accepts Y on the same frame, runs all
50 fade updates and starts the next Time Trial on the recorded clock.
Both saved files match byte for byte. All 263 restarted frames match the
race clock, ghost capture cursor and local car's position, velocity and
yaw at the precision of the native trace. Linux draws the just-saved
ghost in 65 of those frames and traces 64 distinct ghost positions.
Other courses and composed results pixels remain open.
[Original retry capture](../build/live-session/time-trial-synchronized-exit/windows-retry/drive.json)
[Retry comparison](../build/live-session/time-trial-synchronized-exit/retry-native/comparison.json)
[SDL retry replay](../build/live-session/time-trial-synchronized-exit/replay_retry.py)
[N exit regression](../build/live-session/time-trial-synchronized-exit/quit-regression/comparison.json)

The two 320×200 recordings also have 51 complete indexed frames each,
from the first results board through the final fade update. Both routes
now match all 51 frames. The earlier Play Again replay switched to
keyboard control one frame ahead of the Windows probe. Windows makes
one more AI decision at clock 167962 before restoring keyboard control
at viewport entry. That decision advances the shared random stream
before the scenery emitters run. The early switch caused 669 differing
pixels from the environmental smoke during the flyby.

The SDL fixture now switches at the original viewport entry. All 155
sampled frames match the environment source timers, sprite packets
and shared random state. Both Time Trial saves remain byte-identical,
and all 263 restarted frames still match at the precision of the
native trace. The indexed comparison samples the completed race
viewport before teardown. Exact camera substitution in the earlier
fixture left all 669 differences intact. The Canada Pursue regression
at this revision matched 2,809 of 2,878 frames. The later
[Pursue replay](#canada-pursue-indexed-playback-and-results) matches every
indexed frame in that capture.
[Previous pixel bounds](../build/live-session/time-trial-results-pixels/comparison.json)
[Original random call trace](../build/live-session/time-trial-render-divergence/windows-rng-fixed/frames.ndjson)
[Environmental particle comparison](../build/live-session/time-trial-render-divergence/aligned-particles/particle-comparison.json)
[Aligned results and saves](../build/live-session/time-trial-render-divergence/aligned/comparison.json)
[Pursue regression](../build/live-session/time-trial-render-divergence/pursue-regression/comparison.json)
[Native tests](../build/live-session/time-trial-render-divergence/aligned/ctest.log)

At 640×480, a Brazil Time Trial matches all 51 indexed results and fade
frames. The 1,431-byte BTZ and the 302,412-byte ghost containing 13,940
poses match byte for byte. Both runs use the original race clocks and
finish at 190.261 seconds. The original window missed N during the
initial capture. The replay sets the original quit and fade flags on
the next recorded frame after the board to exercise composition and
save behavior. SDL sends N on that frame. This covers the resulting
original viewport and save path. A natural 640×480 Windows key event,
final display palette and other courses still need independent checks.
[Brazil viewport and save comparison](../build/live-session/time-trial-results-pixels/brazil-native/comparison.json)
[Synchronized Windows probe](../build/live-session/time-trial-results-pixels/capture_brazil_fixed.py)
[Native tests](../build/live-session/time-trial-results-pixels/brazil-native/ctest.log)

### Championship advancement

The Linux build reads the course sequence from race.c and compiles the
standings branch of Race_SaveGhostAndStandings with typed finish slots. The
championship replay compares 42 six-car updates against Windows, including
the stage cap, cumulative points and next grid. The awards replay checks
the actual courses loaded across four tiers and the course and car counts
after exporting and reloading settings. It supplies finishes directly.
The full save routine remains partial, including out-of-range finish slots
and Windows file error behavior.

The sdl_courses replay shares one scratch profile between the engine tests
and six launches of the SDL application. The engine test supplies finish
positions and stores the resulting profile through the application writer.
Each native launch uses keyboard input to wrap upward from the first course
and starts that race. The F12 palette identifies Austria on a fresh profile
and after second place, Iceland after the first cup win and Japan after
each later win. This covers the single-race selector. Completing a cup by
driving under SDL and verifying other modes remain separate checks.

### Menu preview timing and input

The [widget adapter](../port/menu_widgets.py) uses the original Menu_Tick
timer branches. The car banner and course picture have separate clocks.
Each tick includes its final fractional step. Each step adds 27 even when
the fraction is zero. The banner refreshes in [160, 187) and the course
in [200, 227). Both timers stop at 400. Leaving the respective pages
clears them on the next step. The player page timers stop at 600 and a
key conflict clears strictly above 1,100.

The [motion replay](../port/tests/replay_menu_motion.py) compares 312
Windows ticks including refresh flags and direction resets. The original
Menu_TickStub at 0x403b00 is a single return. The replay checks that
instruction and counts its calls in the instrumented Windows tick.
Only the empty callback is newly classified as verified. Menu_Tick
still has other branches outside the comparison.

Menu_DrawPageFrame installs the second driver's directions on the second
car page without overwriting existing actions. Linux now builds the
action table once before the control polls using the original assignments.
The replay compares 2,304 complete maps including duplicate bindings,
reserved keys and editing. Windows updates the map at draw time.
All polls in the next frame share the same mapping. The comparison
uses the default map as its starting point for each case. A separate
sequence presses B together with Enter on the first car page. That
press leaves the second car unchanged. Pressing B again starts the
slide with a delay of 400 on both systems.

The [renderer](../port/core/src/menu/draw.cpp) consumes the refresh flags
after controls. With the course code active, Menu_UpdateCheatCodes sets
the refresh flag on every press, including early presses during a shrink.
The replay compares selection, timer and sheet image for two 34-frame
sequences. Linux types the code in one run. Windows starts with the
corresponding flag and uses the original key, timer and sprite descriptor
routines. The [code replay](../port/tests/replay_codes.py) checks recognition
separately. These sequences compare state and image choice at 16 ms per
frame. The [frame replay](../port/tests/replay_menu_frames.py) compares
the resulting pixels at sampled animation positions.

### Menu navigation and locked rows

The [navigation adapter](../port/menu_transition.py) reads the 25 original
route rows and resolves destinations through the 128-entry menu page table.
It runs the history comparison from Menu_TransitionPage, the selection and
numeric branches of Menu_ProcessControls and the two device checks and
language skip from Menu_ProcessPageKey. The [Windows replay](../port/tests/replay_navigation.py)
compares 328 history prefixes, including unmatched paths and callback
destinations. Another 1,292 cases cover enabled rows, numeric bounds,
language choices and shared devices. The movement and numeric tests
inject actions into a synthetic page, including actions outside the retail
key map. Device and language tests use the Windows page records.

The [menu replay](../port/tests/replay_menu.py) checks 932 ticks across 35
paths and a no-disc run. The [input test](../port/tests/test_phase6_input.cpp)
opens single race with a stale seventh selection on a five-course profile.
Enter cannot start the locked race. Up skips the disabled rows and Enter
then starts the transition on the fifth course. Windows tests the enabled
field before matching a forward route. Numeric arrows compare the value
after the increment or decrement, including values outside a changed range.

All three functions remain partial. Linux still manages page history,
editor state and resource callbacks in [controls.cpp](../port/core/src/menu/controls.cpp).
The route comparison bypasses widget refresh and tests forward destinations.
It does not verify the whole callback sequence, mutable resource pointers
or intermediate page state during a transition.

### Menu transition callbacks

The port compiles Menu_SetViewDistanceA and B with Gfx_SetViewDistance
from the C owners. The shared distance slot gates input during menu
transitions, car changes and binding conflicts. The transition replay
checks both timers and the delay against Windows for all 256 event bytes,
high-byte aliases and signed setter inputs. The menu replay executes
both original transition callbacks in its Windows navigation paths.
This verifies the three small routines. Menu_Tick remains partial.

### Native settings commit

The [settings adapter](../port/menu_reset.py) compiles the C startup
conversion for screen size and difficulty, the two blank name checks,
Menu_ApplySettings and the original driver tag order. The [race start
replay](../port/tests/replay_race_start.py) compares all 1,431 bytes in
2,112 Windows applications of settings. Inputs cover four game modes,
four lobby values, three main and multiplayer selection combinations,
four screen sizes, all car slots, variable name lengths and nonzero
padding. A further 12 live routes exercise track loading and quit.
Verification of Menu_ApplySettings covers valid car indices and terminated
names. The native adapter bounds each name copy to 15 bytes. Offline races
use lobby state 2. The paired engine test covers states 3 and 4 through
the first loading stage.

The application saves the applied menu settings at the end of the
transition before attempting to load a race or quit. The core test
checks the order and single write request even with a missing track.
During each of six live single races, sdl_courses compares all 1,431 bytes
of IGN_WIN.BTZ with Windows Menu_ApplySettings using the previous profile
and expected selections. Run replay_sdl.py with --display-keys to check
both player names and 800x600 in that file before the first resize.
The replay holds each keypad resolution key until SDL reports the new
dimensions, then checks the screenshots and settings saved after the race.
Network lobby settings and save errors remain separate coverage gaps.

### Tire sounds

The Linux race loads GENERAL/SOUND/SKID and uses the rear contact
material from the preceding physics step. The skid_audio adapter compiles
the original axle activation conditions, material table, smoke emission,
initial request, pitch update, replacement and stop branches from
race_vehicle_effects.c. The smoke lifetime uses extended division before
truncation. At the zero RNG draw, it expires at age 39. The skid replay
matches 165 Windows cases, including 34 meshes and 56 smoke packets.
The simulator checks match requests at the Race_PlaySpatialSound boundary,
including the different divisors for start and update. A separate mixer
test checks PCM output, surface changes and stopping with both visual
effects disabled. Sample indices outside the five supplied files are
silent. Complete mixed races and all wreck or reset transitions still
need independent comparison.

### SDL display shortcut

The [SDL backend](../port/backends/sdl3/sdl_backend.cpp) allocates the
replacement texture and sets nearest sampling before releasing the old one.
Presentation requires an explicit mode change. The [SDL tests](../port/tests/test_sdl.cpp)
check all three sizes, padded scanlines, mismatched frames and reuse of
the active texture after invalid size requests.

Alt+Enter, including keypad Enter, switches desktop fullscreen on key
release. SDL keeps the race resolution and a centered 4:3 presentation.
The backend suppresses the Enter press so the shortcut cannot confirm a
menu or unpause a race. Losing keyboard focus cancels a pending shortcut.

The presentation and sdl_pause replays compile a small X11 window manager
fixture inside launcher scratch. It handles fullscreen requests on a
private 1024×768 Xwayland server. They check the software renderer against
the indexed race frame on entry and return at all three game resolutions.
The Spanish route also compares the language page to the headless image
before confirming. These checks do not cover accelerated drivers or physical
monitor mode switching.

The [SDL flags replay](../port/tests/replay_sdl_flags.py) compares live
Xwayland RGB captures against Windows Menu_DrawPageFrame with the retail
MENU.COL palette. It covers all four selectable flags at five window sizes
on both SDL software and OpenGL. The test verifies the renderer name. It
uses the software scaler's 16.16 sample steps and exact pixel centers on
OpenGL, allowing either adjacent texel only at a midpoint.

A 939×637 output previously disagreed with the centered 4:3 target at
x=178, y=235. SDL now draws into an explicit 848×636 rectangle there.
At 701×707 the target is 700×525. Odd leftover pixels go on the right or
bottom. These checks use a Linux presentation policy for the original
indexed image. They do not establish monitor scaling or physical GPU use.

### Game and race clocks

The game_time adapter compiles Game_GetTime and Timer_GetDeltaTime from
platform.c with explicit counter inputs and per-instance storage. Linux
publishes the accumulator as a single double. The game_time replay runs
the Windows image with supplied performance counters and fallback ticks.
It compares 972 active-time results and 1,350 race timer results, including
all updated counters, pause origins, the delta cap and millisecond wrap.
The timer replay uses the live race's extended x87 precision, while the
other routines use their fixture's 53-bit precision. Both assume a stable
tick during a call. Offline races use network state 2.

The [timing replay](../port/tests/replay_timing.py) compares 1,320 samples
from 60 races and seven empty resets. It covers all seven saved record
indices, one through eight racers, the four game modes, pause, natural
starts and skips. [Reset](../port/core/src/race/timing.cpp) clears each
snapshot, best and three splits, preserving elapsed time and lap start.
With no racers only the origin changes. The [clock adapter](../port/game_time.py)
compiles the eligibility loop from [race.c](../decomp/src/race.c) and the
[countdown](../decomp/src/race_countdown.c) with native field bindings.
A natural start samples the timer again and resets lap data. A skip
backdates the origin without clearing the lap data.

The split finish requests a display rebuild once when both drivers have
finished and the timer reaches 120. The replay counts Windows resolution
calls and checks the Linux request and palette restore. Countdown remains
partial because the Windows display call is intercepted. Linux rebuilds
the raster tables at the next render and the comparison does not cover
device errors or pixels during the transition. The [full race replay](../port/tests/replay_full_races.py)
drives both local Canada cars through three laps. It checks that the first
results frame still has two viewports and the next clock update merges
them. The run kept one viewport from tick 11,000 through tick 15,999.

The [clock adapter](../port/game_time.py) also compiles the whole-tick
loop from Game_StateDispatcher. The [clock replay](../port/tests/replay_game_time.py)
compares the exact accumulator bits and callback order in 448 cases at
0x4177f8 through 0x417946. These include split and network rosters,
finish gates, road resets and multiple ticks in one frame. Hotkeys remain
outside this loop. The [driving replay](../port/tests/replay_driving.py)
checks 128 Windows steering samples using the half-step physics count as
an independent clock. The [turbo replay](../port/tests/replay_turbo.py)
checks charge and active state against repeated Windows updates through
depletion and recharge, including a second press before recharge completes.
The full dispatcher and shared random sequence still need comparison.

The SDL app samples Game_GetTime from its performance counter and supplies
the millisecond fallback. Like WinMain, it drains window events before
sampling and dispatches no frames while inactive. No calls to Game_GetTime
occur in that wait, so the next active sample includes the gap. The race
timer caps the simulation delta separately. The focus replay switches
between two SDL applications on a private display and checks frame time,
timer state, pause retention and shutdown while inactive. The application
stops filling the audio queue in the wait. The physical device's output
during the gap has not been compared to DirectSound.

## Transmission and braking

The [transmission adapter](../port/transmission.py) compiles the automatic
selector, brake update (Race_UpdateVehicleCamera) and the direction branch
of Race_ApplyVehicleControlSink from [race.c](../decomp/src/race.c).
The selector uses the first model's torque rows and a 30-tick limit from
player setup. A shift occurs when the counter exceeds that limit. The
automatic gearbox can enter reverse above 5 brake units when slow or facing
away and return to first above 50 throttle units in the same update.
Drift requires more than 50 brake units and the skid event requires more
than 80 and forward speed above 2. Countdown and finish rules can override
normal braking.

The [Windows replay](../port/tests/replay_transmission.py) checks 2,928
cases across all 200 bins, angle boundaries, counters, human and AI shifts,
pedal thresholds, finish delays and countdowns. It checks sound requests
and truncated rear coordinates before mixing. Verification covers valid
per-driver state. The control sink replay isolates preceding engine and
voice calls and stops at smoothing. Control caching, mixer output and
the remaining action branches need separate coverage.

Curve setup and RPM calculation share the 12 parameter sets extracted from
race.c, including the alternate driver row. The [vehicle replay](../port/tests/replay_vehicles.py)
compares 125,400 integer samples from the C curve builder for 19 grids at
each of two x87 precision settings. This covers the game's curve inputs.

## Engine force and steering

The [powertrain adapter](../port/powertrain.py) binds Race_UpdateVehiclePowertrain
to the active driver's model and gear row. The [Windows replay](../port/tests/replay_powertrain.py)
compares force, RPM, rank boost and timestamp, throttle state, skid ticks and
both low-torque counters in 3,187 cases. The varying curves cover all 11
models, three gears, four difficulty settings and human and AI controllers.
Airborne state at offset 0x270 and skidding at 0x298 are independent.

All compared outputs match bit for bit at the live x87 control word
`0x037f`. The adapter keeps the force calculation, force blend, RPM
arithmetic and finish bound in extended precision and retains the
binary64 stores of the force target and RPM ratio. At finish time 5
with three places remaining and race time 6.2, the extended finish
bound falls below 6.2. Windows and Linux both cut throttle in that case.
[Powertrain replay log](../build/live-session/phase7-sustained-driving/replay-powertrain-final.log)

The [steering adapter](../port/transmission.py) compiles Race_UpdateCameraSmoothing
and its three model tables. Wheel filtering uses the initial value 10 from
[vehicle setup](../decomp/src/race_vehicle_setup.c). For joystick and AI
drivers the steering angle goes straight to the integrator. Keyboard control
blends with the previous angle. The [replay](../port/tests/replay_transmission.py)
matches both outputs bit for bit in 4,400 cases at `0x037f`, including
threshold speeds and release across all models and three joystick modes.
The adapter retains the original multiplication order and the binary64
stores between the extended calculations. A [live race test](../port/tests/test_phase6_input.cpp)
checks that centering a joystick clears steering on the next physics update.

A synchronized Canada Pursue capture compares the integrator inputs for
4,200 calls. The steering and engine-force mismatches drop from 446 and
618 to zero. The first remaining input difference is racer index 2's yaw
rate and velocity at half-step 688, 4.004 seconds after green.
[Windows input packets](../build/live-session/integrator-countdown/capture/frames.ndjson)
[Input comparison before](../build/live-session/phase7-sustained-driving/integrator-input-join.json)
[Input comparison after](../build/live-session/phase7-sustained-driving/integrator-input-join-drive-control-final.json)

In the 45-second replay, matching AI decisions increase from 976 to 1,020
of 1,378. The first position difference above 0.0001 stays at 10.808
seconds. In the capture through the first elimination and results, that
threshold moves from 14.577 to 53.077 seconds and the matched indexed
frames increase from 1,836 to 2,428 of 2,878. Lap crossings, the local
elimination at 59.153 seconds and page 1 at 62.485 seconds now occur on
the same frames. The first results camera difference is at 62.513 seconds.
[45-second replay](../build/live-session/phase7-sustained-driving/drive-control-45sec-final/comparison.json)
[Results replay](../build/live-session/phase7-sustained-driving/drive-control-results-final/comparison.json)

`Race_FindVehiclePairContacts` in [obstacle_math.py](../port/obstacle_math.py)
now keeps its two edge products and both denominators in x87 extended
precision before their binary64 spills (`0x40f360..0x40f3dc`) and calls
hardware `fpatan` (`rd_x87_atan2`) for the contact normal angle
(`0x40f618`), matching the adaptation already used by
`Race_FindSegmentQuadContacts`. That closes the step-687 pair-contact
divergence between racers 2 and 3. All **4,200 / 4,200** integrator input
packets now agree bit for bit (`first: {}`, `counts: {}`). On the
45-second Canada Pursue replay, all **1,378 / 1,378** AI control decisions
match with zero position differences above `0.0001` (largest offset
`7.03e-5` world units, down from `1,888.64`). Both Clang and GCC match
129 Windows pair-contact cases (126 hits) at `0x037f` including the exact
step-687 response values, and both split-screen two-keyboard Pursue runs
still match all `4,208 / 4,208` and `4,143 / 4,143` indexed frames.
[Pair-contact integrator join](../build/live-session/phase7-sustained-driving/integrator-input-join-pair-precision.json) ·
[45-second replay after fix](../build/live-session/phase7-sustained-driving/pair-precision-45sec.json) ·
[Clang collision replay](../build/live-session/phase7-sustained-driving/replay-collision-math-clang.log) ·
[GCC collision replay](../build/live-session/phase7-sustained-driving/replay-collision-math-gcc.log) ·
[Release CTest](../build/live-session/phase7-sustained-driving/pair-precision-rel-ctest.log) ·
[ASan/UBSan CTest](../build/live-session/phase7-sustained-driving/pair-precision-san-ctest.log)

## Turbo, exhaust and burst audio

The [adapter](../port/turbo.py) binds the transition parent, active trail,
periodic exhaust and attached burst in [race.c](../decomp/src/race.c) to
one live driver. It also uses the control sink's action branches. Remote
players consume the pending burst flag at 0x550 from the packet adapter.
The control sink remains partial because the tests isolate earlier engine
and surface audio calls and do not verify the entire cached input path.

The [turbo replay](../port/tests/replay_turbo.py) compares 220 Windows
force and charge updates and 720 Windows control cases, then checks six
recharge scenarios and one pending network burst. The Windows fixture
observes a word at voice offset 0x34. The Linux replay separately seeds
and reads the prior voice's frequency at 0x10 as laid out in
[audio.h](../decomp/include/audio.h). The [native mixer test](../port/tests/test_phase7_dynamics.cpp)
checks repeated bursts for all eleven models, attenuation, the siren's
loop count and handle reuse. The [audio replay](../port/tests/replay_sound.py)
checks stereo output in the running port. It does not compare the complete
waveform to a Windows recording.

The [sprite replay](../port/tests/replay_exhaust.py) compares 9,786 Windows
updates, including each sprite's final frame, with the same initial pose
and random seed. It covers both launch and standard boost, every model,
all 16 police light phases, and exhaust with throttle on and off. These
checks use valid models and a particle pool with available slots. Particle
replacement at capacity and whole-race random sequences are separate.

## Race audio listeners

The [voice adapter](../port/voices.py) builds the engine and road updates
from [race.c](../decomp/src/race.c). They run after powertrain, turbo and
periodic exhaust during control dispatch. The Linux host also silences
wrecked cars when they skip controls. The main listener follows the
leader until the finish camera becomes eligible. For engine and road
loops, angle 3 or the first driver's follow flag selects the leader again.
The second road listener uses its X coordinate twice. The ghost includes
the second listener even with merged views. Signed road selectors use the
preceding rate table for negative remainders.

The viewport and sound code share the 21 camera records from race.c.
Spatial effects and the ghost can address camera 3 without falling back.
On the last track their X and Z reads reach the words at 0x4986dc and
0x4986e4. The adapter appends the observed three words to keep those
reads within the array. The [listener replay](../port/tests/replay_listeners.py)
uses the original executable's table and compares 4,032 cases across all
tracks, angles, finish gates, split modes, varied RPM curves and mute
conditions. It checks four loop frequencies and volumes, ghost volume
and spatial gain. The [mixer fixture](../port/tests/test_phase6_audio.cpp)
combines these channels to test them together, including combinations
that are separate game modes during normal play.

The [scenery replay](../port/tests/replay_scenery_sound.py) compares 2,240
Windows levels and checks 208 live loops. The host resolves handles and
filters placements before calling the original distance and gain code.
These checks cover valid live channels. The mixer still limits frequencies
to 1–160,000 Hz and levels to 0–65,536.

The [request replay](../port/tests/replay_requests.py) compares initialization
and 600 Windows cases covering master volume, all eight spatial request fields
at the listener, submission return values, sample rates, loop counts, priority,
retention, generation rollover and stale handles. The listener replay also
checks gain through the Linux mixer. Menu and spatial requests share sample
lookup and voice creation. Weather, debris and recovery effects can now use
the sample rate stored in the bank.

Voice creation and resolution remain partial. Linux manages the free list,
checks sample lifetimes and strides, and rejects out-of-range slots. The C
calculation adds a signed generation to the shifted slot. When the generation
becomes negative, the returned handle can refer to the previous slot.
The [WAV replay](../port/tests/replay_sound.py) checks deterministic Linux
output. Complete Windows waveform parity is open.

## Intro movie decoding

The [Linux adapter](../port/menu_cdp.py) compiles the three CDP routines
from [menu.c](../decomp/src/menu.c) and uses the original
[dispatch offsets](../decomp/metadata/cdp_dispatch.c). The
[CDP replay](../port/tests/replay_cdp.py) compares Windows header fields,
palette bytes, return values, cursor positions and complete output buffers
for all 256 opcodes. It checks a third decode after the second frame
rewinds, including loop flags 0, 1, 2 and 65535. Only 1 keeps playback
active on the final frame. The [intro replay](../port/tests/replay_intro.py)
checks 522 retail frame hashes through the player.

Verification covers separate input and output buffers with the stock table.
Linux reads unaligned little-endian words explicitly, bounds pixel writes and
closes truncated streams. Windows pointer aliasing, changes to the dispatch
table at runtime and out-of-bounds memory effects are outside this comparison.
The final CDP image is decoded and replaced in the same tick. The trace
records that image in `final_frame_hash` and the displayed image in `pixels`.

## Return from the intro to the menu

The [menu adapter](../port/menu_widgets.py) uses Menu_DrawPageFrame's C
script clock, logo exclusions and language flag loop. The language page
stays black behind the flags. At intro time 1278 the script begins advancing
under the current palette. At 1306.8 the logo and corners appear. Passing
the empty panel through MENU.TAB still changes some background colors.
Ordinary captions resume when the intro timer clears.

The [return replay](../port/tests/replay_intro_return.py) compares 342
complete frames at 16, 33, 100 and 300 ms intervals, both after natural
playback and after a key skip. It invokes the Windows script renderer from
the Windows page callback, comparing the script remainder, background
and displayed image separately. The page replay takes the live elapsed
time as input. The palette replay below checks the clock independently.
Another 100 frames cover live navigation through settings, records and
quit confirmation after a skip. The intro replay also drives the car and
track selectors with key presses during the fade.

The [page replay](../port/tests/replay_fade_pages.py) checks 768 frames
at four points during the fade across all six languages. It supplies the
same backdrop to Windows and Linux and checks the complete image, including
528 car poses, stationary and moving previews, the records layer, lobby
rosters and confirmation rectangles. These rectangles can be shaded before
the ordinary widget threshold. The Windows page corresponding to the local
session selector has no visuals and is excluded from this image comparison.

Menu_Tick clears the input delay on each step strictly after 1312.56.
The [audio test](../port/tests/test_phase6_audio.cpp) checks that the
track selector can queue Right during the fade and the next control poll
consumes it after this release. Menu_Tick and both page routines remain
partial. The tests supply device services and do not establish equivalence
for arbitrary input sequences or network events.

## Color tables and intro fades

The [color replay](../port/tests/replay_color.py) exercises the original
[color routines](../decomp/src/color.c) through the Linux API. It compares
all 599 written squares, four brightness bands and both chromaticity arrays
after each of two classifications. For each palette entry it compares the
mean, paired mean, interpolation at eight factors and two nearest-color
queries. A second Linux context changes the shared tables between classification
and lookup. The adapter restores the selected row and red chromaticity
under the same lock used by the table builders.

The comparison covers the entire transparency table, the 128 blend table,
16 by 19 exact and banded shading tables, every step and blend factor from
−1 through 257 and five positive scanline divisors. Scope is initialized
tables, ordinary byte colors and separate buffers. Linux bounds invalid
channels and returns zero for a zero divisor. Banded search and shading
remain partial because a completely full band can continue into adjacent
storage on Windows. Linux uses a bounded fallback for such rows.

The [intro palette replay](../port/tests/replay_intro_palettes.py) compares
6,121 complete engine palettes at 16, 17, 33, 100 and 300 ms per tick.
It runs Windows Menu_Tick with decoder calls recorded, supplies the six
retail palette blocks by frame index and executes Windows Color_BlendPalette
for all 525 blends. The startup flag triggers two slot 3 requests after the
tick's decoding and palette changes. This can clear an already decoded
frame on a slow tick. The replay checks the startup tick and Windows request
parameters. It does not measure sound reaching the speakers or SDL display
latency. The [intro test](../port/tests/replay_intro.py) separately checks
that skipping before startup leaves Linux audio silent. It runs the Windows
page callback for A and Space with action zero, checking the timer reset,
palette request and both voice lookups before silence. The Linux engine
polls all 256 flags through the menu control loop after decoding and fading.
The replay checks that the first flag skips the movie, Down in the same
scan moves the selection once, and Down on the next tick also works during
the fade. The Windows callback accepts navigation at exactly 1,278 units.
These checks leave full transition rendering during the fade unverified.

## Chunk input, mesh readers and text mesh parsing

The [format replay](../port/tests/replay_formats.py) differentially checks
`ChunkStream` ([chunk_reader.cpp](../port/core/src/foundation/chunk_reader.cpp))
and `rd::formats::text_mesh_next_line` / `parse_text_mesh`
([menu_3d_formats.cpp](../port/core/src/formats/menu_3d_formats.cpp)) against
`IGN_WIN.EXE`:

- `ChunkInput_Enter`, `ChunkInput_Leave`, `ChunkInput_HasRemaining`,
  `ChunkInput_ReadU16`, `ChunkInput_ReadU32` and `ChunkInput_ReadF32`
  (`0x468b50..0x468c60`): matched all 16 nested operations including
  empty-stack `HasRemaining`/`Leave`, unread trailing bytes skipped on `Leave`,
  and an empty inner chunk.
- `Gfx_MeshReadU8`, `Gfx_MeshReadU16`, `Gfx_MeshReadU32` and `Gfx_MeshReadF32`
  (`0x463210..0x463240`): matched all 10 aligned and unaligned reads including
  negative, zero, sign-bit and subnormal float bit patterns.
- `Gfx_TextMeshNextLine` (`0x4620d0`): matched all 7 newline-terminated cases
  (LF, CRLF, CR, blank lines, trailing-newline EOF, mixed runs and leading CRLF).
  On inputs containing no `\r` or `\n`, native safely returns `npos`, whereas
  `IGN_WIN.EXE` loops on `c != 10 && c != 13` before a dead `c == 0` check
  ([graphics_text_mesh.c](../decomp/src/graphics_text_mesh.c)).
- `parse_text_mesh` fixed a mismatch where face lines previously read 3 ints
  instead of `"%d %u %u %u"` (ignoring the leading vertex count as in
  `Gfx_TextMeshLoad`). Vertex lines now scan with `std::sscanf("%f %f %f")` to
  preserve per-coordinate partial-line reuse before scaling by `coord_scale`.
  `Gfx_TextMeshLoad` remains `partial` because the retail disc has no text-mesh
  files and the kind-1 primitive `count12 = face + 1` publication path is not
  wired. `Gfx_MeshRead3ds`, `Gfx_MeshReadChunk` and `Screenshot_SaveTGA` remain
  `partial` (the screenshot replay preserves existing `IGN%d.TGA` files across
  sessions).

[Format replay log](../build/live-session/format-readers/replay-formats.log) ·
[Screenshot replay log](../build/live-session/format-readers/replay-screenshot.log) ·
[Release CTest](../build/live-session/format-readers/rel-ctest.log) ·
[ASan/UBSan CTest](../build/live-session/format-readers/san-ctest.log)

## Solo Canada Pursue results parity and Race Batch 4A

After `7ef095f9` preserved x87 extended precision in
`Race_FindVehiclePairContacts`, re-running the full solo Canada Pursue
elimination and results capture
(`mode-pursue-CANADA-results-pixels`) now matches all **2,878 / 2,878**
indexed frames (up from 2,428 / 2,878), including all **449 / 449**
results-page frames, with `first_step: null`, `first_position: null`
(max offset `7.04e-5`), `camera.first_difference: null` (max offset
`6.98e-5`, max angle `5.02e-6`), `speedometer.first_difference: null`,
`pursuit.first_difference: null`, and `finish.first_differences: {}`.
[Results replay log](../build/live-session/phase7-sustained-driving/pair-precision-results.log) ·
[Comparison JSON](../build/live-session/phase7-sustained-driving/pair-precision-results/comparison.json)

Batch 4A directly reuses three additional C routines via
[obstacle_math.py](../port/obstacle_math.py) (`Menu_Div16` from
[menu.c](../decomp/src/menu.c), and `Race_TestSegmentIntersection` and
`Race_ComputeHeadingAngle` from [race.c](../decomp/src/race.c)), expands
[replay_walls.py](../port/tests/replay_walls.py) across all 7 tracks and
material/edge-cancellation boundaries, and confirms 12 race functions:

- `Menu_Div16` (`0x012640`): matched 284 signed 16.16 divisions on both Clang
  and GCC inside the non-overflowing signed 16.16 range (`denom != 0`,
  `|num/denom| < 32768`).
- `Race_TestSegmentIntersection` (`0x0290a0`): matched 264 cases (58 interior
  hits) including reversed endpoints, vertical/horizontal epsilon perturbation,
  parallel/degenerate segments, and non-zero initial accumulators.
- `Race_ComputeHeadingAngle` (`0x029280`): matched 240 binary64 outputs
  bit-for-bit at `0x027f` across all quadrants, axes, signed zeros, and wrap
  boundaries on both Clang and GCC.
- `Race_CollectClearanceEdges` (`0x028b90`): matched 50 Windows edge lists
  covering all 7 track `mode=0` vertical limits (`350, 350, 200, 450, 350,
  350, 125`), `mode=1` vertical/horizontal limits (`2500`/`700`), material
  boundaries (`0, 39, 40, 99, 100, 101, 109, 110, 131, 132`), `option_a`
  (`99` vs `100`), and reversed-edge cancellation (`< 16` vs `>= 16`).
- `Race_InitTrackSegments` (`0x01b360`) and `Race_BuildRoadSequence`
  (`0x016250`): matched all 7 valid retail `.PLC`/`.MSH` tracks with maximum
  angle error `0`.
- `Race_CaptureImpactParticles` (`0x0242b0`),
  `Race_UpdateCheckpointCollisions` (`0x029a40`),
  `Race_UpdatePaletteParticleType6` (`0x030300`),
  `Race_UpdateWreckParticleType7` (`0x0307b0`),
  `Race_UpdateMovingParticleType3` (`0x02ed60`), and
  `Race_UpdateWreckParticle` (`0x032040`): matched across their differential
  replays at intercepted renderer/audio boundaries (378 pair contacts / 864
  admitted fragments / 594 voice requests; 96 debris + 90 flying updates;
  148 retail obstacles across 7 tracks and 592 hits / 740 misses / 12,994
  ticks; 28 lightning decisions / 600 ticks; 80 water wreck updates / 372
  splash meshes / 576 wheel spray cases; 801 easing samples, 82 wreck updates,
  and 80 rolling wreck updates).

[Collision math Clang](../build/live-session/race-batch4a/replay-collision-math-clang.log) ·
[Collision math GCC](../build/live-session/race-batch4a/replay-collision-math-gcc.log) ·
[Walls](../build/live-session/race-batch4a/replay-walls.log) ·
[Road](../build/live-session/race-batch4a/replay-road.log) ·
[Ground](../build/live-session/race-batch4a/replay-ground.log) ·
[Pair effects](../build/live-session/race-batch4a/replay-pair-effects.log) ·
[Fragments](../build/live-session/race-batch4a/replay-fragments.log) ·
[Checkpoints](../build/live-session/race-batch4a/replay-checkpoints.log) ·
[Obstacles](../build/live-session/race-batch4a/replay-obstacles.log) ·
[Lightning](../build/live-session/race-batch4a/replay-lightning.log) ·
[Water](../build/live-session/race-batch4a/replay-water.log) ·
[Recovery](../build/live-session/race-batch4a/replay-recovery.log) ·
[Release CTest](../build/live-session/race-batch4a/rel-ctest.log) ·
[ASan/UBSan CTest](../build/live-session/race-batch4a/san-ctest.log)

## Reachable missing functions and remaining 51-function triage

Batch 4B implements and verifies all 5 runtime-reachable functions that were
previously `missing` in [linux_inventory.py](../tools/linux_inventory.py),
reducing `missing` from 56 to **51** (`491 verified, 261 partial, 51 missing`):

- `Lisa_PrintVersion` (`0x05b4f0`): reused verbatim from
  [lisa3d.c](../decomp/src/lisa3d.c) via [lisa_scene.py](../port/lisa_scene.py);
  matched `IGN_WIN.EXE` stdout (77 bytes) and return value (`0`).
- `Mem_FatalOutOfMemory` (`0x046560`): implemented as
  `rd::fatal_out_of_memory(FILE*)` in
  [memory_pool.cpp](../port/core/src/foundation/memory_pool.cpp); matched the
  exact 43-byte message (`"Out of memory, please refer to the manual!\n"`) and
  exit code `1`.
- `Audio_CloseCD` (`0x0580a0`): added `hal::ICdAudio::close()` and
  `headless::TocCdAudio::close()` ([cd_audio.cpp](../port/backends/headless/cd_audio.cpp))
  and wired `Engine::shutdown()` to close the CD device after stopping playback.
- `Menu_DestroyPool` (`0x010920`): added `MemoryPoolSystem memory_pools` to
  `EngineContext`, creating pool `0` on menu entry and destroying it in
  `Engine::release_menu_scene()` ([models.cpp](../port/core/src/menu/models.cpp)).
- `Game_ProcessCDPrompt` (`0x0182d0`): reused `g_cdPromptStrings[6]` and
  `g_cdPromptScale[3]` verbatim from [platform.c](../decomp/src/platform.c) via
  [game_time.py](../port/game_time.py) (`rd_cd_prompt_layout`), wired into
  `Engine::process_cd_prompt()` for `main_state == 2`, and verified across all
  6 languages at `320x200` and `640x480` plus 4 input/CD state transitions
  (`idle`, `ret_nocd`, `ret_cd`, `escape`) directly against `IGN_WIN.EXE`
  `0x4182d0`.

While re-verifying startup, `SurfaceSystem::publish`
([surface_system.cpp](../port/core/src/gfx/surface_system.cpp)) was also fixed
to pass the computed frame pitch only to `hal::FrameView` without overwriting
an unlocked `ctx_primary.pitch_bytes`, restoring the **20 / 20** tick match in
[replay_startup.py](../port/tests/replay_startup.py) against
`baseline_original.ndjson`.

[Reachable missing replay](../build/live-session/reachable-missing/replay-reachable-missing.log) ·
[Startup replay](../build/live-session/reachable-missing/replay-startup.log) ·
[CD transport replay](../build/live-session/reachable-missing/replay-cd-transport.log) ·
[Menu I/O replay](../build/live-session/reachable-missing/replay-menu-io.log) ·
[Release CTest](../build/live-session/reachable-missing/rel-ctest.log) ·
[ASan/UBSan CTest](../build/live-session/reachable-missing/san-ctest.log)

### Remaining 51 `missing` functions (zero live-reachable runtime paths)

| Category | Count | Functions |
| --- | ---: | --- |
| Zero-caller / dead stubs & helpers | 25 | `Mem_RegisterSecondaryHandle`, `Audio_NoopCD`, `Audio_EjectCD`, `Menu_Noop`, `File_Rename`, `Lisa_ReturnZeroStubA`, `Lisa_ReturnZeroStubB`, `Network_GetConstantTwo`, `Gfx_UninstalledSpriteCallback1`, `Gfx_UninstalledSpriteCallback2`, `Gfx_UninstalledSpriteCallback3`, `Gfx_UninstalledSpriteCallback4`, `Gfx_AllocTrackedBytes`, `Gfx_FreePrimitiveBytes`, `Gfx_FormatPrimitiveNameList`, `Gfx_PrimitiveNameListOpNative`, `Gfx_TickNamedPrimitivePrefix`, `Gfx_CopyNamedPrimitiveByStem`, `Gfx_LegacyNamedPrimitiveOpNative`, `Gfx_ResourceReturnZero`, `Gfx_ResourceReturnVoid`, `Gfx_ResourceNoopTwoArg`, `Gfx_FindOrAllocKeyedRecord`, `ChunkInput_FreeTextures`, `Gfx_FreeTrackedBytes` |
| Offline / debug-only builders & dumps | 12 | `Menu_BuildSpatialGrid`, `Menu_PopulateSpatialGridCell`, `Menu_RegisterSpatialTreeNodes`, `Menu_EmitSpatialTreeNodeTriangles`, `Menu_DrawDebugInt`, `Menu_DrawDebugFloat`, `Menu_DrawDebugTrackRadar`, `Menu_DrawDebugRacerBars`, `Menu_DrawDebugCrosshair`, `Menu_DrawDebugPointStub`, `Menu_DumpAISplineLists`, `Gfx_BakeResourceLightmaps` |
| Win32 DirectSound / DirectPlay dialogs & callbacks | 8 | `Audio_LockDirectSoundBuffer`, `Audio_UnlockDirectSoundBuffer`, `Network_DialogCloseSession`, `Network_DialogEnableControl`, `Network_DialogFreeListItems`, `Network_DialogProviderCallback`, `Network_DialogEnumerateSessions`, `Network_DialogSessionCallback` |
| Unused / Win32-only primitive & chunk loaders | 6 | `Gfx_InstallSpriteDispatch`, `Gfx_InitPrimitiveState`, `Gfx_EnablePrimitiveControl`, `Gfx_FindKeyedRecord`, `ChunkInput_LoadResources`, `ChunkInput_ParseResourceEntries` |

## Retail audio decoders, paired mixed PCM and CD-DA FLAC (Batch 5A)

Batch 5A directly reuses `Audio_ComputeReciprocal32`,
`Audio_ConvertSampleSign` and `Audio_BuildSampleEnvelope` from
[audio.c](../decomp/src/audio.c) inside
[sound_requests.py](../port/sound_requests.py) and wires
[audio_formats.cpp](../port/core/src/formats/audio_formats.cpp) to call them
with bounds and zero-divisor guards.

The new [audio-format replay](../port/tests/replay_audio_formats.py) checks:

- `Audio_ComputeReciprocal32` (`0x458240`): matched 256 non-zero divisors
  including boundary powers of two, `0x7fffffff`, `0x80000000`, `0xfffffffe`
  and `0xffffffff` (native guards divisor `0` to return `0`).
- **All 131 retail audio sample files** (`82 .WAV`, `41 .PAT`, `8 .XI`) plus
  4 synthetic `.RW8` files (lengths 65, 256, 1,025, 4,096) matched
  `IGN_WIN.EXE`'s `Audio_LoadWavSample`, `Audio_LoadPatSample`,
  `Audio_LoadXiSample` and `Audio_LoadRawSample` **byte-for-byte** on
  `length`, `loop_start`, `loop_length`, `bits_per_sample`, `sample_rate`,
  `chunk_reciprocal`, `envelope_shift`, all 64 `envelope` bytes and every PCM
  byte.
- **Paired retail mixed-audio PCM**: 5 concurrent retail samples
  (`0_SEL.WAV`, `00_A.WAV`, `00_A.PAT`, `03_SIREN.PAT`, `00_S_ASF.XI`) matched
  `IGN_WIN.EXE` `Audio_MixPoolToOutput` (`0x465f20`) **bit-for-bit** across all
  **52,880 bytes** (22,050 Hz and 44,100 Hz, 20 ticks each, including a master
  volume change on tick 5 and voice stop on tick 10).
- **All 7 CD-DA FLAC tracks (`track02.flac..track08.flac`)**: verified
  bit-exact against `libsndfile` PCM at 44,100 Hz, non-zero resampled mixing at
  22,050 Hz, active track tracking, and `TocCdAudio::close()` cleanup.

[Audio formats replay](../build/live-session/audio-batch5a/replay-audio-formats.log) ·
[Voice pool replay](../build/live-session/audio-batch5a/replay-audio.log) ·
[Mixer replay](../build/live-session/audio-batch5a/replay-mixer.log) ·
[Requests replay](../build/live-session/audio-batch5a/replay-requests.log) ·
[Sample banks replay](../build/live-session/audio-batch5a/replay-sample-banks.log) ·
[Sound replay](../build/live-session/audio-batch5a/replay-sound.log) ·
[Release CTest](../build/live-session/audio-batch5a/rel-ctest.log) ·
[ASan/UBSan CTest](../build/live-session/audio-batch5a/san-ctest.log)

## Reciprocal unlocks, Single Race retry and multi-course Time Trial (Batch 6A)

Batch 6A extended [test_sdl.cpp](../port/tests/test_sdl.cpp) to:

- Capture settled AI `finish_position` values across the 50-frame fade-out in
  `play_championship()` before `leave_race()` calls `rd_advance_round()`, fixing
  the timing race on Pro car 2.
- Wait for `w.results.published[0]` on an advanced results-board frame before
  tapping `Y`/`N` in `live_race(single)` and `live_single_race_retry()`,
  matching the original viewport rule that skips record publication once the
  exit fade starts.
- Add `--live-single-race-retry`, `--live-time-trial-course` and
  `--check-profile-start`.

Evidence recorded under `build/live-session/phase8-full-progression/`:

- **Pro car 2 passive-AI Championship**: completed cleanly with no assertion
  failure (`game-over 2 5`, `profile 7 9`): qualified through 5 rounds
  (including 3 retries survived on round 4 with 0 credits remaining) before
  missing qualification on round 5. As previously recorded, no unlocked car
  won all 7 Pro rounds under passive AI control; all 4 tiers and promotions
  are covered differentially by `replay_awards.py` (60 Windows podium rankings
  and unlocks, 12 trophies, 6 languages), `replay_split_awards.py` (16 badge
  images, 12 trophy positions across 3 resolutions) and `replay_championship.py`
  (42 stage, score and grid updates).
- **Mirror & All-Unlocks reciprocal profile checks**: valid 1,431-byte
  `IGN_WIN.BTZ` profiles for Mirror (`tier=3`, `unlocks=(3,0)`, 10 cars) and
  All-Unlocks (`tier=3`, `unlocks=(3,1)`, 11 cars) passed both native
  `--check-profile-start` (`courses=7`, `available_cars=10/11`, `tier=3`,
  `track=5`, `car=9/10`) and original Windows `IGN_WIN.EXE`
  `capture_tier.py --start-only` (`track=5`, `tier=3`, `round=0`,
  `timer_p2=-1`, `car_steps=9/10`, `unlocks=(3,0)/(3,1)`).
- **Single Race retry & relaunch**: Canada Single Race completed race 1
  (`141.696`, place 1), retried with `Y` (`fade1=50`, valid shuffled grid
  permutation matching `saved_settings().driver_order`), completed race 2
  (`147.488`, place 1), exited with `N` (`fade2=50`), and reloaded both sorted
  top-5 record tables after engine relaunch (`race_top=141.696`,
  `lap_top=45.983999999999995`).
- **Multi-course Time Trial at 640×480 and 800×600**: Austria
  (`track=4`, `640x480`, `175.296s`, `302412`-byte `.GST`, `fade=50`) and
  Tokyo Bullet (`track=6`, `800x600`, `174.688s`, `302412`-byte `.GST`,
  `fade=50`) both reloaded byte-for-byte as moving ghost opponents
  (`captured=129`, `ghost_match=exact`).
- **Regression replays & CTest**: `replay_single_race.py` (`place=1`,
  `total=142.496`, `fade_updates=50`), `replay_save_trial.py` (12 cases),
  `replay_results_retry.py` (`y` and `n` solo Pursue captures), Clang Release
  CTest (17/17) and Clang ASan/UBSan CTest (17/17).

[Pro car 2](../build/live-session/phase8-full-progression/native-pro-car2.log) ·
[Native profiles](../build/live-session/phase8-full-progression/profiles-prepared.log) ·
[Windows Mirror start](../build/live-session/phase8-full-progression/windows-mirror-start.log) ·
[Windows All-Unlocks start](../build/live-session/phase8-full-progression/windows-all-unlocks-start.log) ·
[Single Race retry](../build/live-session/phase8-full-progression/single-race-retry.log) ·
[Multi-course Time Trial](../build/live-session/phase8-full-progression/multi-course-time-trial.log) ·
[Awards replay](../build/live-session/phase8-full-progression/replay_awards.log) ·
[Split awards replay](../build/live-session/phase8-full-progression/replay_split_awards.log) ·
[Championship replay](../build/live-session/phase8-full-progression/replay_championship.log) ·
[Single Race replay](../build/live-session/phase8-full-progression/replay_single_race.log) ·
[Save trial replay](../build/live-session/phase8-full-progression/replay_save_trial.log) ·
[Results retry Y](../build/live-session/phase8-full-progression/replay_results_retry-y.log) ·
[Results retry N](../build/live-session/phase8-full-progression/replay_results_retry-n.log) ·
[Release CTest](../build/live-session/phase8-full-progression/ctest-clang-rel.log) ·
[ASan/UBSan CTest](../build/live-session/phase8-full-progression/ctest-clang-san.log)

## Multiplayer, native SDL devices, compiler sweep and Phase 7-8 closure (Batch 6B)

Batch 6B executed the remaining Phase 8 integration, device, multiplayer and
multi-compiler checks under `build/live-session/phase8-closure/`:

- **Sustained TCP multiplayer**:
  - `replay_network_sdl.py`: two native SDL windows hosted and joined a six-car
    race over TCP (`port 52673`); host returned cleanly to the menu on
    disconnect.
  - `replay_lobby.py`: rejected 12 invalid client messages; paired engines
    exchanged race state, restarted and processed a client quit; matched 181
    Windows lobby exchanges including packet bytes and packed settings.
- **Native SDL Xwayland display, focus, scaling, fullscreen and media**:
  - `replay_presentation.py`: matched `320×200`, `640×480` and `800×600`
    paused frames at six window sizes and across fullscreen.
  - `replay_focus.py`: language menu, race and pause menu stopped dispatching
    frames on focus loss and resumed on focus gain.
  - `replay_sdl_flags.py`: both `software` and `opengl` renderers matched all
    four Windows flag selections at five window sizes.
  - `replay_sdl_pause.py`: checked Spanish pause and both prompts over
    `640×480` and `800×600` race scenes, plus `800×600` paused frames at six
    window sizes and across fullscreen.
  - `replay_sdl_media.py`: verified startup without music, disc insertion,
    removal, recovery, close and relaunch.
  - `replay_video_modes.py`: matched four Windows viewport layouts across
    `640×480` split, `800×600` solo and `800×600` split.
- **Joystick / controller paths** (via SDL virtual joystick — no physical
  gamepad attached on this host):
  - `replay_joystick.py`: 672 Windows joystick samples matched.
  - `replay_menu_joystick.py`: 2,352 Windows menu joystick polls matched.
  - `replay_race_joystick.py`: 2,116 Windows pause and championship joystick
    polls matched, plus live controller navigation, CD mode, resume, credit
    retry and quit.
- **3-compiler CTest sweep (17 / 17 each)**:
  - Clang Release (`-DRD_BUILD_SDL3=ON -DRD_ENABLE_SANITIZERS=OFF`): **17/17**
    in `1.71s`.
  - Clang ASan/UBSan (`-DRD_BUILD_SDL3=ON -DRD_ENABLE_SANITIZERS=ON`): **17/17**
    in `5.49s`.
  - GCC Release (`-DRD_BUILD_SDL3=ON -DRD_ENABLE_SANITIZERS=OFF`): **17/17**
    in `1.97s`.
- **Final inventory (`tools/linux_inventory.py`)**:
  **803 functions: 498 verified, 254 partial, 51 missing** (zero
  live-reachable missing functions; all 51 remaining `missing` are audited dead
  stubs, offline/debug builders & dumps, Win32 DirectSound/DirectPlay dialogs &
  callbacks, or unused primitive/chunk loaders).

### Known scope limits (documented honestly)

- **Passive-AI Pro Championship**: no unlocked car won all 7 Pro rounds under
  passive AI control (Pro car 2 reached `game-over 2 5` with no crashes). All 4
  tiers, promotions and unlock transitions are verified differentially by
  `replay_awards.py` (60 cases), `replay_split_awards.py` (16 badges, 12
  trophies), `replay_championship.py` (42 updates), and reciprocal native <->
  Windows Mirror (`tier=3`, `unlocks=(3,0)`, 10 cars) and All-Unlocks
  (`tier=3`, `unlocks=(3,1)`, 11 cars) start-to-green verification.
- **Hardware devices**: display, focus, fullscreen and controller checks ran
  under Xwayland and SDL virtual joysticks; physical monitors, speakers and
  physical gamepads were not attached in this headless automation session.
- **Remaining 254 `partial` functions**: each has a working native Linux
  equivalent in `port/` with documented partial differential scope (for example,
  Win32-specific error/pool paths, debug overlays or unexercised edge branches).
- **Phase 9 (ARM64)**: deferred per project scope.

[Network SDL](../build/live-session/phase8-closure/replay_network_sdl.log) ·
[Lobby](../build/live-session/phase8-closure/replay_lobby.log) ·
[Presentation](../build/live-session/phase8-closure/replay_presentation.log) ·
[Focus](../build/live-session/phase8-closure/replay_focus.log) ·
[SDL flags](../build/live-session/phase8-closure/replay_sdl_flags.log) ·
[SDL pause](../build/live-session/phase8-closure/replay_sdl_pause.log) ·
[SDL media](../build/live-session/phase8-closure/replay_sdl_media.log) ·
[Video modes](../build/live-session/phase8-closure/replay_video_modes.log) ·
[Joystick](../build/live-session/phase8-closure/replay_joystick.log) ·
[Menu joystick](../build/live-session/phase8-closure/replay_menu_joystick.log) ·
[Race joystick](../build/live-session/phase8-closure/replay_race_joystick.log) ·
[Inventory TSV](../build/live-session/phase8-closure/linux_inventory.tsv) ·
[Clang Release CTest](../build/live-session/phase8-closure/ctest-clang-rel.log) ·
[Clang ASan/UBSan CTest](../build/live-session/phase8-closure/ctest-clang-san.log) ·
[GCC Release CTest](../build/live-session/phase8-closure/ctest-gcc-rel.log)

## Portable software 80-bit extended precision (`SoftExt80`, Phase 7)

See [soft_ext80.md](soft_ext80.md) for the full technical architecture, migrated
file list, and build/audit commands. Summary of verified results:

To prepare for ARM64 (`aarch64`) and eliminate hardware x87 dependencies on
extended-precision math paths, `port/` now includes a self-contained,
zero-dependency IEEE-754 binary80 implementation
([ext80.hpp](../port/core/include/rd/core/math/ext80.hpp),
[ext80.cpp](../port/core/src/math/ext80.cpp)) wired through
[x87_trig.h](../port/core/include/rd/core/math/x87_trig.h):

- **Selection**: `RD_USE_SOFT_EXT80` auto-defaults to `0` (hardware x87) on
  x86/x86-64 and `1` (software `SoftExt80`) on ARM/non-x86. On `x86_64`, opt in
  explicitly with `-DRD_SOFT_EXT80=ON` (CMake) or `--soft-ext80` (Ninja), which
  compiles the 19 `RD_EXT80_UNITS` generated translation units as C++20 with
  `-DRD_USE_SOFT_EXT80=1`.
- **Precision**: `ext80.cpp` delivers **0 ULP** on conversions, add/sub/mul/div,
  sqrt, floor, ceil, and comparisons against hardware x87 `long double`.
  Transcendentals (`sin`/`cos`/`tan`/`atan`/`atan2`/`asin`) run in `Q3.124`
  fixed-point with Intel's exact 66-bit `pi/2` range reduction for `|x| > 1.25`
  (keeping unrounded `Q3.124` `r` and single-rounding `div_q124_to_ext80` for
  `tan`), direct polynomial evaluation for `|x| <= 1.25`, and factored
  `(1 - |x|) * (1 + |x|)` in `ext80_asin` to match both glibc `asinl` and
  VC4.2 x87 on exact wave boundaries (`320×200 p=13` `shift=24` and
  `640×480 p=5` `shift=32`). `rd_ext80_tests` reports max ULP (64-bit
  significand) of **`sin=1 cos=1 tan=1 atan=1 atan2=1 asin=1`**.
- **4-config CTest sweep (18 / 18 each)**:
  - Clang Release (`RD_SOFT_EXT80=OFF`): **18/18** in `1.67s`.
  - Clang Release (`RD_SOFT_EXT80=ON`): **18/18** in `2.34s`.
  - Clang ASan/UBSan (`RD_SOFT_EXT80=ON`): **18/18** in `5.99s`.
  - GCC Release (`RD_SOFT_EXT80=ON`): **18/18** in `2.53s`.
- **Zero-leak & zero-x87 audits (`clang-rel-soft`)**: **0** matches for
  `long double`/`*L`/`*l` in generated `.c` files and **0** matches for x87
  instructions (`fsin`, `fcos`, `fptan`, `fpatan`, `fsqrt`, `fldt`, `fstpt`,
  `faddp`, `fmulp`, `fdivp`, `fsubp`, `fild`, `fistp`) in `librd_core.a`.
- **Regression replays (`port/build-san --soft-ext80`)**: **9/9 PASS** —
  `replay_collision_math`, `replay_walls` (480), `replay_road` (all 7 tracks,
  max angle error 0), `replay_save_trial` (12), `replay_wave` (324,000 gradient
  bytes, 141 menu transitions, 306 race wave frames), `replay_recovery`
  (801+82+80), `replay_weather` (32,340+72+256+252), `replay_single_race`, and
  `replay_awards` (60).
- **Live Windows-vs-Linux Canada Pursue (`RD_SOFT_EXT80=ON`)**:
  - `mode-pursue-CANADA-45sec` (`1,808` frames, `45.052s`): **`1,378 / 1,378`
    exact AI decisions**, `first_step: null`, `first_position: null`
    (`largest_position_offset: 7.034e-5`), `camera.first_difference: null`,
    `pursuit.first_difference: null`.
  - `mode-pursue-CANADA-results-pixels` (`2,878` frames, `75.029s`):
    **`2,534 / 2,878` exact indexed frames** (`first_difference` frame `2,534`
    at `65.425s`, 56 pixels), `first_step: null`, `speedometer.first_difference:
    null`, `pursuit.first_difference: null`, `finish.first_differences: {}`,
    `first_position` frame `1,379` racer 5 (`dist=1.018e-4`,
    `largest_position_offset: 619.30`, `camera.first_difference` frame `2,723`,
    `same_results_page: 105/449`). Note: hardware x87 remains the default on
    `x86_64` (2,878/2,878 exact indexed frames on this capture) while
    `SoftExt80` eliminates the remaining 1-ULP gap between `x86_64` and future
    `aarch64` builds.
- **ARM64 toolchain note**: `aarch64` cross-compilation was not run on this host
  because no `aarch64` compiler or `qemu-aarch64` is installed; `x86_64`
  `-DRD_SOFT_EXT80=ON` exercises the identical zero-x87 software codepath.

[Clang HW CTest](../build/live-session/phase7-soft-ext80/ctest-clang-rel-hw.log) ·
[Clang Soft CTest](../build/live-session/phase7-soft-ext80/ctest-clang-rel-soft.log) ·
[Clang ASan/UBSan Soft CTest](../build/live-session/phase7-soft-ext80/ctest-clang-san-soft.log) ·
[GCC Soft CTest](../build/live-session/phase7-soft-ext80/ctest-gcc-rel-soft.log) ·
[Leak audit](../build/live-session/phase7-soft-ext80/generated-leak-audit.log) ·
[x87 audit](../build/live-session/phase7-soft-ext80/x87-audit-soft-broad.log) ·
[Wave replay](../build/live-session/phase7-soft-ext80/replay_wave.log) ·
[45s Pursue Soft](../build/live-session/phase7-soft-ext80/pursue-45s-soft.log) ·
[Results Pursue Soft](../build/live-session/phase7-soft-ext80/pursue-results-soft.log)
