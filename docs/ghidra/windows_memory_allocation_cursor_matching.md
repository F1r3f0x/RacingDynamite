# Memory allocator cursor reconstruction

Authenticated Windows IGN_WIN.EXE SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline23b3a1d:361 relocation-aware matches,452 different,2 blockers among815
reconstructed functions. Owner: memory, complete production mem.c; edited
Mem_Alloc RVA5ae10/406 original bytes. Mem_CloseHandleId5b490/84 is additionally
declared for regression investigation; all changes to that function are discarded.
No header/layout assertion, address correspondence, original range or flag changes.

## Authenticated instructions and retained source

Fresh read-only Ghidra program identity precedes allocator metadata, decompilation,
full instructions and callers in build/memory-allocation-cursor-next-ghidra.json.
All five requests succeed. Mem_CloseHandleId is not defined as a function in that
Ghidra project: four function-level requests fail, retained honestly in
build/memory-allocation-handle-next-ghidra.json. Follow-up program identity,
read_memory of the entire84-byte region and address xrefs succeed in
build/memory-allocation-handle-raw-next-ghidra.json. Independently authenticated
PE/FPO extents, complete instructions and inventoried direct-caller scans for
both functions are saved in every audited build. No Ghidra analysis mutation.

The allocator originally walks page-slot, block-slot and size-word addresses,
incrementing them4,4 and8 bytes. Its source instead used scaled-index macros,
spilled the page index and emitted415 bytes. The retained C uses three typed
volatile cursors for those existing loads. Initial addresses use the existing
named layout; cursor increments use unsigned32 integer addresses so an exhausted
lookahead read does not require C indexing beyond an aggregate. Every selected
page/block pointer is still reloaded after its initial nonzero test. The size
scan reads the next size before its16-record bound, just as the original does.
The final new-block size clearing also reuses the size-word cursor.

Keep original first-hole priority, ascending traversal, six malloc sites,
attach-before-initialize order, partial hierarchy retained on failure, the
existing-page branch's untouched record-zero size until payload success, pointer
words left alone until populated, cached destinations across malloc and zero-size
record reuse. No new null/index/size guard, cleanup, memset call or allocation is
introduced. All existing type sizes and member-offset assertions remain.

## Strict comparison and rejected regression

Focused complete build cad3b9bd1eb143dd8401ece53cceead3 emits406 allocator bytes,
matching original extent length, but ten instruction bytes still differ in
[28h,32h). The rebuilt MOV EDX,EAX precedes the page spill and first block-slot
CMP; the original performs that MOV only after the CMP and nonzero branch.
After actual references are resolved, every byte before28h and from32h through
the complete end agrees. This remains different, not a function match.
All18 other memory definitions retain identical bytes/relocations, including
all16 established memory matches. Runtime data, directives and COMMON extents
remain unchanged, as do all77 other production units.

A guarded-loop/declaration-order candidate matches all406 allocator bytes in
build60b5de76362a4b5496670e4dd62c072b, but changes the established handle-ID
cleanup's ESI/EDI assignment (nine differing bytes). It is rejected. Further
complete-unit declaration orders, register/storage views, callback invocation,
comparison, loop and typed cursor variants do not preserve both matches; all
cleanup source changes are restored. Do not record the transient allocator match
or downgrade the old cleanup match. Trials remain in build/memory-alloc-*-next.json
and corresponding unique complete build directories. No dummy locals, copied
instructions, assembly exception or weakened comparison is introduced.

An explicit unmapped-first-block-slot probe makes the remaining discrepancy
concrete: original faults at offset2ch with incoming EDX unchanged; the retained
candidate faults at2eh with EDX equal to the page address. General fault-state
identity is therefore contradicted, not merely untested. An exact candidate that
also preserves every established match remains future reconstruction work.

## Current component evidence and remaining work

The current pinned complete unit is executed against the full original routine
and an independent hierarchy oracle for554 fixtures, including every pool ID,
every page/block/record position, all six allocation failure sites, dense
exhaustion/lookahead reads, all insertion/reuse branches, seeded request sizes,
cached destination mutations, and two consecutive zero-size allocations that
overwrite record zero's pointer. The oracle accounts for2,807,713 hierarchy
reads,32,635 stores and1,388 modeled malloc calls. Full fixture memory, ordered
volatile access traces, requests/results, all general registers, EFLAGS and
callee-saved/cdecl stack behavior agree on successful returns. The complete
source and original functions execute; only malloc is an explicit component
fixture, never a production stub, linked substitute or native heap claim.
Current receipt: build/matching/cad3b9bd1eb143dd8401ece53cceead3/
memory-allocation-component-audit.json. Full/index byte audits bind identical
current-batch tested runtime material and the receipt hash. Historical behavioral
receipts do not establish matching claims.

This batch reduces415 to406 source bytes, but counts remain361 matches,
452 differences and2 blockers. Full completion, required tests/fidelity/audit/
export checks and the normal actual-index gate must preserve all prior matches
and export honest different results to SQLite and both dashboards. The two
code-region blockers,28 unresolved link symbols, native complete heap/game
behavior, original executable layout and byte-for-byte executable equality
remain unfinished.
