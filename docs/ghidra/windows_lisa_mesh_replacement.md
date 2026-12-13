# Lisa dynamic-object mesh replacement and slot return

Owner: existing complete production Lisa unit. Original IGN_WIN.EXE SHA-256:
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Baseline766ef91 has988 reconstructed
functions,492 relocation-aware matches,495 differences and one blocker. This
batch supplies two previously unsourced complete leaves, not either parent driver.
Original source filenames, historical C spellings and final linker order are unknown.

| RVA | Semantic source name | Original bytes | Rebuilt bytes | Focused result |
| --- | --- | ---: | ---: | --- |
| 47070 | Lisa_SetDynamicObjectMesh | 217 | 213 | different |
| 471C0 | Lisa_ReturnDynamicObjectSlot | 26 | 26 | relocation_match |

## Original evidence, ABI and callers

The identity-first `build/vector-polar-leaves-ghidra.json` session authenticates
the mesh updater's metadata, complete instructions, decompilation and15 xrefs.
Its decompiler incorrectly suggests fastcall and a64-bit result. Actual original
instructions load seven DWORD stack arguments and return EAX0 with an ordinary
RET; EDX is scratch. Caller preparation confirms descriptor, mesh, auxiliary,
option_a, option_b, radius and option_c. Option/radius arguments are narrowed to
16 bits by the observed stores and comparison.

Four function-level requests for471C0 fail because it is absent in the saved
Ghidra function database. They establish no boundary or source proof. The fresh
identity-first `build/lisa-mesh-replacement-raw-ghidra.json` instead authenticates
both full217/26-byte FPO extents and address xrefs. Its raw slot leaf loads the
existing cursor at63C5E8, subtracts4, publishes it, reads descriptor->object,
stores that pointer into the slot and returns zero. There is no direct caller in
Ghidra or in the independent exhaustive E8/E9 scan of executable sections.
This does not prove absence of indirect callers.

`build/lisa-mesh-replacement-callers.json` records all15 mesh transfers. Each
site is independently decoded at its inventoried caller instruction boundary;
all15 agree with Ghidra. The fresh identity-first18-request
`build/lisa-mesh-replacement-callers-ghidra.json` authenticates112-byte windows
around every site, the cursor cell and the constructor's cursor load/publication.
Callers include physics, mesh damage, skid effects, particle producers and the
unreconstructed overview camera. This removes the previously unsourced447070
leaf dependency recorded in the effects-driver research; those large parents
still need complete reconstruction.

## Complete source behavior and assembly exception

Reuse the existing32-byte descriptor, packed42-byte spatial object and12-byte
integer vertex. All existing layout assertions remain. Replace only option_a,
radius, mesh, auxiliary, option_b and option_c, in that exact game-memory order.
Do not alter position, orientation, spatial links, descriptor ownership or state.
Explicit radius values bypass the mesh entirely, including null/invalid meshes.

Auto radius is selected by low16 bits equalFFFF. Start maximum at-1000 and use
the signed vertex count; zero/negative counts publish FC18. For each vertex,
read X/Y/Z, then compute a signed wrapped L1 prefilter. The pinned intrinsic abs
emits the native INT_MIN wrap; this is target-specific compiler evidence, not a
portable C overflow claim. Only candidates greater than the current maximum
reload X/Z/Y for the extended squared sum, FSQRT and actual signed64 `_ftol`;
only its low32 bits participate in the signed maximum. The final radius takes
low16 bits. Keep overflow rejection, truncation, untouched fields and all faults.

Ordinary complete-unit C is insufficient for the live FP boundary. The initial
220-byte form rereads each coordinate and changes arithmetic access order. Four
C trials with once-loaded double locals, reversed first sum and scoped locals
produce197/198-byte bodies, still keeping an extra x87 stack value across `_ftol`
and emitting a later FSTP. Reports are `build/lisa-mesh-c-trials.json`; none is
retained. The existing constructor has a separately documented similar compiler
limitation, but the updater's native arithmetic order is different.

The retained scoped assembly expresses only the live three-coordinate x87
calculation and leaves its result for the real `_ftol`. The enclosing C performs
all metadata, loop, prefilter, maximum and final stores. An intermediate190-byte
form still let VC4.2 reorder independent volatile game reads. Volatile integer
locals retain the native X/Y/Z sequence, yielding the retained213-byte complete
body. No instruction blobs, padding, stubs, fabricated split region or forced
integer-register assembly is used. The updater remains different; original
register allocation, frame size and instruction scheduling are unresolved.

Slot return is ordinary C using unsigned32 cursor subtraction. It deliberately
adds no empty-stack check, spatial unlink, descriptor clear, memory free or
ownership validation. Null object pointers are forwarded unchanged. Publish the
cursor before reading the descriptor, including aliasing and subsequent faults.
The existing canonical cursor backing is reused; no new storage is introduced.
The single new global correspondence `_g_lisaNextFreeObjectSlot`=63C5E8 follows
both full slot operands and the original constructor. Its original and compiled
initial value is zero. Complete runtime-data and existing backing remain intact.

## Shared-header compiler stability

An initial full build with the two declarations inserted into lisa3d.h regressed
Menu_LoadTexturePages CD60, Network_ResolveSenderSlot5A310 and the compiler-private
static symbol correspondence in Network_DialogCreateSession5A830. That complete
report,4dcbaf5efdf146e09dcd72fd08eb2208, is rejected and never recorded as progress.
The established Lisa header is restored byte for byte. New declarations live in
the opt-in lisa_dynamic_object.h, included after existing Lisa source definitions.
No existing consumer gains those declarations. This preserves existing compiler
symbol identities and keeps both new implementations in the same complete unit;
it is a demonstrated compiler constraint, not historical source-order evidence.
The original shared types and canonical cursor backing remain the only owners.

## Fresh comparison and execution limits

Focused manifest `build/matching/5a5e6d70babb4974a8d4bea133072284/build.json`
builds complete Lisa and conversion units. All eight prior matches in that focus
(including the39-byte `_ftol`) remain. The slot leaf compares its entire26 bytes
and both real cursor references; the updater compares213 against217 and remains
different. No comparison rule, extent, compiler setting or assertion is weakened.

The actual focused objects execute against authenticated original bodies in
271 paired cases:255 mesh updates and16 slot returns. The receipt
`lisa-mesh-replacement-paired.json` beside that manifest binds both complete object
hashes. Ordered game reads/writes, actual callee events, complete fixture data and
fault prefixes agree, including nine faults. All normal returns are zero, balance
cdecl and preserve EBX/ESI/EDI/EBP.186 cases additionally pass independently
derived complete-fixture oracles; bounded integer radii use exact integer square
root. Extreme/alternate-precision cases use paired actual execution without
claiming the bounded integer oracle covers their rounding.

Coverage includes explicit/high-word radii, negative/empty counts, signed and
wrapped magnitudes, overflowing conversion results, precision/rounding settings,
metadata aliases, unmapped/partial vertices, read-only objects, cursor wraparound,
null object pointers and cursor/descriptor aliases. All255 mesh full general
states differ; all16 slot full general states agree. Full x87 state agrees in
all271 cases. These limited fixtures do not certify arbitrary unmasked FP faults,
concurrent mutation, complete lifecycle/game acceptance or original executable
layout. There are no successful service models or original-code fallbacks: the
actual matched original/compiled `_ftol` is the only callee.

## Independent memory/file follow-up

Before this recovery, all13 fresh identity-first instruction/caller requests in
`build/file-pool-release-followup-ghidra.json` succeed for Mem_Free5B000,
Mem_DestroyPool5B080 and File_ReadAt57420. Their existing constraints remain.
Seven complete file-unit value-lifetime trials are retained in
`build/file-read-value-trials.json`. Destructive subtraction/XOR and result reuse
replace the native CMP with a different opcode; a relational pair grows to125
bytes; signed count, declaration order and success branching do not match.
All eight file matches remain in every trial. File source is restored byte for
byte, with no processor override or weakened operand comparison. These rejected
trials add no match and do not resolve the two memory differences.

Full completion,163 tests, fidelity/DB/export checks, runtime-material audits,
fresh linking and the normal actual-index gate are required for this batch.
Expected progress is990 reconstructed,493 relocation matches,496 differences and
one unchanged Lisa perspective-region blocker. The14 unresolved production
symbols, complete link/layout and exact executable equality remain unfinished;
the new updater is a real dependency definition, not a completed parent driver.
