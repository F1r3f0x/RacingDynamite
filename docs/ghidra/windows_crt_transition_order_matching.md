# Complete calendar transition publication schedule

Existing owner `crt_calendar`, complete `decomp/src/crt_calendar.c`.
This batch refines `Crt_ConvertTransitionDate` RVA72ed0/395 bytes. All four sibling
function tuples, existing three owner matches, canonical runtime data, headers
and layout assertions remain unchanged. Four owner functions now match1,698 bytes;
local timestamp conversion remains different. These are relocation-aware function
matches, not native timestamp integration or executable equality.

## Authenticated original and callers

Identity-first read-only Ghidra inspection in
`build/crt-calendar-transition-order-ghidra.json` authenticates Windows SHA-256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
The complete original395 bytes,115 instructions and three inventoried direct
caller windows are independently retained in
`build/crt-calendar-transition-order-original.json`. All calls originate in the
603-byte `_isindst`; eleven pushed DWORD arguments and44-byte cleanup agree with
the existing cdecl void interface. Original complete-function SHA-256 is
`a0b71ff6130675d576759b84d60244a968f366d418615406d90a18684ab26ba2`.
No new callee/global alias, allocation, code-region mapping or range is introduced.

## Complete-unit compiler evidence

The former complete395-byte C body differed in13 instruction/operand bytes.
`build/crt-calendar-transition-order-candidates/` retains96 unsuccessful complete
production-TU C trials under pinned CL10.20.6166 `/TC /O2 /Gy /Z7`. These vary six
existing-local declaration orders, four arithmetic expression forms, comparison
orientation and a meaningful relative-year mask. The best still differs in11
bytes. Actual commands, sources, objects, logs, comparisons and changed siblings
are retained. No trial is installed or profile/header altered.

The first symbolic implementation in
`build/crt-calendar-transition-order-symbolic/symbolic-result.json` matches the
entire395-byte extent and preserves every sibling tuple. It retains existing
local declarations and derives cache fields from the asserted CrtTransitionDate
type. All original instructions, separate relative/absolute and start/end paths,
partial register restores and memory publications are explicit. No opcode bytes,
emit directive, padding, optimization pragma, truncation or comparison relaxation
is used. Existing source-owned tables and cache cells keep their verified operands.

## Preserved arithmetic and original quirk

Only relative==1 selects weekday conversion; only start==1 selects the start
cache. Other values retain the original absolute/end paths. Year arithmetic,
LEA/shift products, argument additions and cache values wrap at32 bits. Relative
conversion uses the original four-year leap test and signed hardware remainder
modulo7, including negative years. Week5 alone applies the final-month bound.
No month, weekday, week, year or time validation is added.

Start publication writes day, then year, restores registers in the original
interleaved order, then writes milliseconds after ESP is restored. End publication
writes day and milliseconds before its correction, pops EBP, writes year, then
restores the other registers. Negative end milliseconds add86,400,000 and decrement
the same milliseconds cell; values at least86,400,000 subtract it and increment
that same cell. The day is not adjusted. There is only one correction, not full
normalization. The resulting original bug and partial-fault state remain intact.

## Fresh bounded component proof

`/tmp/probe-crt-transition-order.py` executes the complete original, new source
and former C bodies from complete production objects. No service/callee model,
original-code fallback or native OS API is supplied. Fifteen real source-owned
records provide all463 initialized calendar bytes, authenticated against original
file bytes/loader zeros and resolved data references, without owning their gaps.

All2,255 original/source cases agree in ordered reads/writes, faults, complete
stack/data, GPRs, flags and physical x87 state:2,240 normal cases and15 faults.
Independent signed-remainder/modular-integer and ordered-publication oracles cover
all2,240 normal cases. Inputs include both paths, all months, relative week/weekday
choices, signed extremes, arbitrary bias/time words and year overflow. Faults
cover early arguments, stack, tables, cache stores, partial year/time publication,
both end corrections, late arguments and return. The former C output differs in
1,252 full states including six sampled fault states, while ordinary cache values
agree. These are bounded machine-state checks, not native fault-timing or
asynchronous-state certification.

All115 original instruction starts are reached. The three earlier owner matches
and all four sibling tuples are preserved, including the still-differing local
timestamp body; matching the transition helper does not complete that routine.

`/tmp/native-crt-transition-order.py` attempts a real calendar/cache-boundary
observer using an archive of all99 fresh complete production objects, pinned
LIB/LINK, eight genuine import libraries, code-free SEH absolute metadata and
`/NODEFAULTLIB`. It remains **blocked_link**, with the same12 unresolved game/data
definitions as production. It does not execute. No application callback, storage
extent, default CRT or substitute helper/global is supplied to force linking.
Unique observer/source/support/archive/log-bound receipts are retained under
`build/crt-transition-order-native/`. Native calendar/game execution is unproven.

Full completion and actual-index gates rebuild all99 units and preserve all557
previous matches. Results:558 relocation-aware matches,471 differences and the
unchanged LISA code-region blocker among1,030 reconstructed functions, with56,484
matched code bytes. This395-byte function moves from different to matched; no
blocker or production-link definition is claimed resolved. All163 tests, fidelity,
preservation audit and database/export checks pass; SQLite and both dashboards
are synchronized. Original link/layout, native game acceptance and exact
executable equality remain unfinished.
