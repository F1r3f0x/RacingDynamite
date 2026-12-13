# Complete small-block in-place resize match

Existing `crt_small_block` owner, `decomp/src/crt_small_block.c`.
Affected RVA 6b6a0/VA 0046b6a0 is `__sbh_resize_block`, complete 200-byte extent.
Its nine matched siblings (980 bytes), two differing allocation kernels, all
runtime data, COMMON extents and shared region/page assertions are preserved.
Ten owner functions now match (1,180 bytes). This is complete function equality,
not original linked-image layout or executable equality.

## Original evidence and C experiments

`build/crt-sbh-resize-order-ghidra.json` records identity-first read-only Ghidra
inspection of the authenticated Windows image, SHA-256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
`build/crt-sbh-resize-order-original.json` records all 77 original instructions
and the direct `realloc` call at 0047722f, with its full argument/cleanup window.
Original function SHA-256:
`c5957bb69b5320466889812b5e14d4fca1a19c64762e418b31e4e6d382cea4ad`.
There are no callee/global references or new address correspondences in the leaf.

Ninety-six fresh complete-unit C trials under pinned CL10.20.6166
`/TC /O2 /Gy /Z7` are retained in `build/crt-sbh-resize-order-candidates/` (64)
and `build/crt-sbh-resize-type-candidates/` (32). They vary cached size types,
comparison spelling, pointer-integer views and scan address expressions.
The best complete 200-byte C body still differs in six bytes: opposite unsigned
size CMP/Jcc encodings and commuted address operands. No C trial is installed.

The documented symbolic exception preserves all 200 bytes using meaningful
instructions, internal branches and offsetof-derived region/page constants.
Existing named local roles remain, without C initializers or owned storage.
There are no opcode arrays, `_emit`, new flags/pragmas, padding, trimmed ranges,
comparison exceptions or guessed addresses. The first symbolic candidate remains
recorded as different: it branched to a repeated CMP instead of the following
JNE. The selected candidate preserves the live comparison flags at that entry.
`build/crt-sbh-resize-assembly-candidates/result.json` binds both actual results.

## Metadata and fault ordering

The cached old size is a byte; requested units remain the full unsigned DWORD.
Shrinking stores the new low byte, increments the region free byte by the wrapped
old-minus-new difference, reloads the live region base and resets largest_free to
f1. It does not update the page cursor/run or global empty-page count. EBP is
restored before the free-byte store; EDI is restored before the second region-base
read and largest-free store. Those partial states remain visible on faults.

An equal request returns zero without mutation. Growth checks the wrapped end
address against the page sentinel, then scans for nonzero map bytes. Success
publishes the size before reading/updating the cached cursor. A cursor within
the enlarged block advances to its end and counts the following free run, or
resets to page map/run zero at the sentinel. It then updates only the region
free-byte count and returns one. Failure preserves prior state; there are no
new zero-size, malformed-map, alignment or allocation guards. Signed page-index
shifts, byte counter wrap, store order and live base reloads remain original.

## Fresh validation and limitations

`/tmp/probe-crt-sbh-resize.py` compares actual authenticated and source-built
code from a complete production unit, without modeled services or original-code
fallback in the source lane. All 1,073 states agree: 1,060 independent whole-region/
page metadata oracles and 13 faults, covering all 77 root instruction starts.
Cases cover shrink/growth/equality, occupied/free runs, sentinel completion,
cursor range cases, unsigned large requests, byte wrap and page indices 0/1/1023.
Faults cover map reads/stores, live base loads, free/largest-byte stores, stack
saves and argument reads. Complete ordered accesses/faults, GPRs, flags, stack,
region/page data and physical x87 state agree. The prior C implementation also
agrees in sampled final states; this batch recovers instruction equality rather
than claiming a sampled numerical bug fix.

`/tmp/native-crt-sbh-resize.py` derives the complete-object dependency closure
from the fresh build: the actual entire small-block and heap objects, linked with
Kernel32 only and no default CRT, replacement globals, helper or metadata object.
Fresh Wine execution passes all 65,792 combinations of cached old size 0..255 and
request 0..256, with 526,336 independent result/map/free-count/largest/cursor/run/
base/sentinel checks. The caller-owned page/region are observer inputs; canonical
heap handle/threshold state comes from the actual complete heap owner. There is
no errno dependency or supplied errno fixture in this two-unit closure.

The actual linker-map address verifies the entire linked 200-byte resize body
against its complete COFF extent. Unique `build/crt-sbh-resize-native/` receipts
bind the fresh manifest, both full objects, derived closure, observer, compile/link
logs, executable/map and check output. This is native metadata validation under
Wine. It does not execute the two differing allocator kernels, realloc integration,
native faults/aliases, the original game or original executable layout.

Full workflow and actual-index gates rebuild all 99 units, protect every prior
match and regenerate the database and both dashboards. Results are 554 relocation-
aware matches, 474 differences and the unchanged LISA region-mapping blocker among
1,029 reconstructed functions, with 54,325 matched code bytes. Tests, fidelity,
all other runtime objects/data/layouts and DB/export audits remain mandatory.
Fresh production linking still has twelve unresolved game/data definitions.
The two owner allocation kernels, complete original layout and executable/native
game certification remain unfinished.
