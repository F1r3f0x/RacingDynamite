# File-to-memory loader live values

Authenticated Windows IGN_WIN.EXE SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline f530de0:362 relocation-aware matches,452 different,2 blockers among816
reconstructed functions. Owner: file, complete production file.c. Preflight
declares RVA574a0/230 bytes and this evidence. No header, type/layout assertion,
original range, address correspondence, data definition or compiler flag changes.

## Instructions, caller and retained C

All five fresh read-only Ghidra identity, metadata, full disassembly, decompilation
and xref requests succeed in build/file-loader-lifetimes-next-ghidra.json. Every
original instruction and inventoried direct caller is independently decoded from
the authenticated PE in each audited build's file-loader-lifetime-original-callers.json.
The complete original extent, including all error epilogues, remains230 bytes.

Use an unsigned32 size local and declare stream, size, buffer in that order.
The pinned compiler now holds filename/stream in ESI, size in EDI and buffer in
EBX, including the original early size-cache MOV before its zero test. The prior
signed-long local and declaration order also emitted230 bytes but differed in41
instruction bytes. Remove the three redundant unsigned casts because the local
now carries those original DWORD bits directly. No statements are reordered.
This is a reproduced compiler constraint, not proof of historical declarations.

File_GetSize's signed32 result converts to the same unsigned bits previously
passed through explicit casts. Only exact zero is rejected. High-bit sizes,
including FFFFFFFF and80000000, are forwarded unchanged to Mem_Alloc and fread;
no negative-size or large-file guard is introduced. Keep the original zero64-bit
file-position pair, ignored fsetpos/fclose status and error values2030,2040,
2050,2000,2010. Fopen failure retains the allocated buffer; short read retains
both buffer and stream. Success leaves the prior error word untouched. The
filename remains cached across the early calls, as the actual native code does.

## Focused trials and strict result

Five signed declaration-order trials and three64-bit-position variants do not
match and are discarded. Five unsigned-int declaration trials find the retained
stream/size/buffer order. Complete unique builds and all nine function results
remain in build/file-loader-lifetime-trials-next.json and
build/file-loader-size-type-trials-next.json. No new result is recorded from a
failed trial, no assembly/dummy locals/padding and no comparison normalization.

Focused complete build e64ffa0eb36b45198ccb7a3b1d2cf0ca records seven matches
and two differences, preserving all six old file matches. All230 bytes agree
with actual references resolved; original hash
2a23d52a4c2588198a7749db30e5de8c2f5ecd150a65f5940dbc2a1a5db87ec3.
All eight other file definitions retain identical code and relocations. Runtime
data, directives and COMMON definitions are unchanged. Full and actual-index
audits additionally require identical material in all77 other production units.
File_ReadAt and File_Write remain different and unfinished.

## Component evidence and limits

The audit executes full original/source routines for4096 paired cases against
independent expected error paths/call order:512 readability failures,32 zero-size
returns,395 allocation failures,270 open failures,271 short reads and2616 successes.
Boundary and seeded sizes include high-bit DWORDs. The positioning and close
fixtures return failures that are intentionally ignored. The first fixture
mutates the caller's filename slot; subsequent calls still receive the original
cached pointer. Every pair compares all general registers, EFLAGS, full stack
bytes, cdecl stack cleanup, exact error writes and external-call arguments.
Fsetpos receives all eight zero bytes. Leaking paths make no close/free calls;
success returns the allocated pointer and retains the initial error sentinel.

These are explicit I/O/heap component fixtures, not production substitutes or
native filesystem/asset acceptance. Complete-function relocation-aware matching
does not establish original executable layout, a successful production link or
whole-file equality. Full completion, required tests/fidelity/DB audit/export
checks and the normal actual-index gate must preserve all362 prior matches and
export only the genuine loader match to SQLite and both dashboards. Existing
code-region blockers and27 missing production-link definitions remain unfinished.
