# Resource callback byte events in C

Owner menu; complete production `decomp/src/menu.c`, public `decomp/include/menu.h`.
Baseline0f0ff759 has733 relocation-aware matches,70 differences and zero blockers,
with350 C/C++ without assembly,21 hybrid and362 assembly-body matches. The two
42-byte view-distance callbacks45B0/45E0 were already relocation matches using
inline assembly gates. The selected ordinary C source retains those exact bytes.
Expected source-form changes are C/C++352, hybrid19, assembly362; total matches
remain733. Original source language and original typedef spelling remain unknown.

## Original contract and shared type

| Function | RVA /bytes | Resulting source form |
| --- | --- | --- |
| Menu_SetViewDistanceA |45B0 /42|C/C++ without assembly|
| Menu_SetViewDistanceB |45E0 /42|C/C++ without assembly|
| Menu_ToggleScreenModeCallback |4610 /290|unchanged C/C++|
| Menu_RestoreSettingsCallback |4740 /65|retained assembly reference|
| Menu_ResetGhostsCallback |4790 /109|unchanged C/C++|

Fresh identity-first readonly Ghidra records include all five complete callbacks,
Menu_ProcessControls10D80/1940, actual Gfx_SetViewDistance10D70/15, xrefs and
caller/table windows. Original image SHA256 is
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Every returned memory byte is independently checked against the PE; analysis
changes are discarded. The31-response record in
build/menu-resource-byte-event-controls/original-evidence.json has SHA256
`4969bd4745dccb9c0c82fdf7a9226a5d55a33467968175bd46629172fdb0e243`.
The earlier19-response formal-type record is retained in
build/menu-distance-byte-formal-controls/original-evidence.json, SHA256
`5fcd51c9027064ac844256389011a2c1125e4f845dad4960d0ad06c1a6339dff`.

Each resource callback consumes only the low event byte in the existing second
cdecl DWORD slot. The first opaque item argument is ignored. Direct calls and
the dispatcher still supply two DWORDs with caller cleanup; no stack-layout,
calling-convention or return-value consumption change is introduced. The native
five-entry pointer table at47DF70 retains all20 bytes and its five relocations.
The generic dispatcher keeps its existing full signed action DWORD and ignores
the callback result. It is not globally narrowed: other callback families remain
outside this type correction. Raw dispatch across recovered function interfaces
is the existing target-specific x86 ABI, not a claim of portable C type safety.

Use uint8_t for the five resource event formals and their existing typed table.
Signed-byte controls produce the same instructions because these callbacks only
compare the byte with6; they do not establish historical signedness. The chosen
unsigned spelling expresses the observed raw byte. The three other callback
bodies remain unchanged, including live volatile event reads and the assembly
settings-restoration frame. All layout assertions and original data stay intact.

For the two view-distance callbacks, ordinary `if (event == 6)` now naturally
emits MOV AL/CMP/JNE. The real setter call800 and exact0.01 timer publications
remain C. For example, raw event words106 andFFFFFF06 select the same action
as6. Unselected AL publication, high EAX bits, flags, one-byte-readable event
slots and fault prefixes follow from identical complete instructions/references.
No instruction payload, padding, unused declaration, helper donor or comparison
exception is added. Previous gates remain recoverable in committed Git history.

## Controlled complete-owner experiments

Six initial controls cover canonical/copied unchanged headers, signed/unsigned
byte prototypes and C89 old-style byte parameter definitions. All compile and
preserve the accepted owner matches; the byte forms reproduce both42-byte roots.
Two isolated byte prototypes introduce two C4028 callback-table warnings. Old-style
forms instead warn at their declarations and require unsupported source-inventory
syntax. Neither is adopted, and the source parser is not weakened.

Four coherent full-table controls compare the unchanged canonical owner, a copied
unchanged menu.h, and signed/unsigned byte families. Each retains107 matches and
seven already-different functions. The copied-header control retains every raw
body/reference tuple, frame and storage contribution. Both byte families retain
all114 physical bodies/references, all frames, non-code backing/publics and every
existing match. Only the two gates become assembly-free. The original three
C4761 warnings remain; no C4028 or other new compiler diagnostic is introduced.
Sources, actual pinned commands/objects/logs and independent conclusions are
retained under build/menu-distance-byte-formal-controls and
build/menu-resource-byte-event-controls. Production remains C with the existing
menu CPU profile; this does not prove original C rather than C++.

This provides positive high-level evidence beyond earlier failed int32/cast
controls in windows_menu_view_distance.md. Those failures did not prove assembly.
The separate47 color/audio source-context controls remain documented in
windows_color_audio_source_context_controls.md; their rejected candidates supply
no production changes or additional source matches.

## Adoption and limitations

Canonical-path focused comparisons, all25 existing calibration cases and bounded
controls, fresh complete queue preservation, the841-test suite, fidelity,
database/export audits, production linking and the actual-index staged/commit
gates are mandatory. Complete code/reference, frame, data/public and assertion
retention is reviewed against0f0ff759. The two natural frames retain zero locals
and two parameter DWORDs. No corpus case, flags, runtime library or producer is
removed or relaxed. Fresh receipts live in build/menu-resource-event-c-adoption;
earlier documentation-only checks remain a separate preliminary control.

The production executable must remain identical to the accepted source-built
parent for this source recovery. That parent still differs from the authenticated
original. These two C recoveries resolve no comparison blocker or remaining
byte-different function. Full high-level recovery,70 differences, original image
layout/metadata, literal executable equality, two final clean identical builds
and required native release acceptance remain unfinished. No new native game
acceptance is claimed from matching source functions or an unchanged image.
