# Named resource registration and name-pair index

See the [production C tests for name insertion and rehash](../ports/graphics-growth.md) for current behavior and limits. Earlier matching results below describe historical builds.

Baseline `4154e52` has 465 relocation-aware matches, 473 different functions,
one blocker and 939 reconstructed functions in 99 complete translation units.
This batch stays in the existing `graphics_resources.c` owner. The authenticated
Windows image SHA256 is
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
All addresses below are original preferred VAs/RVAs, not linked-source placement.

| Routine | RVA | Original/source bytes | Focused result |
| --- | --- | --- | --- |
| Gfx_HashResourceName | 0x63790 | 72 / 72 | relocation_match |
| Gfx_NamedPrimitiveOpNative | 0x60DE0 | 419 / 410 | different |
| Gfx_RemoveNamePair | 0x63860 | 226 / 233 | different |
| Gfx_InsertNamePair | 0x63950 | 79 / 79 | different, 18 bytes |
| Gfx_GrowNamePairs | 0x639A0 | 120 / 115 | different |
| Gfx_ShrinkNamePairs | 0x63A20 | 133 / 133 | different, 8 bytes |

These six complete source functions cover 1,049 original code bytes. Only the
72-byte hash is a new function match. The other five remain unfinished, as do
their processor-state differences. There are no instruction blobs, guessed
addresses, new backing, assertion removals, comparator changes or unit splits.

## Instruction and caller evidence

Fresh identity-first Ghidra evidence is retained in
`build/named-primitive-registration-ghidra-next.json` (five requests),
`build/resource-name-index-ghidra-next.json` (13), and
`build/resource-name-rehash-ghidra-next.json` (nine). Existing copy dependencies
were re-inspected in `build/named-copy-order-ghidra-next.json` (13).
All requests complete successfully; full disassembly/xrefs have no further pages.

`build/named-registration-raw-next.json` authenticates all six complete ranges
and 18 caller windows after identity (25 requests). Independent executable-section
E8/E9 scanning, retained in `build/named-registration-transfers.json`, finds
seven registration calls, four hash calls, two removal calls, three insertion
calls and one call each to grow/shrink. Ghidra lists only five registration
callers. The scan and instruction boundaries are checked against original bytes;
Ghidra's inferred names/signatures are not ABI proof. In particular its void
hash pseudocode omits the live EAX arithmetic, which callers actually consume.

The registration uses the existing named control at VA `0x5203B8` and pair
control at `0x520370`. Both are already owned and mapped; no duplicate table,
state alias or new data correspondence is introduced. The packed descriptor is
the established 77-byte view, and its existing layout assertions remain intact.

## Hash and C scheduling

The hash processes signed bytes until NUL. The first two bytes of each group
multiply the current 32-bit value by 257 and add the sign-extended byte. The
third multiplies by 33, adds its signed byte, and adds one. Arithmetic wraps
at 32 bits; case and high-bit bytes are retained, and NULL still faults.

The source spells out those three stages. Advancing the C cursor after each
hash update produces the original MOV/cursor increment/shift scheduling, while
advancing before the update or within its intermediate stages leaves nine
bytes different. Whole-unit trials and unchanged-other-body checks are retained
in `build/resource-hash-order-trials-next.json`. The successful focused manifest
is `build/matching/1075dbcec49845babeffb0ab5bd410ce`.
The complete 72-byte source/original hash is
`0f52e73d94c2eb0e45c8494a47f99f60b2205d85a14a694ad5ebf35d6ebcb1b1`.
It has no relocations and uses ordinary C with no assembly exception.

The existing packet copier RVA60D70 also improves from four differing bytes to
three: retain the real allocation return in its observed EAX result variable,
publish that value, then cache the output pointer and reset the copy counter.
Its entire extent remains 102 bytes. Existing instruction-free publication
barrier and raw result contract remain; comparison/branch and copy-address
operands are still different. This is not a new packet-copy match.

Definition-order trials of the unchanged packet function produced no match.
Whole-unit /G3, /G4 and /GB candidates added none, while /G5 regressed eight
established matches. Those processor/configuration trials are discarded;
`decomp/matching.json` is unchanged. Artifacts are
`build/named-copy-definition-order-trials-next.json`,
`build/packet-publication-trials-next.json` and
`build/graphics-resource-processor-trials-next.json`.

## Registration and index semantics

Registration accepts a source descriptor and an ID. ID zero searches from the
live next-ID cursor, growing the existing pointer table in 1,000-entry steps
when needed. Other negative/out-of-capacity IDs return zero. It captures a
slot for unchecked 77-byte allocation, reloads the current record table, copies
19 DWORDs plus one byte, duplicates the current prefix name, inserts the new
name hash/ID pair, then duplicates the current parameter packet stream.

Replacing/deleting first hashes the old current name, removes its ID from the
pair index, and frees current prefix pointers at offsets 0 and 33. These are
not the temporary descriptor's ownership fields at 37/41. It preserves the
original repeated live table reloads and captured record pointer across calls.
Deletion clears the slot and may lower the signed next-ID cursor, then returns
zero. Replacement/allocation returns the selected ID. Owned-field/tail bytes
are copied unchanged; no new cleanup, rollback, NULL-name check or stale-pointer
repair is added. Allocation failures and aliases retain partial publications.

Pair storage has 8-byte key/ID entries, zero ID as the empty marker, a capacity
word, tracked-count word, mask and pointer in the existing 16-byte control.
Insertion probes linearly using its captured mask, writes key, reloads storage
for the ID write, increments the tracked count and grows when twice that count
exceeds signed capacity. Removal probes by ID from the supplied hash bucket,
uses the exact original signed circular-gap conditions and ordered move/clear
stores, then can shrink even when no ID was removed. Equality cases in the
original gap conditions are preserved rather than replaced with a generic
hash-table deletion algorithm.

Grow allocates old_capacity*16, zeros two entries per old slot, doubles live
capacity and computes live_mask*2+1. Shrink uses the original masked allocation
size and signed halves for its zero count, live mask and live capacity. Both
capture old storage/capacity, publish allocation before clearing, reinsert
nonzero IDs through the actual insertion routine, and free old storage last.
Neither resets the tracked count before reinsertion. Recursive resizing and
count inflation are retained: growing a 16-slot table with nine occupied entries
and tracked count nine ends at capacity 64 and tracked count 26, still with nine
entries. These observed details must not be repaired or normalized.

## Execution, preservation and limits

The focused path is `build/named-registration-focus.path`. Its fresh
`resource-name-index-paired.json` executes eleven complete source functions,
including all six new bodies and actual pointer-table growth, allocation/free
wrappers, string and packet copy. Only underlying CRT malloc/free are explicit
models. All source execution remains inside its actual compiled function extents
or those two model entries; unmapped instruction fetches fail the probe.

The 546 cases include 35 faults and 350 independent oracles. They cover every
nonzero byte value, all hash alignments, NUL/group boundaries, guarded/readonly
names, collisions and wrap, absent IDs, zero/negative IDs, negative/zero/extreme
capacities, recursive grow/shrink, NULL allocation, readonly slots/counts,
source/self overlap, and allocator/free mutations. Fixture memory, ordered
accesses, full source call-graph arguments, services and fault addresses agree;
callee-saved registers/stack and defined hash/registration EAX results agree on
returns. Hash cases additionally compare all general registers, flags and IP.
Other measured processor state differs in 55 cases, explicitly unfinished.

The prior copy-chain probe is rerun against these current objects: 2,456 cases,
538 faults and 1,252 independent oracles preserve its memory/service/return
scope. Its 1,069 processor-state differences remain explicit. No allocator
model is a native heap, filesystem, game or exact executable validation claim.

Full workflow completion and actual-index gates protect all 465 established
matches. Thirty-five prior graphics bodies/references remain byte-identical;
only the declared packet copier improves one operand byte. Other 98 complete
units and all owned/common data must remain unchanged. Required 163 tests,
fidelity/provenance audits, export checks and a fresh production link diagnostic
remain part of the batch. SQLite and both dashboards distinguish the new hash
match from the five new differing source functions. The LISA multi-range blocker,
remaining race link roots, native execution, original layout and exact executable
equality remain unfinished.


## Complete recursive mutator schedule follow-up

Owner remains graphics_resources, full production translation unit. This batch
recovers insertion63950/79, growth639A0/120 and removal63860/226. Existing C
shrink63A20/133 stays matched and unchanged. Original interfaces,16-byte controls,
8-byte entries,77-byte descriptors, canonical storage and every layout assertion
remain. Fresh identity-first read-only build/resource-table-rehash-ghidra.json
authenticates the five inspected full bodies and all reported caller windows.
Original program SHA256 remains7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.

Nine fresh complete-TU C forms under resource-table-c-candidates and two lookup
forms rebased on the accepted mutators under resource-pair-lookup-c-candidates
recover no full match. They exercise real allocation-result/cached-count reuse,
key capture, zero-marker reuse and a live-load scheduling barrier; no dummy local
is introduced. All those candidates are rejected. Six initial symbolic producer
trials and fifteen corrected name-pair combinations retain actual complete source,
objects, commands, hashes and every owner-match regression in result.json files.
The initial removal candidate branched two bytes too early at4638FC, redoing the
comparison instead of entering the MOV at4638E0. It is rejected and corrected;
no result or original byte is masked. The accepted three-mutator combination is
resource-pair-native-combinations/Gfx_InsertNamePair-Gfx_GrowNamePairs-Gfx_RemoveNamePair.c.
It preserves every606 prior match. Larger combinations regress old matches and
are rejected, even when their selected functions match in isolation.

The symbolic native exception preserves captured insertion mask/storage, live
storage reload for the ID store, retained-count growth bug, raw wrapped allocation
requests, captured rehash entry count, live mask/capacity publication and original
clear/read/call/free ordering. Removal retains its unusual signed circular-gap
conditions, equality cases and zero-ID marker, key/ID move-before-clear order,
ID-based probe, live shrink decision even when no entry is removed and physical
cdecl stack/exit behavior. No generic hash-table replacement or count reset is
introduced. Every instruction is source assembly; there are no instruction blobs,
_emit/data opcodes, filler, address guesses, owner splits, layout/range changes,
compiler flag changes or weakened comparison. Stack offsets account for actual
saved words; control fields/entry widths use the existing asserted layouts.

Fresh /tmp/probe-resource-pair-mutators.py executes all four actual original and
source insert/grow/remove/shrink bodies, including real recursive calls. Only
raw CRT malloc/free are explicit models; source has no original-code fallback.
It compares every step's GPR/EIP/EFLAGS and physical x87 fields/registers, full
ordered memory accesses, fault state, complete fixture/stack bytes and call graph.
Independent valid-table scalar oracles check retained-count resize behavior,
allocation request sizes and resulting key/ID sets. Collision/wrap and later-ID
removal fixtures reach the native move block; valid slow cases receive a larger
observation budget. Malformed/full-table bounded walks remain unfinished
observations. Aliases, null allocations, signed/odd/extreme capacities, readonly
and guarded control/storage, malloc/free mutations and incoming DF are observed.
These are modeled-heap component checks, not native heap/game/exception delivery
or executable certification. Focused/full and actual-index receipts must bind
fresh objects and script hashes. Lookup and pointer-table growth remain different.

Full workflow protects all prior matches and records every real differing sibling
context change. SQLite, SQL, inventory, registry and both dashboards export one
snapshot. Required tests, fidelity/provenance/history/data/export audits, production
link diagnostic and the normal actual-index rebuild gate remain mandatory. The
LISA mapping blocker, unsourced link roots, complete layout and exact executable
equality remain unfinished.

The final focused corpus contains753 cases:714 returns,27 faults and12 bounded
malformed/full-table walks, with all237 instruction starts reached in both lanes.
Independent table/resize/request oracles pass667 cases. Actual call counts include
4514 insert,532 grow,293 remove and203 shrink entries. The observation budget is
not a production cap; bounded fixtures are not claimed to terminate or complete.
Three unchanged-source differing sibling bodies change compiler output; two
additional instruction-identical bodies only rename same-offset local LABELs.
These remain subject to fresh full and actual-index preservation checks.

## Subsequent complete callee match

The419-byte60DE0 operation is now matched in its complete owner;see
windows_named_primitive_operation_match.md for current producer/context/native
evidence. Earlier differing-callee statements describe the earlier batch. No
legacy,hash,pair,copy or countdown producer loses its established match.
