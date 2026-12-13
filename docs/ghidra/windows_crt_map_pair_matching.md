# Complete NLS mapping and bounded-copy dependency

Existing owners `crt_locale_mapping` and `crt_bounded_copy`; complete production
translation units retain original filenames as unknown. Scope: ANSI mapper
Crt_MapStringLocale RVA73bc0/555, wide mapper Crt_MapWideStringLocale RVA73970/524,
and its real bounded-copy dependency strncpy RVA722e0/254. Original ranges and
fingerprints, shared headers, compiler flags and comparison rules are unchanged.

## Authenticated instructions and callers

Identity-first read-only Ghidra evidence is retained in
`build/crt-map-pair-ghidra.json`, -caller-ghidra.json and
`build/crt-map-copy-ghidra.json`. Target SHA-256 is
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Independent complete decodings and inventoried caller contexts are in
`build/crt-map-pair-original.json` and `build/crt-map-copy-original.json`.

| RVA | Bytes | Instructions | Original SHA-256 |
| --- | ---: | ---: | --- |
|73970|524|217|dfeb93cae56b8a4dd17daf5e53e925881ad78a57cf7a7b5a741b0b3886741d00|
|73bc0|555|222|31ae569b90f472afe4ac4c3f2ad2cc2c1b7f1b58b32fb6022a75575df059f8f5|
|722e0|254|109|0318574df8288c6fc0e543c779d4c1098344731f9acf2a7c790c2176ab7bdf4c|

The ANSI mapper has three direct inventoried calls: tolower at4715fc and _strupr
at478a8f/478abe. The complete229/187-byte callers are authenticated separately;
seven pushes and28-byte cleanup establish seven cdecl arguments. The Ghidra
nine-argument prototype and shifted pointer/types are wrong. No inventoried direct
caller or saved function object exists for73970; decompilation reports
FUNCTION_NOT_FOUND. Its seven-argument frame, actual API/scanner/copy calls and
complete existing inventory extent establish the source interface without changing
analysis. This is not proof the wide mapper is unused.

strncpy has four direct inventoried calls: _NMSG_WRITE at46f317, timezone setter
at472b79/472c44 and the wide mapper at473b04. Three pushes/12-byte cleanup and the
actual stack operands retain char pointers and32-bit unsigned count. No new ABI,
external callee alias, inferred boundary or copied instruction blob is introduced.

## Mapping behavior

Each mapper owns a distinct initialized backend DWORD: wide4bc838 then ANSI4bc83c.
The complete compiled eight zero bytes retain that authenticated relative order.
The wide mapper probes LCMapStringW before A; ANSI probes A before W. Probe flags
are0x100 with existing empty strings47b420/47b41c. Backend1 means W,2 means A;
complete failure returns0 without caching success. Each call caches its native
API pointer before scanning, preserves all three original backend stores, and
reloads the selector after a positive-count scanner call. Unexpected selectors
return that live selector, without a new failure policy.

Real scanners remain Crt_CountMapWideCharacters473b80 and Crt_CountStringBytes473df0.
They retain their post-limit reads. Direct native dispatch forwards the adjusted
count and all other arguments. Opposite-width fallback defaults zero codepage to
actual shared locale state4bc6e8. ANSI conversion queries use flags9 then1; wide
conversion uses0x220 both times. Queried counts, rather than later conversion/map
return lengths, control allocation and subsequent mapping. Wrapped ANSI wide-buffer
allocation uses query_count*2; wide fallback allocates queried byte counts.

SORTKEY0x400 is deliberately asymmetric. ANSI query-only output returns required
bytes without a second map; insufficient signed capacity fails. Wide fallback
always allocates/maps its ANSI result, skips copying only for capacity0, and calls
real strncpy with the signed minimum of capacity and required count. It returns
the queried required count even for truncated output. Negative wide sort-key
capacities therefore become huge unsigned copy counts; no guard is added. Normal
mapping converts back with original flags and output sizing, preserving output
query calls, API-pointer lifetimes, failure order and separate restore paths.

First query/allocation failure returns directly. All later failures free source
then destination pointer, including NULL; success uses the same original free
order. No new errno update, Unicode validation, rollback, locale rule or destination
resize is introduced. Canonical probe strings, codepage and heap remain source-owned
by their existing units; the wide backend is the only new four-byte data record.

## Bounded-copy behavior and compiler evidence

strncpy returns the supplied destination, including count0 with unreadable pointers.
It preserves the native save schedule, byte alignment prefix, two distinct aligned
source-word loads, zero detection arithmetic, forward writes and ordered padding.
Full word reads may include bytes after a terminator. Padding aligns the destination,
then writes words and trailing bytes. No overlap guarantee, null guard, DF change,
replacement helper or modern byte-loop semantics are introduced.

Sixteen complete mapper C trials in `build/crt-map-pair-candidates/` all miss the
original extents: ANSI541 bytes; wide538 or518. They vary live selector views,
local order, equivalent modular allocation expressions and buffer initialization.
Eight fresh complete copy C trials in `build/crt-map-copy-candidates/` vary the
two source-word load views and register hints:240 or243 bytes, with both established
byte-counter tuples preserved. All use pinned CL10.20.6166 `/TC /O2 /Gy /Z7`;
actual sources, objects, commands and real comparison reports are retained.

The complete symbolic exceptions express native frame/argument roles, original
integer and zero-detection operations, actual callees and typed API IAT operands.
All native stack/word widths and frame positions are asserted. Initial assembly
labels permit VC4.2 to move shared blocks: the mappers emit575/538 bytes and copy264.
C labels between assembly blocks retain the original order, yielding complete
555/524/254-byte matches with every verified reference. The selected and rejected
sources/builds are retained under `build/crt-map-pair-block-order/`,
`build/crt-map-copy-block-order/` and their symbolic-build manifests. No emit,
padding, trimming, patched byte, optimization pragma or comparison exception is used.
Both prior44-byte counter tuples, all old backing data and all shared headers stay
intact. Function matching remains distinct from complete native NLS/game execution,
original section/link layout and exact executable equality.


## Fresh execution and preservation scope

`/tmp/probe-crt-map-copy.py` compares complete original/compiled strncpy bodies
without service models or original-code fallback. All36,999 cases agree in ordered
accesses, faults, full stack/data, GPRs, flags and physical x87 state:36,986 normal
returns and13 faults. Independent full-data copy oracles cover36,961 disjoint
normal cases; return/callee-save/DF oracles cover every return. Twenty-five overlap
cases are compared without claiming ISO C overlap safety. A deliberate change
before the second word read checks the retained reload. All109 instruction starts
are reached. Faults cover all three argument reads, each partial register save,
source word/tail/second read, destination byte/split word/padding and return slot.

`/tmp/native-crt-map-copy.py` compiles a native observer with the pinned compiler,
links the complete actual bounded-copy production object and kernel32 with
`/NODEFAULTLIB`, and executes it in the configured Wine prefix. It passes152,064
disjoint copy/guard-boundary cases and39,080,452 assertions, with no substitute
helper, default CRT or original instruction bytes. Native original differential
execution and native overlap/fault-state equality are not claimed. Unique receipts
and rehashed artifacts are under `build/crt-map-copy-native/`.

`/tmp/probe-crt-map-pair.py` executes both complete original/compiled mapper roots
with eight real source-built callees: both scanners, strncpy and five actual heap
routines. Five complete code units and one data-only unit provide actual production
objects; nine source-owned records authenticate2,095 bytes. Threshold0, new-mode0,
empty self-linked head and a fixture Windows heap handle bound the exercised heap
paths. No small-block allocation or successful native heap initialization is claimed.

All1,678 paired cases agree in ordered accesses, faults, stack/data/IAT state,
GPRs, flags and physical x87 state:1,620 returns and58 faults. Independent API
sequence, result, cleanup, backend-store and caller-output oracles cover every
normal return;4,280 supplied API calls have argument oracles. Real source calls
include759 malloc entries,806 free entries,383 byte scans,383 word scans and81
bounded copies. All439 mapper instruction starts are reached. The58 faults include
20 guarded real-copy faults from unchecked negative wide SORTKEY capacity; these
are preserved unfinished input behaviors, not successful bounded output handling.
Probe/cache/selector and IAT mutations, conversion/map/allocation failures, query
and output capacities, retained queried lengths, byte padding and cleanup are covered.

The six explicit service models are LCMapStringA/W, MultiByteToWideChar,
WideCharToMultiByte, HeapAlloc and HeapFree. Query counts and later return counts
are intentionally distinct fixtures; outputs retain unwritten allocation bytes.
Deterministic models and unprovided-API boundaries do not certify actual Windows
NLS behavior, asynchronous equivalence or native game execution. No CRT callee
model, original-code fallback or fabricated production global is supplied.

`/tmp/native-crt-map-pair.py` attempts real mapping/heap integration from an archive
of all99 complete production objects, pinned LIB/LINK, eight authenticated import
libraries, code-free absolute SEH metadata and `/NODEFAULTLIB`. It remains
blocked_link with the same12 actual game/data definitions and does not execute.
Unique observer/archive/support/log receipts remain under
`build/crt-map-pair-native/`; no stubs force a run.

Full and actual-index gates preserve all562 earlier matches. The two previous
differences and one newly reconstructed mapper add1,333 matched bytes:565
relocation-aware matches,468 differences and the unchanged LISA region blocker
among1,034 reconstructed functions, with58,717 matched code bytes. Both prior
counter tuples, all97 unrelated runtime units, old data/COMMON, headers, maps,
ranges and assertions are preserved. The authenticated wide backend is the only
new four-byte data/address record. All163 tests and fidelity/audit/export checks
pass; the authoritative SQLite store and both dashboards are synchronized.
No production-link root, native mapping/game acceptance, original layout or exact
executable equality is claimed resolved.
