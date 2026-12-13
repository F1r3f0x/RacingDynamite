# Native FILE refill, output flush and temporary buffers

Authenticated Windows IGN_WIN.EXE SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline0a3c0e6:236 relocation-aware matches,409 different,1 blocked among646
reconstructed functions and1082 candidates;30 production units compile.

Owner crt_stdio; complete decomp/src/crt_stdio.c. Preflight covers _filbuf
RVA6aae0/240B,_flsbuf6c1a0/328B,_stbuf6d0b0/146B, retaining original extents/hashes.
Read-only Ghidra get_program_info precedes instructions/xrefs; all seven calls
succeed in build/crt-stream-buffer-ghidra.json. Independent original decoding
and caller scan: build/crt-stream-buffer-original.txt and -callers.json. fread
469241 and byte-input4708ca call refill; fwrite469c27, formatted output469618/
46a7e8 and write_char46ccc6 call flush; fprintf469778 and printf46a507 call stbuf.

## Recovered shared state

Eight-byte fallback low-IO descriptor VA4bc170 contains native handleFFFFFFFF,
flags00,lookahead0a,reserved0000. Both refill and flush use it only for FILE
_file==-1; otherwise index the existing64ae60 block table without adding capacity
or active checks. The complete native8-byte layout already has named size/offset
assertions. Two writable initialized null pointers at4bbd10 select persistent
4096-byte stdout/stderr temporary buffers. Source reconstructs the complete16
initialized bytes and asserts both record/table sizes. These address bindings
are separate from final linked data ordering and executable equality.

## Refill

Require flag83h and absence of string40h; otherwise returnEOF without error writes.
Write mode2 sets error20h and fails. Otherwise set read1, allocate via _getbuf
only if no10ch storage flags, or reset pointer to base. _read receives file,base,
bufsize and its result is assigned to count. Exactly0/-1 sets EOF10h/error20h,
resets count0 and returnsEOF. Other negative counts are not normalized.

On success, read-only/nonupdate flags (no82h) plus low-IO flags82h set FILE2000h
Ctrl-Z state. Fallback descriptor handles file-1. If bufsize512,owned8 and no400h
user-size flag, enlarge bufsize to4096. Decrement count and return unsigned byte
from pointer postincrement. No EOF reset, handle validation or rollback is added.

## Flush one byte

Cache file before flags. Require82h and absence of string40h; invalid flags gain
error20h. If reading, clear count first; lack of EOF10h fails with error20h.
Otherwise reset pointer to base and clear read1. Perform the two original ordered
flag publications (set write2, then clear EOF10h), then count0. If no10ch storage,
_getbuf is skipped only for stdout/stderr that _isatty recognizes as devices.
Other streams allocate normally. Existing named FILE assertions remain.

For108h buffering, compute signed pending pointer-base count; set pointer=base+1
and count=bufsize-1 BEFORE I/O. Positive pending count calls _write. Nonpositive
pending count instead checks low-IO append20h (with the same file-1 fallback),
then seeks0/end without checking result if needed. Always store the new low byte
at the currently loaded stream base afterward, including failed/short writes.
Unbuffered output writes one byte directly from the original int argument slot.
If written count differs from pending count, set error20h and fail; otherwise
return character&ffh. Negative pending counts, ignored seek failures, state reset
before failure and new-byte write after failure are preserved.

## Temporary activation

Call _isatty first for every stream; only device stdout/stderr continue. Increment
the existing shared activity counter BEFORE checking10ch storage flags. Existing
storage returns0 after that increment. Select buffer slot0/1; if null allocate4096,
store the allocation result even when null, and return0 on failure. Reload the
slot and publish base,pointer,bufsize4096,count4096,then OR flags1102h, returning1.
Slots remain allocated for later activation; _ftbuf handles flush/reset separately.
No new ownership/freeing or unrelated FILE fields are written.

Whole COMDAT extents are compared without instruction copying, trimming, padding,
assembly or comparison exceptions. Production link/layout and EXE equality remain
unfinished; each differing result remains unfinished reconstruction.

## Current complete-unit comparison

Focused build/matching/cb487097408b4c08b1c686b9dfb1ed6e/comparison.json records
_filbuf240B and _stbuf146B relocation_match. _flsbuf has its complete328-byte
extent but remains DIFFERENT at18 bytes in descriptor lookup scheduling/register
operands: the rebuilt code loads the group pointer before masking the low index;
native forms both indices before the table load. This remains unfinished.
Explicit intermediate indices or reversed declaration order emitted the same
remaining lookup differences and were discarded in favor of the simpler source.

Refill needs volatile count updates and pointer postincrement to retain the
native decrement/load/store ordering; ordinary field caching produced252 bytes,
and only forcing the count left five scheduling bytes different. Flush requires
consistent flag-field reads, ordered write/EOF publications, count0 stores and
reloading the base at the descriptor write. Initialize the written-result local
after count publication; the compiler schedules its native zero in the proper
place. Earlier variants were314/317/320 bytes. These are source ordering/field
views, with no padding or register-forcing assembly. All assertions remain.

Independent COFF data audit in build/crt-stream-buffer-data-check.json checks
both complete8-byte initialized records, zero relocations and exact original
values. Matching references and initializer agreement do not establish final
section/link layout. Full-queue and staged gates protect all established matches,
record the actual difference, audit provenance, and refresh DB/SQL/inventory plus
both dashboards. Production linking and complete executable equality remain open.

## Superseding native I/O schedule evidence

The historical differing read/write/flush-buffer producer results above are
superseded where applicable by windows_crt_stream_io_closure_matching.md. It
records pinned complete-unit C limitations, symbolic native schedules, protected
existing matches and fresh comparison/execution scope. Historical reports remain.
