# Windows CRT scan helpers and character predicates

This batch owns four complete formatted-input helpers and fifteen complete
character-classification functions, in two new direct production units:
`crt_scan_helpers` and `crt_ctype_predicates`. No existing source unit is split
or edited. Baseline `f2eee6d` has389 relocation-aware matches,457 different and
two blocked among848 reconstructed functions. Historical application flags,
translation-unit arrangement and final link layout remain unqualified.

## Authenticated instructions, identities and callers

Target:915968-byte Windows image, SHA-256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Identity-first project-local Ghidra sessions are retained in:

- `build/crt-scan-leaves-next-ghidra.json`:17 successful requests, complete
  metadata/decompilation/instructions/xrefs for the four scan helpers.
- `build/crt-scan-space-next-ghidra.json`:five successful requests for `isspace`.
- `build/crt-ctype-predicates-memory-next-ghidra.json`:31 successful requests,
  full reads with no gaps and complete address xrefs for all fifteen predicates.

All53 requests succeed. Independent complete instruction decoding is in
`build/crt-scan-leaves-original-next.txt` and
`build/crt-ctype-predicates-original-next.txt`. The full inventoried-code call
scan in `build/crt-scan-ctype-original-callers-next.json` finds33 direct sites:
hex adjustment2, get18, pushback9, counted whitespace2, and `isspace`2. Caller
contexts are retained, including the still-unreconstructed main input parser.
These are current inventory/xref observations, not proof against indirect calls
or uninventoried code.

`build/crt-scan-ctype-library-identity-next.json` corroborates all19 full extents
and their exact library names after genuine operand resolution. The locked
`LIBC.LIB` hash is
`2605dee35360600b9794f14138d44d2a89aab5d7346d7694a6dac3ecde574370`.
The unique `__input` linker-index member is at650672, SHA-256
`8fc8a691c229ab9f8a0e0dbd675842a19f0903a594ab641d45d04796133dcd48`.
It contains the3225-byte main parser plus the four complete local helpers.
The unique `_isspace` index member is at100720, SHA-256
`b760ef2960745277df5eb67131a56966f582d189be9210ebc00a674ca930e7ff`;
its entire fifteen-function family is reconstructed here. The original scan
helpers have local archive symbols; the reconstruction exposes their C entries
for the future parser dependency. It does not claim historical symbol visibility.
The main `_input` body is still unfinished and is not given a substitute.

The library is read-only corroboration: no archive object is linked into the
reconstruction or component, and no original/archive instruction bytes are copied
into production source. The source names distinguish C and COFF decoration:
`_hextodec` produces `__hextodec`, standard `isspace` produces `_isspace`, and
`__isascii` produces `___isascii`. Database labels explicitly record C names.

Existing correspondences are reused: multibyte width at VA`0x4BC584`, mutable
character-table pointer at`0x4BC378`, `_isctype` at`0x46F950`, `_filbuf` at
`0x46AAE0` and `ungetc` at`0x4734A0`. No new global storage or address mapping is
introduced. All prior types and layout assertions remain unchanged.

## Complete functions and preserved behavior

| RVA | C definition | Bytes | Original behavior |
| --- | --- | --- | --- |
| `0x70870` | `_hextodec` | 62 | Return digit character unchanged; otherwise `(c & ~32)-7`, wrapping32 bits |
| `0x708B0` | `_inc` | 35 | Decrement FILE count; buffered unsigned byte/postincrement or actual `_filbuf` |
| `0x708E0` | `_un_inc` | 24 | Void wrapper; EOF makes no stream access, otherwise actual `ungetc` |
| `0x70900` | `_whiteout` | 43 | Increment caller counter before each read, including EOF, until nonspace |
| `0x73170` | `isalpha` | 50 | Raw classification mask `0x103` |
| `0x731B0` | `isupper` | 45 | Mask `1` |
| `0x731E0` | `islower` | 45 | Mask `2` |
| `0x73210` | `isdigit` | 45 | Mask `4` |
| `0x73240` | `isxdigit` | 50 | Mask `0x80` |
| `0x73280` | `isspace` | 45 | Mask `8` |
| `0x732B0` | `ispunct` | 45 | Mask `0x10` |
| `0x732E0` | `isalnum` | 50 | Mask `0x107` |
| `0x73320` | `isprint` | 50 | Mask `0x157` |
| `0x73360` | `isgraph` | 50 | Mask `0x117` |
| `0x733A0` | `iscntrl` | 45 | Mask `0x20` |
| `0x733D0` | `__isascii` | 17 | Unsigned input below128, Boolean result |
| `0x733F0` | `__toascii` | 8 | Low seven bits, with no validation |
| `0x73400` | `__iscsymf` | 71 | Alphabetic mask or underscore, Boolean result |
| `0x73450` | `__iscsym` | 71 | Alphanumeric mask or underscore, Boolean result |

All19 definitions use C. The11 raw-mask predicates return masked bits rather
than normalized Boolean values. They call actual `_isctype` when the mutable
multibyte maximum exceeds1, otherwise index the original uint16 table directly.
The latter path retains unchecked indexing and machine address wrap. The two
identifier predicates return0/1. ASCII helpers do not inspect locale or the table.

The hex helper is a scanner character adjustment, not a standalone hexadecimal
value decoder or validator. Decimal digits remain ASCII codes; the main parser
later subtracts `'0'`. Other inputs are transformed even if they are not hex
digits. FILE/count arithmetic retains the original32-bit wrap and unchecked
pointer/alias behavior. `_whiteout` counts attempts and uses actual predicate
results, with no added EOF condition. `_un_inc` remains void; observed EAX in
machine comparisons is not promoted into a new C return-value contract.

The first focused build matched18 functions. The SDK ctype macro expanded the
whitespace test inside `_whiteout`, yielding77 bytes instead of43. Calling
`(isspace)(character)` selects the actual SDK-declared function and reproduces
the original call/loop. The predicate unit disables SDK ctype macros before
including declarations. Existing units and shared headers remain untouched.
No assembly, function-specific flags, padding, range splitting or comparison
weakening is introduced.

## Focused comparison and execution evidence

Final focused manifest:
`build/matching/a8b9053bc1f6413eb94e7405841b204f/build.json`.
It compiles five complete units: both new units, locale, stdio and pushback.
Comparison yields64 matches and18 existing differences. All45 prior matches
in that dependency set are preserved; all19 new complete bodies agree, adding
851 matched bytes.

The same build's `crt-scan-ctype-component-audit.json` binds every actual object.
New predicate object SHA-256:
`b6b955c09fa9360700b9da7b727c95f208af4bfce3dfd496396205b9e580f508`.
New scan object SHA-256:
`33675070d7c006527e28f5b290b8fe805e8444fa1affc69906c07d07a199dd9a`.
58,312 paired original/source cases pass, including49,460 independent integer/
table oracles and412 fault pairs. There are22 actual source functions in the
component closure; every one executes. No helper or OS service is modeled.

Coverage includes every byte and EOF, original/random/bit-basis classification
tables, multibyte maxima0/1/2/4, unchecked single-byte integer/address-wrap cases,
all low-byte FILE flag combinations with high bits, buffered reads and guarded
refill exits, actual pushback, protected buffers, extreme counts and invalid
pointers. Whitespace checks include count aliases to FILE fields and count wrap.
28 cases compare bounded16-read loop prefixes when mutable classification/alias
state keeps scanning; they are not claimed as completed returns or proofs of
infinite execution. The test cutoff never enters production code.

Comparisons cover actual helper arguments, full FILE/count/buffer/table bytes,
ordered writes, matching fault kind/address/width, unchanged errno/doserrno and
x87 state, preserved registers and stack cleanup. EOF pushback's no-read behavior
is independently asserted. Real I/O refill and out-of-range multibyte NLS
conversion are explicitly guarded out of this component. This is emulation,
not new native/full-runtime or executable-equality certification.

## Full gates and remaining reconstruction

Workflow completion and the actual-index gate rebuild all89 complete production
code units and protect all389 preceding matches. Fresh object audits require
all87 prior units/849 physical definitions, initialized data/BSS and references
to retain their previous runtime material. The163-test suite, fidelity/DB audit,
export and whitespace checks accompany the commit. SQLite and both dashboards
are refreshed from real complete comparisons. Production linking includes all
code units, existing code-free SEH metadata and eight authenticated DLL import
libraries; its result remains a diagnostic.

The3225-byte main `_input` parser, its scan-set state and conversion dependencies
still need reconstruction before source `sscanf` can be completed. Existing457
different functions, two discontiguous comparison blockers, missing production
definitions, original code/data layout and release/native game certification
remain unfinished. These19 relocation-aware function matches do not establish
exact executable equality.
