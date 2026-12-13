# Matching scalar x87 loops in ordinary C

Owner `scalar_math`, complete `decomp/src/scalar_math.c`. Recovered routines are
radians normalization RVA0x46330+93 and range wrapping RVA0x46390+113;
preserved siblings are461D0/71,46220/30 and462D0/93.
Authenticated original image SHA256:
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
The complete radians fingerprint is
`9128cd5fe1e206f6c46d383539a2937a9a8de90ced8a94e33e147583576ad83e`.
The complete range-wrapper fingerprint is
`ed8a35d7e7a37ebc74cb672c06c30d71549ced0825e3e1f7721c2c9d21a8b578`.
This replaces both accepted assembly references with compiler-generated C while
retaining their complete93/113-byte relocation-aware matches. Original language, source
order and original translation-unit boundaries remain unknown.

## Instructions, callers and actual compiler cause

Fresh identity-first, read-only Ghidra inspection is retained in
`build/scalar-c-evidence/original-evidence.json`:15 responses, SHA256
`fa4eca0779f24dbdf61abc0b20dff515983a96f3ab336816e03b1e97d1c9fea4`.
Both complete scalar assembly references and real caller windows are independently
checked against PE bytes. Radians callers include vehicle setup, collision and
matrix/angle consumers; the earlier detailed x87 receipt remains historical in
[the scalar exception investigation](windows_scalar_x87_exceptions_matching.md).

The native entry uses FLDZ/FCOMP to test ordered negativity. Its negative loop
adds the binary64 period from VA47ADA0 to the extended accumulator, duplicates
that accumulator for the VA47AD98 zero comparison, and spills only after the
loop. The positive phase reloads the argument, tests it against the period and
subtracts until below that period, again spilling only after its loop. The
binary64 period is exactly6.2831853071796. No fmod, epsilon, clamp, finite guard,
endpoint correction or termination fix is introduced. NaNs and nonterminating
infinite inputs follow the complete native instruction sequence.

At the old definition position, ordinary C emits95 bytes: FLD period/FADD ST1/
FCOM/FSTP ST1 replaces the native FADD memory/FLD ST0/FCOMP sequence. Volatile
period expressions emit97 bytes. Inline arithmetic helpers do not recover that
lifetime at the old position. Definition order is a real compiler-context input.

The adopted C definition is first, after the shared header and two **used** typed
extern declarations for the existing canonical boundary and period. The numeric
definitions retain their original reconstruction order. The period expression
uses an ordinary const-double view; the loop boundary retains its volatile view.
The pinned /TC,/O2,/Gy,/Z7,/G5 complete owner then matches all five functions.
No empty assembly barrier, extra helper, dummy declaration, padding, callee,
instruction payload or comparison exception is used. The prior implementation
remains in Git rather than a duplicate production archive.

The recovered range wrapper keeps the second negative test inside the first,
adds `range + val` in a do-loop against the canonical wrap boundary, and exits
that phase without positive normalization. Its positive phase explicitly tests
`!(range > val)`, then subtracts in a do-loop continued by `val >= range`.
This preserves the original unordered entry, extended accumulator lifetimes,
negative endpoint, final argument-slot stores and original arithmetic operand
order. The exact113-byte result supersedes the earlier failed C gate/scheduling
experiments; those finite failures did not prove that assembly was necessary.

## Controlled C and C++ hypotheses

Commands, complete sources, compile logs, hashes and strict comparisons remain in:

| Ignored build directory | Controlled question | Result |
| --- | --- | --- |
| scalar-c-arithmetic-controls | Nine actual addition/helper/view forms at the old position | Radians95..99 bytes; four siblings retained |
| scalar-c-frontend-controls | C/C++, const definition and six bounded FP/CPU options | No complete-owner adoption; flags can regress existing matches |
| scalar-c-linkage-controls | Explicit external C numeric linkage under C++ | Radians93 matches; degrees95 regresses its93-byte match |
| scalar-c-isolation-controls | Separate complete radians C/C++ owner and remaining C owner | Both frontends match radians; split introduces another compiler-generated zero literal |
| scalar-c-period-order-controls | Period definition after body or explicit extern initializer | Both remain95 bytes |
| scalar-c-definition-controls | First, before degrees, or last real definition position | First preserves all five matches and complete storage; before-degrees regresses degrees; last remains97 |
| scalar-wrap-frontend-controls-v2 | Two addition orders, two positive-loop spellings, C/C++ with actual external numeric linkage | All eight complete-owner variants match all five functions and complete backing |

Plain C++ controls give internal const identities such as
`_g_mathRadiansPeriod$S351`; these are unresolved experimental correspondences,
not guessed addresses or production blockers. Explicit external C definitions
resolve the actual linkage issue. Successful matching C **and** C++ controls
demonstrate why neither frontend proves historical language. No C++ owner or split
is adopted. No source flags or compiler profile change is adopted.

The corrected range-wrapper controls use the fresh preliminary C owner as their
numeric-identity baseline. The first generator accidentally doubled `extern` in
four C++ variants; those are generator errors, not frontend limitations. Its C
degree-literal spelling was also unbound against the older baseline. The corrected
controls bind the actual same-offset literal from complete storage and rerun all
eight cases. No failed or blocked trial is counted as an accepted function match.

An independent palette placement investigation also remains unsuccessful:
`build/palette-c-placement-controls/report.json` records eight complete-owner
placement/scalar-type controls. Six retain41 bytes with25 differing bytes; two
wide-channel forms emit52 bytes. The97-byte filter sibling stays matched.
Fresh palette evidence is in `build/palette-c-placement-evidence/`. These finite
failures do not establish original assembly; the protected reference remains.

## Storage, ABI and accounting

All80 readonly scalar bytes, numeric offsets, section flags and original zero
cells remain intact, including the unreferenced compiler zero at offset64.
The existing360.0 degree literal remains at offset72 with complete readonly
contribution SHA256
`fc12809e28c568cf3a8a1487e835620d37dc84606fb690b9a83328685ebbe6be`.
Its compiler-private spelling changes from `$T277` to `$T291`; its original
VA47AD90 is unchanged. The correspondence is renewed from actual symbol offset,
complete backing and native degree operands, not merely a same-valued constant.
The eight public numeric objects retain their exact definitions and offsets.
No numeric producer, duplicate backing or guessed alias is introduced.

Original, old-object and recovered C FPO fields agree:93/113-byte extents, zero local
words, two/four parameter words respectively and flags0. The ordinary cdecl argument slots, all x87
operations, branch conditions, arithmetic spills and return are covered by the
complete function match. No frame-debug patch is introduced. Historical runtime
probes are not reused as current completion receipts; current completion, linked
body/frame checks and the fresh bounded compiler corpus verify the actual producer.

The batch begins at `ed6b8203`:729 relocation-aware matches,74 different, zero
comparison blockers,309 C/C++ without assembly,24 hybrid and396 assembly matches.
It replaces two assembly bodies with C, aiming to retain729/74/0 and267294 matched
code bytes, with311/24/394 source-form matches. All804 emitted function bodies and
their measured operand identities must remain unchanged, apart from the private
degree-literal spelling. All1093 existing layout assertions remain mandatory.

Radians and range wrapping become calibration cases17/18 across eleven complete owners. Two fresh
baseline builds, controlled frontend/flag/declaration/path trials, complete-owner
comparisons,739 tests, audits/exports, production linking and normal staged/commit
gates are required. Bound baseline, review/final proofs and immutable build paths
are retained under `build/scalar-radians-c-adoption/`. This does not certify exact
executable equality, original data/code placement, two clean identical images or
native game acceptance. The complete five-function scalar owner now uses ordinary C.

The preliminary radians-only completion,17-case calibration, link and audits
remain historical under `preliminary-radians17/`. Its live full-suite runner was
intentionally stopped, with no child process, before adopting the final range
wrapper; it supplies no passing full-suite receipt. Final validation rebuilds the
two-function source with18 calibration cases. Both genuine completion reports
remain in append-only matching history.
