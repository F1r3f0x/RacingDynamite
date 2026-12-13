# Native file resize and descriptor mode/device helpers

Authenticated Windows IGN_WIN.EXE SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline a398bd1:233 relocation-aware matches,406 different,1 blocked among640
reconstructed functions;30 complete production translation units compile.

Owner crt_stdio, complete decomp/src/crt_stdio.c. Preflight covers original
_isatty RVA71f40/42B,_chsize73800/359B,_setmode76190/128B. Extents/hashes remain
unchanged. Separate Ghidra get_program_info precedes disassembly/xrefs in
build/crt-resize-mode-ghidra.json. Independent authenticated instructions and
callers are build/crt-resize-mode-original.txt and -callers.json. _sopen calls
resize47120f, and resize calls mode476190 twice; CRT __flsbuf46c20f and temporary
buffer helper46d0ba call isatty. Pinned io.h declarations confirm the C names/ABI.

Isatty returns0 for unsigned descriptor outside capacity. Otherwise it returns
the raw device40h bit from the8-byte descriptor, with no active-bit test or error
writes. It does not normalize the result to1.

Setmode requires in-range descriptor and active bit1; bad descriptor sets errno9
without writing doserrno. Read flags once, retain old80h, accept binary8000h or
text4000h only, and write flags with80h clear/set. Bad mode sets errno22 without
writing flags or doserrno. Return old text4000h/binary8000h. Existing block/field
layout assertions remain in place.

Resize invalid descriptor sets errno9 only. Valid descriptors seek0/current,
then0/end; exactly-1 in either step returns-1 without restoration. Size minus
end uses original32-bit modular subtraction followed by signed comparison. For
growth initialize4096 stack bytes to0, set binary mode without checking return,
then write min(4096,remaining) until remaining<=0 or write returns exactly-1.
Actual positive counts reduce remaining; zero writes can loop forever, and other
negative values are not normalized. Write failure with doserrno5 forces errno13;
other write failures preserve the existing errno. Always restore the saved mode,
even if it was-1; its return is ignored and its error writes remain observable.

Shrink first seeks to the requested size without checking success, then calls
SetEndOfFile on _get_osfhandle(file). Zero API status gives result-1, sets errno13
BEFORE GetLastError and writes that result to doserrno; any nonzero status gives0.
Unchanged size skips growth/shrink. After all three paths, seek to the saved
position and ignore failure, then return the prior resize result. No negative
size rejection, recovery/rollback or extra errno normalization is introduced.

The original359-byte resize prologue probes1004h stack bytes via476210. This is
a compiler runtime callee correspondence, not permission to copy its instructions.
The4096-byte zero buffer is generated from memset, including compiler intrinsics.
SetEndOfFile is authenticated at IAT64c360 through original import metadata.
Existing seek/write/error/mode/handle dependencies remain actual native callees.
No copied code, padding, trimmed COMDATs or comparison exceptions are introduced;
production linking and exact EXE equality remain unfinished.

## Comparison and callee evidence

Focused build/matching/af8c0ecf58a448a4a7639d3a8789cf4a/comparison.json records
_isatty42B and _setmode128B relocation_match. Isatty views the flag byte as
signed char before integer masking; the mask result is identical for all256
bit patterns, and the compiler emits the original full-width mask sequence.
The prior unsigned-byte form instead emitted44 bytes. No field layout changes.

_chsize is DIFFERENT at two bounds comparison bytes, with all359 bytes present:
original CMP capacity,descriptor/JBE versus rebuilt CMP descriptor,capacity/JAE.
All other357 bytes agree after resolving authenticated references. Combining
the two early seek failures shares the native return path; a signed minimum
chunk calculation recovers the original growth-loop code. Independent returns
and an unsigned sizeof comparison instead produced372 bytes. The two comparison
bytes remain unfinished reconstruction; no masks or assembly hide them.

The original call at473805 passes allocation1004h in EAX to476210. Independent
callee decode in build/crt-stack-probe-original.txt shows saved ECX, page strides
1000h with memory TESTs, residual probe, ESP switch and saved-return transfer,
ending RET47623e before alignment INT3 at47623f. Evidence summary/hash is retained
in build/crt-stack-probe-evidence.json. This establishes the compiler-emitted
COFF __chkstk correspondence. The current1081-candidate inventory has no entry
at RVA76210: this is a discovered coverage gap, not a reconstructed helper body
or an assertion that the whole code inventory is complete. A future source-built
probe with its compiler-private stack ABI is still needed for production linking.
All seven Ghidra inspection requests for the three scoped functions succeeded.
Full-queue/staged checks protect existing matches and refresh authoritative DB,
inventory and both dashboards; no new assembly is introduced in this batch.

The later stack-probe batch documents/imports and reconstructs this missing
candidate in windows_crt_stack_probe_matching.md. The callee-only limitation
above describes this resize batch's historical scope.

## Superseding close/length schedule evidence

windows_crt_close_length_matching.md records the accepted complete-unit close/mode
schedules, unchanged C length recovery, protected prior matches and fresh evidence.
The historical rejected candidates above remain retained with their limitations.

## Superseding low-IO initialization and lookup evidence

windows_crt_lowio_init_lookup_matching.md records the accepted terminal-check
schedule and preserved unchanged C resize output under the startup layout
assertions. Earlier C and matching results above remain historical and unaltered.
