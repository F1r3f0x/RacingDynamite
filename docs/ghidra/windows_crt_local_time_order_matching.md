# Complete local calendar timestamp conversion

Existing owner `crt_calendar`, complete `decomp/src/crt_calendar.c`.
This batch refines `__loctotime_t` RVA6f9f0/227 bytes in vintage C. The four prior
owner matches and all four sibling tuples remain unchanged. All five complete
calendar functions now match1,925 code bytes. Source-owned tables/caches/strings,
headers, assertions, compiler settings and address mappings stay intact. These
are relocation-aware function matches, not native timestamp or executable equality.

## Authenticated instructions and caller

Identity-first read-only Ghidra inspection is retained in
`build/crt-loctotime-order-ghidra.json`, authenticating Windows image SHA-256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Independent full227-byte/73-instruction decoding and the direct inventoried call
are in `build/crt-loctotime-order-original.json`. The complete137-byte caller,
`Crt_TimeFromFileTime` VA46a470, is independently decoded in
`build/crt-loctotime-order-caller.json`. Its call at46a4e7 pushes seven arguments;
the following52-byte adjustment removes28 argument bytes plus its24-byte local
FILETIME/SYSTEMTIME frame. No extra public argument or guessed ABI is introduced.
Original complete-function SHA-256:
`5fb50b5ec5d7f12d6eaa4e4a075eaee23114cd1fae400491684f42298fdc059e`.

## C load-order refinement

The former complete C body has226 bytes: it loads timezone into EAX at offset6c,
then adds the seconds argument later. The original loads the seconds argument at
6c, publishes the partial tm, and reads timezone through ADD EDX at91. The original
memory form is one byte longer and has distinct late-read/fault state.

`build/crt-loctotime-order-candidates/` retains32 actual complete-TU trials under
pinned CL10.20.6166 `/TC /O2 /Gy /Z7`: arithmetic staging/reassociation, one scoped
volatile timezone view, a saved-seconds local and equivalent32-bit result types.
Eight variants match;24 differ. Selected C-1100 preserves the existing long result
and locals. It computes minute-scale arithmetic, adds one volatile view of the
existing long timezone cell, then adds seconds. The pinned compiler emits every
original byte and reference; all four sibling tuples are identical. No new
assembly exception, global qualifier/storage, alias, flag, padding, range change
or comparison relaxation is retained. Source filenames/TU order remain unproven.

## Original behavior retained

Year subtraction and bounds remain original1970..2038; rejection returns-1 before
any timezone call, without adding errno handling. Other fields remain unchecked.
The month table/day/four-year leap adjustment precedes the real __tzset call.
Year/month/day stay cached; later arguments and timezone retain their original
load order. Integer arithmetic and the signed32-bit return preserve wraparound,
including dates beyond the signed2038 timestamp limit within accepted year2038.

Only tm_yday, tm_year, tm_mon and tm_hour are assigned. Seconds, minutes and the
other tm fields remain uninitialized, including during automatic DST checks.
Forced daylight1 adds bias regardless of the shared daylight flag. Automatic-1
requires a nonzero flag and the real _isindst result; other values skip bias.
Real cached-year/transition helpers and their original adjustment bug remain.
No replacement timezone/DST routine, struct clearing or modern rule update is used.

## Fresh bounded component proof

`/tmp/probe-crt-loctotime-order.py` executes the complete original/new/prior root
with all four real calendar callees and the real150-byte getenv from two complete
production objects. All six source bodies are checked against original extents
and verified references. Seventeen actual source-owned data records authenticate
471 bytes:463 calendar bytes and the two real environment pointers. No callee or
service model, fake environment cell or original-code fallback is supplied.

All1,620 original/source cases agree in ordered memory accesses, faults, complete
stack/data, GPRs, flags and physical x87 state:1,607 normal cases and13 faults.
Independent integer/cache oracles cover every normal return;1,062 cases also agree
with an independent UTC civil-date oracle. At204 actual _isindst entries the
complete36-byte private tm is checked independently, including its uninitialized
fields. Real source calls include1,178 lazy guards,204 DST checks,101 transitions,
two native-timezone setter entries and one environment lookup. All73 root
instruction starts are reached.

Fixtures cover year rejection, signed extremes/wrap, forced/disabled/automatic
DST, cached/fresh/reversed/equal transition days, uninitialized stack patterns,
late argument/global mutations and protected arguments/tables/cells/private frame.
The former C body has1,176 different final states/access traces and eight different
sampled fault states, while ordinary numeric returns agree. The timezone-read
fault specifically observes the original partial tm publication before the read.
GetTimeZoneInformation is an intentionally unmapped loader-fixture target; the
boundary is observed without a simulated API return. Successful OS initialization,
native fault timing and arbitrary asynchronous-state equivalence are unproven.


`/tmp/native-crt-loctotime-order.py` attempts an epoch/year-wrap calendar observer
with an archive of all99 fresh complete production objects, pinned LIB/LINK,
eight genuine import libraries, code-free absolute SEH metadata and
`/NODEFAULTLIB`. It remains **blocked_link**, with the same12 actual game/data
definitions unresolved, and does not execute. No source callback/storage stub,
default CRT or substitute helper/global is supplied. Unique source/support/
observer/archive/log-bound receipts are retained under
`build/crt-loctotime-order-native/`. Native calendar/game execution remains unproven.

Full and actual-index gates rebuild all99 complete units and preserve all558
prior matches. Results:559 relocation-aware matches,470 differences and the
unchanged LISA code-region blocker among1,030 reconstructed functions, with56,711
matched code bytes. This227-byte function moves from different to matched; no
blocker or production-link definition is claimed resolved. All163 tests, fidelity,
preservation audit and database/export checks pass. SQLite and both dashboards
are synchronized. Original link/layout, native game acceptance and exact EXE
equality remain unfinished.
