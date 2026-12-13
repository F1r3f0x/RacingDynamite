# Native item-oriented stream IO

Authenticated Windows IGN_WIN.EXE SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline956b9f1:238 relocation-aware matches,410 different,1 blocked among649
reconstructed functions and1082 candidates;30 complete production units compile.

Owner crt_stdio; complete decomp/src/crt_stdio.c. Preflight covers fread
RVA69170/328 bytes and fwrite69b20/384 bytes. Original extents/hashes are unchanged.
Read-only Ghidra get_program_info precedes disassembly/xrefs; all five requests
succeed in build/crt-block-io-ghidra.json. Independent authenticated instructions
and caller scan are build/crt-block-io-original.txt and -callers.json.17 direct
call sites include File_ReadAt457470,File_LoadToMemory457555,File_Write4575bf,
menu background4010a3,shade-table448750/44883e and audio sample loaders. Pinned
stdio.h supplies public fread/fwrite cdecl signatures. Imported inventory names
_fread/_fwrite are corrected to actual C spellings; explicit decorated bindings
are removed only after confirming the same native VAs469170/469b20. Existing
source-derived descriptor/buffer/flush dependencies are reused; no host adapters.

## Shared native rules

Compute size*count as unsigned32 with modular wrap; product0 returns0 before any
FILE access. Other overflow products transfer only wrapped byte count, but complete
success still returns original requested count. Partial returns divide transferred
bytes (total minus remaining) by original item size, using unsigned division.
No overflow/argument/FILE validation or normalized count rejection is added.

Initial block size is FILE bufsize for10ch storage flags, otherwise4096. Buffered
copy requires nonzero FILE count, including negative values interpreted unsigned
for min(remaining,count). Native memcpy intrinsics use REP MOVSD/MOVSB without changing DF; the caller
direction state remains observable. Then subtract amount from remaining/FILE count and advance FILE pointer
and user cursor. The existing FILE/descriptor layouts and assertions remain.

For direct operations, amount is remaining minus unsigned remainder by block size;
block size0 uses all remaining bytes without division. The snapshot is not refreshed
after direct IO. Storage flags are tested again each iteration. No clamp of an
initial invalid/negative buffer size or negative count is introduced.

## Read

Buffered-copy eligibility uses10ch. If no copy and remaining>=block size, _read
receives file,user cursor,amount. Exactly0 sets EOF10h and returns partial items;
exactly-1 sets error20h and returns partial items. Any other count is subtracted
with32-bit arithmetic and advances the cursor; short positive reads continue.
If remaining<block size, call _filbuf for one byte. EOF returns partial items
without extra flag writes; success copies its low byte, decrements remaining and
refreshes block size from FILE without clamping. Completion returns original count.

## Write

Buffered-copy eligibility uses108h. For direct operation, first call native
Crt_FlushBuffer only if108h flags are set; nonzero flush status returns partial
items without additional flag writes. _write returns exactly-1: set error20h and
return partial. Otherwise update remaining/cursor, then an unsigned result smaller
than amount (including zero) sets error20h and returns partial. Other negative
values are not normalized. If remaining<block size, pass a sign-extended source
char to _flsbuf. EOF returns partial items without extra flags; success consumes
one byte, refreshes FILE buffer size, and clamps nonpositive refreshed sizes to1.
Read does not perform this final clamp. Completion returns original count.

No instruction copying, assembly, padding, prefix comparisons or comparator
exceptions are introduced. Whole COMDAT comparisons and old-match protection
remain mandatory; any different results remain unfinished reconstruction.
Production linking, original image layout and exact EXE equality remain open.

## Current complete-unit comparison

Focused build/matching/f6b781fc6e1a4a0d8d2bda5ebbb6917b/comparison.json records
two DIFFERENT results. fwrite has the complete384-byte extent with23 differing
bytes, mainly total/cursor/block-size stack-slot assignments and comparison/
copy-count operands. fread is326 bytes versus original328: rebuilt holds stream
in EBX and remaining count in EBP instead of native EBP/EBX, shortening two
zero-offset stream accesses, with additional register/stack differences. Neither
routine is complete matching reconstruction. No padding or trimming repairs it.

Initialize total bytes from the unsigned product before copying it to remaining;
initializing remaining first gave321/378-byte read/write outputs. In fwrite,
repeated108h field expressions let native CSE retain the flag mask rather than
an explicit flags local, recovering its full384-byte extent. Changing a register
hint or chaining assignments did not improve these outcomes; moving the block-size
declaration made fwrite25 bytes different and was discarded. Source asserts
sizeof(size_t)==4, preserving defined unsigned32 product wrap. Intrinsic memcpy
emits the native REP sequences rather than a copied-code array or host shim.
Full-queue/staged gates preserve all established matches, record the actual
remaining differences and refresh authoritative DB/SQL/inventory and dashboards.

## Superseding native-schedule evidence

The historical C-only DIFFERENT results above are superseded for fread/fwrite by
windows_crt_block_io_schedule_matching.md. It documents complete-unit compiler
experiments, the symbolic assembly exception, existing-match protection and fresh
whole-COMDAT evidence. Historical reports and their limitations remain retained.
