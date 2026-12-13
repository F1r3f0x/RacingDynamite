# Windows CRT binary64 sign, scaling and classification neighbors

This batch owns five complete routines in the new direct production unit
`decomp/src/crt_binary_neighbors.c`. The historical source filename and
translation-unit boundary are unknown. No previous production unit is split.
The committed baseline is `370f23b`: 379 relocation-aware matches,458 different
and two blocked among839 reconstructed functions.

| RVA | C definition | Complete original/source bytes | Focused result |
| --- | --- | --- | --- |
| `0x75C20` | `_chgsign` | 32 / 32 | relocation_match |
| `0x75C40` | `_scalb` | 24 / 24 | relocation_match |
| `0x75C60` | `_logb` | 279 / 279 | relocation_match |
| `0x76090` | `_finite` | 21 / 21 | relocation_match |
| `0x760B0` | `_isnan` | 47 / 47 | relocation_match |

## Original identity and caller evidence

The authenticated target remains the915968-byte Windows image, SHA-256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
`build/crt-binary-neighbors-next-ghidra.json` retains21 project-local requests,
with program identity first. Ghidra has a complete279-byte function at`0x475C60`
and supplies metadata, decompilation,99 instructions and empty complete xrefs.
For the other four entries its function-dependent requests fail:16 failures are
retained, not counted as successful inspections or evidence of no code/callers.

The fallback session in
`build/crt-binary-neighbors-memory-next-ghidra.json` authenticates identity first,
then reads each entire extent and queries address-based xrefs:11 successful
requests. All memory reads have the requested lengths and no gaps; all xref
responses are complete and empty. Independent full instruction decoding is in
`build/crt-binary-neighbors-original-next.txt`. The complete original inventory
call scan in`build/crt-binary-neighbors-original-callers-next.json` finds no direct
callers for these five entries. This is limited to current code-region coverage;
indirect calls and uninventoried code are not ruled out. The original `_scalb`
caller of `ldexp`, call VA`0x475C4F`, was recovered in the preceding batch.

The pinned SDK `FLOAT.H` lines263..268 corroborate the five C signatures. The
pinned library member authenticates their precise names, complete extents and
all operands after genuine symbol resolution. The read-only report is
`build/crt-binary-neighbors-library-identity-next.json`. Locked`LIBC.LIB` SHA-256:
`2605dee35360600b9794f14138d44d2a89aab5d7346d7694a6dac3ecde574370`.
Member offset874816, SHA-256:
`7ac4401d5bbbe3d5a96865439abb1801f58267e511906e78ea79851c27654ecd`.
Its COFF names are`__chgsign`, `__scalb`, `__logb`, `__finite`, `__isnan`;
source names have one leading underscore. The database explicitly records that
identity rather than guessing names from adjacency. No archive code is linked
into production or component execution, and no instruction bytes are copied into
production source. All five routines are C with the existing compiler profile.

## Reconstructed behavior

`_chgsign` copies the two binary64 words and toggles only the high sign bit.
The actual return is an x87 binary64 load: signaling NaNs may quiet and subnormals
may set the denormal flag. It is not replaced with arithmetic negation or a
pure integer return that would omit those hardware effects.

`_scalb` forwards its double and32-bit signed long exponent to actual source-built
`ldexp`, retaining that routine's wrapping exponent/`INT_MIN`, NaN and extreme
underflow quirks. There is no independent scaling algorithm or substitute runtime.

`_logb` selects raw x87 control`0x133F` under mask`0xFFFF`, then classifies by
integer exponent fields. Infinities return the original argument, including
negative infinity. Quiet NaNs use the existing unary handler with operation37;
signaling NaNs use invalid flags8 and original`1+x` ordering. Both signs of zero
route through divide-by-zero flags4 with negative original infinity. Other values
call actual decomposition, discard its floating return, convert`power-1` to
binary64 under the temporary control and restore the original control before
reloading the result. Modern logb semantics must not replace these original paths.

`_finite` tests whether the11-bit exponent is all ones. `_isnan` distinguishes
infinities from signaling/quiet NaNs through integer high-half, high-word fraction
and low-word tests. Neither predicate loads the argument into the FPU or changes
FP status/control/tag, including on signaling NaNs. Their return values are0/1.

No persistent storage or new global correspondences are introduced. `_logb`
reuses the original positive infinity at`0x4BC940`; all callees are established
source definitions. Original extents, layout assertions and comparisons are intact.

## Build and execution evidence

The first complete-unit build
`build/matching/98061aa0b3c6465ba22221a435291a6e/build.json` matches all five
routines. The full seven-unit dependency comparison
`build/matching/f01502b413c9409d878f4f02ea8d7f8c/build.json` has30 matches and
seven existing differences: all25 previous matches in those units are preserved.
Together the five new matches contribute403 code bytes.

The component audit in that dependency build binds all seven object hashes and
executes only actual original/source instructions. Inputs cover every binary64
exponent/sign class with four fraction patterns, random patterns, NaN payloads,
signed zeros, subnormal and infinity boundaries, and `_scalb` extreme32-bit
exponents. Twelve hardware precision/rounding settings and sticky flags are varied;
every third case retains two live x87 values. Comparisons cover integer/80-bit
returns, full x87 status/control/tag, errno/policy, untouched argument bytes,
actual helper arguments/math-error records, saved registers and stack cleanup.
The integer predicates also have independent bit-field oracles. Hardware exceptions
remain masked; no OS service is modeled. This is emulation, not native unmasked
exception or full game certification.

Full workflow completion and the staged hook rebuild every reconstructed unit and
protect all previous matches. Fresh object audits require the preceding85 units
and840 physical definitions to retain code, data/BSS extents and relocations
outside debug sections. Required tests, fidelity/DB audits and synchronized
SQLite/SQL/JSON/Markdown/both-dashboard exports accompany the commit.

Relocation-aware function matching remains separate from exact linked executable
equality. Seven dependency differences, two discontiguous comparison blockers,
missing production definitions, historical link/data layout and release/native
game checks remain unfinished.
