# Menu car model drawing

`Menu_DrawCarModel` (RVA `0xC5A0`) selects and draws a car for the menu frame.
Its complete production definition is in [menu.c](../../decomp/src/menu.c).
The [review record](../../tracking/behavior/0xc5a0.json) and
[executable contract](../../tests/menu_car/run.py) bind the source and evidence.
Use `python tools/port_status.py` for current qualified progress.

The original scans eleven 20-byte placement records and chooses the **first**
matching model ID at offset 8. A missing ID selects index zero. Each selected
model descriptor occupies 32 bytes. There is no null-pointer or index repair.
The function keeps its cdecl signature, including the binary64 distance in two
of its six caller-cleaned DWORD slots, and returns the raster wrapper's EAX.

The resolution selector indexes eight-byte width/height slots. Frame origin is
`frame + width*center_y - (width*height)/2 - width/2 + center_x`, with original
32-bit wrapping products/sums and signed halves truncated toward zero. This
also preserves reads beyond the nominal resolution array for unusual selectors;
it does not make those selectors supported display modes. Both framebuffer
context pointers receive this origin; the lookup and command-list pointers
come from the existing shared roots. Bounds are `(0,0,width-1,height-1)`.

Camera Y and Z come from `240/distance + 1000` and `-460/distance + 1000`.
The original, hash-locked VC4.2 `__ftol` converts each extended intermediate;
its signed low DWORD is then stored as binary64. A premature binary64 rounding
or replacement conversion would change some boundary and nonfinite cases.
The C captures retain the original coefficient reads, conversion operands,
exception flags and phase order under the tested masked x87 modes. Fresh
camera-root reads occur in the original phases, including after the second
conversion. Exact coefficient sign round trips prevent the compiler from
splitting floating reads or moving negation onto a NaN quotient.

The angle adds `rotation_delta` with 32-bit wrap, reloads the descriptor root,
and subtracts 3600 **once** when the signed result is at least 3600. Negative
angles and values still above 3599 are retained. It reloads the descriptor for
`Lisa_UpdateObjectSpatialGrid`, then reloads the descriptor and visible-list
roots to publish its object. Finally it reloads the camera, publishes visible
count one, sets raster right bound `0x12C00`, calls `Lisa_RenderScene`, and
calls `Menu_ExecuteRasterCommands`. These children retain their existing owners
and interfaces; this acceptance gives them no additional coverage credit.

The [oracle](../../tests/menu_car/oracle.py) compares 5,808 original/C cases:
242 input/state scenarios across three masked precisions, four rounding modes
and empty/two-value live x87 stacks. It checks full supplied RAM and original
image data, ordered shared reads/writes/calls/conversions, first faults, return,
argument words, stack, nonvolatile registers, DF and defined FP state. The
original conversion helper executes; the other three callees are controlled
boundaries. There are 5,448 returns and 360 first faults. Changing the single
angle correction from 3600 to 3599 changes 4,584 final states.

The [native fixture](../../tests/menu_car/caller.c) compares 4,656 original/C
cases through a measured CALL and 24-byte cleanup in the actual
`Menu_DrawPageFrame` caller (RVA `0x9FB0`). The complete caller body,
relocations, readonly numeric contribution, coefficients, conversion provider
and three real callee bodies are authenticated in both native images. A guarded
frame supplies six raw argument words; only the reference-phase CALL target
and temporary continuation RET are patched. The mutation fails at candidate
case zero after every original reference case has completed.

Native scene passes are disabled, the memory-touch counter is zero and the
command list is empty. These tests exercise actual child entry/return and
spatial pose changes, but establish no rendered-pixel or audio fidelity. They
do not execute earlier menu routing/argument construction, the complete frame
entry, or the later continuation. `Menu_DrawPageFrame` remains open; its nine
original car-draw calls and seven current COFF calls are recorded without an
assumption that their full parent behavior agrees. Synthetic root replacement,
aliases and invalid-root fault prefixes are separate model coverage. Private
stack/code aliases, arbitrary concurrent writes, unmasked exception delivery,
condition codes and exception instruction/data pointers are excluded.

The separate `Menu_UpdateVehiclePreview` remains open. Its real control child
can read a pre-entry stack cache; see [the recovered boundary](../ghidra/windows_menu_control_cache_matching.md).
Revisit a C preview caller after a native caller-history experiment establishes
that cache input across frames, or after migrating the related control/caller
boundary together. Initializing that cache to zero would invent behavior.

The paired three-lap control on `612d05b` in [game smoke evidence](../game_smoke.md)
predates this car-draw port and supplies no whole-game verdict for this change.
