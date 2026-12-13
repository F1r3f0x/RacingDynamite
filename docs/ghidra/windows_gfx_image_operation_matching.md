# Complete native image resource operation

Authenticated standard Windows IGN_WIN.EXE SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline76842ae:764 relocation-aware matches,322 differences,zero blockers and
44 unreviewed. Owner: graphics_resources, complete graphics_resources.c. Scope
covers all78 owner routines. Edited roots:61360/329,636B0/112 and5F770/61.
The latter two preserve their already-matched complete function/reference tuples.
No global storage, header, type, qualifier, existing layout assertion, compiler
option, correspondence, original range or code-order policy changes.

## Original evidence and behavior

Fresh identity-first read-only Ghidra root/instructions/callers are retained in
build/gfx-image-operation-ghidra.json and -helpers-ghidra.json. Independent PE
read/xref authentication is in the corresponding -authentication.json files.
Root61360 has SHA25681b591def47aa754c8a41dd4255ba978ad5ff82514ca2533537dd607077a2020.
Ghidra reports six direct calls; independent complete19-byte forwarder decoding
confirms a seventh at45C90A, documented in -additional-caller.json. The installer
stores the root's address as a callback. No exhaustive indirect-call claim.

The original captures source before ID, saves EBX/ESI/EDI/EBP and uses no private
stack locals. Null source deletes only a positive in-range ID: free current name,
reload live table/record for packing release, lower the live signed next-ID when
greater, reload/free current record (including null), reload table again and
zero the selected slot. It does not repair changed aliases or roll back faults.

Nonnull source with explicit nonzero ID rejects negative/out-of-capacity IDs.
Automatic ID0 instead compares live signed cursor/capacity, grows the real control
and retries from the source test without recapturing source/ID argument slots.
It captures cursor as selected ID, scans with a captured table base and live
capacity, and publishes the next cursor. Noncanonical automatic cursors bypass
explicit-ID validation; wrapping32-bit indices and negative/zero results remain.
The explicit-negative edge reuses flags from the original ID TEST.

Creation captures the slot address before allocation, publishes into that slot,
then reloads the live global table/record. Replacement frees name and reloads for
release, then reloads the final destination. At461484 the complete sixteen-DWORD
copy is REP MOVSD with no CLD. Forward overlaps and incoming DF therefore retain
instruction-ordered effects; there is no source snapshot or memmove repair. Copy
name from the resulting destination through actual Gfx_CopyAllocatedString, call
actual Gfx_AssignSpritePackingStorage, and return captured selected ID. Preserve
all unchecked allocation, pointer, count, ownership and partial-copy faults.

## Complete-owner C trials and documented exceptions

The prior C parent emits371 bytes and a scalar forward-copy loop. Constant-size
memcpy and aggregate assignment recover REP but emit360 bytes. Shared error tails,
explicit source snapshots, typed slot/record/table views and instruction-ordered
labels reach339, preserving all65 previous owner matches in the best forms.
They still differ in argument load order, common-subexpression/register lifetime,
conditional encoding and destination schedule. No C failure becomes a match.
Exploratory signed parameter-reuse variants are not adopted; unsigned wrapping
arithmetic remains explicit in the preserved C baseline and symbolic producer.
All full source/object/command results remain under build/gfx-image-operation-*
-candidates directories. Malformed naked-context C experiments in the first
helper trial set are discarded and are not compiler-limitation evidence.

The adopted symbolic whole-function producer emits the complete329-byte schedule
using existing typed control offsets and descriptor sizes. It contains no copied
instruction bytes, filler, invented bound, new callee or guessed address. Whole
owner trials also test a checked-macro/EOF-view form; its other regressions make
it unsuitable. It is not adopted and no existing assertion is removed.

The changed compiler context regresses the C iterator5F770 and append helper636B0.
Three append value/argument/address forms do not recover its112-byte schedule.
Seven valid iterator argument/capacity/branch forms retain an encoding mismatch or
wrong extent. Document symbolic producers for both to preserve the established
bytes. The iterator retains cached signed capacity, capacity read before rejecting
negative current, ordered scan and three original missing-result exits. Append
retains a four-byte local, saved registers, signed IDIV50, wrapping allocation
size count*4+200, live count on every copy iteration, actual free/publication,
late caller-ID read and original store/increment/fault order. All pointer/scalar
widths and control offsets remain checked by the existing complete-owner types.
No new allocation/error policy or return value is introduced.

Focused complete-owner comparison records66 matches and12 differences: one new
parent match, all65 old matches retained. The helper tuples are identical to HEAD.
Other unchanged-source differing bodies affected by compiler context remain
unfinished and receive no matching or new behavioral claim.

## Validation boundaries

Full completion must preserve all764 prior matches, compile every complete owner,
refresh authoritative SQLite/SQL/inventory/both dashboards and pass tests, audits,
normal actual-index gate and fresh source-to-linked-byte checks. Native observers
retain real allocation/free/string/growth/packing helpers and caller-owned fixtures;
hardware breakpoints observe real entries and controlled state changes, then
resume actual instructions. No API/callee replacement or instruction patch.

Tests cover creation/replacement/deletion, real positive pixel packing, unchecked
automatic cursors, forward/backward copy aliases, callback-driven live table reloads
and captured allocation slots/source arguments. Terminal fault probes inspect
partial writes, actual fault PCs/registers/stack words and state without repair or
resumption. Append/iterator are checked through actual compiled bytes and native
calls. These are focused synthetic memory/image fixtures under Wine, not original
native execution, real game assets or complete-game acceptance. Packing assignment
and release callees still differ from their original complete extents; their
original equivalence is not established by testing the now-matched parent.
Original absolute layout, all remaining differing/unreviewed code/data, two clean
identical builds and exact executable equality remain unfinished.

## Measured results

Full queue:765 relocation-aware matches,321 differences,zero blockers and44
unreviewed, with183509 unique matched bytes. Delta:one complete329-byte match;
all764 prior matches retained. All120 complete code owners compile, retaining
1089 complete bodies/fragments. No compilation blocker was present or resolved
in this batch. Packing assignment/release remain different.

The preservation audit checks all1089 old function/reference tuples:1083 remain
identical; two raw-identical different functions only rename private references
which resolve to identical section/offset targets; three previously different
bodies change with compiler context; the parent changes371 to329. Both matched
helper tuples remain identical. Every runtime data byte, flag, relocation, public
data definition and COMMON symbol remains unchanged. Only three full function
replacements, one module-state append, three database note appends and this
evidence document change reconstruction inputs. Matching history is append-only.

Fresh native execution under Wine passes4270 cases and7824099 independent checks,
including304 direct parent calls:28 directional alias fixtures,64 positive real
packing lifecycles,40 live-state mutation fixtures and12 noncanonical automatic
cursors. Forty-eight independent append fixtures retain negative counts and
wrapping stores. Hardware entry observers perform56 state mutations, then resume
real production code. All prior960 image/256 reserved forward calls and earlier
CRT/file/graphics/menu/LISA/track/network checks remain active. Fifteen terminal
fault processes pass, including two partial REP-copy boundaries, the iterator's
capacity-before-negative check and append's negative-count publication/store.

The production diagnostic and native companion independently prove all1089
complete source-built bodies; selected direct dependency proofs cover67 bodies.
The normal staged gate rebuilds literal index inputs. Fresh production linking
retains114 original import lookups, three complete numeric producers and four
code-free metadata objects. Existing normalized network4109-byte, floating-point
2016-byte and direct-forwarder142-byte groups retain zero differing bytes, with
original relative starts and linker gaps. Absolute addresses still differ.

Validation also requires284 unit tests, fidelity, database audit/export checks,
clean diff and normal staged regression gate. Ignored build evidence retains
actual-index object captures, fresh native/private-binding/layout reports, logs
and a postcommit receipt; historical receipts do not establish these results.
