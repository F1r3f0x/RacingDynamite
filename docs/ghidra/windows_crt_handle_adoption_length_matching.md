# Native OS-handle adoption and file-length query

Authenticated Windows target SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline2ffe177:232 relocation-aware matches,405 different,1 blocked among638
reconstructed functions;30 complete production translation units compile.

Owner crt_stdio, complete decomp/src/crt_stdio.c. Preflight covers original
_open_osfhandle at RVA70d90/163 bytes and __filelength787c0/138 bytes. Original
routine extents/hashes remain unchanged. Read-only Ghidra get_program_info first,
then instructions/xrefs requests: build/crt-descriptor-dup-length-ghidra.json.
That saved project has no function object at470d90: its function disassembly/xref
requests report FUNCTION_NOT_FOUND, while filelength inspection succeeds. A
separate get_program_info/read_memory/get_xrefs_to sequence in
build/crt-handle-adoption-memory-ghidra.json verifies all163 bytes at470d90
against the authenticated file (same original routine SHA256), with no memory
gaps and no address references returned. No function is created or project state
modified. Independent
original disassembly/callers: build/crt-descriptor-dup-length-original.txt and
-callers.json. Artifact prefix is retained from the initial hypothesis; no
DuplicateHandle call occurs in the163-byte function. The pinned io.h names and
signatures identify _open_osfhandle(long,int) and _filelength(int).

## Adoption

Parameter1 is the native handle passed to GetFileType; parameter2 bits8/4000h
supply append20h/text80h descriptor flags. No implicit default text mode is read.
GetFileType0 maps GetLastError then fails without closing the caller's handle.
Exact type2/3 adds device40h/pipe8h; no low-byte type masking is applied. Allocate
a low-IO descriptor through470b40; exactly-1 fails errno24,doserrno0 without
closing the native handle. Otherwise installer470c00 receives file then handle,
its status is ignored, and the block-table descriptor flags become accumulated
flags|1. Unsupported open bits have no effect. There is no native duplication,
rollback, close-on-failure or extra active-state check. No direct CALL/JMP caller
was found in the inventoried code ranges; this does not prove absence of other
callers. Name/classification is grounded in code semantics and pinned declaration.

## File length

Unsigned descriptor below capacity and active bit1 are required; invalid state
sets errno9,doserrno0 and returns-1. Seek0/current obtains the saved position;
exactly-1 returns-1 without seeking end. Other values, including other negatives,
continue to seek0/end. If returned end differs from saved position, seek saved
position/from-start and ignore its status. The end result is returned, including
minusone after attempted restoration. No extra failure check or errno restore is
added, and no restore seek occurs when end equals saved position.35 direct callers
include Audio_LoadRawSample4586c3 and Race_LoadMeshFiles419c26/419cbe. The existing
__filelength binding is replaced by actual source-derived decoration at the same
VA4787c0. Existing seek, error and native API correspondences are reused.

All named FILE/descriptor assertions are retained. Whole COMDAT extents are
compared without assembly, copied code, trimming, padding or comparison masks.
These object results do not prove complete production linking or EXE equality.

## Current complete-TU results

Focused build/matching/512eb1b5151b4c6a9768a47ae0cd2f24/comparison.json records
_open_osfhandle relocation_match across163 bytes, without any new external
correspondences. _filelength is DIFFERENT at two bounds-CMP/Jcc operand bytes,
although all138 bytes are present. Original CMP descriptor,capacity/JAE versus
rebuilt CMP capacity,descriptor/JBE remains unfinished; no equivalent-code claim
is substituted for equality. Ordering length before saved-position locals recovers
the native EBX/EDI lifetimes and removes the other nine differences from the
first complete138-byte build. A direct unsigned, nonvolatile capacity view did
not resolve the remaining comparator pair and was discarded. Full workflow and
staged gates retain the comparison, protect all old matches, and update the
authoritative DB, inventory and both dashboards.
