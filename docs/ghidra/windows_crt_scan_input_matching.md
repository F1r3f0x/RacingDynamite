# Windows CRT formatted-input parser reconstruction

## Ownership and authenticated original

The complete `crt_scan_input` production translation unit owns `_input` at
RVA0x6FBD0 (3225 bytes) and `sscanf` at RVA0x6A800 (68 bytes). The preflight
covered these two RVAs, source/header, module registry, correspondences and this
evidence document. No established source unit was split or modified. Baseline
6969b05 has408 relocation-aware matches,457 different and two blocked among867
reconstructed functions.

The authenticated image SHA256 is
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Identity-first Ghidra requests are retained in
`build/crt-scan-input-next-ghidra.json`; the remaining389 parser instructions
follow the initial500 in `build/crt-scan-input-page-next-ghidra.json`. The complete
parser includes both switch tables. The string entry calls the parser at
VA0x46A837; its original callers are VA0x461ED9,0x461F54,0x461FCC in the
function at VA0x461EA0. Original instructions and caller contexts are independently
checked against the authenticated image in the batch audit.

`build/crt-scan-input-library-identity-next.json` independently authenticates
all3225 parser bytes and all68 entry bytes, including every relocation addend
and local code label, using the pinned LIBC archive. Archive SHA256 is
2605dee35360600b9794f14138d44d2a89aab5d7346d7694a6dac3ecde574370;
parser member offset650672, SHA256
8fc8a691c229ab9f8a0e0dbd675842a19f0903a594ab641d45d04796133dcd48;
entry member offset674622, SHA256
1f2c8c8c1b5480a3a441dec6c6807b0cf0829ee2032e506562ede71de8947c08.
Those objects are read-only evidence: none is linked into production or used as
source instruction initializers.

## State and preserved control flow

Two evidence-backed writable arrays are initialized semantically: six bytes
`" \t-\r]"` including NUL at VA0x4BC590, and two bytes `"]"` including NUL at
VA0x4BC598. The intervening two-byte alignment gap is not separately owned.
Existing locale/classification/decimal state is reused. Float assignments call
the existing optional dispatch cell VA0x4BBC30 with length-1, destination and
token arguments; no duplicate cell, replacement parser or substituted runtime
is provided. The actual startup callback remains responsible for assignment.

The source implements the full format/modifier switch, numeric32/64-bit
accumulation, scansets, narrow/wide strings and characters, floating token
lexing, literal/DBCS handling, suppression, count stores and EOF accounting.
It calls the existing scan helpers, ctype predicates, mbtowc and compiler
64-bit multiply. The original quirks remain: I64n stores the zero accumulator;
I64p takes the decimal64-bit branch; signed overflowing widths are not clamped
at zero; incomplete float exponents can succeed; missing scanset terminators
can run past format NUL; an unsigned-byte range ending at255 can wrap forever.
No added bounds checks or corrected behavior are claimed.

The parser reads an initially uninitialized token word for its initial current
character, and wide conversion can retain an uninitialized value after an error.
The C implementation preserves that intent, but stack-layout-dependent behavior
is not certified. Neither native execution of the full parser nor exhaustive
behavioral equivalence is claimed by this batch.

The string wrapper constructs the original FILE flag0x49, base/pointer/count
fields, stack va_list and parser call. A FILE pointer local and chained
pointer/base assignment recover the authenticated store order naturally in C.
Other FILE fields remain uninitialized as in the original.

## Validation and remaining work

Focused pinned VC++4.2 build
`build/matching/3ac0ddaf28404d87b80098b23567c900/build.json` compares both complete
functions without recording results. `sscanf` is a68-byte relocation-aware
match with zero differing bytes. `_input` remains different: the whole source
COMDAT is3241 bytes against original3225. Its switch data is not trimmed, its
extent is not weakened and mismatched local labels are not guessed. This is
unfinished parser reconstruction, not a parser match.

Workflow completion must rebuild the full production queue, preserve all408
baseline matches, record the actual two results in SQLite and regenerate both
dashboards. Required unittest/fidelity/database/export checks, unchanged prior
object material, compiled string data and authenticated caller contexts are
checked again for the final full and actual-index builds. Their fresh manifests
and batch audit artifacts are retained under `build/matching/`.

The two older region blockers remain separate. Production-link diagnostics
still have unresolved game/CRT definitions; no complete link, final placement,
original section layout, native game acceptance or executable equality is
established. A relocation-aware match for the entry does not certify the parser
it calls or a byte-identical IGN_WIN.EXE.

## Parser branch-layout followup

After baseline016e472 (409 matches,458 different,two blocked), preflight again
covered both existing module RVAs and this source/evidence pair. Fresh
identity-first inspection is retained in
`build/crt-input-schedule-ghidra-next.json`. The authenticated instructions place
the non-percent literal/DBCS branch after conversion processing, reached by the
conditional jump at VA0x46FC81. The C outer conditional now follows that order;
the literal branch and common EOF test retain the same operations and ordering.

Pinned full-unit focused build
`build/matching/48c600c1858e43d6af952e23241dc55e/build.json` produces3229 parser
bytes, reducing the previous3241 by12. The original is3225; strict comparison
still records **different**, not a partial match. The entry remains a complete
68-byte relocation-aware match. Sixteen modifier-loop, register-declaration and
byte-classification variants are retained as rejected experiments in
`build/crt-input-control-trials-next.json`; none establishes a parser match.

The focused directory retains `crt-input-component-audit-next.json`:2548 paired
original/source executions,1274 for the direct parser and1274 for sscanf, with
24 independent integer/string/float result checks. The47-function loaded source
closure executes31 distinct functions, including the actual scan/ctype, FILE EOF
and pushback helpers, compiler64-bit multiply, mbtowc default-C branch, floating
assignment callback, single/double conversions and extended decimal chain.
Each source object hash is bound in the receipt; the final complete build checks
its runtime material against those focused objects and the baseline dependencies.

Fixtures cover integer bases, signs, overflow, widths, I64/count/pointer quirks,
narrow/wide strings and characters, scansets/ranges, suppression, literal formats,
embedded input NUL, floating signs/exponents/widths and over/underflow. The entry's
strlen and the parser's direct FILE count are tested separately. Returns,
destination guards, caller FILE state, input/format bytes, errno/doserrno, FPU
control/status/tag, actual callee sequence and stack/callee-saved-register ABI
agree. The oracle includes the original I64n zero, I64p decimal and width-one i
prefix behavior. Real single/double assignment uses the existing dispatch cell
initialized to each engine's genuine callback code, rather than a modeled result.

There are no helper or OS-service models. The harness guards I/O refill and NLS
service paths and rejects unexpected faults or instruction bounds. Fixtures use
authenticated default-C tables and initialized locale state; they do not establish
all locale, invalid-format, invalid-pointer, uninitialized-stack or native runtime
behavior. Source execution uses local COMDAT labels only at source execution
addresses; this does not relax the strict comparison's original extent rule.
The parser is unfinished despite these component results. No correspondence,
layout assertion, instruction comparison, import recipe or compiler flag changes
are part of this followup.
