# Small-block heap diagnostic

Existing owner `crt_small_block`, complete `decomp/src/crt_small_block.c`.
This batch reconstructs the complete diagnostic at RVA6b770/460 bytes.
The twelve existing owner matches (2,195 bytes), shared headers, layout assertions,
metadata storage and compiler/comparison settings remain unchanged. The new C
function is **different**, with a complete461-byte COMDAT. It is unfinished
byte-matching reconstruction, not a new function match or executable equality.

## Authenticated extent, naming and callers

Identity-first read-only Ghidra evidence in `build/crt-sbh-check-ghidra.json`
authenticates Windows image SHA-256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
`build/crt-sbh-check-original.json` records all161 instructions, the complete
460-byte extent and a direct-call scan of inventoried ranges. No direct inventoried
caller was found; this does not exclude indirect or uninventoried callers.
Original complete-function SHA-256 is
`cd207ed381efc7689d1e663eea105f2e07a75761ee3e6b31da0488807ca03bfd`.

Pinned LIBC.LIB SHA-256 is
`2605dee35360600b9794f14138d44d2a89aab5d7346d7694a6dac3ecde574370`.
Member134 SHA-256 is
`55bdec3a58e440be651ff922671d01ed6aea2e2079f02d6e28f05a81348dd754`.
Its public COFF symbol `___sbh_heap_check` has460 bytes, three DIR32 references
at offsets15,29,328, and no callees. Resolving its head/current/head operands to
004bb408/004bbc1c/004bb408 reproduces every original byte. The archive member is
inspection evidence only; it is not linked as reconstructed production code.
See `build/crt-sbh-check-library.json`.

The imported inventory spelling had three underscores and was already decorated.
The recovered no-argument cdecl C name is `__sbh_heap_check`, emitting that same
three-underscore COFF symbol. Tracking normalizes the C spelling without changing
its established RVA, size, ranges or fingerprint. Existing source-owned head and
current-region correspondences suffice; no address alias or mapping is added.

## Complete-unit trials and remaining difference

`build/crt-sbh-check-candidates/` retains65 complete-unit C trials under pinned
CL10.20.6166 `/TC /O2 /Gy /Z7`, varying cursor volatility, inner-loop end lifetime,
initialization order, equivalent address expressions and32-bit count types.
`build/crt-sbh-check-c2/` retains32 further aligned-byte/local-declaration and
comparison/register variants. None matches; all preserve the previous twelve
complete function tuples. The installed form derives from C-111000, with repeated
volatile cursor loads and an uncached inner-loop bound. It has461 complete bytes
versus460 original bytes, different register/operand ordering, byte-local packing,
stack-slot assignment and branches. No padding or truncation is accepted.

Symbolic assembly experiments in `build/crt-sbh-check-symbolic/` reproduce most of
the original schedule but remain different: the ordinary initial stack store has
459 total bytes because the assembler omits the original zero displacement.
Several alternate forms either produce incorrect addressing or fail compilation.
None is installed. No assembly exception, opcode blob, emit directive, new compiler
flag, address guess, comparison relaxation or replacement helper is retained.

## Preserved diagnostic behavior

The circular walk counts encounters of the current-region pointer, including
null-base regions, and skips null-base page arrays. Each other region scans1024
page entries. Only the first ff free-byte entry is checked against first_uncommitted;
there is no final check when no entry is ff. Committed pages use an unsigned cursor
upper bound, sentinel ff and240 allocation-map paragraphs. There is no cursor lower
bound. Allocation lengths skip interior bytes and every skipped byte must be zero;
no extra length clamp or linked-list validation is added.

Largest-free and signed cached-run checks occur only at nonzero block markers.
Trailing free runs do not receive those checks. Free counts and cursor encounters
are validated after each map. Error precedence and values remain first-uncommitted
-1, cursor upper bound-2, sentinel-3, largest-free-4, cached run-5, block interior-6,
free total-7, missing cursor-8 and absent current region-9. Success is zero. The
original reads the cached DWORD as signed here; high-bit values can therefore pass.
No heap mutation, metadata normalization or extra safety check is introduced.

## Fresh verification scope

`/tmp/probe-crt-sbh-check.py` runs the complete authenticated original diagnostic
and the actual compiled C body against272 deliberate canonical-head/current input
fixtures:16 error/quirk cases and256 independently generated allocation maps.
All return values, complete region/page immutability, callee-saved registers and
stack balance agree with the independent length/span interpreter. All nine errors
are exercised. Full machine states differ in all272 cases; this is expected for
a differing body and is explicitly recorded. No fault, asynchronous or corrupt-list
execution equivalence is claimed. There is no modeled service or original-code
fallback in the source lane. Unique manifest-bound receipts are retained beside
the complete matching objects.

`/tmp/native-crt-sbh-check.py` links the two actual complete small-block/heap units
with pinned LINK, Kernel32 only and no default CRT, helper replacement or supplied
heap state. Real HeapInit supplies canonical metadata and VirtualAlloc pages.
Sixteen temporary metadata corruption/quirk cases restore that real state between
calls and verify that the diagnostic changes none of it. Fourteen additional heap
checks span multi-region allocation, fragmentation, reallocations, frees and
decommit. These include missing lower cursor validation, unchecked trailing run
and signed high-bit cached-run acceptance. Native Wine execution passes36,346,886
checks,30 checker calls,3,240 independent page vectors and256 reallocations.
All13 actual linked owner bodies are verified in full against the fresh source
COFF and actual linker-map addresses:2,656 bytes, including the differing461-byte
checker. This does not assert original equality for that checker. Native faults,
forced API failures, asynchronous mutation and original native game execution
remain outside this observer's scope.

Full completion and actual-index gates rebuild all99 complete units. The556 prior
matches remain; there are473 differences and the same LISA code-region blocker
among1,030 reconstructed functions. Matched code remains55,340 bytes;100 inventory
entries remain unreviewed. The checker moves from unsourced/unreviewed to sourced
but different; no existing difference or blocker is claimed resolved. All163 tests,
fidelity, database audit and export checks pass, keeping SQLite and both dashboards
synchronized. A fresh99-object production-link diagnostic retains the same12
unresolved game definitions, eight import libraries, one code-free SEH metadata
object and zero duplicates. Production linking, original layout and exact
executable equality remain unfinished.

## Native-frame producer follow-up after3b30fc0

Fresh identity-first read-only full bytes/decompilation/xrefs are in
build/crt-sbh-check-frame-ghidra.json. Twelve complete-TU mixed C/assembly frame
trials lose unobserved C stores or produce EBP-based locals/extra prologues;
twelve volatile-frame variants preserve stores through EBP rather than the native
ESP frame. All24 are rejected; none is installed or executed. Complete sources,
objects/commands/logs and sibling comparisons are in
build/crt-sbh-check-frame-candidates and crt-sbh-check-volatile-frame-candidates.
The current461-byte C checker, all sibling bodies, data and headers remain intact.
This does not resolve its original460-byte encoding or establish fault-state
equivalence. Independent work continues with the process entry and semantic scope.

## Pure C diagnostic-frame follow-up after04d1f50

Fresh identity-first read-only bytes, decompilation and xrefs are retained in
build/crt-sbh-check-c-frame-ghidra.json. Thirty-two complete-TU pure C variants
use all seven real diagnostic fields in an asserted28-byte frame, varying
volatility, byte/word representation and initialization order. None matches:
nonvolatile forms produce460..470 bytes with different registers/branches and
volatile forms482..489 bytes. All twelve established sibling tuples survive.
Full sources, commands, logs, objects and strict comparisons are retained in
build/crt-sbh-check-pure-frame/result.json. An initial trial-generator member
substitution error was corrected before those32 successful compilations. No
variant is installed; the461-byte C checker remains different. Independent
work proceeds with the two native renderer slope leaves.

## Complete-owner CPU follow-up after dcce452

Fresh identity-first discard-only inspection of all13 original owner functions
and complete inventoried callers is retained in build/heap-check-owner-ghidra.log;
build/lisa-visibility-authentication.json independently authenticates its reads.
Three complete-owner profile trials are retained in
build/heap-check-cpu-trials.json. /G4 and /GB retain the differing461-byte checker
and twelve sibling matches. /G5 emits485 checker bytes and regresses seven sibling
matches,leaving five. All candidates are rejected and matching.json is restored
byte-for-byte. These are compiler diagnostics,not new equivalence results. The
production461/460-byte checker and its zero-displacement/frame/register constraint
remain unfinished. Independent work proceeds with the spatial-bucket unlink leaf.
