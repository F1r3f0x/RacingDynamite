# Bounded UTF-16 NLS counters

Existing owner `crt_wide_string`, complete `decomp/src/crt_wide_string.c`.
Scope: `Crt_CountMapWideCharacters` RVA73b80/51 and `wcsncnt` RVA76b00/51.
The first name describes its observed mapping caller, not a recovered symbol.
The second is the existing inventory name. Original filenames remain unknown.

Identity-first read-only Ghidra evidence is retained in
`build/crt-wide-nls-count-ghidra.json` and the separate -caller-ghidra.json.
Authenticated Windows SHA-256 is
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Both complete51-byte bodies have SHA-256
`5e226f95f7a733fb6218b51184699ae53da114596202d6d7994806be29599f0b`.
Each has23 instructions and no external references or owned data. Independent
complete decoding and inventoried direct-call contexts are retained in
`build/crt-wide-nls-count-original.json`. The saved project has no function object
at473b80; its decompile request reports FUNCTION_NOT_FOUND. Its complete memory
read and existing inventory extent authenticate the body without creating a
function or modifying analysis. No range is guessed or changed.

The complete524-byte caller at473970 calls473b80 at4739e5; it handles wide mapping
and LCMapStringA conversion fallback. The complete571-byte ___crtCompareStringW
at4768c0 calls476b00 at476940 and476958. These calls push count and source and
remove8 bytes. Positive signed wrapper counts are bounded before API dispatch.
Both callers remain unsourced and unfinished; adding their scanner definitions
does not close any of the12 current production-link roots.

The scanners save ESI/EDI, retain source in ECX, count/result in EAX, cursor in EDI
and decremented remaining count in ESI, with EDX retaining the prior remaining
value. Each loop tests the current16-bit word before advancing by2. Exhausting
count still tests the current word, including count0. Zero returns the signed
32-bit byte difference arithmetic-shifted by1; a nonzero terminal word returns
the supplied count. There is no null check, Unicode validation, errno update,
initialization or terminator-inclusive result. High-bit counts and modular x86
pointer arithmetic remain unchecked. A modern bounded-length replacement would
miss the terminal read and its faults.

Thirty-six complete-production-unit C trials under pinned CL10.20.6166
`/TC /O2 /Gy /Z7` are retained in `build/crt-wide-nls-count-candidates/` and
`build/crt-wide-nls-count-lifetime-candidates/`. They vary loop/termination form,
remaining type, declaration order, register hints and definition placement.
Every trial preserves both existing sibling tuples, but none reproduces both
original complete instruction schedules. Equivalent C return values do not
establish fault/register equivalence. The selected symbolic assembly exception
expresses the actual stack saves, counter, cursor, loads and returns using named
ABI/element constants. No instruction blob, padding, patched byte, altered flag,
new storage, range adjustment or comparison exception is supplied. Existing
wcslen and terminator-inclusive bounded count source and ABI assertions stay intact.

Function matches, bounded execution validation, native component execution,
production layout and exact executable equality are distinct claims. Wide NLS
wrappers, complete production linking and native game acceptance remain unfinished.


## Bounded execution evidence

`/tmp/probe-crt-wide-nls-count.py` executes each complete original and actual
compiled source body in separate lanes, with no service model, original-code
fallback, replacement callee or invented production data. All9,306 paired cases
agree in ordered accesses, faults, stack, GPRs, flags and physical x87 state:
9,290 returns and16 faults. Independent result, exact word-read sequence and
stack-write oracles cover every normal case. Both bodies reach all23 instruction
starts. Corpus coverage includes count0/exhaustion, terminators on either side
of the limit, arbitrary16-bit values, odd addresses, high-bit counts, pointer
wraparound, two protected argument reads, both partially completed save paths,
zero-count/terminal/cross-word faults and the return-slot fault. Untouched data
and callee-save state are checked. These are bounded fixtures, not arbitrary
asynchronous-state or native-original differential certification.

`/tmp/native-crt-wide-nls-count.py` compiles a standalone observer with the pinned
compiler, links the entire actual wide-string production object with kernel32
and `/NODEFAULTLIB`, and executes it under the configured Wine prefix. It passes
9,952 source scanner calls across both bodies, plus six real protected-page access
violations observed by child-process exception filters: zero count, exhausted
count and split-word reads for each helper. The9,984 total observer assertions
include process/API checks; they are not9,984 independent scanner inputs. No
native original function is invoked, no default CRT or substitute production
helper/global is linked. Manifests and rehashed artifacts are retained under
`build/crt-wide-nls-count-native/`. The observer's first host-side summary expected
the wrong assertion total; actual execution passed9,984, and the corrected
summary reruns the complete native observer rather than reusing that attempt.

The required full/staged gate preserves all559 earlier matches, the24-byte wcslen
and49-byte terminator-inclusive sibling tuples, all runtime data and every existing
range/map/assertion. The two new scanners add102 matched code bytes; the four
owner functions cover175 bytes. Complete linking, NLS wrapper reconstruction,
original image layout and game acceptance remain separate unfinished work.


The first full build, `build/matching/ea163eb1216e4c5494f1168c07bff4d9/`,
rejected a shared-header declaration addition: although both new scanner bodies
matched, the existing wcstombs75650 match regressed through VC4.2 source context.
The two prototypes are removed; the header is byte-identical to HEAD. Neither
new scanner has a reconstructed external caller yet, so its definition suffices
in its owning unit. No compiler/profile relaxation or tolerated regression is
introduced. A fresh full build must restore all559 established matches.
