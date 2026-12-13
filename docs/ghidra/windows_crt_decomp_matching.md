# Complete binary64 decomposition match

Existing owner `crt_binary_math`, production `decomp/src/crt_binary_math.c`.
Affected function `__decomp` is VA 00475ae0/RVA 75ae0, complete 238-byte extent.
The other nine owner functions and the eight-byte half constant are unchanged.
All ten owner functions now match, totaling 864 code bytes. These are complete
relocation-aware function matches, not original executable layout/equality.

## Instructions, callers and C schedule

`build/crt-binary-decomp-ghidra.json` records identity-first read-only inspection
of the authenticated Windows image, SHA-256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
`build/crt-binary-decomp-original.json` contains all 70 original instructions and
five direct call sites with 56-byte instruction windows: `__handle_exc`, `_logb`,
two `_nextafter` sites and `ldexp`. Full original function SHA-256 is
`3bb663b0b3403bbbee9d40beba32f75d96d33813038cca5c53bd3b32a9075a0e`.
Both paths call the real, already matched 57-byte `__set_exp` at 004759a0.
No address correspondence, code extent or ABI changes in this batch.

The baseline complete C body was 209 bytes. Sixty-four fresh complete-unit C
trials under pinned CL10.20.6166 `/TC /O2 /Gy /Z7` vary field and exponent widths,
assignment order and result volatility. Actual sources, objects, commands and
comparisons remain in `build/crt-binary-decomp-candidates/`. Two trials match;
the selected `C-us-p32-110` retains the original local types and nonvolatile result.
It changes only two assignment orders:

- Set the subnormal exponent to -1021 before comparing the input against zero.
- Assign the ordinary-path floating result before calculating its exponent.

Together these recover the original SI field lifetime, the initialization between
FCOMP and FNSTSW, and the two distinct replacement-call paths. Reversing only the
ordinary-path assignment order gives the right extent but leaves 24 different
bytes; both changes are necessary. No new assembly, pragma, flag, padding, copied
instruction bytes, comparison mask or layout change is used.

## Behavior retained

Both signs of zero produce positive floating zero and exponent zero. Subnormal
fraction bits are shifted until their leading one reaches the implicit position;
the exponent starts at -1021 and decrements once per shift. The sign is determined
by the original x87 comparison, including its denormal status effect, then restored
after integer normalization. Ordinary exponents, including the all-ones field,
produce exponent field minus 1022 and a signed significand with exponent 3fe.
Infinity and NaN bit patterns are not assigned a new special-case policy.

The real replacement helper and binary64 spill/reload preserve x87 results and
status. The final floating load occurs before the output pointer is loaded; EDI
is restored before the exponent store, followed by ESI. A fault on the exponent
publication therefore retains the original partial-restore state and live floating
return. Incoming by-value argument mutation, output aliases and unchecked pointers
are retained rather than normalized into a new API contract.

## Fresh validation and limits

`/tmp/probe-crt-binary-decomp.py` loads only the two actual original or compiled
function bodies, with verified references and no helper model/original fallback
in the source lane. All 2,988 original/source states agree: 2,952 independent
bit-based decomposition/result/publication oracles, 72 stack aliases, and 36
faults at output writes, stack saves and argument reads. It compares complete
ordered reads/writes and faults, GPRs, flags, stack/data memory and physical x87
registers/control/status/tags, covering all 70 root instruction starts. The prior
C object differs in 2,946 final binary states, including 24 faults; ordinary
numeric outputs agree. Masked control words and all 64 initial sticky-status
combinations occur in this bounded emulator matrix.

`/tmp/native-crt-binary-decomp.py` links the entire actual ten-function unit with
pinned LINK, Kernel32 only and no default CRT/substitute helper. Fresh Wine execution
passes 294,912 integer/Fraction/extended-result oracles, including 6,144 decomposition
calls, twelve precision/rounding controls, every exponent/sign classification and
all 65,536 low-WORD inputs for each exponent operation. All six sticky status bits,
control word, stack TOP and result tag are checked. The observer's unused `_fltused`
linkage datum has no runtime relocations in the observer or production functions;
it does not replace production startup state or supply a callable runtime helper.
Actual linker-map addresses verify all ten linked bodies (864 bytes) against their
complete COFF extents/references and the numeric half constant against its source
object. Unique receipts in `build/crt-binary-decomp-native/` bind the fresh build,
object, observer, vectors, map, executable and results. Undefined x87 condition
bits, native unmasked traps/fault states, arbitrary native output aliases and
original native game execution remain outside this observer's scope.

Full workflow and actual-index gates rebuild all 99 units, protect all 552 prior
matches and refresh the database and both dashboards. The result is 553 matches,
475 differences and the same one LISA region-mapping blocker among 1,029
reconstructed functions; matched code totals 54,125 bytes. Required tests, fidelity,
object/data preservation and database/export checks must pass on the frozen inputs.
Fresh production linking still has twelve unresolved game/data definitions.
Original section placement, complete linking and native game/release certification
remain unfinished; no exact executable equality is claimed.
