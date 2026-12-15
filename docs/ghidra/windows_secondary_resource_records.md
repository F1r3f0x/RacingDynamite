# Windows secondary resource records

Owner: existing complete graphics_resources translation unit. Semantic function
names and opaque fields are analysis descriptions; historical names and original
source filename remain unknown. Authenticated target SHA-256:
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.

| RVA | Original bytes | Source function |
| --- | --- | --- |
| 0x5F690 | 86 | Gfx_CopySecondaryResourceDescriptor |
| 0x5F7B0 | 245 | Gfx_SecondaryResourceOpNative |
| 0x5F8D0 | 61 | Gfx_StoreSecondaryResourceDescriptor |
| 0x5F910 | 61 | Gfx_LoadSecondaryResourceDescriptor |

## Instructions, callers and layout

Identity-first Ghidra responses in build/secondary-descriptor-copy-ghidra.json
and build/secondary-resource-operation-ghidra.json contain18 successful requests
covering identity, metadata, complete instructions, pseudocode and callers.
All four functions are defined and no response is truncated.
build/secondary-resource-raw-ghidra.json independently authenticates the four
complete ranges and15 caller windows, after identity verification. Executable
E8/E9 scanning and full inventory-range decoding verify every caller boundary.

The selector is called at VAs45E7B1/461DA6/461E39/463050/463DC2/463E38/464672/
468381. These callers consume the output descriptor rather than a defined return
value. Store has its direct call at45F88F in the record operation; load is called
at45F6C8 in the selector. Registration callers are461DE0/461E83/463128/464B58/
46847F; they use its raw EAX ID, including zero/failure and caller list updates.
The15 transfers are retained in build/secondary-resource-transfers.json.

The operation pushes0x60 at VA45F878 before calling Gfx_AllocBytes, proving a
96-byte record. Copy-in/out accesses start at record+52 and end at+95. The
44-byte descriptor consists of a24-byte prefix copied with six forward DWORDs,
a12-byte aggregate copied with three sequential DWORD load/store pairs, and
DWORDs at offsets36/40. Its corresponding record offsets are52/76/88/92.
New local opaque types assert sizes44/12/96 and offsets24/36/40/52. The first
52 record bytes are left opaque and untouched; no field meaning is guessed.
Existing public headers, types, layout assertions and owned globals remain intact.

The default backing is the already established11-DWORD array at VA51FBC8;
the pointer control is the existing canonical16-byte secondary control at520360,
with cursor at0, signed capacity at8 and records at12. No new address mapping,
alias storage or default backing is introduced.

## Behavior

The selector reads live signed capacity before checking the ID sign. IDs at or
above capacity, IDs<=0 and NULL table slots copy all44 default bytes. Other IDs
call the actual extraction helper on the selected record. Neither destination
validation nor a new failure return is added. Its void interface does not invent
a defined EAX value for paths where the original only leaves scratch values.

Copy-in and copy-out retain the observed24/12/4/4 access partition, ordering and
field widths. Pinned VC4.2 inlines the24-byte memcpy as the authenticated forward
REP MOVSD sequence; the12-byte typed aggregate and two scalars match the remaining
instructions. Overlapping buffers are checked against the actual generated code;
this is not a portable-language promise about overlapping memcpy. Direction flag
is clear under the tested ordinary cdecl entry contract.

The operation takes a nullable descriptor and signed ID. NULL descriptor deletes
only positive IDs below live capacity: it loads the old record, calls existing
Gfx_FreeBytes even for NULL, reloads records, clears the slot, then possibly
lowers the live cursor. A free callback can change which table gets cleared.
Deletion returns zero. It neither clears before free nor adds ownership work.

For a nonnull descriptor, nonzero IDs must be positive and below capacity.
ID zero selects the live automatic cursor, growing the table and retrying until
that cursor is below capacity. It caches the selected ID, scans subsequent slots
against live capacity, publishes the next cursor, and uses the selected record.
An automatic cursor of zero is retained even though zero is also the failure
return and default-selector sentinel. Provided IDs do not advance the cursor.
Missing records are allocated with96 unchecked bytes through Gfx_AllocBytes.
The slot address is cached across allocation; the record table is reloaded before
copy-in. Existing records are reused. Only52..95 are written, leaving the opaque
prefix's allocation contents unchanged. There are no new NULL allocation guards,
metadata initialization, bounds repairs, free-on-replace or field clearing.

## Strict compilation results

Both61-byte leaves match every original byte with no relocations. This adds two
relocation-aware matches and122 matched bytes. The selector's full86-byte extent
has two differing comparison/branch bytes. The operation builds235 versus245
original bytes; an explicit cached byte offset follows the original slot handling
and improves on the initial222-byte form, but does not establish a match.

Selector type trials in build/secondary-selector-type-trials.json and operation
flow/type trials in build/secondary-operation-flow-trials.json produce no exact
match and are restored. Complete-unit comparisons remain strict: no instruction
copying, padding, compiler profile change, assembly exception or byte normalization
is introduced. Both nonmatching functions remain unfinished reconstruction.

## Historical execution evidence and limits

The focused manifest's secondary-records-paired.json binds1,124 paired cases and
secondary-records-cases.json retains individual results. Seven actual functions
execute: these four plus Gfx_GrowPointerTable, Gfx_AllocBytes and Gfx_FreeBytes.
Only raw malloc/free are explicit service models; no original code fallback is
used for source execution and every complete code extent is guarded.

The corpus covers unaligned and overlapping copies, default/output/control aliasing,
zero/negative/out-of-range IDs and cursors, empty/populated tables, registration,
replacement and deletion, growth, NULL allocations, invalid/readonly/guarded memory,
partial writes, and allocator/free mutations of cursor and table pointers.
There are259 fault cases and434 independent forward-DWORD copy or record/cursor
oracles. Fixture data/access order, fault addresses, allocator/free traces and
actual source-callee arguments agree, as do defined registration EAX, normal
cdecl stack cleanup and callee-saved registers. Stack-memory traces and native
heap behavior are outside that fixture scope. The growth oracle explicitly
discards entries beyond the old capacity rather than assuming they are copied.

There are197 full processor-state differences:182 selector cases (130 normal,
52 fault) and15 faulting operation cases. They remain explicit, including flags
from the reversed comparison and operation fault context/instruction placement.
The exact leaves have no observed processor-state differences in this corpus.
This is not runtime equivalence or native game validation, and the existing
Gfx_GrowPointerTable remains different.

Full workflow completion, tests, artifact/provenance/export audits and the actual
staged rebuild protect every established match and synchronize SQLite plus both
dashboards. The LISA region mapping blocker, unresolved production-link symbols,
original executable layout and byte-for-byte executable equality remain unfinished.

## Historical allocation and release schedule

The fresh, identity-first Ghidra read covers 81 instructions and five
direct call sites. The original retries selection after growing the table.
On release it reloads the table after the free, then clears the slot and
possibly lowers the allocation cursor. During allocation it keeps the
previous slot address for pointer publication, then reloads the table
before passing the record to the descriptor writer. The signed branch for
an existing ID uses flags from the original test before reading capacity.

Complete-owner C variants emitted 235 or 239 bytes. The symbolic inline
implementation matches all 245 bytes after verified relocations. Its
declaration precedes the descriptor helpers and its definition follows
the store helper. This source placement preserves the already matching
projection, rotation and color cube bodies. The original linked order is
specified independently by the authenticated code order.

The graphics frame verifier checks the original 12-byte prologue, four
saved registers, two argument words, and all three epilogues. The source
object's placeholder FPO row is replaced only in the production linker
input copy, and the linked debug overlay verifies the resulting row.

## Reviewed C operation

The [C operation](../../decomp/src/graphics_resources.c) retains the two
different table lookups during allocation. If the allocator redirects the
table, the old slot receives the new pointer and the current slot supplies
the record for the descriptor write. Freeing also consults the current
table after the callback. A null slot still reaches the release service.
An allocation failure can reach a descriptor write through a null record.

The [differential cases](../../tests/mesh_secondary/contract.py) use the
Windows descriptor writer and controlled growth, allocation and free
services. They compare slot reads, cursor changes, call order, fault
boundaries and the return ID. The [native fixture](../../tests/mesh_secondary/caller.c)
checks creation through mesh placement, reuse and release. Returning zero
on successful publication loses the mesh ID and fails the fixture.
The [review](../../tracking/behavior/0x5f7b0.json) excludes general heap
behavior, concurrent changes and exception recovery. The original frame
comparison above describes the archived assembly implementation.

The C retry loop now samples the cursor before capacity, including after a
growth call. The [record replay](../../tests/mesh_secondary/contract.py)
compares the two reads in order and exercises registration through the native
mesh placement caller. The replay uses controlled growth responses.
