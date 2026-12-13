# Windows CRT math error closure

Scope: CRT math-error complete functions75520,754C0,754F0,75410,75560,74B70,74BC0.
Owner crt_math_error; original source filename/TU boundary unknown. Original image
SHA2567665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Read-only Ghidra evidence: build/crt-math-error-next-ghidra.json,
build/crt-math-nan-next-ghidra.json and build/crt-math-policy-next-ghidra.json.
Lookup walks exactly27 eight-byte records,4BC840 to excluded end4BC918. Each
record's actual pointer establishes its corresponding NUL-terminated readonly
name string. Source initializers use the recovered operation integers and text;
no original instruction bytes or opaque table blob is used. The independent
four-byte file-backed control cell4BC918 starts at9876, not a guessed boolean.
Existing errno4BB0B0 remains stdio-owned and raw _ctrlfp remains float-env-owned.
Function comparisons remain strict; measured incomplete results and validation
limits are recorded below.

## Source and original behavior

The complete closure comprises error-code selection, error-type errno mapping,
name lookup, local record handling, the actual default callback and both quiet-NaN
wrappers. All seven use C; no assembly exception is added. Raw _ctrlfp is reused
from its existing complete production unit, including its established50-byte match.
No startup, I/O, error cell or control helper is redefined in production.

Error-code priority is20h->5,8->1,4->2,1->3,2->4, otherwise0; higher input bits do
not affect it. The errno helper returns its input unchanged and writes33 only
for type1,34 only for types2/3. Other types preserve the existing errno cell.
Name lookup returns the first matching entry, including a null/invalid pointer
value if the mutable table contains one, without dereferencing the name. It stops
at the evidenced27-record endpoint; no invented table capacity is used.

The local error record is32 bytes: type0, name4, argument1 at8, argument2 at16,
result24. Types and every offset/size are asserted in the header. Argument/result
copies use the binary64 word views so they retain exact bits without adding FP
loads or quieting signaling argument NaNs. The handler gets the actual source-built
name lookup result; for a nonnull name it fills the record, restores low16 raw
control bits, passes the record to the real default callback and sets errno when
that callback returns zero. It returns the record result through x87. A null name
skips callback/record use, still restores control and applies errno, then returns
the supplied result. The callback's entire authenticated body is XOR EAX,EAX;RET.
Its descriptive source name is not a claim about a recovered historical public
symbol, and its zero return is not a fabricated linking substitute.

The unary wrapper uses the record handler with type1, argument2=0 and result equal
to argument1 when the original control cell is zero. Otherwise it writes errno33,
restores control and loads argument1 into x87. The binary wrapper loads argument2,
adds argument1 under the entry control, and spills the sum to binary64 before
choosing its error route or restoring control. That ordering, the operand order,
NaN payload/exception effects and pending sticky flags are retained. The nonzero
control path also writes errno33. The record handler uses the actual table and
callback on the zero path, even though both paths ultimately share errno behavior.

The control cell has eight Ghidra references, all reads or the table-end bound;
no producer lifecycle is inferred from those reads. Both zero and arbitrary
nonzero runtime values are tested. The table is writable and strings are readonly,
matching original section permissions. All27 IDs, all27 text/pointer associations,
complete string NUL extents and all216 table bytes are audited. Twenty-nine new
correspondences come from those actual table pointers, bounded lookup operands and
control-cell operands. Existing correspondences remain unchanged. Link order,
string padding and complete section placement are not recovered by this batch.

## Measured matching and validation

Focused build/matching/666890d5cf5640749a19a68267b2318c compiles the complete
math-error, float-environment and stdio units. Five new complete matches total285
bytes: quiet-NaN unary79, binary111, errno42, error selection50 and callback3.
The name lookup remains38 bytes with five register-operand differences. The
record handler remains174 bytes with eleven stack-copy scheduling differences.
These two routines remain unfinished. Index-type/declaration and record-copy
experiments add no match; the retained record copy improves17 differing bytes to11.
No original range, comparison rule or existing assertion is changed.

The new full math-error object SHA256 is
cc5c13067bb07be15ce05de717d5b71bb2001f02011a20ab09dd6fbd96c94792.
Current-batch paired component receipt in that focused build executes5564
original/source cases with actual complete callees, including source-built raw
_ctrlfp and the original/source default callback. It uses no service models.
The5564 cases include5556 normal returns, eight errno-protection faults and1452
full32-byte callback records. It checks saved GPRs and normal stack cleanup,
integer/x87 results, all FP status/control/tag state, actual call order/arguments,
ordered errno writes and preserved lookup/control data.

An independent integer/record oracle checks error-bit precedence, errno selection,
all27 nominal operations, misses, duplicate IDs and mutated null/unmapped name
pointers, including first-hit behavior. Floating cases include boundary/random
bit patterns, signed zero, subnormals, infinities and NaN payloads under twelve
precision/rounding controls and64 preexisting sticky-flag patterns. Protected errno
writes check fault address/error and pre-fault control state, distinguishing control
restoration timing between the direct and record routes. Emulator FP accuracy and
unmasked hardware trap behavior remain outside this component proof; this is not
native execution or an emulator-independent arbitrary-FP oracle.

A native whole-unit probe was attempted with pinned LINK /OPT:REF and /NODEFAULTLIB
using the same three fresh production objects. It fails with15 unresolved startup/
I/O/FP-linkage references, even when the probe only calls error-code selection.
Evidence: build/math-error-native-link/1739e7378e624aebadcd33e6f4ec7eba/link.log.
No substitute globals, fake helpers, forced unresolved executable or CRT library
are added to make that native probe run. Native full-unit execution is unproven.
This diagnostic does not replace the normal complete production-link result.

Read-only Ghidra evidence contains35 successful requests, complete bodies/callers
and no paged remainders. The batch audit independently decodes all seven original
extents and direct inventoried call contexts, checks the full relocated source data
against the original and preserves all81 previous units/826 definitions. Workflow
completion and the actual-index gate enforce all369 previous matches, update the
authoritative SQLite record and export both dashboards. Seven reconstructed
functions add five matches and two differing routines. The two existing region
blockers, remaining25 production-link symbols and complete executable layout/equality
remain unfinished; this batch does not implement the CIasin/CIfmod dispatch roots.
