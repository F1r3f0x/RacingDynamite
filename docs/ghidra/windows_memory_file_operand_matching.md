Current memory free and creator declaration follow-up: [windows_mem_free_cursor_state.md](windows_mem_free_cursor_state.md). Creator declaration order below is historical.

# Memory pool and positioned-read operand refinement

Authenticated Windows IGN_WIN.EXE SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baselinef1f6234:256 relocation-aware matches,419 different,1 blocked among676
reconstructed functions and1084 candidates. Ownership preflight declares memory
Mem_CreatePool RVA5ad80/132 bytes, Mem_DestroyPool5b080/182 and file-owned
File_ReadAt57420/123; complete production mem.c/file.c, unchanged original extents.

Fresh read-only Ghidra get_program_info precedes instruction/caller inspection;
all seven requests succeed (build/memory-file-refinement-ghidra.json). Independent
authenticated original instructions and direct caller contexts are saved in
build/memory-file-refinement-original.txt and -callers.json. Existing evidence
windows_mem_pools.md, windows_mem_alloc.md and windows_file_read_write.md remains
applicable. No original asset, range, address correspondence or layout is changed.

## Complete pool-creator match

Baseline creator already has the full132-byte extent with exactly two differing
SIB bytes at offsets62h/6dh: original name-copy/terminator stores use EAX base
and EDI index; rebuilt uses EDI base and EAX index. The addresses are algebraically
equal, but every instruction/operand byte remains strict; do not normalize SIBs.

Declare the MemPool pointer before the character-copy index in the complete source
function. The pinned compiler then emits the original SIB forms, recovering all132
bytes with actual relocations resolved. Complete build/matching/1c4239e62c0a4e9f81520056742b3d8d/
comparison.json establishes the match. No behavior changes: preserve first null
root,320-byte allocation, attach-before-initialize order, null-name handling,
next-source-byte read before63-byte limit, untouched name tail and64 page clears.
All named32/16-bit widths, allocation record/page/pool sizes and member-offset
assertions remain. No assembly, padding, copied code or comparator change.

An initial typed volatile pool-name view and removal of the destination alias
emit identical baseline bytes and are discarded. Only declaration ordering is
retained; it is a demonstrated vintage source/compiler constraint, not an
invented historical source-order claim. Full-unit protections cover the other
memory and file routines and all external consumers.

## Unfinished independent routines

File_ReadAt remains123 bytes with one differing ModRM byte at offset59h:
native CMP ESI,EAX versus rebuilt CMP EAX,ESI. Reversing the equality operands,
capturing a named read result, and expressing an unsigned requested-minus-actual
zero test all emit the exact same differing object bytes and are discarded.
Retain the original committed C source: signed32 offset extension for fsetpos,
ignored positioning/close status, original status values and short-read stream
leak. No comparison masking, forced assembly or extra validation is introduced.

Mem_DestroyPool remains181 versus original182 with page/null spill scheduling
and register assignment unresolved. Separating a nullable entry from the owned
page yields182 bytes but38 different instruction/operand bytes; moving the leaf
counter declaration first leaves181; explicit counted pointer walks yield180.
All are discarded. Retain the original full C routine and its ascending64x64x16
traversal, nonzero-size-only payload frees, hierarchy/root frees, final root clear
and lack of new bounds/null checks. These results remain unfinished reconstruction.

Full-queue completion and staged gates must preserve every256 HEAD match, record
the creator's actual new match and export DB, SQL/inventory and both dashboards.
No function-count, boundary or metadata inflation is used. Lisa's explicit complete
multi-region mapping, other differing functions, production link/layout and exact
executable equality remain unfinished.
