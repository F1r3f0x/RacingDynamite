# Native initialized input, perspective and sprite state

Baseline `e90f0969e48b99e9a65d2e9a3038edc27947a89b` has803 source functions,
730 relocation-aware matches,73 differences and zero comparison blockers.
Matched source forms are315 C/C++ without assembly,24 hybrid and391 assembly.
This batch recovers **462 original initialized data bytes and31 typed views**;
it adds no function match or high-level function recovery claim. Original source
language and compiland boundaries remain unknown.

## Ownership and authenticated original evidence

Complete code owners remain `decomp/src/input.c`, `lisa3d.c` and `renderer.c`.
Declared consumer scope includes RVAs537DC,51470,68C70,55E20,41390,51747,4FF20 and52EBC; preflights
also declare the existing metadata/build/link/workflow implementation. All code
statements, function extents, ABI declarations and existing assertions remain.
The parent differences51470/629 and41390/3229 stay unfinished.

The authenticated original SHA256 is
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Fresh identity-first, read-only Ghidra sessions retain256 responses, including219
memory reads independently checked against the PE. These include whole mapped
code regions, all31 named data views, the two retained integer cells and actual
instruction/caller windows. No original analysis changes are saved.

| Evidence under build/native-scratch-evidence/ | SHA256 |
| --- | --- |
| original-evidence.json | 1f2a3ac86d6b8a247b739c96639e43d9821092792fd6f197585b9e2c2d3152c0 |
| supplement.json | b0c8fe5cb08f398da6c51f7d608b08caef8e7e0ce3226b6368c4f281b42db2a5 |
| ownership-supplement.json | 0d51f0ccd141ef6fce9432effb0ef6c98f2236adb28080ee25641b27303ef8c0 |
| ownership-callers.json | 903839b7022e5807658c45a53a0bffc9d2b2497d05b4074d448200143345a764 |

## Six complete data producers

| Producer under decomp/metadata/ | Original VA interval, end exclusive | Bytes /views |
| --- | --- | --- |
| input_gear_state.c | 49499C..4949A0 | 4 /1 |
| input_axis_state.c | 4949CC..4949DC | 16 /4 |
| input_timer_state.c | 4BA658..4BA660 | 8 /2 |
| lisa_flat_tail_state.c | 4B3CDE..4B3CE8 | 10 /2 |
| lisa_perspective_state.c | 4B630C..4B6440 | 308 /21 |
| renderer_sprite_scratch.c | 4BAF1C..4BAF90 | 116 /1 |

These are observed spans, not recovered allocation bounds or original class/file
declarations. Their recipes retain existing authenticated global correspondences
and exact original instructions. No address is guessed or changed. Header types
and compiled size/offset checks determine every public view.

Twenty-three old COMMON objects account for408 bytes: seven input DWORDs,
fifteen perspective records and the116-byte transformed-sprite record. All are
zero in the original **file-backed** data section. Loader-zero COMMON allocation
elsewhere in the new image did not recover their original storage or adjacency.
They become typed extern views onto the sole initialized producer, with no second
backing or new initialization routine.

The perspective producer also owns the existing scale, scratch, two16-bit x87
control words and rounding bias. The original control words at4B6334/6336 are
adjacent; separate C globals previously introduced two2-byte alignment gaps.
The complete native view preserves their real relation, all named records and
every intervening byte. It retains the previously unmodeled integer values15/16
at4B6344/6348 and the12582912 rounding bias at4B6330. Unknown roles remain opaque;
neither absent recognized reads nor an initial zero makes a cell disposable.

The rounding bias moves from its separate readonly reconstruction contribution
to the original writable view. Its const-volatile source access type stays intact.
The former readonly word becomes compiler alignment zero; the original unit/zero
pair at47AEC0/47AEC4 independently authenticates that zero. Every other readonly
byte and numeric identity must remain unchanged. The old writable contribution loses two groups totaling32 bytes:26
consumed bytes transfer to native views and six C-global alignment bytes retire.
Original halfword-step/flag and16-bit-word adjacency, not missing references,
demonstrate why those gaps are not the original layout. The complete new native span preserves all original values/zero cells.

## Compiler, metadata and linked layout checks

Three complete-owner extern controls preserve all code/reference tuples and
155 existing owner matches. Six complete data units compile using the pinned
VC4.2 compiler and actual SDK/header types. Sources, commands, objects, hashes,
logs and strict reports remain in `build/native-scratch-extern-controls-final` and
`build/native-scratch-producer-controls*`. The earlier direct zero-initializer
controls remain preparation, not the adopted complete native layout.

The existing renderer-state path now requires twelve regions in schema7. Its
older six regions remain strictly zero-only. Only the named, extent-pinned native
perspective view admits the three authenticated nonzero words. The compiled C
initializer, semantic non-code COFF labels, full original bytes, permissions,
absence of pointer relocations, every typed declaration/operand and sole ownership
must agree. There is no instruction payload or runtime code in these producers.

All new recipes are build inputs. Completion and the actual-index gate require
every adopted recipe/producer and reject missing or duplicate backing, stale
proofs and changed numeric bytes. Regressions cover retained values/zero cells,
source and linked payloads, complete extents, recipe freshness and missing regions.

The first full completion correctly rejects conservative inferred-storage overlap
after removing the old globals. The guard is retained. A further complete-owner
control transfers the adjoining six-byte flat-line steps, allocation flag and
reciprocal-table address too. The ten-byte halfword-aligned tail and the named
address word now have exact native ownership; no source extent is trimmed. The
rejected completion and preliminary745-test run are historical and do not validate
the final source.

The original flat-step tail ends at4B3CE8, where the existing shaded span begins.
The shaded span ends at4B630C. The new308-byte producer includes the following original reciprocal-address
word and perspective state. Pinned LINK must place the tail and both
complete objects contiguously:10+9764+308=10082 original-relative bytes. The linked
guard rejects even a one-byte gap and checks all individual views and file-backed
writable bytes. No padding instruction, invented alignment payload or absolute
address assignment forces this relation. Other input/sprite spans remain separate;
their unmodeled surrounding storage is not fabricated.

## Preservation and limits

Fresh full completion must retain730 matches, all804 complete code/reference
tuples, existing frames/source forms and all1093 old source layout assertions.
Eight former initialized symbol definitions transfer to metadata labels, and23
COMMON definitions transfer there; these are existing identities, not new global
address discoveries. Remaining code/data/public identities and original ranges
stay protected. Database notes and real matching history are append-only.

The bounded20-case calibration, required full tests, fidelity/exports, fresh pinned
default-library link and normal staged/commit gates remain mandatory. Review and
final proofs live under `build/native-scratch-adoption`. Compiler-owned runtime
remains external provenance. Original absolute data/code/debug placement, remaining
differences and high-level recovery, two clean identical release builds, native
smoke acceptance and literal executable equality remain unfinished.
