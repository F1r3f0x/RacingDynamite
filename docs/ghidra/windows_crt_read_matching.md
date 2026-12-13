# Native descriptor read

Authenticated Windows target SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline36a6cf9:236 relocation-aware matches,408 different,1 blocked among645
reconstructed functions and1082 candidates;30 complete production units compile.

Owner crt_stdio, complete decomp/src/crt_stdio.c. Preflight covers _read
RVA6abd0, established611-byte FPO extent/hash
0863073eb09807dd9078ec2ebd13b598c973aa6bb69463d1608596fdf93a6cbc.
Read-only Ghidra get_program_info precedes disassembly/xrefs in
build/crt-read-ghidra.json; all requests succeed. Independent authenticated
instructions and direct-call scan are build/crt-read-original.txt and -callers.json.
Callers include fread469227, filbuf46ab32, _sopen4711fa, mesh readers and raw file
loaders. Original import metadata authenticates ReadFile IAT64c2dc. Existing
seek/error/state bindings are reused. Source-derived decoration replaces the
redundant __read binding only after confirming the same original VA46abd0.

## Preserved read/error behavior

Unsigned descriptor bounds and active bit1 are checked before count0/EOF2 return0;
bad descriptors set errno9,doserrno0. Device/pipe48h with saved lookahead byte
other than LF10 emits that byte, decrements requested count, counts one input
byte and resets lookahead to LF. ReadFile is still called if remaining count0.
On its failure, already copied lookahead is ignored in the return: error5 sets
doserrno5 then errno9 and returns-1; error109 returns0 without CRT error writes;
other errors map through the native mapper and return-1. Success adds actual
ReadFile bytes to any prefixed lookahead count. Binary mode returns that count.

Text80h updates descriptor bit4 from actualRead!=0 AND original buffer[0]==LF,
not from combined prefixed count or the first new ReadFile byte. It then compacts
in place using source/output/end pointers. Other flags are retained. Ctrl-Z26
stops translation for every descriptor; non-device handles additionally set EOF2,
while devices do not. The Ctrl-Z byte and following bytes are not copied, and
there is no seekback for them. If Ctrl-Z is first, the unmodified input byte can
remain26 while return count0, explaining the _sopen EOF-trimming caller contract.

Ordinary bytes copy unchanged; an internal CR/LF pair becomes LF, and CR followed
by non-LF remains CR. For a final CR, advance the source to end and ReadFile one
peek byte. Peek API failure captures GetLastError locally; nonzero error or zero
actual count emits CR without mapping CRT errors. Existing errno/doserrno remain
observable. A failed peek reporting GetLastError0 continues to test actual count,
including its existing output value; no new initialization is added.

Device/pipe peek LF emits LF; any other peek emits CR and saves that byte in the
descriptor lookahead slot for the next read. For regular files, empty output plus
peek LF emits LF now. Otherwise seek minusone/current, ignoring failure, and emit
CR only when peek was not LF. When output already exists and peek LF, emit neither
CR nor LF and leave the seeked-back LF for the next read. This avoids a zero-byte
result for the empty-output LF case while preserving native boundary accounting.
Text returns output-buffer length, overriding intermediate count/error locals.
All block-pointer reloads after buffer/API writes and named descriptor layouts
are retained; no buffer/handle validation, recovery or error normalization is added.

Whole611-byte COMDAT comparison remains strict. No assembly, copied code,
padding, truncation or comparison exceptions are introduced. Production linking,
original image layout and exact EXE equality remain unfinished.

## Current complete-unit result

Focused build/matching/76092437a5a0402694471c642fb85d1c/comparison.json records
DIFFERENT over the entire611-byte extent with41 differing bytes. The native byte
offset/source/output registers are EBX/ESI/EDI; rebuilt uses ESI/EDI/EBX. Unsigned
descriptor bounds and source/end loop comparisons also emit opposite operand
orientations, and the saved peek-byte/block-pointer load scheduling differs.
This remains unfinished reconstruction; no equivalence claim replaces byte equality.

The first source build was608 bytes because the optimizer cached the first flag
byte. Explicit volatile field views preserve the observed three independent
active/EOF/device reads and recover the611-byte extent. Indexed descriptor access
and a named flag-byte pointer recover native address calculations for text-bit/EOF
updates, reducing differences108->44; source/output initialization order reduces
that to41. Natural block array indexing emits the same native strength reduction
as the equivalent bit-offset expression. Reusing the initial read cursor as the
translation source and an explicit peek value preserve that same result. No new
assembly or comparison masks are introduced. Full-queue/staged gates preserve
established matches, record the real difference, and refresh DB/SQL/inventory and
both dashboards. The new native body remains a production-link dependency with
unfinished instruction reconstruction.

## Superseding native I/O schedule evidence

The historical differing read/write/flush-buffer producer results above are
superseded where applicable by windows_crt_stream_io_closure_matching.md. It
records pinned complete-unit C limitations, symbolic native schedules, protected
existing matches and fresh comparison/execution scope. Historical reports remain.
