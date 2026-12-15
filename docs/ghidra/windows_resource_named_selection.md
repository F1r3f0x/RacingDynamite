# Named resource prefix countdown and stem selection

The existing `graphics_resources` owner gains four complete original regions:
`Gfx_TickNamedPrimitivePrefix` at RVA `0x60AF0` (82 bytes),
`Gfx_CopyNamedPrimitiveByStem` at `0x60BE0` (154), and two authentic empty leaves
at `0x61510` (zero return, three bytes) and `0x61520` (RET, one byte).
Historical names and the empty entries' application roles remain unknown.
No public header, storage definition, address correspondence or compiler profile
changes. Existing control and 77-byte packed descriptor views retain their checks.

## Original evidence and ownership

Identity-first, discard-only Ghidra inspection uses the project-local launcher
and separate analysis project. All 240 new code bytes agree with independent
PE reads of target SHA256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
The batch also reauthenticates the matrix, scale and caller (702 bytes), for
942 authenticated bytes in total. Ghidra reports no entry xrefs for these four
new routines. Decoding every authenticated inventory code region finds no direct
CALL/JMP to them; the entire PE contains no DWORD equal to their absolute entry
addresses. These scans do not prove absence of computed dynamic calls.

Original instructions identify existing primitive control `0x51FE98`, named
control `0x5203B8`, and real callees `Gfx_NamedPrimitiveOpNative` (`0x460DE0`),
`Gfx_CopyNamedPrimitiveDefault` (`0x460CB0`) and
`Gfx_CopyNamedPrimitiveDescriptor` (`0x460CF0`). The last two already match;
the named operation remains different. No replacement callee or fabricated
address is introduced. Four authenticated rows extend source order to 1105
complete code bodies while retaining the existing 121 code owners.

## Preserved behavior and bugs

The countdown routine starts at index zero and continues while a slot in the
**primitive** table is zero. It unconditionally dereferences the same index in
the **named** table, wraps the DWORD decrement at descriptor +4, reloads that
table and slot, and calls the actual named operation with NULL and the index
when descriptor +8 equals one and the new countdown equals zero. It reloads the
primitive table for each sentinel test. There is no capacity check, NULL-record
check or conversion to the seemingly more conventional named-table sentinel.
The original table mismatch and slot-zero behavior remain.

Stem selection falls back to the real default copier for NULL input or a first
NUL/dot. Otherwise it measures until NUL, dot, or 256 bytes; then scans every
index below the live signed named capacity. Every slot is dereferenced without
a NULL guard. Matching requires the entire measured stem and a terminating NUL
in the record name. It calls the real descriptor copier for **every** match,
including index zero (whose real callee selects the default), and rereads capacity
and the records root between iterations. Repeated matches overwrite the output
and can leak earlier owned copies. An output alias may change later iteration
bounds or input bytes. Case folding, path handling and a first-match return are
not added. A 257-byte input may select a 256-byte stored name because of the
original measurement limit.

## Production reconstruction

Ordinary C with an explicit initial sentinel test and do/while loop matches all
82 countdown bytes. Its unsigned index and byte offset preserve machine wrap;
the cast at the real call retains the original index bits. The initial while
form had the same 82-byte extent but 15 operand/scheduling differences. Both C
forms with the original conditional initialization match; no forced registers,
assembly or padding is needed for this routine. The two empty leaves are also C.

Ten stem C forms emit 153 or 155 bytes. They choose EDX+EBP instead of the
original EBP+EDX compare, omitting its required zero displacement, and choose
a different final capacity-compare direction. The documented symbolic assembly
exception preserves all 154 instructions/operands bytes after evidenced relocation
resolution, including that native address form and memory-first comparison.
Its private checked ABI view derives argument, saved-register and existing
control offsets; it adds no runtime storage. It uses real symbolic calls and
labels. There are no copied instruction bytes, added alignment bytes, truncated
regions, changed assertions or comparator exceptions.

The matrix remains different at 11 bytes. Its new failed compiler experiments
are recorded in `windows_resource_rotation.md`, without adopting any alternative.

## Validation and limits

Focused comparisons and full completion preserve all 801 prior matches and every
1101 prior complete code body. The new 240 bytes raise the relocation-aware count
to 805 and unique matched bytes to 190022. Differences remain 297, blockers zero,
and unreviewed candidates fall from 32 to 28. Database matching history is
append-only; SQL/JSON exports, registry and both dashboards share the snapshot.

A separately compiled native observer links all real production owners and
metadata. Its 1268 new cases cover countdown wrap/modes/prefix lengths, no-call
DF and x87 preservation, all precision/rounding modes for empty leaves, negative
and zero capacities, real default and repeated descriptor copies, 255/256/257-byte
stems, real named removal, and output/control alias shortening the live loop.
A hardware execution observer authenticates 46 actual stem-copy calls, their
index order, original caller PC, arguments and stack. Seven guard/NULL faults
check original instruction PCs, registers, stack, access addresses and direction:
primitive sentinel, countdown dereference/write, input byte, NULL record,
partial name compare and terminal-name byte. Actual allocating copy/removal paths
run with DF clear; no-call paths and fault cases also exercise set DF. The
unmatched named-operation dependency is retained as real source, with no claim
that its full body matches the original.

The existing 16795001 native cases and 45 terminal scenarios remain; new totals
are 16796269 normal cases and 52 terminal scenarios. Full tests, fidelity,
database/export checks, source/data/layout audits and the normal fresh actual-index
commit gate remain required. Production linking retains 1105 bodies, four numeric
producers, five code-free metadata objects and 114 imports. These component checks
do not establish original absolute placement, matrix equivalence, whole-game
acceptance, two clean identical builds or exact executable equality.

### Countdown argument and frame record

The authenticated FPO row at RVA `0x60AF0` records an 82-byte function
with zero local words, **one parameter word**, and flags `0x140D`. The body
never reads the incoming word. Its value and application meaning are unknown.
The previous void prototype reproduced the instructions but emitted a zero
parameter count. Declaring an unused 32-bit argument gives VC++ 4.2 the
recorded stack layout. Indexing both tables by slot preserves the two named
slot reads and the separate primitive-table sentinel test.

The [reviewed C stem lookup](../ports/resource-names.md) preserves the repeated copies, live bounds, exact stem comparison and default path.
