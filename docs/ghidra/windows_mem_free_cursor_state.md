# Native memory free: C search cursors and stack initialization

Authenticated IGN_WIN.EXE SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline ae196a2:519 relocation-aware function matches,509 differences,one
mapping blocker among1029 reconstructed functions. Owner memory: Mem_Free
RVA5B000 (127 bytes),with preservation of Mem_CreatePool RVA5AD80 (132 bytes).
Complete production mem.c and all established header/layout assertions remain.

## Native instructions and recovered C

Fresh read-only identity-first Ghidra evidence in
build/mem-free-cursor-state-ghidra.json authenticates all51 instructions and
four direct caller windows (4127AC,41FCBB,4208BC,45645A). The creator refresh
is retained in build/mem-free-creator-state-ghidra.json. Each target identity
is checked before inspection; no original program or asset changes.

The native free routine initializes its sole stack counter before saving
registers and reading the unchecked pool slot. It walks64 page slots,64 block
slots and16 pointer records in ascending order. It compares pointers regardless
of the recorded size,including null/stale pointers,and stops at the first
match. It calls CRT free with the cached target,then clears only that selected
record's size word. The pointer remains unchanged,so repeated frees remain
possible. Empty searches return0; a matched search returns1. No bounds/null
checks,extra cleanup or altered release policy are introduced.

Initialize page_index before the pool lookup,and express the lookup directly
with unsigned32 modular address arithmetic. Declare block_index inside the
non-null-page block,and record_index inside the non-null-record-block block.
Define this routine after the existing destructor and before pool shutdown.
These C lifetime/source-order constraints recover the native saved registers,
search registers and eight-byte zero-displacement counter initialization.
No assembly exception,instruction blob,raw encoding,padding or comparator
change is used. The old naked-assembly trial shortened that store and remained
unfinished; the complete C form resolves that limitation.

Removing the old free definition from the beginning of mem.c initially changes
four indexed address operands in the already matched creator. Declaring its
copy index before pool_id and pool restores the entire creator body. Its
executable logic and all18 other memory function bodies/references are preserved.
This is demonstrated pinned-compiler behavior,not a claim about original source
names,definition order or final section placement. Runtime initialized data,
COMMON storage,public data ownership,headers and address maps remain unchanged.

## Trials,validation and remaining work

Complete-unit trials retain their source,objects and logs under build/:
mem-free-initialization-candidates (12),mem-free-declaration-order-candidates
(720),mem-free-cached-target-candidates (10 valid final cases),
mem-free-walk-state-candidates (20),mem-free-identity-order-candidates (26),
mem-free-walk-order-candidates (20),and mem-free-preserve-creator-candidates
(49). The selected final candidate is creator-preservation48; free walk6
already matches but regresses the creator,so it is not installed by itself.
An initial cached-target const-assignment trial is invalid C89 and establishes
no compiler limitation; the final candidate set omits it. All trials use the
pinned compiler,unchanged flags and complete translation units.

Focused/full and actual-index comparisons must independently verify all127
free-routine bytes and preserve all519 baseline matches. The bounded component covers467 cases:451 normal returns,15 memory faults
and one service-entry stop,with198 release notifications. All451 normal cases
have independent search,storage and ordered-access oracles. It covers all256
pool IDs,all64 page/block positions,all16 record positions,two dense65536-record
searches and repeated release. Nine diagnostic prior-C cases differ in complete
state; eight have different GPR/flags/EIP state,and the stack-write guard case
instead has a different fault address and write value. It executes the complete free routine with one explicit CRT-free fixture and
checks first-match ordering,size-independent selection,cached size clearing,
repeat releases,caller/live-storage mutation and partial-fault state. This is
not a native heap or complete game acceptance claim.

The full workflow and actual-index comparison provide authoritative match
counts. Source changes preserve all18 other memory bodies and all other
production units; file sources remain unchanged. The separate LISA discontiguous mapping,12 unresolved production-link
symbols,original executable layout,two clean linked images and native game
acceptance remain unfinished. Relocation-aware function matching is distinct
from exact executable equality.
