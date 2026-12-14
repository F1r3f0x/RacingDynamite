# Tagged primitive descriptor lifecycle

Owner: existing graphics_resources translation unit. Names and opaque fields
are semantic analysis labels, not recovered historical names. Original target
SHA-256: `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.

| RVA | Original bytes | Source function |
| --- | --- | --- |
| 0x5FA60 | 134 | Gfx_InitPrimitiveKind1 |
| 0x5FBE0 | 99 | Gfx_InitPrimitiveKind3 |
| 0x5FC50 | 89 | Gfx_InitPrimitiveKind4 |
| 0x5FCB0 | 77 | Gfx_InitPrimitiveKind5 |
| 0x5FD00 | 290 | Gfx_InitPrimitiveKind1Capacity |
| 0x60000 | 89 | Gfx_FreePrimitiveOwnedFields |
| 0x60060 | 232 | Gfx_FreePrimitiveCurrentFields |

## Evidence, callers and storage

Identity-first Ghidra responses in build/primitive-descriptor-lifecycle-ghidra.json
contain29 successful requests for metadata, instructions, pseudocode and callers.
All seven functions are defined, with no truncated response. The existing FPO
ranges remain authoritative for full comparison, including the current release's
embedded switch table which is not treated as additional executable instructions.
build/primitive-lifecycle-raw-ghidra.json authenticates seven entire ranges and
20 caller windows after identity verification (28 successful requests).

Independent executable-section E8/E9 scanning and full caller-range decoding
confirm20 direct calls. Constructors1/3/4/5 are called at45FE70/45FE94/45FEA6/
45FEB8 by RVA5FE30. The capacity constructor has calls45FECC/45FEE3/45FEFA,
with counts100/10000/100000. Owned release is called at45E9FC/45EA0C/462052/
46207E/4623A6/4624CC/463DFC/4646E9/464B68/46822C/468239. Current release is
called at46019F/460237 inside RVA60150. The transfer inventory is retained in
build/primitive-lifecycle-transfers.json; output/cleanup arguments and caller
use of scratch returns are checked without inventing a defined return value.

No new globals or address correspondences are needed. These routines call the
existing complete Gfx_AllocBytes and Gfx_FreeBytes dependencies. New local types
assert a minimum60-byte descriptor view: name0, scalar bits4, flags8, owned
name12, owned parameters16, six auxiliary pointers20..43, opaque44..51, kind52
and current parameters56. This is not a claim about larger caller allocations.
The existing37/77-byte named-primitive types and every public header remain
unchanged; they are distinct views.

Kind1 parameters are36 bytes: count0, storage pointers4/8, count12, pointers16/
20/24/28, opaque32. Kind4 parameters are packed45 bytes: nine DWORDs, byte36,
unaligned DWORDs37/41. Fourteen size/offset assertions retain these access facts;
no payload meaning or surrounding allocation is guessed.

## Construction behavior

Default constructors initialize only observed header fields: name0=NULL,
scalar bits4=0x3F800000, flags8=0 and kind52. Store order is preserved for each
constructor, including different order for kind3. Allocation failure is unchecked.

Kind1 allocates36 bytes and zeros all nine DWORDs. Kind3 allocates36 bytes,
stores zero to offsets0/16/32,256 to offsets4/8/12 and0x42C80000 to28;
offsets20/24 remain untouched.
Kind4 zeros its45 bytes with the observed nine DWORD, byte, unaligned DWORD,
unaligned DWORD accesses. Kind5 allocates20 bytes and zeros five DWORDs.

Each constructor reads the live name before publishing parameters56, then
publishes that name to owned12 and reloads parameters56 into owned16. Kind1
reloads the live parameter pointer before each mirror of payload pointers4/8/
16/20/24/28 into owned auxiliaries20..40. Kind5 mirrors payload16 into owned20;
kinds3/4 leave those auxiliaries untouched. No blanket header clearing is added.

The capacity constructor also sets kind1, but allocates36 bytes plus six arrays
using wrapped DWORD sizes12*n, live count0*8, cached n*16, live count12*16,
live count12*8 and live count12*4. It stores count0=n and later count12=n;
allocation callbacks may change other live fields. It initializes16-byte records
at storage16 as `[3,0,0,0]` against live signed count12, and zeros DWORDs at
storage28 against that live count. Other array contents remain untouched.
Negative/zero/overflowing sizes, unchecked NULLs, partial faults and pointer
aliasing are preserved, without saturation, extra allocation guards or cleanup.

## Two separate release paths

Owned release frees live fields12 then16, reads the live kind, and frees six
owned auxiliaries for kind1 or only owned20 for kind5. It does not reread kind
inside the six-element loop, clear fields, deduplicate aliases or inspect current
parameters. The C switch reproduces the complete original89-byte body.

Current release frees name0 before reading kind. Kind1 reloads parameters56
before each child free at payload4/8/16/20/24/28 and before freeing the parameter
block itself. Kinds2/3/4 free only the current block. Kind5 frees payload12,
then reloads/frees the block. Unknown kinds perform no additional release.
The kind5 payload12 access is deliberately distinct from the constructor's
payload16 mirror and owned release's owned20. Free callbacks can alter the live
fields; no caching or ownership correction replaces these reloads.

Its232-byte COMDAT includes211 instruction bytes through RET, one NOP and a
20-byte generated five-entry switch table. The original JMP table displacement
and all five entries have authenticated HIGHLOW fixups; source COFF LABEL targets
resolve within the same complete matched region. The full comparison includes
every code/table byte and addend, with no trimming, copied table/instruction bytes,
new global label guesses or comparison changes. The source switch generates it.

## Strict results and execution scope

Four default constructors and both releases match their complete original ranges:
six relocation-aware matches,720 matched bytes. The capacity constructor remains
different in eight prologue bytes of its290-byte extent. Its first form differed
by21 bytes in loop/register scheduling; retaining an early zero counter gives
the original loops but different argument-load/register-save/zeroing order.
Further counter forms are retained in build/primitive-counter-trials.json; inferior
forms are restored. No assembly exception or compiler setting change is introduced.

The focused manifest's primitive-lifecycle-paired.json binds402 paired cases and
primitive-lifecycle-cases.json retains individual outcomes. Nine actual functions
execute (these seven plus allocator/free), with only raw malloc/free as explicit
models, no source-original fallback, and code-extent guards excluding switch-table
data from execution. The original six switch fixups come from PE relocation
records; compiled counterparts come from scoped COFF labels.

Cases cover packed/unaligned headers, untouched poison bytes, NULL and guarded
allocations, partial writes, wrapped/negative/zero counts, both live counters,
allocation aliases and mutations, typed cleanup including unknown kinds, repeated
or NULL pointers, readonly/guarded inputs, and actual constructor-to-release
sequences. There are153 fault cases and52 independent full fixture/size/free-order
oracles. Fixture data and access order, fault addresses, modeled allocator/free
traces and ordinary source-callee arguments agree. Normal cdecl stack cleanup and
callee-saved registers agree. Guarded unreadable stack arguments are recorded as
unreadable rather than read by the probe's argument tracer.

One full processor-state discrepancy remains: a capacity-constructor stack argument
at a protected page faults after a different register-save/zeroing sequence. It is
unfinished, despite equal data/fault address. Stack memory traces, native heap/SEH,
complete game behavior and executable equality are not certified by this probe.

Full workflow completion,163 tests, artifact/provenance/export audits and the
actual-index rebuild protect prior matches and synchronize SQLite and dashboards.
The projection constructor, other missing bodies, LISA discontiguous-region blocker,
unresolved production link and original layout/equality remain independent work.

## Reviewed publication and cloning

The [line table operations](../../decomp/src/graphics_resources.c) use 60-byte
primitive records. Descriptor requests for IDs 0 through 4 select kinds 1
through 5. IDs 5 through 7 select a kind 1 template with capacity 100,
10,000 or 100,000. Negative and out-of-range IDs fall back to template 0.
An in-range ID above 7 follows its slot even when the slot is empty.

[Publication](../../tracking/behavior/0x60150.json) accepts explicit positive
IDs below capacity. Deletion skips IDs 1 through 7. Replacement releases
current fields, reloads the slot, allocates if necessary and copies the whole
descriptor before cloning its name and selected parameters. The copied
ownership pointers can still refer to the input allocations.

[Cloning](../../tracking/behavior/0x5fe30.json) records owned fields on the
output. Kind 1 records six auxiliary pointers. Kind 3 has an unusual transfer.
The fresh parameter pointer goes into the **source**, while the copy keeps
the previous pointer as both its current and owned parameters. Changing the
copy helper's destination would change which allocation each release uses.
Each kind check reads the live tag again.

The [comparison](../../tests/primitive_records/contract.py) uses controlled
constructors, copiers and heap services. It checks overlapping copies,
changing tags, redirected tables, faults and calls from the legacy binary
mesh reader. The [native test](../../tests/primitive_records/caller.c) loads
one vertex, clones the resulting record, then exercises the kind 3 transfer
and cleanup with real allocations. Its controls discard a published ID and
clear a kind 1 ownership pointer. These tests cover selected x86 paths.
They do not establish general heap safety, portability of overlapping
copies, complete mesh import or rendered output.
