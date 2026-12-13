# Windows CRT floating exception closure

Scope: complete original RVAs74C30(187),74CF0(232),74DE0(876),75150(704),
owner crt_fp_exception. Original Windows SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Fresh read-only identity, complete instructions/decompilation/callers are retained
in build/crt-fp-exception-closure-next-ghidra.json. The876-byte bridge extent
includes its actual16-byte embedded switch table; no original extent is trimmed.
The RaiseException indirect operand at47506A targets IAT64C2E4, authenticated by
the actual KERNEL32 named-import recipe. Original numeric operands4BC940/4BC950
encode positive infinity and maximum finite binary64 as explicit word fields.
Record/control-mask quirks and uninitialized fields are retained. Measured
matching and validation scopes are recorded below.

## Representation and original behavior

All four recovered bodies use C, with real source-built math, raw-FP and error
callees. No new assembly exception or runtime substitute is introduced. The
pinned SDK FPIEEE.H independently describes the88-byte record,24-byte operand
values,128-bit payload union and control/cause/enable/status bit fields. The
source provides named word/binary64 payload views and asserts every recovered
record/operand offset and size, plus consistency with the actual SDK types.
Existing assertions remain. Only the low64 payload bits are copied; other payload
words, reserved bits and padding are left as the original caller supplied them.

The masked-result handler starts with flags&1Fh and processes one prioritized
invalid/divide/overflow/underflow branch, followed by a separate inexact branch.
It invokes the real91-byte flag generator rather than setting synthetic status
bits. Overflow follows the saved rounding mode, sign/unordered comparison and
original infinity/maximum-finite operands. Underflow normalizes through the actual
source decomposition helper, subtracts1536 from its exponent, shifts the two-word
significand with carry and tracks discarded bits. Negative values below the
cutoff become positive zero; an input negative zero bypasses decomposition and
keeps its sign. The retained floating negation after shifts preserves denormal
status effects that an integer sign-bit OR would lose. NaN/unordered and composite
flag cases are not replaced by modernized arithmetic or multiple-error handling.

The record bridge zeros only cause/enable/status words, maps raw mask and status
bits, fills rounding/precision/operation and marks operand1/result as binary64.
It retains the untouched portions of the record. The exception-code assignments
have the original priority inexact,underflow,overflow,divide,invalid, with later
recognized flags overriding earlier ones. If no recognized cause is supplied,
the local exception code remains uninitialized; no default or early return is
invented. The raw status is captured, flags are cleared with the actual _clrfp,
and the real RaiseException import is called with one argument containing the
record pointer. After a handler returns it reloads edited record fields, updates
the caller's control word and copies the selected result words back.

Precision restoration intentionally clears bits0C00h, not0300h, before ORing the
original precision value. It can therefore clear rounding while retaining old
precision bits. The record enable flags only clear the corresponding mask bits;
they do not set masks for zero fields. These quirks are checked by an independent
integer oracle. Inputs/outputs are unchecked and original pointer faults remain.

Unary/binary wrappers keep an uninitialized local record. Unary clears only the
operand2-valid bit; binary sets the valid/format bits and copies its actual second
argument without extra FP loads. Each calls the masked-result handler, conditionally
raises a record, gets the original error type, and routes through the existing
math-error mode/callback or direct errno/raw-control path. Returned binary64 data
loads through x87, retaining signaling-NaN and pending-exception behavior. No
record zeroing, sign correction, control-mask repair or new failure guard is added.

## Complete comparisons and current-batch checks

Focused build/matching/247f52e53a3b4b178241ef6d3d2a18d5 builds the complete five
production units needed by this chain. Thirty functions compare:23 relocation
matches and7 different, including the following four new entries:

| RVA | Function | Complete original/source bytes | Status |
| --- | --- | --- | --- |
|74C30|__except1|187/187|relocation_match|
|74CF0|__except2|232/232|relocation_match|
|74DE0|__raise_exc|876/884|different|
|75150|__handle_exc|704/700|different|

The two wrappers add419 matched code bytes. The bridge has different register
allocation/copy reloads and still includes its entire generated switch table.
The masked-result candidate's branch/mask scheduling differs. Whole extents stay
strict; none is padded, truncated or divided into manufactured regions. Four
record-declaration/payload trials add no match; direct parameter views retain an
884-byte bridge instead of888. Compound operations on the existing remaining-bit
mask reduce the handler from733 to700 bytes. Those two functions remain unfinished.
The named payload union reflects the original SDK representation without changing
the verified wrapper code, and no old source unit is split or edited.

Current-batch paired receipt in that focused build executes6154 original/source
cases through fifteen actual compiled/source/original functions. It checks3760
complete pre-exception records and3760 post-handler control/result transitions,
normal saved registers/stack cleanup, caller-visible arguments/data, integer/x87
returns, status/control/tag state, full call order and six pointer-fault pairs.
The only service model is the external RaiseException boundary: observed arguments,
record/control edits, optional pointer redirection stress and stdcall return.
The production code uses the genuine authenticated KERNEL32 import. The model is
not a production helper or evidence of native exception delivery/resumption.

Three independent integer/bit-field oracles verify masked-result priority and
binary64 outputs, all88 record bytes including preserved fields, exception-code
precedence and post-handler masks including the precision/rounding bug. Cases
include every relevant low5 cause combination and low6 mask combination, sign/
exponent/underflow boundaries, NaN payloads, twelve entry precision/rounding modes,
64 preexisting sticky-flag patterns, handler edits and unmapped pointer
paths. Thirty-two zero-cause bridge cases observe the same poisoned-stack code
value; they do not certify all histories of that uninitialized value. Arbitrary
aliasing, emulator-independent hardware FP results and native full-unit exception
resumption remain outside this component proof. No prior native receipt is reused
to claim native validation of the new bridge.

The tested new object SHA256 is
68ed665e661725a44baf1afcb195fd734ce62ac6e90a789119c3d0f1e578cbed.
Fresh Ghidra evidence adds full inspections of callers472100,475C60,475D80 and476640
in build/crt-fp-exception-callers-next-ghidra.json, for34 successful requests across
the two sessions. Independent raw audits preserve complete fingerprints, all
executable instructions and the bridge's16-byte table, plus direct call contexts.
Source-owned local labels are linked only at their actual compiled offsets for
component execution; that does not create original code-region correspondences
or bypass a length mismatch in the production matcher.

Full completion and the actual-index gate protect all375 previous matches, all83
previous complete units/834 definitions and refresh authoritative SQLite plus both
dashboards. New correspondences are limited to two whole8-byte numeric operands
and the verified RaiseException IAT slot. The original8-byte gap between the two
numeric operands is not reconstructed or claimed as source-owned padding.
The two region blockers, remaining25 production-link symbols, common CRT entry/
kernel dispatch, original executable layout and exact EXE equality remain open.
