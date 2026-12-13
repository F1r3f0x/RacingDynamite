# Windows CRT small-block support reconstruction

Owner: crt_small_block; shared allocation policy and heap handle remain in crt_heap.
Original source filename and translation-unit boundaries are unknown. Authenticated IGN_WIN.EXE
SHA-256 7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Affected new source RVAs: 6ae90 (heap init), 6aed0 (heap shutdown), 6af10/6af20
(threshold getter/setter), 6b0b0 (release region), 6b110 (decommit pages),
6b1f0 (find block), 6b250 (free block). All established crt_heap matches remain
protected, and full comparisons cover all reconstructed production TUs.

## Region layout and file initializer

Original instructions establish next/previous pointers at 0/4, current-page and
first-uncommitted indices at 8/c, 1024 page free-unit bytes at 10, 1024 cached
largest-free bytes at 410, and region base pointer at 810. Named source layout
assertions fix all offsets and the 814-byte structure extent. This extent is
also independently confirmed by the original head at 4bb408 and current-region
pointer at 4bbc1c. No unknown private field is assigned guessed semantics.
The full file-backed head initializer has self next/previous links, zero indices,
both arrays containing only first byte ff and all remaining bytes zero, and null
base. Current region is initialized to the head; empty page count 4bbc20 is zero.
These values are checked from the authenticated file before source definition.

Find-block has strict base < pointer < base+400000 checks, preserves original
32-bit wrap arithmetic and signed shifts, writes region and aligned page outputs
only on success, and returns page+8+((pointer-page-100)>>4). It does not validate
alignment or allocation ownership. Free-block uses the byte map's existing size,
clears that map byte, updates free-byte metadata and largest-free cache, and calls
decommit(16) only when the empty-page count becomes exactly 32. No validation,
new locking, bounds clamp or callback/return behavior changes are introduced.

Region release ignores VirtualFree failure, updates current-region when needed,
unlinks/destroys allocated metadata with HeapFree, and only clears the static
head's base for the sentinel. Decommit scans pages backward and may release a
fully decommitted region; original loop and failure behavior must be preserved.
Heap init creates HEAP_NO_SERIALIZE heap with initial 4096/max zero, then creates
a small-block region; failure destroys the heap but leaves its stored value.
Shutdown releases each non-null region base and destroys the heap without clearing
list or heap globals. Threshold setter rounds modulo 32 bits to 16 bytes and
accepts values through 780; overflow-to-zero behavior remains.

The 368-byte new-region, 635-byte allocate-block and 380-byte allocate-from-page
functions remain external reconstruction dependencies. No stub bodies are added.
Complete production linking, exact data layout and native certification remain
unfinished; object relocation matches do not prove whole executable equality.

## Complete module and compiler trials

The complete original allocation-policy TU and header are unchanged from HEAD.
The new production crt_small_block.c and crt_small_block.h own all eight support
functions, the sentinel, current-region pointer and page counter. Ownership is
explicit in modules.json; this is not a source-fragment harness or a claim about
historical translation-unit boundaries. Initial integration into crt_heap.c
changed its protected 54-byte raw-helper comparison encoding; isolating the
state-owning module preserves all seven established heap matches with original
source, flags and strict comparisons.

The selected complete-module build matches heap init (57 bytes), shutdown (58),
threshold getter (6), setter (31), find block (81) and free block (70). Lookup's
output-pointer capture recovers ECX page-mask dataflow; free separates the counter
increment from its live comparison to recover the original memory operations.
Decommit declarations recover EBP page, EBX metadata cursor and EDI byte offset;
a captured first-uncommitted value retains the observed single load. Eight named
layout assertions remain mandatory in the production header.

Region release emits the complete 94 bytes with one differing CMP operand-order
opcode. Decommit emits 215 bytes with three CMP/Jcc operand-order encoding bytes
different. Structured, cast/pointer-view and explicit-flow trials did not resolve
these encodings. Both are unfinished reconstruction; no comparison is weakened
and no assembly or copied instructions are introduced. Six matches do not imply
these two support routines or their dependencies are complete.

The semantic C sentinel initializer and current-region pointer were independently
compiled and checked against all 2068+4 authenticated data bytes, resolving only
actual DIR32 self-reference operands. Head SHA-256 after relocation resolution:
fdabfbb95743fee1c6bea1f7744589c9e9fb76bd256b0a1be779013050907591.
This is scoped data-initializer agreement, not complete production data layout.
The data check is retained in build/crt-small-block-data-check.json.

Seven new correspondences come from actual operands: sentinel 4bb408, current
region 4bbc1c, empty-page counter 4bbc20, new-region callee 46af40 and IAT slots
HeapCreate 64c364, HeapDestroy 64c2e0, VirtualFree 64c368. Semantic imports validate
all three IAT identities. Previous manual find/free-block bindings are replaced
by actual C definitions at identical RVAs, preserving original COFF identities.

## Original instruction and caller inspection

Project-local get_program_info authenticates the image before disassembly/xref
queries. Ghidra defines heap init, new region, region release, decommit and
find/free block. Shutdown and both threshold accessors are undefined there;
their complete authenticated FPO ranges provide direct instruction evidence.
All original extents and the new-region metadata writes were inspected directly.
Original caller argument/cleanup windows are retained in build/crt-small-block-callers.json.
Direct scans cover complete inventoried ranges, not indirect/uninventoried callers.

- Crt_HeapInit: 0 direct sites.
- Crt_HeapShutdown: 0 direct sites.
- Crt_GetSmallBlockThreshold: 0 direct sites.
- Crt_SetSmallBlockThreshold: 0 direct sites.
- __sbh_release_region: 1 direct sites; 0x46b1c4 __sbh_decommit_pages.
- __sbh_decommit_pages: 1 direct sites; 0x46b28d __sbh_free_block.
- __sbh_find_block: 2 direct sites; 0x4693c7 free, 0x477204 _realloc.
- __sbh_free_block: 3 direct sites; 0x4693de free, 0x477285 _realloc, 0x4772de _realloc.
