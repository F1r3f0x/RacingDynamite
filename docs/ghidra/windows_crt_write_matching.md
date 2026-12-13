# Native descriptor write

Authenticated Windows target SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline da4ab9e:236 relocation-aware matches,407 different,1 blocked among644
reconstructed functions and1082 candidates;30 complete production units compile.

Owner crt_stdio, complete decomp/src/crt_stdio.c. Preflight covers _write
RVA6f470, established555-byte FPO extent/hash
aa7e6b30c6dcf5fd2ccbe6fab8cbce95d33083e792d8a6a940388b3907d82fda.
Read-only Ghidra get_program_info precedes function instructions/xrefs in
build/crt-write-ghidra.json; all requests succeed. Independent authenticated
instructions and direct-call scan are build/crt-write-original.txt and -callers.json.
Callers include fwrite469bef, matched flush46a5be, flsbuf46c248/46c2ae and
file resize4738ad. Native WriteFile IAT64c3ac is independently authenticated
through original import metadata; existing seek/error/state bindings are reused.
The explicit __write correspondence is replaced by the actual C definition at
that same original VA46f470.

## Preserved behavior

Unsigned descriptor bounds and active bit1 are checked before a zero-count
return0; invalid descriptors set errno9,doserrno0. Append20h issues seek0/end
without checking failure. The block pointer reloads afterward before testing
text80h. Binary writes call WriteFile once on the original input. Failure ignores
its written-count output, records GetLastError and leaves total0; success records
actual written count and error0.

Text starts with error0, source at input, inserted CR count0 and total output0.
Before each input byte, test unsigned source-input difference against count.
LF adds CR and increments inserted, then copies LF. Other bytes copy unchanged.
After each copied source byte, stop a chunk when signed output-buffer difference
reaches at least1024. A chunk can therefore reach1025 bytes when LF crosses the
threshold. Source uses a1025-byte logical buffer, sufficient for all observed
writes; original frame allocation418h supports1028 aligned storage bytes plus
five other DWORD locals. Historical source array spelling/size is not asserted.
No probe call is needed for this original frame size below one page.

WriteFile uses the currently reloaded descriptor handle. On success total adds
actual output and a signed actual-vs-chunk comparison stops short writes; full
writes continue with the next source chunk. Failure records GetLastError and
stops without adding that chunk's count. Inserted CRs already counted for the
prepared chunk remain counted, including failed/partial chunks. If total is
nonzero, return total minus ALL inserted CRs with32-bit modular arithmetic,
suppressing later API errors and preserving possible negative return values.
No rollback, input-count cap or corrected partial-translation accounting is added.

If total0 and nonzero error: error5 yields errno9/doserrno5, other errors pass
through the native error mapper, then return-1. This deliberately differs from
normal access-denied mapping. If total0 and error0: current device40h plus first
input byte1a returns0; otherwise errno28,doserrno0 and return-1. Only the device
path dereferences input here, and the earlier count0 path already returned.
No new handle validation or error normalization is added.

All named FILE/descriptor layout assertions remain. Whole COMDAT comparison
includes every instruction and operand, with no trimming, padding, copied bytes
or assembly added. Production linking/layout and exact EXE equality remain open.

## Current complete-unit comparison

Focused build/matching/8feaf5d1987e433797ee438749553d77/comparison.json records
DIFFERENT over the full555-byte extent, with14 differing bytes. The native text
source cursor uses EBX and output cursor/chunk length EDI; the rebuilt function
uses EDI and EBX respectively. All remaining bytes, including bounds checks,
error/partial accounting, binary path, stack418h allocation, API references and
text-path call scheduling, agree. This is unfinished reconstruction; register
allocation equivalence is not byte equality.

The first complete555-byte build differed at31 bytes. Explicit ordered CR
store/count/pointer increments and a direct descriptor-handle expression at the
text WriteFile call recover the native instruction scheduling, leaving the14
register operands. Pointer declaration order, local pointer constness, and local
names did not resolve those operands. Initializing the source pointer at function
entry changed extent to550 bytes and was discarded. Retained source uses plain
C, original failure paths and complete generated code; no padding, register-forcing
assembly or instruction patching is introduced. Full-queue/staged checks protect
all established matches and refresh DB, inventory and both dashboards.

## Superseding native I/O schedule evidence

The historical differing read/write/flush-buffer producer results above are
superseded where applicable by windows_crt_stream_io_closure_matching.md. It
records pinned complete-unit C limitations, symbolic native schedules, protected
existing matches and fresh comparison/execution scope. Historical reports remain.
