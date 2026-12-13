# Windows CRT raw allocation and handle matching

Owners: crt_heap and memory. Authenticated Windows target SHA-256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Affected CRT RVAs: 693b0 (raw free), 69400 (malloc), 69420 (allocation policy), 69470 (raw heap allocation),
694b0 (new forwarding), 694c0 (delete forwarding), 6ae60 (handler capture).
Memory candidates 5b410 and 5b490 are separately inspected; established memory
matches must remain through complete-TU and full workflow comparisons.

## Raw allocation evidence and ownership

The inventory's __heap_alloc at RVA 69470 is given the explicit semantic C name
Crt_HeapAllocRaw and placed with its sole policy caller in crt_heap.c. Its entire
54-byte original extent is inspected through authenticated PE/FPO instructions
and project-local Ghidra identity/instruction/xref queries. Source filenames are
unknown. This is a new reconstructed inventory entry, not a sliced C harness.

Original raw-helper instructions: PUSH ESI; load size; ADD 15; AND fffffff0;
unsigned CMP against DWORD 004bbc24; if no larger, call 0046b2a0 with rounded
size shifted right four; keep a non-null result; otherwise call HeapAlloc via
IAT 0064c314 with heap from DWORD 0064af64, flags zero and rounded size.
The threshold is file-initialized 0x1e0; heap handle is loader-zero storage.
Original HeapAlloc IAT identity is independently checked by decomp/imports.json.

The small-block callee 0046b2a0 is the inventoried 635-byte ___sbh_alloc_block.
It accepts one stack DWORD in 16-byte units and returns a pointer in EAX;
original raw helper removes four argument bytes. Its full instructions and
caller are inspected, but its private region/page allocator is not reconstructed.
The external C declaration __sbh_alloc_block therefore has an explicit COFF
___sbh_alloc_block binding, without an invented implementation or name alias.

Original policy 69420 repeats the unsigned ceiling comparison inside the retry
loop, passes normalized size directly to the raw helper, and calls the captured
new-handler policy after a null result only when mode is nonzero. No retry limit
is introduced. Delete 694c0 always calls original free at 4693b0, including NULL;
its old source-only null check is removed. Original free itself handles NULL.
The free extent is 79 bytes, not the 61-byte historical prose estimate.
The existing _free inventory entry becomes C free in crt_heap.c, preserving its
actual _free COFF identity for production callers. This ownership is declared
explicitly in modules.json. Its original 79-byte body reserves two local words,
returns immediately on NULL, and calls 46b1f0 with (block, &second, &first).
A non-null returned block-map pointer invokes 46b250 with (second, first, block_map); otherwise
HeapFree via original IAT 64c318 receives (CRT heap, zero, block). The find/free
block helpers are separately inventoried, incomplete dependencies, declared
with opaque pointer arguments instead of guessed private structure layouts.

The original 20-byte malloc at 69400 loads file-initialized zero DWORD 4bb400
as handler mode, forwards it with caller size to policy 69420, removes eight
argument bytes and returns EAX. C malloc preserves original _malloc COFF identity;
its source definition replaces the old manual _malloc binding at the same RVA.
The manual _free binding is similarly superseded by C free's source definition,
without changing either original address or relaxing the correspondence check.

## Validation and limitations

The complete CRT heap TU produces seven relocation-aware matches: handler
33 bytes, allocation policy 74, raw allocation 54, malloc 20, new 16, free 79
and delete 14. The standalone zero assignment first emitted a 71-byte policy;
a conditional-expression candidate restores MOV EAX,0 and all 74 bytes.
This is compiler/dataflow recovery, not a claim about historical source spelling.
The 16-byte rounding occurs only in the raw helper, preserving unsigned wrap
there and the policy's separate ffffffe0 ceiling. No size clamp or retry limit
is added, and malloc's live mode is distinct from new's constant mode 1.

Eight new bindings follow direct authenticated operands: threshold 4bbc24,
CRT heap 64af64, new mode 4bb400, three small-block callees 46b1f0/46b250/46b2a0,
and HeapAlloc/HeapFree IAT 64c314/64c318. Both IAT names, hints and slots are
independently checked by the semantic import recipe. No comparison/tool or
compiler-flag changes are made. The external private helpers are not stubs.

The memory release/close trials did not recover the original register allocation.
Release remains 61 emitted bytes versus 62, with EAX offset instead of original
ECX. Close remains 84 bytes with counter/ID registers differing from EDI/ESI.
Declaration-order and explicit-ID-copy trials were discarded; both C bodies are
unchanged. Original full ascending duplicate scans, live later-slot reads,
clear-before-callback behavior and ignored callback return values remain.
Ghidra defines release and reports its caller at 456230; close is undefined in
the project, so its complete FPO range and callers use direct image inspection.

Complete production TUs use the pinned VC++ 4.2 profile. Focused and full
comparisons must preserve every established match, including unchanged new and
handler wrappers. No byte patches, guessed addresses, relaxed comparisons or
removed layout assertions are used. The private small-block implementations, CRT heap
startup/teardown, production linking, exact data layout and native certification
remain open. Object relocation agreement is not complete executable equality.

## Original callers

Ghidra identity was verified before both original inspection sessions. Ghidra
provides definitions for the policy, raw allocation/free, delete and the three
private helpers. The malloc wrapper is independently inspected from its complete
authenticated PE extent; new/handler evidence is retained by the prior policy review.
Direct CALL scans over complete inventoried ranges additionally preserve stack
argument/cleanup windows in build/crt-heap-callers.json. They do not claim coverage
of indirect or uninventoried callers. Representative sites and total counts:

- free: 82 direct sites; 0x401136 Menu_FreeBackgroundNodes, 0x401846 Menu_FreeBackground, 0x4018af Menu_ClearItemGroups.
- malloc: 72 direct sites; 0x401a6a Menu_AddItemGroup, 0x401aa4 Menu_AddItemGroup, 0x401ae0 Menu_AddItemGroup.
- Crt_AllocateWithNewHandler: 2 direct sites; 0x46940b malloc, 0x4694b7 Crt_New.
- Crt_HeapAllocRaw: 1 direct sites; 0x469448 Crt_AllocateWithNewHandler.
- Crt_New: 24 direct sites; 0x402985 Menu_InitModelData, 0x4029bc Menu_InitMenuData, 0x4029ee Menu_InitMenuData.
- Crt_Delete: 22 direct sites; 0x403746 Menu_Tick, 0x4039e6 Menu_Shutdown, 0x4039f4 Menu_Shutdown.
- Crt_CallNewHandler: 3 direct sites; 0x46933c _calloc, 0x469459 Crt_AllocateWithNewHandler, 0x477312 _realloc.
- __sbh_find_block: 2 direct sites; 0x4693c7 free, 0x477204 _realloc.
- __sbh_free_block: 3 direct sites; 0x4693de free, 0x477285 _realloc, 0x4772de _realloc.
- __sbh_alloc_block: 3 direct sites; 0x4692fd _calloc, 0x469489 Crt_HeapAllocRaw, 0x477246 _realloc.
- Mem_ReleaseHandleId: 1 direct sites; 0x456230 Font_Shutdown.
- Mem_CloseHandleId: 0 direct sites.


The later [small-block support recovery](windows_crt_small_block_matching.md)
provides heap lifecycle, threshold access, lookup/free and page/region release in
a separate state-owning production module. New-region/block/page allocation
remain external, and region release/decommit still differ. Earlier dependency
limits above describe that batch's boundary; none establish native acceptance.
