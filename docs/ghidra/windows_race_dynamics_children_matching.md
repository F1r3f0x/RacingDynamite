# Mesh-state and track-clearance dependencies

The direct `race_dynamics` owner covers complete entries269A0/403 and28B90/1284.
Original filename and translation-unit boundaries are unknown. Baseline0a4c9c5
has640 relocation-aware matches,428 differences and one LISA mapping blocker over
1069 reconstructed functions;106 complete code owners compile. Neither a complete
source implementation nor a behavioral observation establishes byte equality.

## Identity, instructions and callers

Identity-first read-only sessions are retained at
`build/race-dynamics-root-ghidra.json`,
`build/race-dynamics-children-ghidra.json` and
`build/race-dynamics-children-data-ghidra.json`. All reads are at most4096 bytes;
the target identity is SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
The full child instruction decodes at
`build/race-dynamics-child-0x4269a0-instructions.json` and
`build/race-dynamics-child-0x428b90-instructions.json` agree with their complete
authenticated PE ranges. Original assets and Ghidra analysis are unchanged.

The403-byte mesh entry has reported callers422BF7 (coordinator) and4264D1
(physics tick); both physical windows pass one racer-index DWORD. The1284-byte
entry is the track-clearance filter, not a steering routine. Its caller422F73
passes output pointer, X, Y, Z and mode as five DWORDs; actual `_ftol` inputs
and the argument construction are inspected. The coordinator's direct caller
417657 in the dispatcher passes a binary64 increment.

The complete3989-byte coordinator remains unsourced. Fresh direct-call inspection
finds24 distinct targets and five missing definitions at134E0/5749,24570/9258,
269A0/403,26B40/4645 and28B90/1284. This dependency batch removes two of those
prerequisites; the other three remain real work. No coordinator stub, partial
function, guessed timing unit or source/match claim is introduced.

## Canonical data and mesh behavior

Three readonly numeric operands are regenerated from C doubles:1.2 at479D60,
0.2 at479D68 and1.6 at479D70. New incomplete views label the existing original
shared PE reservation at603AE0 (changed-car mesh walk) and4C5B08 (clearance edge
records). The old590 labels and physical span remain unchanged, giving592 labels.
The8000-byte racer step and40-byte edge step prove walks, not buffer capacities.
No independent storage, maximum count or new guard is added. The40-byte borrowed
edge view asserts the original flag/X1/Z1/X2/Z2 offsets. Existing Lisa42-byte
spatial objects and32-byte descriptors retain their established types/assertions.

Mesh change selects the model from the indexed76-byte player record, copies the
wrapped signed `vertices*3+polygons*11+2` DWORD extent and reloads source counts.
Each original X/Y/Z integer is multiplied by its corresponding scale with live
x87 precision and converted through the real `_ftol`; output is the low DWORD.
It calls the existing seven-argument `Lisa_SetDynamicObjectMesh` with descriptor,
new mesh, auxiliary pointer1, ID, zero, radiusFFFFFFFFh and zero. ADD AX,100
retains the original high WORD of the racer index. The decompiler's nine-argument
guess is rejected using the actual push sequence and existing callee interface.

The existing31-byte error view at499248 remains owned by `race.c`. On nonzero
mesh-helper return, log that original error. Then convert racer Z before X with
the private `_ftol` interface and round the resulting signed DWORDs to binary32
before calling the real nine-argument spatial-sound interface (sample6, volume
65536, frequency22000). No replacement audio behavior or new error string exists.

## Clearance behavior and retained bugs

Mode0 uses horizontal limit600. Its explicit track IDs0/1/4/5 choose height350,
ID2 chooses200, ID3 chooses450 and ID6 chooses125. Other IDs leave the native
automatic height slot unset. Nonzero mode uses700/2500; no default is invented
for unsupported mode0 tracks. Coordinate differences and absolute values retain
32-bit wrapping, including the signed INT_MIN absolute-value behavior. Spatial
object IDs are compared as signed WORDs against100.

The filter captures the camera visible-count CELL and initial visible-list
pointer, then reloads the count as it walks. Selected triangles have material
high WORD below40,100,101, or110..131 when mode is exactly1. Build three directed
edges per triangle from translated integer X/Z vertices. The scratch is not
cleared or bounded beyond those actual writes.

For each unmarked edge, compare reversed endpoint differences through real
`_ftol`, using a strict signed absolute threshold16 and the original short-circuit
order. The inner walk includes `j == edge_count`: it reads the next, unwritten
record and may mark it. Do not repair this inclusive scan or initialize that
record. Candidate flags are not checked before comparison, so previously marked
candidates remain eligible. The original flag test is a signed-zero bit test,
not a floating comparison. Matching edges receive split DWORD1.0 flags. Copy
surviving coordinates to unchecked caller output in original high-DWORD/low-DWORD
publication order and return the edge count.

Ordinary C casts generate the mesh coordinate and spatial argument conversions
through the pinned compiler's private `_ftol` interface. Targeted inline x87
expressions preserve the unrounded endpoint subtractions supplied to ST(0).
There is no copied instruction blob, whole-function assembly, changed range,
comparison mask or synthetic function row. Behavior, stack/fault sequencing and
code size remain unfinished wherever actual source differs from original.

Required validation uses complete pinned translation units, authenticated numeric
initializers, original/source component observations with explicit service
boundaries, full existing-match regression, data/code/ownership/history audits,
tests, fidelity, exports and the normal actual-index gate. Artifacts use the
`build/race-dynamics-children-` prefix. Shared-region native observation is a data/
color component only; native game acceptance, original absolute layout, remaining
coordinator prerequisites and exact executable equality remain open.

Eight complete-unit processor/source-form trials are retained at
`build/race-dynamics-children-processor-trials.json`. None recovers a complete
function match; no processor override or flag change is adopted. The ordinary
C candidate remains431/1161 bytes against403/1284 and is unfinished. The paired
component corpus exercises the actual source roots, real Lisa mesh replacement
and real `_ftol`; log/spatial audio are explicit service boundaries. A single
nonzero setter-result case is an explicit boundary experiment to observe the
otherwise unobserved error branch, not a claim about real Lisa failure behavior.
All intermediate read order, private stack layout, unmasked x87 delivery and
native game execution remain outside the behavioral claim.
