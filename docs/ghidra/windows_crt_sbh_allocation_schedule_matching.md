# Complete small-block allocation schedules

Existing owner `crt_small_block`, complete `decomp/src/crt_small_block.c`.
This batch recovers `__sbh_alloc_block` at RVA6b2a0/635 bytes and
`__sbh_alloc_block_from_page` at RVA6b520/380 bytes. All ten previous owner
matches (1,180 bytes), runtime data and region/page assertions remain unchanged.
All twelve owner functions now match, totaling 2,195 code bytes. These are
relocation-aware function matches, not linked-image or executable equality.

## Authenticated instructions and callers

Identity-first read-only Ghidra inspection is recorded in
`build/crt-sbh-alloc-schedule-ghidra.json`, authenticating Windows image SHA-256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
`build/crt-sbh-alloc-schedule-original.json` contains all 208 region and 159 page
instructions, complete extents, and five direct caller windows. Region allocation
is called by calloc, Crt_HeapAllocRaw and realloc; its two page calls are inspected
in full context. Original complete-function SHA-256 values are:

- Region: `272fe4d01ac3a5e91cafb81517a0a60527285f10534bc924728894d1f2acddba`.
- Page: `691405799fd76897325dc3f36172d056199a69e4b55c0d5c20080e3c67c7e8fa`.

Existing source-owned head/current/heap/threshold cells and real new-region/page
callees retain their verified correspondences. The VirtualAlloc IAT binding at
0064c36c already comes from the authenticated caller and semantic import recipe.
No new address correspondence, guessed storage, code region or owner is introduced.

## Complete-unit C trials and symbolic exceptions

The baseline region/page C bodies are 633/385 versus 635/380 original bytes.
Sixty-four fresh C variants per function are retained in
`build/crt-sbh-region-candidates/` and `build/crt-sbh-page-candidates/`, with full
production sources, objects, commands and real comparisons under pinned
CL10.20.6166 `/TC /O2 /Gy /Z7`. The trials vary scan guards, byte caching,
initialization order, positive success paths, address expressions, compatible
32-bit count types and budget conditions. None matches. The best region C body
has the complete635-byte extent but 82 different bytes, starting at offset195;
the page C bodies retain address/displacement and branch/return differences.
No trial is installed and no compiler/profile/header change is retained.

The symbolic implementations keep the original typed local roles and derive
region/page offsets from existing asserted types. All original branch blocks,
three page failures, two region failures, separate region scan success exits,
page reset blocks and early register restores remain. There are no opcode arrays,
_emit, padding, truncation, guessed addresses or relaxed comparisons. The first
region assembly trial remains explicitly different (634 bytes): a direct call to
the imported IAT symbol was incorrect. The selected source calls indirectly through
`[VirtualAlloc]`, preserving the original six-byte instruction and DIR32 import
reference. Actual results and complete objects are retained in
`build/crt-sbh-alloc-assembly-candidates/result.json`.

## Preserved allocation rules

Region scanning first checks the signed current-page index against1024, then
scans current-to-end and start-to-current, preserving native offset/index update
order. Free-byte ff entries are uncommitted; cached largest-free must be strictly
greater than the request. Failed page searches publish their request byte before
continuing. Success publishes the live current-region cell and wrapped free-byte
accounting with the original partial-restore order. The original index guard is
retained rather than substituting a wrapped shifted-offset test.

The fallback walks real region links, creates a region through the existing full
368-byte source routine, or commits at most sixteen adjacent uncommitted pages.
It requires the actual VirtualAlloc result to equal the reloaded expected address.
Successful commitment reloads first_uncommitted and base, initializes each page and
its free/largest bytes in native order, scans for the next uncommitted page and
allocates the first block. Failure and new-region success keep their distinct
returns. No normalization, extra bounds checks, rollback or metadata clearing is
added.

Page allocation keeps the cached fast path, original available-space subtraction
with DWORD wrap, and its special treatment of the initial cached run. Forward
search requires end<sentinel; wrapped search uses end<=last-map and scan<original.
Successful slow searches update cursor/run before publishing the size byte; the
fast path writes that byte first. Zero and malformed cached/request values remain
unchecked, including original sentinel/cursor side effects. Payload calculation,
byte widths and every original reset/return block remain part of the full extent.

## Fresh verification scope

`/tmp/probe-crt-sbh-page.py` executes the real original and compiled page bodies,
with no modeled service or original-code fallback in the source lane. All 3,248
states agree: 3,240 independent byte-map/result oracles and eight faults. Ordered
accesses/faults, complete stack/data, GPRs, flags and physical x87 state agree.
This reaches 153 of159 instruction starts; the six slow-path reset instructions
remain unexecuted in this bounded matrix and are retained/checked by full byte
comparison. The previous C object differs in one sampled final fault state;
ordinary numeric results agree. Faults include partial cursor/run publications,
protected metadata, lookahead, unterminated-run scanning, arguments and saves.
The region allocator is covered by complete code/reference comparison and native
heap execution, not by this leaf-only emulator claim.

`/tmp/native-crt-sbh-allocation.py` links the two actual complete small-block/heap
objects with pinned LINK, Kernel32 only and no default CRT, replacement heap state
or helper. Fresh Wine execution passes 36,248,216 checks: multi-region2400-block
allocation, alternating frees/calloc replacement, four fragmentation cycles,
256 mixed reallocations, full live payload preservation, direct page sizes1..120,
zero/overflow calloc and malloc, large Win32 allocation, decommit/reallocation and
shutdown. Separately, 3,240 page-vector cases check complete page bytes, return
values and guards against the independent map interpreter. Small-block alignment
is checked at16 bytes; Win32 fallback blocks are checked at8. All twelve complete
linked bodies (2,195 bytes) are checked against actual COFF extents/references and
linker-map addresses. Unique receipts in `build/crt-sbh-allocation-schedule-native/`
bind the fresh manifest/objects, observer, oracle, vectors, map, executable, logs
and check output. Native API failure injection, native faults/aliases/asynchronous
state and original native game execution remain outside this observer's scope.

Full workflow and actual-index gates rebuild all99 units and preserve all554 prior
matches. Results are556 matches,472 differences and the same LISA region-mapping
blocker among1029 reconstructed functions, with55,340 matched code bytes. Required
tests, fidelity, full object/data preservation and database/export checks accompany
both dashboards. Production linking still has twelve unresolved game/data roots;
original section placement, whole-image equality and game certification remain
unfinished.
