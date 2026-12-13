# Windows subsystem startup coordinator matching

Authenticated standard IGN_WIN.EXE SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Owner: complete decomp/src/platform.c; original source filename unknown.
Baselineb73fa86:730 relocation-aware matches,354 differences,zero blockers.
Affected complete region: Game_InitSubsystems RVA12500/47.

Fresh project-local read-only/discard Ghidra calls get_program_info first and
checks that identity. It reads the complete coordinator, original callees,
initialized flag and native callers/window-message consumer. Retained evidence:
build/platform-subsystem-ghidra.json/-ghidra.log and both preflight logs.
Original call12502 selects backend0 (456AF0),1250A opens graphics (456BC0),
and12513 initializes input (455AC0), with the latter skipped if graphics returns
zero. Backend selection's result is ignored. Both other results use nonzero
truth, including negative/noncanonical values. Either failure reaches the same
XOR EAX/RET; only complete success writes1 to initialized4C5390 at41251C, then
returns1. Failure does not clear a prior/live flag or roll back earlier work.

The original two-condition/shared-failure control flow is ordinary vintage C.
Replacing two separately duplicated failure returns with one short-circuit success
condition recovers the full47-byte schedule. No assembly, copied instructions,
padding, guards, new helpers or comparison exceptions are introduced. Named
signatures/types, volatile qualifiers, existing assertions and compiler flags
remain unchanged. Initial focused output reaches the original extent but reports
an honest blocker for the previously missing initialized-flag correspondence.

Original MOV at41251C and the native window-message read independently bind
_g_nativeInitialized to4C5390. The four-byte cell lies in the authenticated
writable PE .data virtual zero tail and initially contains0. Its existing exact
volatile int32_t definition becomes an extern view of canonical shared backing.
All673 existing labels/numeric bytes remain, with one new label (674 total).
The old independent initialized cell and any compiler alignment change are
explicitly audited; no game capacity, final absolute placement or whole-data
layout is inferred.

Focused machine comparisons and paired diagnostics must retain short-circuit
call order, unchanged failure flag, success publication, returned flags/registers,
stack behavior and fault side effects. Explicit nonproduction lifecycle input
fixtures are not execution of native graphics/input initialization or game
acceptance. Input_InitNative remains different; no matched startup closure is
claimed. Required completion, tests, fidelity/provenance/export, code/data audit,
production link/layout and normal actual-index gate must pass. Expected scope:
731 relocation-aware matches,353 differences,zero blockers and174870 unique
matched bytes. All remaining differing/unreviewed routines, original executable
layout and exact executable equality remain unfinished.
