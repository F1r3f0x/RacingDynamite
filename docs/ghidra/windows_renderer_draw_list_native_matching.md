# Native renderer draw-list traversal and triangle publication

Baseline8bdbb3a:689 relocation-aware matches,395 differences,zero blockers.
Renderer owns complete contiguous RVAs57250+96 (Gfx_SpriteDrawListNative) and
572C0+173 (Gfx_SubmitDrawListTriangleRequest). The callback572B0+1 stays unchanged.
Target SHA2567665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Fresh identity-first readonly evidence in build/renderer-draw-list-native-ghidra.json
contains both full bodies, callback, initialized data and181-byte dispatch installer
456E60. The installer publishes the traversal address at456E9C; traversal calls
callback4572B0 and submission4572C0, which calls workspace triangle45D8A0.
The prior windows_sprite_draw_list.md contains historical behavioral analysis;
its retired harness does not establish current instruction matches.

## Address and storage evidence

Two missing DIR32 correspondences name existing source storage, without moving,
resizing, duplicating or changing its initializer:

| COFF name | Original VA | Evidence |
| --- | --- | --- |
| _g_triangleDrawListStride | 004BA704 |457283 MOV EAX,[4BA704],457288 SHL EAX,2; original initialized DWORD4 |
| _g_triangleWorkspacePacket |004BA718 |45734B PUSH4BA718 and thirteen stores to base+4..52 at4572C9..45735E; original fourteen words18,0..0 |

All actual absolute active-request operands use0050EBFC. Two addresses in the
historical draw-list document's relocation bullet list say0045EBFC; those are
transcription errors, superseded by the authenticated decoded instructions.
The known source packet has14 words, matching56 authenticated initialized bytes.
Its later neighbor and gaps are not assigned guessed capacities. The current
numeric shared backing, every size assertion and all other mappings are retained.

## Native interfaces and exception

Traversal has one cdecl list argument, saves ESI and returns EAX=1. It sets EAX
to the header's address and ECX to its value before the real one-byte callback.
It captures each batch pointer, tests the first word, calls the real submission,
then rereads stride and active pointer. Pointer advancement wraps at32 bits.
The global active request remains live after callbacks/submission. Header/batch
terminators are separate; the return path does not clear DF.

Submission uses no arguments/nonvolatile registers. It captures the active request,
repeatedly rereads vertex slots and later rereads the active global before vertex2
and attributes. Each output is visible before subsequent source reads. Attribute
slot+12 is retained but its pointer is reread for every field. The packet address
is pushed before the final two attributes are read/stored. An access fault there
therefore observes that extra stack word. The real cdecl workspace triangle call
is retained, with ordinary stack cleanup and no adapter/stub.

Eight complete-renderer C trials in build/renderer-draw-list-native-c-trials/
cover ordinary/size optimization, structured/explicit traversal and volatile live
slot reads. Traversal emits94/104/109 bytes against96; submission142/146/180/183
against173. Symbolic naked assembly retains the native registers, ordered aliasing,
call stack and partial faults. There is no instruction byte data, artificial
padding, guessed address, range change or comparison exception. Unused old local
names retain complete-unit compiler context. Whole-renderer/G5 and getter size
preference remain intact. Trial source/object/commands are retained in
build/renderer-draw-list-native-trial/.

Only these two functions and two still-different workspace triangle siblings
change old code/reference tuples. The unchanged ordinary workspace C body remains
2230 bytes; the clipped C body changes1965 to1981. All118 other owners, numeric
material, COMMON and1091 of1095 old tuples must remain intact. There are no new
functions. All689 prior matches must survive full completion and the normal
actual-index staged gate. Expected totals691 matches,393 differences,zero blockers,
160278 unique matched bytes (+269). These are relocation-aware function claims,
not original layout or executable equality.

## Bounded validation

Fresh focused/full comparisons must use complete production units and all byte
extents. Paired execution checks original versus freshly relocated complete source
bodies, instruction-start registers/flags/x87, exact ordered data accesses, stack,
shared data and an independent mutable-memory publication/traversal oracle.
Explicit downstream call boundaries and post-call continuations are bounded
observations; they do not substitute a callee or prove unfinished triangle bodies.
Live pointer/stride mutations are external perturbations, not original callbacks
or a concurrency certificate. Faults retain partial publication and stack state.

Native observations link all119 production code owners, two numeric data producers
and three code-free metadata objects with pinned LINK/NODEFAULTLIB and real original
imports. Full traversal uses the actual callback, submission and current workspace
triangle dependencies, with offscreen geometry for bounded rejection. It proves
that exercised path, not complete triangles or game execution. The six unrelated
private-symbol observer audit blockers remain separate from the strict production
COFF-companion proof of all1095 retained functions and114 imports.

Full completion updates SQLite and both dashboards from genuine matching evidence.
Tests, fidelity/export/audits and strict code/data/reference preservation are
required. Original absolute layout, complete native triangles/game, two clean
identical builds and exact executable equality remain unfinished.
