# Graphics tracked allocation and occupied-resource enumeration

Owner: existing graphics_resources translation unit. Names are semantic;
historical linker/source names remain unknown. Original IGN_WIN.EXE SHA-256:
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.

| RVA | Original bytes | Source name |
| --- | --- | --- |
| 0x5F4C0 | 151 | Gfx_AllocTrackedBytes |
| 0x5F5F0 | 79 | Gfx_FreeTrackedBytes |
| 0x5F770 | 61 | Gfx_NextOccupiedResourceId |
| 0x5F6F0 | 19 | Gfx_NextSecondaryResourceId |
| 0x5F710 | 19 | Gfx_NextLineResourceId |
| 0x5F730 | 19 | Gfx_NextNamedResourceId |
| 0x5F750 | 19 | Gfx_NextImageResourceId |

## Evidence and caller scope

Identity-first inspection is retained in
build/graphics-tracked-allocation-ghidra.json. Only the generic enumeration
and secondary wrapper are defined in Ghidra: nine successful identity/function
requests, with20 undefined-function errors excluded from successful evidence.
The remaining functions have established authenticated FPO extents; complete
PE instruction decoding covers each through RET, without trimming or padding.
build/tracked-allocation-raw-ghidra.json authenticates all seven complete
ranges and six caller windows after identity verification.

Independent executable E8/E9 scanning finds four direct calls to the generic
search at VAs45F6FA/45F71A/45F73A/45F75A, from its four wrappers. The secondary
wrapper has calls at463DAA and463E16 within inventory RVA63CD0. Full caller
range decoding checks every call boundary; the parent consumes EAX, checks
against -1 and iterates IDs. Ghidra lists only one of the generic search's
four callers; the PE evidence covers all four. No direct call/jump is found
for the tracked allocator/free or the other three wrappers. Reachability and
unseen indirect use are not invented.

All addresses reuse existing canonical controls and layout assertions:
primitive-record VA51FC88 (16 bytes), secondary520360, line51FE30,
named5203B8 and image520380. No global, header layout or new correspondence
is added. The cached-capacity scan uses the established capacity/records
offsets8/12. These functions belong beside the existing allocator and pointer
table growth, not in a duplicate translation unit or state clone.

## Allocation and release behavior

The allocator takes a DWORD byte size and returns a pointer. Size zero returns
NULL without accessing control state. Otherwise it caches the signed cursor
at prefix0, checks live signed capacity, and on exhaustion calls the complete
Gfx_GrowPointerTable followed by Gfx_AllocBytes. The returned allocation is
not entered into the table on that growth path: this original behavior is
retained rather than changed to retry the tracked path.

The ordinary path reloads prefix0, and if signed prefix1 is lower, writes
reloaded cursor minus one to prefix1. It calls raw malloc, reloads records,
stores the unchecked allocation at the cached cursor slot and scans forward
while entries are nonzero and the cursor is below live capacity. It reloads
records before publishing the resulting cursor, then returns the original
slot through that cached final records pointer. Allocation failure, malformed
negative cursor and state mutations are not given new guards or repairs.
Unsigned address/offset arithmetic preserves DWORD wrapping; signed index
increment is bounded by the checked signed capacity.

The free helper ignores NULL and unknown pointers. It scans from slot zero
against live capacity, reloads records on a hit, clears the first matching
slot before raw free, then compares its index to the live cursor and lowers
the cursor if needed. Duplicate pointers are not all cleared. Prefix1 is not
updated. The void interface does not claim a defined historical return value.

## Enumeration behavior

The generic helper takes signed current ID and a pointer control. It reads
capacity before checking current ID, returns -1 for current>=capacity or
current<0, then starts at current+1. With no remaining index it returns -1
without loading records. Otherwise it caches records, reads each DWORD slot
and returns the first nonzero slot's index. Capacity remains cached. There
are no NULL/table/overflow guards beyond the original signed comparisons.
Wrappers pass the canonical controls and return the raw EAX ID; Ghidra's
inferred void signatures are not used to erase that original return behavior.

## Compiler exception and strict results

Complete-unit pinned VC++4.2 builds match free79, enumeration61 and all four
19-byte wrappers, adding six relocation-aware matches and216 matched bytes.
An unsigned capacity local with explicit signed comparisons makes the61-byte
search exact. No compiler profile change is retained.

The allocator has the complete151-byte extent but remains three bytes different:
CMP operand/branch direction at VA45F4FE/45F504 and a scale-one SIB base/index
choice at45F522. Its first C form differed by16 bytes. A signed cursor local
and a documented code-free `__asm { }` scheduling barrier reduce this to three.
The barrier is necessary to retain the original records-load-before-cursor-store
order at45F545/45F54A: without it VC4.2 moves the live load after the store,
changing accesses on a readonly-control fault. It emits no instructions and
copies no original instruction bytes. Reproducible complete-unit results are
in build/tracked-allocator-type-trials.json; further address/prefix C forms
in build/tracked-address-form-trials.json give no improvement and are restored.
This is a narrow compiler scheduling exception, not a guessed historical
assembly implementation or a relaxed comparison.

## Current execution checks and limits

The focused manifest's tracked-allocation-paired.json binds a991-case paired
execution of all seven new functions plus actual Gfx_GrowPointerTable and
Gfx_AllocBytes source. Only raw malloc/free are explicit service models;
source execution has no original fallback and guards every complete code extent.
Cases include empty/full/sparse tables, growth and the untracked fallback,
zero-size/NULL allocations, unknown/duplicate pointers, negative indices and
capacities, invalid tables/controls, readonly controls and allocator/free state
mutations. There are79 fault cases and563 independent return/table oracles.
Fixture data, fixture access order, fault addresses and allocator/free call
traces agree; defined EAX results, normal cdecl cleanup and callee-saved
registers agree. Stack memory access traces are outside this fixture-data scope.
Four full processor-state differences remain on readonly prefix1 writes,
from the allocator's reversed CMP; these are unfinished. The existing grow
helper also remains different and is not promoted by these checks.

All established matches are protected by the full workflow and actual-index
gate, with SQLite and dashboard exports refreshed together. These are not
native heap/game validation, complete linking, original layout or executable
equality claims. The independent LISA region blocker and unresolved link
symbols remain open. Failed search/slope/compiler trials from this batch are
recorded in their respective evidence notes with original source/config restored.


## Complete native allocation schedule follow-up

Fresh build/resource-memory-schedule-ghidra.json authenticates all151 original
bytes after program identity; no direct Ghidra xref is found, and unseen indirect
reachability remains unclaimed. The full source producer now retains memory-
versus-EAX prefix1 comparison/JGE, original publication SIB and all original live
records/capacity reloads. Size zero bypasses control reads. Growth still delegates
to untracked Gfx_AllocBytes and never inserts that allocation in the table.
Unchecked raw malloc, prefix1=cursor-1, wrapped slot addresses and final records-
load-before-cursor-store remain. The existing pointer-control assertions and
canonical backing are preserved; native cdecl offsets include real saved words.

The documented symbolic exception follows earlier rejected C type/address/loop
forms. New declaration-bearing native producers regress existing matches and are
rejected. The combined complete-TU producer in resource-memory-native-minimal-
candidates/all.c matches151, secondary86 and packet102 with no established match
lost. It retains no unused local, opcode payload, filler, new backing or guessed
address. See the appended windows_graphics_copy_refinement.md for fresh paired
execution scope, independent oracles, explicit grow/malloc models, full queue,
staged gates and remaining native heap/game/layout/equality limits. Historical
991-case partial-state evidence above is not reused as a fresh receipt.


## Tracked-free context preservation with lookup

Fresh build/resource-lookup-free-ghidra.json reauthenticates79-byte free and
119-byte lookup plus reported references. Ten complete-TU C free forms preserve
source intent but emit reversed comparison operands once lookup's native producer
is installed. The accepted symbolic free retains the entire existing79-byte
instruction/reference tuple, including first-duplicate clearing before raw free,
live cursor comparison after the call, signed bounds, exact pop/return and fault
state. Its void interface stays unchanged. No new matched bytes are counted for
this already matched function. See the appended windows_named_resource_lookup.md
for the eleven full producers,668-case/129-start fresh four-body probe, explicit
free model and full/staged preservation gates. All old control/data/header/range
assertions remain; no original code bytes, dummy locals or new backing are used.
Pointer-table growth remains different. Native heap/game/layout/equality remains
unfinished.

## Signed resource-table scan at RVA 0x5F770

The 61-byte iterator first reads the signed capacity. It rejects a negative
or exhausted current ID before fetching the slot table. If another ID lies
within the cached capacity, it loads the pointer and probes one four-byte
slot per iteration. A nonzero slot returns its ID. Exhausting the table
returns -1. The four 19-byte callers at RVAs 0x5F6F0, 0x5F710, 0x5F730
and 0x5F750 pass the secondary, line, named and image controls directly.

The historical C implementation survives in commit `1624757e`. In the
current owner a signed in-place cursor preserves the native comparison order
and the conditional pointer load. The read-only volatile view retains those
accesses when the actual control or table changes. The 1,056 paired execution
cases inspect all four callers, exhausted and negative IDs, wrapped table
addresses, 276 access faults and 90 mid-scan slot changes. The prior mnemonic
implementation remains available in Git. Compiler experiments in the complete
graphics owner leave the historical C or C++ attribution open.

## Expanded current-owner context review

Fresh identity-first discard-only Ghidra inspection authenticates all nine
selected complete original bodies and reported caller windows, including the
lightmap baker at RVA0x63CD0. The capture has54 responses and SHA256
20b02f1a158d8bc28e68163b8ec26acaa328a9ade4dd2b2242de2f1cb6c05f78,
under build/graphics-iterator-next-context/ghidra. Every memory read agrees
independently with the authenticated PE; all reported xref pages are complete.

Three current complete-owner C controls compile all105 functions with the
retained pinned profile and unchanged headers. The assembly control and the C
iterator in its existing definition position both retain99 matches and six
differences, including all data contributions. Moving the C definition after
the baker, with its real prototype used by the four callers, still matches
the61-byte iterator. It regresses the previously matching resource rotation
at0x5EA20 (282 to284 bytes) and mesh-file loader at0x61A90 (one differing byte
at offset38). That definition-order trial is rejected.

The retained C position changes1,222 raw compiler bytes in the already-different
lightmap baker. Its rebuilt extent remains3,271 bytes against the original
3,760, with142 relocations and the same source frame. The baker's source body is
unchanged; its reconstruction remains unfinished. Compiler-local switch labels
also receive new names in the primitive copy/free and mesh-format dispatcher.
Their actual section offsets and complete placed instructions remain equal.
No comparison, extent or source-form preservation rule changes. These C
controls do not establish the historical C or C++ language.

## C++ core recovery and preserved parent

The tracked-free79 and generic iterator61 have moved to the direct complete
`graphics_table_walk.cpp` owner with verified C linkage and canonical shared
state. Four table-specific C wrappers stay in graphics_resources.c. The free
body is now ordinary high-level source. Complete-owner controls preserve every
old instruction/data/public tuple, including the unfinished lightmap baker;
only compiler-local label spellings and free's now-native compiler FPO differ.
The selected C++ frontend does not establish original language. See
[the fresh evidence and full preservation requirements](windows_graphics_table_walk_cpp.md).
