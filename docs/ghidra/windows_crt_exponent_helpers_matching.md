# Windows CRT exponent helpers and instruction scheduling

Scope: existing whole `crt_binary_math` production unit. Improve `__set_exp`
(RVA`0x759A0`), inspect the still-different `__decomp` (`0x75AE0`), and recover
complete adjacent `_get_exp` (`0x759E0`), `_add_exp` (`0x75A00`) and `_set_bexp`
(`0x75A30`). Baseline commit`595e8ba` has384 relocation-aware matches,458 different
and two blocked among844 reconstructed functions. No previous unit is split;
all five established matches in this unit and every match elsewhere are protected.

## Original identity, instructions and callers

Target:915968-byte authenticated Windows PE, SHA-256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
The project-local session in`build/crt-binary-exponents-next-ghidra.json` begins
with program identity, then full metadata/decompilation/instructions/xrefs for
the two existing helpers: nine successful requests. Independent instruction
comparisons are retained in`build/crt-binary-exponents-before-next.txt`.
Original-code inventory scanning in`build/crt-binary-exponents-callers-next.json`
finds eight direct calls to exponent replacement and five to decomposition.
Ghidra lists only seven replacement calls; the missing one is the previously
unreviewed `_add_exp` call at`0x475A25`, whose entire46-byte body is now recovered.
The other replacement callers are decomposition twice, nextafter twice and ldexp
three times. Decomposition callers are masked exception handling, logb, nextafter
twice and ldexp. These complete original call contexts were inspected.

The three new entries are absent from Ghidra's function definitions. The session
`build/crt-exponent-leaves-next-ghidra.json` retains its initial identity success
and12 function-dependent failures. They are not successful inspections. The
fallback`build/crt-exponent-leaves-memory-next-ghidra.json` authenticates identity
first, reads all three complete ranges with no gaps, and queries address xrefs:
seven successful requests. Independent full decoding is in
`build/crt-exponent-leaves-original-next.txt`; the inventory call scan in
`build/crt-exponent-leaves-callers-next.json` finds no direct callers of these
three entries. Xref/code inventory coverage does not rule out indirect calls or
uninventoried code. Overall there are17 successful and12 retained failed Ghidra
requests; all successful instruction/xref responses are complete.

The locked `LIBC.LIB` independently corroborates all five complete extents and
identities in`build/crt-exponent-helpers-library-identity-next.json`.
Library SHA-256:
`2605dee35360600b9794f14138d44d2a89aab5d7346d7694a6dac3ecde574370`.
The unique linker-index entry for`__set_exp` identifies member880456, SHA-256
`b77e63fe3c33e0594605fbaf33da5a81739af977d9b8ed095630abfe594c3c5a`.
Every complete original body agrees with that member after resolving actual
`__set_exp` calls to VA`0x4759A0`. The new C names `_get_exp`, `_add_exp`,
`_set_bexp` correspond to COFF`__get_exp`, `__add_exp`, `__set_bexp`.
Existing internal source API `__set_exp` is retained; its original correspondence
is already verified. No library object is linked into reconstruction/tests and
no original/library instruction bytes are copied into production source.

## Preserved arithmetic and compiler result

The existing replacement helper copies the full binary64 value into its union,
then replaces its upper16 bits with the original sign/fraction nibble OR the
truncated16-bit `(exponent+1022)*16`. The pinned compiler implements that copy
with integer loads/stores: no input FLD, quieting or FP conversion is introduced.
The final FLD retains the original result-dependent NaN/denormal effects.
The previous two word-copy assignments caused a different instruction schedule;
one whole-value C assignment reproduces every original instruction. Accessing
`result.halves[3]` uses the existing asserted layout. All assertions are preserved.

`_get_exp` extracts the raw11-bit exponent and returns exponent minus1022 via the
original signed16-bit subtraction/extension. It does not classify special values
or touch the FPU. Its range includes-1022 for zeros/subnormals and1025 for
infinities/NaNs. `_add_exp` extracts that exponent, adds the supplied32-bit signed
adjustment with explicit unsigned wrap, and calls the actual source-built exponent
replacement. It preserves sign/fraction fields and performs no range checks.
`_set_bexp` replaces the biased exponent directly: low16 adjustment bits shifted
left4 and truncated, OR original sign/fraction nibble. It does not add1022.
None of these helpers substitutes modern `frexp`/`scalbn` semantics.

New declarations live in supplemental `crt_exponent_helpers.h`, leaving the
shared `crt_binary_math.h` unchanged. The first full audit caught an unrelated
register-allocation change in the differing exception-record bridge when the
three declarations were added to its shared header. That candidate was rejected.
The supplemental header avoids that compiler interaction; all other units are
required to retain their previous runtime material. Native/component validation
was rerun against the final complete math object after this correction.

The complete focused unit
`build/matching/1c3e17356b584d1b9961226bb0240572/build.json` has nine matches
and one existing difference:

| RVA | C definition | Original / source bytes | Result |
| --- | --- | --- | --- |
| `0x759A0` | `__set_exp` | 57 / 57 | relocation_match |
| `0x759E0` | `_get_exp` | 21 / 21 | relocation_match |
| `0x75A00` | `_add_exp` | 46 / 46 | relocation_match |
| `0x75A30` | `_set_bexp` | 53 / 53 | relocation_match |
| `0x75AE0` | `__decomp` | 238 / 209 | different, unchanged source |

The four matches add177 matched bytes;120 bytes are newly reconstructed. The
original five matching sibling bodies and unchanged decomposition remain complete.
No new global storage/address correspondence, assembly, padding, borrowed region,
function-specific compiler option or comparison-policy change is retained.

## Remaining decomposition difference and rejected experiments

The original has separate normalization/ordinary `__set_exp` call regions and
retains the exponent field in SI. The current compiler merges the two calls and
uses AX for initial classification, giving209 bytes rather than238. This is
unfinished reconstruction, not a match or a justified range split. The records
`build/crt-binary-exponents-trials-next.json`,
`build/crt-decomp-result-trials-next.json` and
`build/crt-decomp-option-trials-next.json` retain56 complete-unit trials of local
variable/expression shapes and optimization pragmas. None matched; all proposed
decomposition changes and pragmas were restored. The successful replacement-copy
trial is in`build/crt-set-exp-trials-next.json`. Future work must recover the full
original code shape without invented instructions or weakening comparisons.

## Fresh execution evidence and gates

The actual final10-function production object is linked under Wine with pinned
VC++4.2/LINK and only real Win32 imports for native component execution. No default
CRT or instruction bytes from the original/archive are used. The fixture's
unreferenced `_fltused` datum is test-only linkage metadata. The native artifact is
`build/crt-exponent-helpers-native/b9b46190de534c32bb67e93fdb1c9e3e/result.json`.
It binds object SHA-256
`67336d2d0c052016405f26f8f234f8da3c08b81ad7b12e4b6d786f24360e1efe`
and executable SHA-256
`17927053ab2aff01f5a10a87f84ee661f6b1d9c84ec2c90f55e765d5e9fb2cbb`.

294,912 native cases pass independent integer/Fraction/80-bit result oracles,
including all65,536 low16 exponent inputs for each of replacement, addition and
biased replacement, every exponent/sign classification with boundary mantissas,
NaN payloads, signed zeros and subnormals. Twelve precision/rounding controls,
all six sticky exception flags, control word, result tag and stack TOP are checked.
The native oracle excludes undefined condition bits and unmasked traps.

The focused build's`crt-exponent-helpers-component-audit.json` binds the same
object and passes24,594 paired original/source calls, including18 invalid-output
fault pairs. It compares actual helper execution, integer/FP results, complete
output page and ordered writes, FP state, saved registers and stack cleanup.
No service is modeled. Neither fixture certifies arbitrary output aliases,
native unmasked traps, full CRT dispatch or executable equality.

Full workflow completion and the actual-index gate rebuild all86 production
units, protect every previous match, require current exports and verify the
compiled extended-factor recipe. Batch object audits require the other85 units
and838 physical definitions to remain unchanged, and all six previous siblings
in the edited unit except exponent replacement to retain complete bodies and
references. The163-test suite, fidelity/DB audits, export and whitespace checks
accompany the commit. SQLite and both dashboards are exported from real results.
Production linking remains an honest diagnostic; missing definitions, original
code/data layout, two discontiguous comparison blockers and release certification
remain unfinished.

## Subsequent decomposition recovery

[windows_crt_decomp_matching.md](windows_crt_decomp_matching.md) records the later
complete 238-byte C match for `__decomp`. Two assignment-order changes recover
SI classification and separate replacement-call paths without assembly or changed
flags/types. All ten owner functions now match (864 code bytes), preserving the
nine earlier matches. The 209-byte result and failed probes above are historical;
fresh state/native validation and full/index preservation gates bind the new batch.
Whole-executable layout, linking and native game certification remain unfinished.
