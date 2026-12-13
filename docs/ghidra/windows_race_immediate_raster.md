# Immediate raster command frontends

Owner: existing complete production race unit. Original IGN_WIN.EXE SHA256:
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Baseline7863ddf has990 reconstructed functions,493 relocation-aware matches,
496 differences and one blocker, with all99 complete units compiling. These
frontends add two source bodies; they do not complete the rasterizer or game.

| RVA | Semantic source name | Original bytes | Retained source bytes | Focused result |
| --- | --- | ---: | ---: | --- |
| 45E20 | Race_DrawImmediateFlatLine | 136 | 140 | different |
| 45EB0 | Race_DrawImmediatePoint | 112 | 112 | relocation_match |

## Authenticated instructions, callers and backing

`build/geometry-missing-leaves-ghidra.json` begins with successful image identity.
Its eight function-level requests fail because neither leaf is defined in the
saved Ghidra function database; they provide no boundary/source proof. The fresh
identity-first `build/palette-lookup-raw-ghidra.json` instead authenticates both
complete FPO extents and successful address-xref results. The first session's
filename reflects an abandoned semantic hypothesis, not the recovered operations.

Independent full instruction decoding checks every byte and the ordinary RETs.
`build/race-immediate-raster-callers.json` scans every executable section for
E8/E9 transfers to both entries and finds none, agreeing with the raw Ghidra xrefs.
Indirect uses remain unknown. Neither routine receives an inferred external
caller or guessed parameter list: original stack loads show five DWORD inputs
for the line and three for the point, and both call438030 with context498730.
The semantic source interfaces are void cdecl; native incidental EAX is left by
the real dispatcher, with no synthesized status result.

Fresh identity-first `build/race-immediate-storage-ghidra.json` authenticates
list pointer63C5BC, packet pointer63C600, full32-byte context498730 and the
established61-byte SceneReset3E6D0 sibling. These are the existing Lisa-owned
list/packet cells and menu-owned raster context. Their previously evidenced
correspondences remain unchanged. New source introduces no storage, immutable
literal, mapping, processor profile, alternate context or duplicate initializer.
All existing types, layout assertions and common headers remain intact.

## Source operations and preserved bugs

Both frontends publish the current packet pointer to list[0], reload the live
list pointer to clear list[1], then reload the packet pointer at each field store.
Coordinate arguments shift left8 in unsigned32 arithmetic; negative/high-bit
inputs wrap exactly as native SHL, without signed C overflow or clamping.

The point writes opcode1, X/Y, opaque+12 zero, full color word+16 and shading+20
zero. All112 original instruction bytes and actual references agree in the
complete COFF extent. The line writes opcode11, endpoints at4/8 and16/20,
color at28 and zero at36. Endpoint opaque words12/24 and the consumer's shading
word32 deliberately remain stale. Original opcode11 consumes a36-byte packet;
the frontend writes a trailing word beyond it. This is an original bug, not an
incomplete initializer to fix. RaceImmediateLinePacket wraps the existing36-byte
view with that explicit trailing word and asserts size40, shade32 and tail36.
The point view remains24 bytes. VC4.2 rejects nested-member offsetof as a constant;
the identical shade32 assertion uses the sum of two supported member offsets.
No assertion is weakened or removed.

Both source bodies call the real Race_ExecuteRasterCommands with the canonical
context. The existing dispatcher and point/line handlers remain separate,
previously reconstructed, differing/adapted code. There is no successful renderer
stub, invented pixel algorithm, source execution fallback or copied opcode blob.
New APIs live in opt-in race_immediate_raster.h, included after established race
definitions to preserve vintage compiler symbol identities. The primary race,
Lisa and other shared headers are unchanged.

## Scheduling constraint and unfinished line comparison

The first complete-unit C emits a135-byte line body and112-byte matching point.
VC4.2 hoists the context PUSH before the last coordinate/color publications. The
native PUSH instead occurs after color publication and before the final tail
store. With packet storage in the caller's stack this changes observable writes.
Two actual baseline executions witness the wrong order; a shorter body alone is
not progress toward native fidelity.

`build/race-immediate-line-trials.json` records three complete-unit alternatives.
An empty dispatch boundary leaves135 bytes but pushes after the tail store;
a volatile context temporary yields146 bytes. Neither recovers the native
handoff order. An empty boundary after color publication yields140 bytes and
keeps the native PUSH-before-final-store sequence. That scoped scheduler boundary
emits zero instructions and is retained for its observed ordering, not as padding.
Integer metadata/publication and all field stores remain ordinary C.

Focused manifest `build/matching/e0eba4909e8345cba2ec35d1057fdfa3/build.json`
preserves all five previous race matches and adds the point. The complete line
still differs in register allocation, zero-store form and scheduling; its original
NOP is not inserted or trimmed. Both complete extents remain strict, with no
prefix equality or normalization promoted to a function-match claim.

## Fresh publication-prefix evidence and limits

`race-immediate-raster-prefix.json` beside that manifest binds the actual current
complete race object and the earlier135-byte trial object.346 paired cases compare
ordered game accesses, fault prefixes, complete fixture data and the context
argument at the real CALL instruction.334 publications reach that instruction;
12 cases fault earlier. Every successful publication also passes an independent
complete-fixture oracle that interprets the native ordered stores and argument
reloads. Coverage includes signed/high-bit coordinates, full color words, stale
packet fields, list/packet/context aliases, pointer-cell aliases, caller-stack
aliases, partial/unmapped memory and read-only packet storage.

The initial135-byte object differs in two stack-alias witnesses; the retained
140-byte object agrees in all observed publication scopes. Full general state
differs in172 cases, all from the unfinished line; full x87 state differs in none.
Both engines stop before executing the actual dispatcher CALL. No successful
callee model is provided, and these observations make no normal caller-return,
rendered-frame, dispatcher integration, native game or exact executable claim.
The full strict point comparison is separate from this limited prefix evidence.

## Independent work and remaining prerequisites

The fresh car caller investigation is recorded in
[the car mesh-change record](windows_car_mesh_change.md). It remains unsourced
because603AE0 scratch has known8000-byte stride but unestablished allocation end.
Do not manufacture an array extent or partial parent body.

`build/car-mesh-unlink-ghidra.json` also authenticates the complete112-byte
spatial-unlink47150 leaf and32 incoming references. Nineteen complete-unit C
trials in `build/lisa-unlink-c-trials.json` test descriptor qualification, state
lifetime, split index arithmetic, declaration order and register parameter.
They emit107/111-byte differing bodies; none matches. Its original source is
restored byte for byte. This batch adds no unlink assembly or forced mapping.

Full completion,163 tests, fidelity/DB/export audits, preservation of all prior
runtime material, fresh production linking and the actual-index staged gate are
required. Expected totals are992 reconstructed,494 relocation-aware matches,
497 differences and one unchanged perspective-region blocker. No blocker is
resolved by these frontends; the14 unresolved production symbols, original
layout, native whole-game acceptance and exact executable equality remain open.

## Shared zero in immediate flat-line publication

At RVA `0x45e20`, the list begins with the current packet address.
The following DWORD is cleared through ECX at offset `0x15`. ECX stays
zero through the five argument loads and packet publications. At offset
`0x7c` the same register clears packet offset 36. The shading word at
offset 32 remains stale and participates in the real renderer lookup.

Reusing the list word for its zero terminator and the trailing clear
expresses that lifetime in ordinary C. The previous assembly scheduling
barrier is unnecessary. VC++ 4.2 now emits the original 136-byte function,
including its context push before the last store. A separate zero local
also matches, but renumbers private constants in other race functions.
Reusing the existing local preserves their complete code and relocations.
