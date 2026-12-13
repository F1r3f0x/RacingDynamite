# Windows scene visibility and panorama projection

The source is standard Windows `IGN_WIN.EXE`, SHA-256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`,
preferred image base `0x00400000`. Addresses below are RVAs unless labeled VA.
Local Ghidra identity was renewed in
`build/workflow/resume-20261103-visibility-production-identity1.json`; analysis
used the separate project copy with changes discarded. Earlier independent
instruction, initializer and original-execution evidence remains under
`build/workflow/visibility-*` and `build/workflow/panorama-*`.

| RVA | Preferred VA | Bytes | Production entry |
| --- | --- | ---: | --- |
| `0x48E70` | `0x00448E70` | 1531 | `Lisa_CollectVisibleObjects`, cdecl, no arguments, returns zero |
| `0x4B340` | `0x0044B340` | 294 | `Lisa_BuildVisibilityMatrix`, cdecl, output pointer to nine signed DWORDs |
| `0x4A3D0` | `0x0044A3D0` | 1318 | `Lisa_TransformVerticesPanorama`, cdecl, no arguments, returns zero |
| `0x4AE20` | `0x0044AE20` | 1295 | `Lisa_TransformObjectVerticesPanorama`, cdecl, three coordinates, spatial object and mesh pointers |

All four routines belong to the existing Lisa module; original translation-unit
names remain unknown. The scene root invokes actual visibility, and the camera
transform's original projection threshold invokes actual panorama projection.
The isolated candidate wrapper at48E70 was removed: the production scene calls
the recovered routine directly. The four new bodies were transplanted into the
current module, preserving the previously validated separate-trig fix at49E70.

## Data, order and original quirks

Visibility uses the existing168-byte camera,42-byte spatial objects, spatial grid,
visible-object array and clip cells. Its region filter is the existing original
BSS location VA63C5D8, now Lisa-owned. Mutable tables at VA499FA0 and49A058
contain46 and2592 DWORDs respectively. The contract compares every initialized
byte against the original; these are data tables, not invented lookup interfaces.

Square-grid and angle/template traversal preserve signed truncation, wrapping
address arithmetic, self-pointer checks, region/tag filtering and linked objects.
A collected head publishes the count before its visible pointer; linked children
publish their pointer before the count. The collected count is stored at camera
+64 before compacting visible objects in place. The original horizontal clip
condition uses OR and is retained. Vertical comparisons are strict. Grid bounds,
cycles and invalid divisors are not repaired or silently clipped.

The matrix routine computes its nine fixed-point coefficients with the original
extended intermediates, binary64 spills, separate sine/cosine operations and
low-DWORD signed64 conversion behavior. Output may alias camera angle storage;
ordered accesses and full mapped memory are compared.

Panorama uses256 rather than1024 projection scaling and multiplies divided screen
coordinates by four. Its matrix spill/order differences and rotated-object term
order are preserved, rather than assuming that changing one scale constant in
the normal transform is equivalent. Both paths share the existing matrices,
separate origin cells, visible submesh bindings, transformed vertices and scratch.

## Validation contract

`uv run python tools/verify_lisa_scene_visibility.py --record` rebuilds the full
production Lisa/menu modules, authenticates all four extents and both tables,
and runs twelve independently retained collections:

- Matrix888 pairs, including twelve precision/rounding settings, nonfinite and
  large angles, output/camera aliases, ordered accesses, memory and ABI.
- Visibility1152 ordinary and576 nonfinite cases,144 multi-cell/template cases,
  84 faults/grid aliases and24 camera/count aliases. Actual matrix child executes.
- Panorama object432 and camera432 pairs,384 expanded projection/angle pairs,
  and384 actual normal-transform-to-panorama caller pairs.
- Actual visibility-to-scene/polygon chain288 pairs and64 scene-to-raster pairs
  at640/800 widths, including nonempty pixel changes.

The collections use synthetic meshes, trigonometric input tables and textures.
They compare the specified full mapped memory, state, ordered accesses/writes,
fault prefixes and cdecl registers/stack/control word. No modeled game call is
reached by the actual scene/raster chains. Other polygon handlers remain explicit
nonreturning fixture boundaries and are not certified by absence of execution.

These counts are separate collections, not unique game scenarios. The registered
entry must pass before tracking can receive compilation/emulation evidence;
full completion, audit, export and staged gates remain required for acceptance.
Earlier isolated native car comparisons are diagnostics, not this contract's
native certification. Native interactive menus, device presentation, input,
audio/music and representative playable races remain unproven.

Physical table adjacency outside the initialized extents, arbitrary private-stack
history, unmasked floating-point traps and complete x87 status are not certified.
Neither compilation nor differential execution proves instruction/raw-byte/linked
identity or recovers the original compiler.

## Production renewal on 2026-11-03

The first registered production run passed all twelve collections and both table
comparisons (`resume-20261103-visibility-contract1.log`). The direct-call audit
also passed after adding the two actual child edges: visibility to matrix and
panorama camera to object transform. No previous assertion or case was removed.
Registry15, ownership9, dependency7 and workflow45 guard tests pass.

A separate diagnostic in `build/runtime/menu_car_visibility_production1` relinks
the retained authentic-assets native host with the current production Lisa object
and remaining nonreturning boundary object. It passes132 original/production car
frames across eleven models, four rotations and three resolutions, plus the
existing three resource modes and1124 script frames. The real viewport API
selects panorama for the high-width modes; full pixels, camera and object state
are compared. The probe source/assertions are unchanged. Its preparation and
execution records and proof hashes remain intact. This is offscreen Wine
component evidence, not a registered native promotion or interactive game test.
