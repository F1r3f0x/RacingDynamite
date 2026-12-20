# Changed-car mesh reset in C

The [C owner](../../decomp/src/race_dynamics.c) keeps the cdecl entry and
shared scratch storage. It copies forward and recomputes the signed word
count after each store. Scaling reads the original model again and rechecks
the vertex count after each triple. Changing the face count to −1 after
the first store can stop the copy while both vertices still get scaled.

The setter receives the original index with 100 added to its low 16 bits
only. A nonzero return logs the mesh error and still plays group 2 sample 6.
The racer pointer is read after logging. Z is truncated before X, then both
integer coordinates are passed as floats in X, Z order.

The [review](../../tracking/behavior/0x269a0.json) compares ordered accesses,
conversion results, call arguments and scratch output against the original.
The [runner](../../tests/mesh_reset/run.py) models the setter, logger and
spatial sound boundary, including an injected failure and racer redirect.
The [native caller](../../tests/mesh_reset/caller.c) uses the real setter
and sound wrapper with audio disabled. Neither check establishes scratch
capacity, audible output or a collision in gameplay.

## Historical instruction matching

The assembly and stack metadata below describe the archived implementation.


Owner: `decomp/src/race_dynamics.c`, `Race_ResetVehicleMesh`, RVA0x269A0,
complete403-byte cdecl entry. Original routine SHA-256:
`ccbdfb8563cea47716de63d047deff5f17d25485059aefb89ec4c9f5d3b58882`.
The authenticated executable SHA-256 remains
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Original filename and historical translation-unit boundaries remain unknown.

## Original instructions and callers

The project-local Ghidra session identifies the authenticated target before any
read. The complete403-byte entry, caller windows at422BE0 and4264B0, and both
incoming-call contexts independently agree with the authenticated PE bytes.
The calls at422BF7 and4264D1 pass one racer-index DWORD from collision resolution
and the physics tick. Seven responses,659 read bytes, are retained in
`build/race-mesh-reset-native/original-evidence.json` (SHA-256
`a65ffb6a17b3ad51ec39b8e0593859a7f261c484fe3a0c59293ba1f3cbb776b9`).
These investigation artifacts do not replace fresh complete-owner build receipts.

## Complete producer and retained behavior

The previous complete C function is431 bytes. Three additional complete-TU C
controls (register-qualified walks, postincrement form, and moving the counter
increment before pointer advancement) remain431 bytes. The earlier eight C and
processor controls also failed to match, as documented in
`windows_race_dynamics_children_matching.md`. No flag change is adopted.
The documented assembly exception expresses the native live-register, fault,
x87 and partial-store schedule with symbolic instructions and existing C symbols.
The trial index is `build/race-mesh-reset-native/results.json`. Its complete
403-byte body matches through the unchanged relocation-aware comparator.

The source reuses the existing player/model/descriptor/racer pointers, incomplete
changed-mesh scratch view and three readonly scale doubles. No new persistent
storage, inferred array capacity, global address, callee alias or range is added.
The forward DWORD walk reloads both header counts after each store, retains
signed wrapping and leaves original alias/fault behavior intact. The vertex walk
retains the counter and pointer updates before each X multiply, the live vertex
count read, unrounded x87 products, real private `_ftol` calls and low-DWORD stores.
The existing scale constants remain1.2,0.2 and1.6 at479D60/68/70.

The native ADD AX,100 changes only the index's low WORD. The seven original
mesh-setter arguments, descriptor and8000-byte scratch walks, nonzero-result
error branch and original error text are retained. No new bounds or error check
is introduced. The sound path truncates racer Z before X through `_ftol`, leaves
X live below the integer Z conversion, rounds each signed result to binary32,
and preserves all nine spatial-sound arguments and their original push order.
The existing real mesh setter, log and sound wrapper remain the callees.

The single NOP at4269B7 is an authenticated original prologue instruction,
retained at its original offset23. It is not added padding to compensate for a
length difference. No instruction byte arrays, emit directives, original-code
payloads, shortened extents, relocation masks or comparator changes are used.
The unused C body and its local variables are removed rather than kept as an
alternative producer. All existing public types and layout assertions remain.

## Native stack and production metadata

A storage-free checked28-byte borrowed frame describes saved EBP/EDI/ESI/EBX,
the four-byte truncated-position local at+16, return address and racer index at+24.
`tools/race_mesh_reset_frame.py` requires the complete matching body, derives
these saves, local/argument counts and24-byte prologue from original instructions,
and checks the original FPO row `(0x269A0,403,1,1,5144)` independently.

Completion and the normal actual-index gate require this proof through code-order
validation. Production linking binds the verified compiler FPO placeholder on a
link-only copy of the complete owner. Only three debug payload bytes change;
function instructions, storage, symbols, sections and relocations are untouched.
Existing linked game-code and debug-overlay checks retain the complete body and
actual native FPO fields. Unknown, missing or altered placeholders fail closed.

This recovers one relocation-aware function and its native stack description.
Complete original absolute placement, executable equality and native game
acceptance remain unfinished. Historical behavioral observations in the older
mesh-change notes are not current instruction-match evidence.
