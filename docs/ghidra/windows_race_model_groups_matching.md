# Track model-group traversal schedule

## Compiler-generated traversal in the complete placement owner

At RVA `0x20090`, the stage-three caller clears and rebuilds the menu's model
groups from the active placement and mesh files. The signed count is the first
PLC word. Each placement has five words. The first two are the mesh word
offset and the placement type. The call to `Menu_AddItemGroup` receives the
mesh address and a zero filter for each type 250. PLC and MSH can both change
across a callback. The traversal reloads their volatile pointer slots and
calculates byte addresses with 32-bit unsigned arithmetic.

Pinned VC4.2 with the complete placement owner and `/TC /O2 /G5 /Gy /Z7`
produces all 78 original bytes and all six function/data reference sites.
The emitted FPO record has zero locals, zero argument words and flags
`0x303`, matching the original three saved registers. Both file loaders keep
their complete 315- and 320-byte matches and frame records. The linked
production check also validates the three frames against the authenticated PE.

The historical C implementation recovered from commit `7a634739` differs at
29 bytes in this owner. Moving the index initialization past the clear call
leaves 11 differences. With the mesh offset itself volatile, the resulting
code pushes zero and reads the model word before fetching the mesh pointer.
An ordinary model word and the live mesh pointer produce the native fetch
order and match through the complete extent. A named temporary for the final
computed pointer changes ten bytes. Naming the word offset instead matches.

The complete three-function owner matches with either the C frontend or the
C++ frontend with explicit C linkage at `/G5`. Default processor scheduling
and `/G4` leave all three functions different in both frontend controls.
The unmodified C++ frontend decorates the game symbols. The original game
compiland language remains unknown.
Read-only Ghidra evidence for the three placement routines, stage-three
caller and both menu dependencies is under
`build/model-registration-c-recovery/ghidra`. The earlier assembly
implementation and compiler investigation are preserved in the history below.

## Earlier reconstruction

Authenticated standard Windows target SHA256:
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Baseline `6d91d01`: 760 relocation-aware function matches, 324 differences,
zero blockers and 46 unreviewed candidates. Owner: `race`, complete production
`decomp/src/race.c`. Root RVA `20090`, complete78-byte extent. Preflight declares
all103 reconstructed owner RVAs because the pinned compiler can change later
routines' register schedules and local reference names. No header, qualifier,
layout assertion, original range, compiler option or address correspondence changes.

## Original evidence and behavior

Fresh read-only Ghidra identity, memory and caller xrefs are retained in
`build/race-groups-ghidra.json`; independent PE authentication is in
`build/race-groups-authentication.json`. The78-byte root SHA256 is
`0346b5b342372ab089b9c201b7a959500a4c41c8d2d64cf8bea2b4f799c4283e`.
The recorded direct caller at418CA1 lies inside the complete386-byte stage-three
initialization routine. No indirect-call completeness claim is made.

The root saves EBX/ESI/EDI, calls real Menu_ClearItemGroups, then zeros EDI and
reads the live PLC pointer at54F9CC and signed count. Only a positive count
initializes ESI=0 and EBX=250. Each iteration reloads PLC, adds the wrapping byte
offset, tests its type DWORD at+8, and skips types other than250. A selected
record first loads the live MSH pointer at525E60 into ECX, pushes filter0, reads
the model DWORD at+4 and forms ECX+EAX*4 with32-bit wrap. It calls the actual
Menu_AddItemGroup; after return it reloads PLC, advances offset20/index1, and
rechecks the signed live count. It does not cache PLC/count/MSH across callbacks,
validate model indices, bound counts or add null handling. Negative counts skip
the loop. The existing real menu allocation/free behavior and bugs are retained.

## Complete-unit compiler limitation and implementation

The baseline C emits78 bytes with32 differing bytes. Moving counter
initializations after clear and into the positive-count branch reproduces the
entry schedule, but leaves14 differing bytes: the compiler pushes0, reads and
shifts the model, then adds the MSH memory operand. Typed signed/unsigned index
arithmetic, reverse addition, signed model, register-local base and direct nested
expression candidates retain that read/calculation schedule. An empty assembly
barrier materializes the earlier MSH read but changes the register allocation,
constant hoist and LEA destination, emitting75 bytes. All such comparable complete
owner trials preserve the26 previous owner matches and produce no new match.

Artifacts are `build/race-groups-candidates/result.json` and
`build/race-groups-more/result.json`. Three malformed exploratory snippets in the
second set failed compilation and were discarded; their blockers are not adopted.
The experimental base-shift form would lose low base bits and is also discarded,
regardless of its81-byte size. None of these trials is treated as a match or used
to weaken the comparison.

The documented assembly exception emits symbolic MOV/CMP/LEA/call/branch
instructions for the entire original routine. It uses existing real globals and
callees, with no original instruction blobs, inserted filler, guessed addresses,
new globals, callee substitutes or compiler overrides. Its complete78 bytes match
after actual relocations resolve. Complete-owner focused comparison records27
matches and76 differences, preserving all26 previous owner matches.

## Validation scope

The native observer links every complete production owner, numeric-data support
and original import identity. It executes the actual root and source-built
Menu_ClearItemGroups, Menu_AddItemGroup, Menu_CountGroupItems and real CRT heap.
Hardware execution breakpoints observe real clear/add entries and resume their
actual instructions. They record arguments, original root return offsets8/58,
loop registers and ordering; no instruction patching or replacement helper.
Caller-owned fixtures change PLC/count/MSH at clear or first add entry, then the
real callee executes. Cases cover zero/negative/positive counts, skipped types,
wrapping model DWORDs, shrinking/growing count, replacement PLC and replacement
MSH. One-polygon fixtures exercise actual group creation, coordinates, layers,
empty collected-item terminators and cleanup. The observer releases the pointer
arrays leaked by the original clear after the real call; production is unchanged.
These are synthetic semantic geometry fixtures, not recovered game assets.

Separate terminal processes test inaccessible first count and first type reads.
They check actual exception addresses, root EIP/registers/saved ABI words and
state after the real clear, then exit without repairing/resuming the fault.
The existing memory/file/audio/raster/LISA checks remain in the same observer.
Actual-index artifacts must be captured and freshly linked/executed after the
normal staged gate. Full completion, tests, fidelity, DB audit/export checks and
preservation review protect all760 prior matches and runtime data.

Only the root source body changes. Other complete-owner compiler-context changes
remain unfinished different functions, with no new behavioral or matching claim.
A successful diagnostic link remains linked_unverified. Final absolute layout,
all differing/unreviewed code, two clean identical builds, native complete-game
acceptance and byte-for-byte executable equality remain unfinished.

## Measured batch results

The candidate native run passes3438 total cases and7753695 independent checks,
including160 track traversals,160 observed real clears and444 observed real adds.
All seven terminal fault processes pass, including both new count/type probes.
Forty-four complete invoked roots/helpers are independently verified in the
observer image; all1087 production bodies and114 original imports remain in the
fresh diagnostic link. The previous LISA suite still observes1007 real free
entries and all160 cleanup calls. These focused Wine checks do not establish
original native execution or full game acceptance.

Full comparison records761 relocation-aware matches,323 differences and zero
blockers. The new78-byte root raises unique matched code to182567 bytes. Of1087
complete function/reference tuples,1053 are unchanged, nine change only local
reference names resolving to the same section/offset, and24 other already-different
bodies change compiler context. All runtime data bytes/flags/relocations, public
storage definitions and COMMON allocations are unchanged. Only the root source
body is edited, and no additional matches are attributed to incidental changes.
