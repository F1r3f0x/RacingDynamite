# Complete NLS comparison schedule

Existing owner `crt_collation`, complete `decomp/src/crt_collation.c`.
Affected core RVA76b40/749 bytes; preserved caller `_mbsnbicoll` RVA76570/59.
Both complete extents now match, totaling808 code bytes. These are relocation-aware
function matches, not native NLS, linked-image or exact executable certification.
Shared headers, CPINFO assertions, canonical data and address mappings remain intact.

## Authenticated instructions and caller

`build/crt-collation-compare-ghidra.json` retains identity-first read-only Ghidra
inspection of Windows image SHA-256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`, all749
core bytes and59 caller bytes. Independent authenticated decoding in
`build/crt-collation-compare-original.json` records all307 core instructions and
the inventoried direct call at476595 from `_mbsnbicoll`. Its seven pushes and
28-byte cleanup retain the seven-argument cdecl interface. Original core SHA-256:
`c82220d03a3e30784d069367d1649d7d74ad07e14598abbbfbb0f57225bda81b`.
No new global/callee correspondence, inferred range or storage is introduced.

## Compiler evidence and symbolic implementation

The previous complete749-byte C body differed at its equal-count CMP operand
byte. All89 fresh complete-TU C trials retain actual sources, objects, logs,
commands and comparisons under pinned CL10.20.6166 `/TC /O2 /Gy /Z7`:

- `build/crt-collation-compare-candidates/`:64 equality, local declaration and
  initialization order, and byte-count naming forms.
- `build/crt-collation-compare-alias/`:24 scoped count aliases, constness and uses.
- `build/crt-collation-source-order/`:one wrapper-first definition order.

None matches. The symbolic implementation preserves the entire original typed
CPINFO/argument/frame roles and every instruction block, rather than replacing
only a mismatched opcode. It calls the actual bounded count and allocation/free
routines and retains indirect Win32 IAT calls. CPINFO lead offsets derive from
its existing asserted SDK type. No instruction bytes, emit directive, padding,
truncation, flag change or comparison relaxation is installed.

The first symbolic build is751 bytes: VC4.2 moves the common count block after
the W probe and inserts a jump. Short-branch, explicit-jump, symbolic-addend and
experimental optimization-pragma forms also fail; none is installed. A C label
between two assembly blocks retains that same common entry without the unwanted
block motion. The c-label row in
`build/crt-collation-block-order/result.json` records: the complete749-byte
core agrees and the59-byte sibling tuple remains identical. The selected source
contains no optimization pragma. Function ordering and runtime data are unchanged.

## Original behavior retained

Backend zero probes A before W, caches2 or1, or returns0 and retries later.
Positive counts pass through the real byte-count routine. Backend2 compares A
directly. Backend1 substitutes the shared conversion codepage for zero, preserves
empty and truncated lead-byte cases, then queries/converts left before right.
Query flags9 and conversion flags1, queried counts, wrapped allocation arithmetic,
short-circuit failures and original left-then-right cleanup all remain.
First query/allocation failure returns without cleanup. Later failure frees the
left buffer then the right pointer, including NULL, through the real free routine.
No extra error, rollback, bounds clamp or negative-count policy is added.

Zero-side counts retain equality2 and right>1/left>1 ordering results before
GetCPInfo. Lead-byte ranges use native sentinels with no new array bound.
Unexpected nonzero backend restores registers without assigning EAX, preserving
its live incoming/probe/count result. Each early exit retains the original restore
sequence; the common later cleanup reloads result only after both frees.

## Fresh execution and preservation scope

`/tmp/probe-crt-collation-compare.py` executes the complete original and compiled
core with six real source-built callees: the44-byte count helper, malloc,
allocation policy/raw allocation, free and small-block lookup. The unchanged
wrapper is compared separately and is not entered by this paired matrix.
Four complete code units
and two complete data units provide actual objects; ten source-owned data records
supply2,099 authenticated bytes, including existing borrowed empty probe strings.
The actual threshold is set0, new-mode remains0, the actual empty head is
self-linked and a Win32 heap-handle fixture is supplied. There is no modeled CRT
callee, default CRT, original-code fallback or claimed small-block allocation.

All446 paired cases agree in ordered memory accesses, fault events, stack/data,
GPRs, flags and physical x87 state:432 normal cases and14 faults. All307 original
instruction starts are reached. Independent control-flow/argument oracles verify
874 modeled API calls and432 return results. Actual source routines execute139
malloc entries,133 free entries and310 count entries. Inputs include zero,
positive and negative counts, embedded terminators, both lead-byte ranges and
sentinel forms, cached/probed/unexpected backends, all query/allocation/conversion
failures, cleanup and protected arguments/globals/stack/source. Boundary faults
stop before selected unprovided API executions and are not native Windows faults.
The six explicit service models are CompareStringA, CompareStringW, GetCPInfo,
MultiByteToWideChar, HeapAlloc and HeapFree. Their supplied deterministic outcomes
are not certification of Windows NLS/heap behavior or asynchronous execution.

`/tmp/native-crt-collation-compare.py` attempts a real NLS/heap observer using an
archive of all99 fresh complete production objects, pinned LIB/LINK, eight genuine
import libraries, code-free absolute SEH metadata and `/NODEFAULTLIB`. It is
**blocked_link**, not executed: the same12 game/data definitions as the production
link remain unresolved. No stub or substitute global/helper is supplied to force
execution. Unique source/support/observer/archive/log-bound receipts are retained
under `build/crt-collation-compare-native/`. Native NLS and original native game
acceptance remain unproven.

The full workflow and actual-index gate preserve all556 previous matches, all98
other runtime units, the59-byte sibling, data, COMMON extents, headers, compiler
profile, mappings and established range fingerprints. Results:557 relocation-aware
matches,472 differences and the unchanged LISA code-region blocker among1,030
reconstructed functions;56,089 matched code bytes. The749-byte core moves from
different to matched. No blocker or production-link definition is claimed resolved.
All163 tests, fidelity, preservation audit and database/export checks pass; SQLite
and both dashboards are synchronized. Complete production linking, original
layout, native game acceptance and exact executable equality remain unfinished.
