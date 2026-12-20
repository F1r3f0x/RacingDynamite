# Windows menu model and scene pipeline

The current handler selector has a complete pinned-VC4.2 C implementation.
See [its reviewed arithmetic, dispatch ordering and native caller limits](../ports/lisa-scene-handler-selection.md).
Earlier scene reconstruction and matching reports below remain historical evidence.

> Byte-matching depth/phase update (2026-11-06): [current x87 source recovery](windows_lisa_vc42_depth_blend.md) preserves the original spill and live-register boundaries. The full LISA unit is still blocked by its precision guard; older component results below are historical and do not certify this source.

The source of truth is `Ignition/Ignition/IGN_WIN.EXE`, preferred image base
`0x00400000`, SHA-256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Addresses below are RVAs; add the preferred base for original VAs.

The current implementation joins menu model placement (`0xC5A0`) to the scene
root (`0x466D0`), camera orientation (`0x48990`), camera/object transforms
(`0x49E70`, `0x4A900`), polygon dispatch selection (`0x4B480`), textured polygon
packet generation (`0x4BB90`), and visible submesh iteration (`0x4C1F0`).
Production ownership remains `menu.c` and `lisa3d.c`. The camera initializer
`0x468D0` uses the same 168-byte camera layout, with union-backed angle words;
scene objects reuse the independently verified 42-byte spatial object layout.

## Current component evidence

The private build at `build/workflow/scene-production-menu2` compiles complete
production menu and Lisa translation units. `verify_menu.build_validation_dll`
accepts `real_scene=True` to remove the corresponding focused boundaries and
link the real scene bodies and CRT random implementation. Remaining panorama,
visibility and polygon handlers are explicit nonreturning fixture boundaries.
The weak raster context fixture used by Lisa-only builds resolves to the real
menu-owned context in this combined build.

`scene-probe.py` passed 288 original/production comparisons through the actual
scene, camera/object transforms, submesh iterator, selector, packet producer and
6,000-bucket drain. It compares mapped state, full fixture RAM, ordered writes,
callee-saved registers and cdecl stack behavior. Geometry, textures and trig
input tables are synthetic. `alias-probe.py` passed the same 288 cases with the
draw-command buffer sharing vertex storage, as in engine initialization.
Neither collection enters the unresolved children.

`root-probe.py` passed 192 scene-root comparisons, including child mutations,
ordered mapped accesses and memory-touch fault cases. Its four rendering children
are modeled; the CRT random stream executes. This establishes the root contract
separately from the actual-child integration cases above.

Build and probe logs are retained as
`build/workflow/resume-20261103-scene-menu-{build2,chain1,alias1,root1}.log`.
The first build failed because the private menu builder and import-library
builder used different output directories; the corrected invocation sets both.
No production behavior or assertions were changed to resolve that fixture issue.
Input source copies and hashes are retained beside the private artifacts.

## Remaining work and limits

The menu model caller comparison passed 532 cases using actual production
spatial, scene and camera bodies; transform, submesh and raster calls remain
modeled in this collection. Separately, 32 scene-produced packet cases passed
through original and same-build production rasterizers, with matching nonzero
framebuffer changes. These are component comparisons with synthetic inputs.

The registered contract is `uv run python tools/verify_lisa_scene_pipeline.py
--record`. It rebuilds complete production modules, authenticates all eight original
extents and24 initialized dispatch pointers, and runs all fourteen collections.
The fresh registered run passed (scene-contract1.log,2026-11-03). It records
compilation and differential emulation separately; full workflow completion and
its exported snapshot are required before committing. Earlier focused proofs are
retained as diagnostics, not substituted for the fresh contract.

Signed-byte opcode dispatch remains unbounded, matching the original operation.
Physical aliases outside the 24-entry initialized table have not been certified.
Panorama (`0x4A3D0`), visibility (`0x48E70`) and other polygon producers remain
unreconstructed dependencies. The frame caller (`0x9FB0`) also remains pending.
No native interactive menus, playable executable, audio/music integration or
representative race acceptance is established by these DLL comparisons.

## Recovered routines and data contracts

| RVA | Preferred VA | Bytes | Production entry and verified behavior |
| --- | --- | ---: | --- |
| `0xC5A0` | `0x0040C5A0` | 370 | `Menu_DrawCarModel`: cdecl, six stack words including a double. Searches eleven 20-byte placements, defaults to slot zero, positions the camera, wraps rotation once, updates the spatial object, binds one visible object and executes scene/raster calls. |
| `0x466D0` | `0x004466D0` | 502 | `Lisa_RenderScene`: cdecl, no arguments, returns draw-command pointer. Reads camera options between children, derives fixed clip bounds, drains 6,000 linked depth buckets and performs the original optional random memory touches. |
| `0x48990` | `0x00448990` | 657 | `Lisa_UpdateCameraOrientation`: cdecl, no arguments, integer return. Target-to-camera orientation with original float spills and ordered angle-word stores; inherited backdrop interpretation was incorrect. |
| `0x49E70` | `0x00449E70` | 1,366 | `Lisa_TransformVertices`: cdecl, no arguments. Builds camera matrices and projects visible objects; calls the object transform for rotated objects and the unresolved panorama path above the original projection threshold. |
| `0x4A900` | `0x0044A900` | 1,300 | `Lisa_TransformObjectVertices`: cdecl, five words (three coordinates, spatial object, mesh). Preserves signed 16-bit angle handling, original normalization and trig indexes, coefficient conversion, fixed-point wrapping and vertex store order. |
| `0x4B480` | `0x0044B480` | 213 | `Lisa_SelectScenePolygonHandlers`: cdecl, no arguments. Mutates dispatch slots based on camera/material modes, including two ordered writes to slot 17 in the verified reset branch. |
| `0x4BB90` | `0x0044BB90` | 1,625 | `Lisa_EmitTexturedPolygonBatch`: cdecl, no arguments. Reads 44-byte polygons; clips, tests winding, chooses mip/depth, and emits 36-byte opcode-17 or 68-byte opcode-20 packets. Reads the next polygon opcode before checking remaining count. |
| `0x4C1F0` | `0x0044C1F0` | 239 | `Lisa_RenderVisibleSubmeshes`: cdecl, no arguments, integer return. Selects handlers, iterates 8-byte mesh/vertex bindings, installs object/texture/packet scratch state and dispatches through signed-byte opcodes. |

The initialized polygon dispatch array begins at VA `0x0049C8E0` and contains
24 relocated pointers. The camera remains 168 bytes: transformed count at
`+0x5C`, visible count at `+0x60`, command counts at `+0x68/+0x6C`, target position
at `+0x70` and target roll at `+0x7C`. Camera angles occupy three eight-byte unions
at `+0x18`; word stores and double reads share the same storage. Spatial objects
are 42 bytes, with signed angle views at `+0x18/+0x1A/+0x1C` and material at `+0x1E`.
The object descriptor used by the menu is a separate 32-byte structure.

Translation and camera matrices reside at original VAs `0x004CDC60` and
`0x004CDCE8`. Origins at `0x0050DDC8`, `0x0050DDE0`, `0x0050DE04` are separate
cells, not a contiguous vector. Producer scratch aliases and zero initializer
checks are retained in `build/workflow/scene-polygon-production-aliases.json`,
`resume-20261103-scene-transform-initializers.json` and
`resume-20261103-scene-polygon-initializers.json` in that workflow directory.

Local Ghidra identity/analysis evidence includes the retained
`resume-20261103-transform-children-identity1.json`,
`resume-20261103-menu-object-transform-ghidra.json`,
`resume-20261102-menu-camera-transform-ghidra.json` and
`resume-20261102-scene-opcode-table-identity.json` under `build/workflow/`.
These used the separate Windows analysis project. Raw decompiler output is not
part of the reconstructed source or committed evidence. Routine byte hashes are
explicit constants in the verifier; each fresh run authenticates all eight.


Registered collection counts: orientation570; object transform432; camera
transform624 and nonpositive zoom432; polygon486, geometry720 and lookahead
fault6; selector396; submeshes288; scene288 and shared-buffer scene288; root192;
model532; raster consumer32. These counts describe separate component/caller
collections and are not unique game scenarios. Full completion now includes141
contracts. Remaining visibility reconstruction also requires matrix RVA4B340.


The first full scene renewal reached the raster-bridge fixture and failed its
discarded-boundary assertion (run `491553142e864469bf59b2b4b3360a74`).
The whole GCC Lisa object retains scene references; the bridge builder had
incorrectly supplied those names, including `Crt_Random`, from its disposable
menu/race boundary object. It now resolves scene dependencies through the shared
archive, with the actual reconstructed RNG and explicit nonreturning scene
boundaries. The original assertion still requires every menu/race fixture
boundary to disappear. Additional map checks require each scene symbol to have
exactly one definition in its expected archive member. This does not execute or
certify unknown scene children. Raster cases, import identities, native probes
and their assertions remain unchanged.

The resource and script native fixtures also link the whole GCC Lisa object.
A focused resource link reproduced their unavailable-boundary failure before
the next full run reached it. Both now supply the same explicit scene dependency
objects and actual RNG through the shared builder. The generic loaded-module
builder and its assertion that every automatically generated unavailable boundary
is discarded remain unchanged. Scene dependency compilation commands are retained
in the native reports. Unknown scene children remain nonreturning and outside
the resource/script execution scope.


Review of the normal camera transform found that GCC combined its separate
trigonometric operations into three `fsincos` instructions. Infinite yaw produced
different public matrices from the original separate `fcos`/`fsin` sequence.
Volatile extended-precision angle temporaries preserve those separate operations;
the candidate emits three `fcos` and three `fsin` instructions. The registered
camera collection retains its 432 cases and adds 192 nonfinite/large-angle cases,
covering each axis, six control-word settings, empty/populated meshes and rotated
objects. Full RAM, matrices, ordered output writes and returned ABI are compared;
private x87 status remains outside this contract. Isolated evidence is retained in
`build/workflow/normal-transform-nonfinite1` (failure),
`normal-transform-nonfinite2` (96 passing infinity cases), and
`normal-transform-edges3` (624 passing pairs). Full run
`31eedf628abd4ac196cf3620dcea1423` was intentionally interrupted before changing
its inputs; it is not a completed proof. Production validation must be renewed.

## Complete native transform schedules

Identity-first Ghidra reads agree with the complete original PE extents
at RVAs `0x49E70`, `0x4A3D0`, `0x4A900` and `0x4AE20`. The scene
calls the perspective camera transform at VA `0x446738`. On its early
branch, the perspective transform calls the panorama transform from VA
`0x449EB4`. Perspective and
panorama call their respective object transforms at VAs `0x44A272`
and `0x44A7A3`. These paths retain the measured signed angle wraps,
ordered global publications, x87 spill precision, clipping paths and
integer projection divides. The earlier C schedules differed in all
four complete compiled extents.

The translated matrix at VA `0x4CDC60` uses nine DWORDs. The three
origin cells retain separate operands at VAs `0x50DDC8`, `0x50DDE0`
and `0x50DE04`. Projection depth at `0x50DDFC` and screen offsets at
`0x4CDBBC` and `0x4CDBE8` retain their own relocated loads and stores. The seven symbols bind to
their original positions in the authenticated writable zero-fill region.
The angle scale and four projection scales form a 40-byte read-only
span at `0x47AE68`. The visibility matrix shares the original angle
cell with both camera transforms. The gate checks each compiled
definition, the original values and the complete numeric consumers.

The camera frames reserve 52 local bytes and have 33-byte and 27-byte
prologues. The two object frames reserve 92 bytes and have 17-byte
prologues. All save EBX, ESI, EDI and EBP. The verified FPO rows encode
those boundaries and the original argument counts. Production binds
the rows in the linker copy of the complete LISA object.


## Scene dispatch and draw-command collection

Ghidra program identity and complete PE extents agree for the scene
renderer (RVA `0x466D0`, 502 bytes), polygon handler selection (RVA
`0x4B480`, 213 bytes), and visible-submesh iteration (RVA `0x4C1F0`,
239 bytes). The viewport caller invokes the renderer at VAs `0x437B41`
and `0x437DB0`. The menu caller invokes it at VA `0x40C6F9`. The scene
pass calls the submesh iterator at VA `0x446749`, and the iterator calls
handler selection at VA `0x44C1F9`.

The prior complete C build emitted 403, 185 and 240 bytes, respectively.
The symbolic x86 schedules retain the three handler-selection returns, the
two independent dispatch-slot writes, the unchecked signed polygon opcode,
and the original command-cursor stores. The scene renderer visits depth
buckets from 5999 to zero, appends each chain in traversal order and clears
the bucket. Its two memory-sampling paths retain the original random-call
and signed-division order.

The calls and indexed data operands bind to existing source symbols. The
clip-bound reads are fields at offsets 16 through 28 of the raster context.
Dispatch destinations 17 and 21 use the existing 24-entry writable table.
Each memory sample reads the pointer and span fields of the existing
eight-byte region record. The 22-byte scene prologue and seven-byte submesh
prologue each save four nonvolatile registers. The submesh frame uses four
local bytes. Handler selection has no stack frame. The production gate
checks these original FPO records and their complete compiled bodies.

## Camera orientation and visibility culling

The authenticated Ghidra program and PE image agree for the complete
camera-orientation body at RVA `0x48990` (657 bytes), visible-object
collector at `0x48E70` (1,531 bytes), and culling body at `0x49470`
(2,557 bytes). The scene renderer calls the first two at VAs `0x446716`
and `0x446727`. Ghidra reports no cross-references to the separate
culling entry. Its original body, relocations, and FPO row establish
the comparison scope.

The C candidates differ in complete extent. The symbolic x86 bodies
retain the live x87 values across float-to-integer conversions, the
original quadrant branches and scattered camera writes, the two grid
walks, and the original clip-normal precision. Orientation reads four
adjacent binary64 values at VA `0x47AE20`. The culling calibration at VA
`0x47AE40` is shared with the grid collectors. The culling body reads
the normal scale at offset 36 as binary32 and its other referenced
members as binary64. The clip-normal scratch at VA `0x4CDCA0` and
the camera matrix at VA `0x4CDCE8` retain their shared writable backing.

All three prologues span 13 bytes and save four nonvolatile registers.
Their stack-local sizes are 8, 100, and 112 bytes, respectively. The
orientation epilogue writes the x87 roll result between register restores.
The production verifier checks those boundaries and the complete
compiled instructions before binding the original-shaped FPO rows.

## Linked scene entry alignment

Two ranges contain only complete matching functions and original 16-byte
entry boundaries. The first runs from the scene renderer at RVA
`0x466D0` through the mipmap generator at `0x47280`. It has 12
entries and 64 bytes of inter-function padding. The second runs from the
2-by-2 texture filter at `0x47FB0` through the polygon dispatch fallback at
`0x4B560`. It has 18 entries and 138 bytes of padding. Every original
gap is filled with INT3, including the single-byte gap before
`0x4B330`. The original visibility helper at `0x47150` has its own
source owner and shares the first range.

The pinned compiler selects byte alignment for some matched COMDATs
when the inline assembly requires size optimization. The link copies
restore 16-byte entry alignment through COFF section flags. This
preserves every instruction, relocation, and function extent. LINK
generates the INT3 padding. The gate compares the complete compiled
bodies with the authenticated image, then verifies each linked entry
and all linked gap bytes. Both groups retain independent absolute
placement, which remains a separate part of the executable comparison.

## Texture span table and joined scene range

The complete 2,377-byte span table producer at RVA `0x475C0` matches the
authenticated original. The call at VA `0x4475A9` passes five argument
words from the mipmap generator. The native frame reserves 196 local
bytes and saves four nonvolatile registers in a 10-byte prologue.
Production checks the compiler and original frame records.

The pinned C candidate differed in extent and ordering. The symbolic
x86 implementation preserves the cache clear order, the four strip
allocations and their publication, the 64 KiB address rounding, and the
indexed palette reads and cached row stores. The original increments the
memory-touch word count before writing the region. The two displaced
operands use the existing region array with addends -8 and -4, preserving
the native calculation from the already incremented count.

The span producer and two existing palette functions at RVAs `0x47F10`
and `0x47F40` join the earlier ranges. The verifier now checks a single
20,123-byte span starting at RVA `0x466D0`, with 33 matching entries and
233 bytes of original padding across three existing source owners.
The linked start RVA still differs from the original.

## Source-built car preview camera

The pinned VC++ 4.2 complete menu owner previously emitted 450 bytes for
Menu_DrawCarModel. The symbolic schedule compares all 370 original bytes
after relocation, including both calls to the native floating-point
conversion helper and the final raster call. The original FPO fields
are `(370, 1, 6, 788)`. Ghidra records nine direct call sites from
`0x40abd3` through `0x40af39`. The authenticated extent inventory places
them in Menu_DrawPageFrame.

The three binary64 coefficients at VA `0x479288` are 240.0, 1000.0, and
-460.0. Native operands at `0x40c634`, `0x40c656`, `0x40c661`, and
`0x40c675` identify their exact offsets, including the shared addition.
The C initializer supplies all 24 read-only bytes without pointer
relocations. The original frame check and production link verify the
complete coefficient span and corresponding code. Linked layout checks
now join lap formatting to the lobby through the car preview, script
frame, settings, scene, and texture and shade loaders. The raster wrapper
and script frame are directly adjacent. Absolute placement remains open.

The pinned compiler renumbers eight private binary64 references. Their
original address bindings are retained.

| VC++ 4.2 symbol | Original VA |
| --- | --- |
| `$T28081` | `0x479110` |
| `$T28083` | `0x479128` |
| `$T28082` | `0x479140` |
| `$T28251` | `0x479278` |
| `$T28253` | `0x479280` |
| `$T28201` | `0x4793a8` |
| `$T28202` | `0x4793c0` |
| `$T28119` | `0x479200` |


## Current car model C behavior

The assembly-free `Menu_DrawCarModel` port is now reviewed through
[the car-draw contract and limits](../ports/menu-car-draw.md). This supersedes
the historical symbolic schedule for that function. It retains the original
coefficient bytes, masked x87 conversion behavior, one signed angle correction,
live root reloads and spatial/scene/raster call order. The native frame CALL
control uses the real three game children with scene passes disabled and an
empty command list; it does not establish the full frame or scene pipeline,
rendered pixels, audio or whole-game fidelity. Those dependencies retain their
separate open/accepted dispositions in `python tools/port_status.py`.

## Pure C scene and object transforms (`0x4a900`, `0x4ae20`, `0x49e70`, `0x4a3d0`)

Replaced all four naked assembly scene/object transform functions in
`decomp/src/lisa3d.c` with pure assembly-free C under pinned VC4.2 `/TC` via
two shared static helpers (`Lisa_TransformObjectVerticesCore` and
`Lisa_TransformVerticesCore`), reducing `lisa3d.c` by 1,297 net lines with zero
warnings and zero compiler constant temporaries.

Preserved behaviors:
- Signed 16-bit angle wrapping into `[0, 3600]`, exact Euler rotation matrix
  multiplication using `g_lisaCosineBacking`/`g_lisaSineBacking` (object) and
  `cos`/`sin` (`fcos`/`fsin`, camera).
- Fractional camera-origin transform via `g_lisaSceneScale4096` and `/ 4096`.
- Unrotated object `ry - vy` negation quirk, rotated object child dispatch,
  `g_lisaSceneOrientationMask`, `scale_x > 300` delegation to panorama mode,
  `g_lisaSceneScale256` + 4x X/Y projection in panorama mode, depth clamping,
  and `g_lisaVisibleSubmeshes` / `g_lisaVertexStorage` updates.

Verified against `build/production-link/0d66f2539ea641e5bba98710fdff560c/result.json`:
- `lisa-transform-obj-v1` (`0x4a900`): 5/5 passed, 4/5 mut, native `0` / `86`.
  Evidence: `build/lisa-transform-obj/be984ec277144efc81bcf3aa0fa4f8d3/result.json`.
- `lisa-transform-obj-pano-v1` (`0x4ae20`): 5/5 passed, 4/5 mut, native `0` / `86`.
  Evidence: `build/lisa-transform-obj-pano/dc1d0208330c47c6a49fa36553350091/result.json`.
- `lisa-transform-verts-v1` (`0x49e70`): 4/4 passed, 4/4 mut, native `0` / `86`.
  Evidence: `build/lisa-transform-verts/5cd0847aadce4af3bcf36a3d7ad35dec/result.json`.
- `lisa-transform-verts-pano-v1` (`0x4a3d0`): 4/4 passed, 4/4 mut, native `0` / `86`.
  Evidence: `build/lisa-transform-verts-pano/ab45c03d644d4b1a87dd6fc67089c2bf/result.json`.

Exclusions: non-finite angles, unmasked FP exceptions, and end-to-end gameplay.
