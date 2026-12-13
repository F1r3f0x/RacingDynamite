# Windows diagnostic logging byte-matching recovery

Owner: log module, complete production log.c and existing log.h interfaces.
Preflight RVAs: 0x5b520, 0x5b550, 0x5b590, 0x5b5c0. The authenticated
Windows target SHA-256 is
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Original logging instructions, CRT callee entries and callers are inspected after
project-local Ghidra get_program_info identity checks and independently from
complete authenticated PE/FPO extents. Ghidra does not define the filename setter
or stream-table initializer; their failed requests are retained and raw PE
instructions supply their evidence instead.

## Verified state and literal addresses

The setter copies to VA004bab88. Its file initializer is Default.fil followed by
NUL. Active, echo and file-output flags are individual bytes at 004bac88/89/8a,
all file-initialized zero. Init/shutdown/printf consistently read and write these
same operands. The stream pointer at 0063c688 is loader-zeroed .data; shutdown
captures it once, and printf performs the original unconditional captured-stream
writeback and later live reload for fflush. Existing declarations and the named
32-byte FILE layout assertion remain. No filename capacity is inferred merely
from the spacing to other globals; unbounded copy and formatting remain bugs.

Original printf and fprintf calls both push the complete three-byte %s/NUL
literal at 004920e8. A unique named reconstruction constant, g_logStringFormat,
represents that operand, avoiding assumptions about pooled literals in other TUs.
The existing wb/NUL binding to 0049c9c4 is independently reconfirmed from its full
three bytes and both logging fopen call sites.

## CRT entry and stdout correspondence

Original direct calls bind C COFF _vsprintf to VA0046a790, _fprintf to 00469770,
and _fflush to 0046a540. These inventory CRT names already carry decoration and
receive explicit evidence-backed mappings, not an automatic extra underscore.
The disassembled vsprintf entry forms a 32-byte temporary stream with flags 0x42
from buffer/format/varargs; fprintf receives a stream and uses the shared formatted
output path; fflush distinguishes null/all-stream and individual stream paths.
The mappings establish caller/callee addresses, not completion of these CRT bodies.
Existing fopen/fclose/printf correspondences are retained unchanged.

The source header defines stdout as &_iob[1], with FILE size asserted as 32.
Its COFF __iob relocation has addend 0x20; original logging pushes 004bb190.
Independent CRT stream initialization at 0046a70b loads base 004bb170, records
20 stream pointers with stride 0x20, then handles standard stream descriptor
fields. Original printf pushes 004bb190 at 0046a502/51b/52a as well. The file-backed
records at 004bb170, 004bb190, 004bb1b0 have descriptor fields 0,1,2 respectively.
Thus __iob binds to 004bb170 and its actual +0x20 addend is preserved, rather than
incorrectly binding the array base to stdout. Full CRT/link/data layout remains
unfinished.

## Original callers and shared consumers

A direct-call scan decoded from every inventoried code-range start finds one
Log_Init call at 00417ffd in Game_InitResources, one Log_Shutdown call at 00420bdd
in game cleanup, 117 Log_Printf calls, and no direct filename-setter call. The
absence of that call does not exclude indirect or non-inventoried callers.
Ghidra returns only the first 100 of 117 printf xrefs (has_more=true); the raw
inventory scan supplies the full bounded list. Memory fatal paths, game resource
loading and cleanup use the same logging entry. Caller cleanup and format/vararg
pushes are independently inspected, including the cleanup printf at 00420bd5.

The platform owner is included for its unchanged Game_InitResources (RVA17ea0):
after Log_Init it stores echo=0 at 0041800e and file-output=1 at 00418021, then
calls printf at 00418028. The unchanged menu owner is included for
Menu_DumpAISplineLists (RVA161c0), whose original fprintf calls at
004161f6/0041621e/00416234 all target 00469770. Thus the new shared callee
correspondence is corroborated by that consumer as well as log.c.

## Production C and focused matches

Log_Init originally tests the fopen result still in EAX after storing it to the
volatile stream global. Capturing that result in a plain local removes the
extra volatile global reload (67 bytes before, 62 afterward). It preserves
active=1 and cleared stream before the flag check, null-open return 0, ignored
prior stream lifetime and successful return 1. Its complete 62-byte COMDAT matches.

Log_Shutdown source is unchanged. The verified globals and existing fclose entry
resolve its complete 38-byte COMDAT. It still clears active first, captures the
stream once, returns 0 for nonzero fclose status, and leaves the global stream
pointer untouched, including after successful close.

Printf's original 206 bytes compare the file flag before capturing the stream,
and compare the flag again before unconditionally writing that captured stream
back. The former byte-local C form deferred each comparison past the volatile
stream access. Materializing byte-sized booleans instead emitted 224 bytes.
Explicit C branches with the same capture/writeback in both arms let the compiler
recover CMP-before-MOV in each case, without a volatile local spill or assembly.
All 206 bytes now match with the original 200-byte stack buffer and varargs layout.
Echo and file output still require flags exactly equal to 1, inactive returns 0,
failed open returns 0, and output/flush results are ignored. The stream capture
and unconditional writeback remain even with file output disabled; the final
fflush still reloads the live stream. Unbounded vsprintf and dangling pointers
are preserved; no new safety behavior is substituted.

## Complete filename setter recovery

The previous explicit uint32 strlen+1/memcpy candidate emitted 41 bytes against
43 original bytes. It cached the source pointer in ESI across the scan, whereas
the original recovers it with SUB EDI,ECX. A direct strcpy side-effect wrapper
now emits the complete original 43-byte COMDAT with the pinned compiler. The
sole DIR32 relocation at offset 27 resolves g_logFileName to VA004bab88; every
byte then agrees with the authenticated original extent, SHA-256
0ced653f17494c89ba0179d90e54df8fca98b5dfc3ee8e74b23a9be0301d4831.
The other three complete logging functions and all runtime data remain unchanged.
No compiler profile, address mapping, assembly or layout assertion changes.

The historical source return type is unknown. The earlier int declaration was
an inference from EAX holding the NUL-inclusive copied count. The source interface
is now void, consistent with the side-effect wrapper and absence of production
source callers. Crucially, the generated native EAX count and the entire native
register/instruction behavior remain identical. Retaining an explicit int return
through strlen(strcpy(...))+1 or a second strlen emits 61 or 60 different bytes;
those trials were restored. This corrects the earlier source-signature inference,
without removing the observed native return-register behavior.

Fresh authenticated Ghidra read_memory returns all 43 bytes without gaps and
get_xrefs_to reports no address xrefs. Function metadata/decompilation requests
fail because the read-only project has no defined function here; those failures
are not successful instruction evidence. Independent authenticated executable
section scans find no E8 target encoding for this entry, no absolute pointer to
it anywhere in the image, and no PE exports. These observations do not exclude
computed indirect callers; full instruction equality preserves their native
contract as well. Existing unbounded forward-copy behavior and Windows string
instruction assumptions remain; no capacity or overlap repair is introduced.

Focused evidence is retained in build/matching/5f6edddfe1f6461dafa4730967a3af67,
including log-filename-copy-audit.json. Fresh Ghidra memory/xref evidence is in
build/log-filename-extent-next-ghidra.json. All four logging routines now have
relocation-aware function matches; this does not establish linked-image equality.

All comparisons use complete pinned-compiler production TUs and full extents.
Ten new named state/literal/stream/callee correspondences are evidence backed.
Existing matches, named assertions and strict relocation/addend handling must
survive full workflow completion and the actual staged gate. Source-built CRT
completion, original linked data/layout, a full production link and exact EXE
equality remain unfinished. Historical behavioral receipts in windows_log.md
are not reused as current instruction-equality evidence.
