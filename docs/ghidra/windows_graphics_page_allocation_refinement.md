# Sprite packing page template copy

Owner graphics_resources, complete decomp/src/graphics_resources.c. Changed
RVA617E0/85 bytes; unchanged parent616C0 and aligned helper61840 are context.
Authentic Windows image SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline e340a8d has502 relocation-aware matches. This page allocator previously
emits118 bytes versus85 original, with explicit six-member template assignments.

Identity-first read-only Ghidra instructions/decompilation/xrefs and full caller
are retained in build/graphics-page-allocation-ghidra.json and
-caller-ghidra.json. Parent616C0 calls at4616CF and46174F; both transfer to the
same no-argument cdecl entry. Native617E0 saves EBX/ESI/EDI, snapshots the template
address into ESI before allocating24 bytes, copies six DWORDs with REP MOVSD,
sets the old next link, then calls real aligned allocation with65536/65536.
It publishes pixels, repairs a freshly read head's previous link, publishes the
new head and returns. EAX remains the old head if nonnull, otherwise pixels;
no purported new-node return contract or failure guard is substituted.

## Source and matching

Replace the six explicit scalar assignments with one volatile aggregate assignment:
*page = g_spritePackingTemplate. The same named24-byte GfxSpritePackingNode type,
source/destination volatile qualifications, existing size/offset assertions and
canonical template/page backing are preserved. No cast-away qualifier, copied
instruction, new assembly, flag, address, region or padding change is used.
The pinned compiler emits the native six-DWORD copy and all85 bytes match with
verified references. The complete object section is compared, not a prefix.

The first volatile-aggregate trial succeeds and preserves all46 prior matches
in the production unit. Its generator also lists an unexecuted memcpy candidate;
that form is not used or claimed tested. Retained report/objects are in
build/graphics-page-allocation-trials.json. Existing aligned-allocation scheduling
boundary and every other source function remain unchanged.

## Fresh component and limits

The624-case paired component executes five actual functions from this complete
unit: page caller, aligned allocator, allocation wrapper, aligned free and free
wrapper. CRT malloc/free are two explicit fixture models. Source execution never
falls back to original code. All624 cases now compare captured
EAX/EBX/ECX/EDX/ESI/EDI/EBP/ESP/EFLAGS exactly, including384 normal cases,
212 memory faults and28 divide-zero cases. The prior36 page-caller snapshot
differences are eliminated; those prior results remain historical.

Ordered fixture reads/writes, service arguments, normal return values, memory
faults, divide interrupts and final data agree. Independent checks include549
allocation/free service/overflow cases and24 page publication/repair cases.
Fixtures cover null/bad allocations, arbitrary and non-power-of-two alignment,
wrapped zero size, unaligned/partial header stores, allocation/free follow-ups,
protected page nodes/old heads, template aliases and live template/head changes.
The old118-byte object fails the dedicated null-node fault register-state check;
see build/graphics-page-allocation-before.log. Fresh
 graphics-page-allocation-paired.json binds probe and actual object hashes.

Forward alias propagation and partial store effects describe this pinned compiler
and bounded emulator observation, not portable overlapping-copy, atomic-copy or
native x86 fault-atomicity guarantees. Native CRT heap, complete game, full CPU/FPU/
FIP/FDP and final layout/equality are not certified. The actual helper bodies run;
this does not replace the two explicit CRT boundary models with native heap proof.

Full and actual-index audits must preserve all502 prior matches, all75 sibling
bodies/references and98 other runtime units, with unchanged runtime data, COMMON
extents, headers, profile flags and layout assertions. Only617E0/85 bytes are
added to the match set. Required tests, provenance/fidelity, current DB/dashboard
exports, fresh production-link diagnostic and normal staged rebuild remain
mandatory. This is a relocation-aware function match, not executable equality.
