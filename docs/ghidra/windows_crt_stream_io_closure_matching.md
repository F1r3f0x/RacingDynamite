# CRT descriptor I/O and flush-buffer schedules

Authenticated IGN_WIN.EXE SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline c83494d:625 relocation-aware matches,438 different,1 blocked among1064
reconstructed functions/1130 inventory entries. All101 complete units compile.
Baseline objects: build/matching/51075b4a6c8145c181f36bb69db93149.

## Ownership and evidence

The existing complete crt_stdio translation unit owns _read RVA6ABD0/611,
_write6F470/555 and _flsbuf6C1A0/328 bytes. Preflight declares these three extents
and decomp/src/crt_stdio.c (build/crt-stream-io-closure-preflight.log). Keep all
headers, layout assertions, public signatures, data owners, ranges and symbols.
No translation-unit split, new address binding, copied opcode data or padding.

Fresh read-only Ghidra get_program_info authenticates the original before complete
memory reads, decompilation, every xref and48-byte caller windows. Retained output:
build/crt-stream-io-closure-ghidra.json/log. All30 read,5 write and4 flush-buffer
call sites are inspected. Real callers include track/texture/mesh loaders,
fread/fwrite, refill/flush, resize, sprintf/vsprintf and write_char. Independent
Capstone instructions for every complete original extent are retained in
build/crt-stream-io-closure-candidates/instructions.json. Close without saving.
Existing evidenced block/capacity/error/IAT/FILE/fallback bindings are reused.
ReadFile64C2DC, WriteFile64C3AC and GetLastError64C338 retain actual indirect calls;
_lseek, error mapping, _isatty and _getbuf retain actual direct source references.

Behavior remains as documented in windows_crt_read_matching.md,
windows_crt_write_matching.md and windows_crt_stream_buffers_matching.md:

- Descriptor bounds/active checks precede zero-count success. Invalid descriptors
  retain original errno/doserrno writes. Reload live blocks after side effects.
- Read keeps lookahead insertion/reset (including a subsequent zero-count API
  call), error5/109 handling, binary totals, text bit4 publication, in-place CR/LF
  compaction and Ctrl-Z behavior. Final CR peeks retain device lookahead versus
  regular-file seekback, ignored seek errors and uninitialized failed-API outputs.
- Write retains ignored append-seek failure, text chunking at signed1024 after
  a byte (so1025 prepared bytes are possible), inserted CR accounting across
  failed/partial chunks, binary API behavior and native zero/error/device rules.
  A successful short text write may return a negative count: all prepared CRs,
  including unwritten ones, are subtracted from actual output. Do not repair it.
- Flush-buffer retains its two ordered flag writes, count/pointer reset before
  I/O, stdout/stderr device allocation exception, negative pending counts,
  file-1 fallback, ignored append seeks, new-byte store even after failed write,
  unbuffered byte from the original argument slot and exact count/error test.

## Pinned C limitations and symbolic exception

Compile complete production units with pinned CL10.20.6166 /TC /O2 /Gy /Z7.
The unchanged C reaches all three complete extents but differs39/14/18 bytes.
Read binds byte-offset/source/destination to other registers, reverses some
comparisons and schedules peek/block loads differently. Write swaps source and
output/chunk registers. Flush-buffer loads a block before forming both indices.

The20 complete-unit experiments in
build/crt-stream-io-closure-candidates/result.json retain commands, full sources,
objects, hashes and every existing stdio match comparison. Nine C read forms
vary original block-byte displacement and signed/unsigned used descriptor offsets;
six C flush forms use equivalent raw/explicit used indices. None matches. Five
flush variants also regress fprintf and are rejected. The eight additional
complete-unit register-hint/unsigned byte-cursor write trials in
build/crt-stream-io-write-c-candidates/result.json retain14 differences without
regressing old matches. Earlier source ordering/register experiments remain
historical in the three original evidence documents.

Use complete symbolic native schedules for these three functions. Preserve
_read's16-byte and _write's418h-byte private areas, _flsbuf's saved-register
frame, actual callee saves, arithmetic/flags, branches, field widths and publications.
The write buffer remains within the original1028-byte aligned private area;
this does not infer an original source array spelling. All code is symbolic
assembly instructions and actual C/import references, never opcode arrays,
_emit payloads, trimmed regions, instruction patches or helper substitutions.

Native read alone regresses get_short_arg and is rejected. Combined read/write
restores that old match; adding flush-buffer retains every625 baseline match.
The accepted native-read-write-flsbuf candidate agrees across all three full
611/555/328-byte COMDATs. No function is moved or dummy declaration introduced.
Focused current-source comparison:
build/matching/1951111f12914207b493573a8093bbe0/comparison.json.

## Execution checks and limits

/tmp/probe-crt-stream-io-closure.py binds the fresh manifest, complete stdio object
and script hashes. Each validated build retains crt-stream-io-closure-paired.json.
669 paired cases agree:635 returns,32 processor/memory faults and2 separate
modeled-service faults. All instruction states, memory traces, fixture/private
frame/global bytes, calls and return state are compared. There is no original-code
fallback. Twelve real source functions execute: the three targets, fread/fwrite,
_filbuf, Crt_FlushBuffer, write_char/write_multi_char, _isatty, _lseek and _getbuf.

All starts in all three target functions and six support functions are covered;
1038/1056 total starts execute. Eighteen untaken support starts in flush/isatty/seek
remain explicitly listed in the report. This is not a claim of exhaustive native
execution. The seven explicit modeled boundaries are Windows ReadFile/WriteFile/
GetLastError/SetFilePointer, existing different error mapper/handle lookup and
allocation. The two modeled-service faults are fixture callback memory failures,
not processor faults or evidence of native Windows API behavior.

Independent expectations cover70 complete binary/text reads,70 binary/text writes,
8 item-count/buffered-output cases and1 short-translation accounting case. The
last writes only CR from prepared CR,LF,A,CR,LF and returns-1 with unchanged CRT
errors after a successful one-byte API output; the independent expected value
preserves the inserted-CR bug. Buffered fwrite output may remain in FILE storage;
the oracle checks emitted plus pending bytes instead of assuming an implicit flush.
Fixtures include block31/32 boundaries, invalid/closed/EOF descriptors, lookahead,
trailing CR peeks, control bytes,1024/1025 text chunks, zero/wrapped item counts,
API errors/short counts, allocation fallback, standard streams, live FILE aliases,
negative pending counts and readonly/malformed buffer/descriptor/private frames.

## Full workflow and remaining reconstruction

Full101-unit completion and actual-index gating protect every625 prior match.
This batch adds3 matches/1494 bytes:628 matches,435 differences,1 blocked,
84,861 matched bytes; game327/library300/shared1. Required171 tests, fidelity,
DB/provenance/history/ownership/export audits and diff checks apply. Refresh
SQLite, SQL, inventory, registry and both dashboards from one current snapshot.

The data audit preserves all runtime sections in100 other units, all stdio data,
COMMON sizes, existing globals and headers. Fifty-five other stdio code payloads
remain exact; two of those change only compiler LABEL names at equal owning
section offsets. The third LABEL rename is in the existing DIFFERENT _output body, which keeps its source,
extent and behavior but the compiler swaps the two padding subtractions at offsets
76B..770: EAX-width minus EDI-text-length versus stack-prefix-length. Both yield
the same32-bit value; the following TEST EBP,0Ch overwrites their flags before
any branch/call. Its remaining full-extent mismatch is still explicit; no new
_output match or whole-function behavioral certification is asserted. Existing
matching history and notes are retained with superseding evidence appended.

No blocked mapping is resolved here. Descriptor guard/mapper/tell/init/formatter
producers and Lisa_DrawPerspectiveRows537DC's discontiguous mapping remain open.
Production linking still requires missing game definitions. Native Windows I/O,
complete original layout and byte-identical source-built executable are not
established by this function-level comparison or the modeled service fixtures.
