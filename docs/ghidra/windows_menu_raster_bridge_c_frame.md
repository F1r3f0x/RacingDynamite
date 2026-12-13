# Menu raster bridge: compiler frame and private ESI call

## Scope and native evidence

The complete C owner remains `decomp/src/menu.c`. The target is
Menu_ExecuteRasterCommands, RVA `0xC720..0xC740` (32 bytes), original SHA-256
`ed481d7acc1c5079ea26a65369e1b8b7bd9057dc3b451a86be825b2749b03817`.
The unchanged race counterpart is `0x38030/32`; the private callee is
Lisa_ExecuteRasterCommands `0x4F0E9/250`. Historical language and original
translation-unit boundaries remain unknown. Production retains C and cdecl.

Identity-first Ghidra evidence, all wrapper xrefs, representative caller windows,
both complete wrappers and the complete callee are retained in
`build/menu-raster-bridge-c-frame/evidence/original-evidence.json`
(SHA-256 `a104ebd028943cb8c4ea7bbe19134a1a0e63f9c70a6cd54ac25ed0a4a542a83f`).
Independent PE reads authenticate every returned byte. The callee begins PUSHAD
and consumes the context through ESI. It remains byte-different (268 source bytes
against 250 original); recovering this bridge does not resolve that callee.

The native wrapper has a standard EBP frame, a four-byte result home, outer
ESI/EDI saves, then an inner ESI/EDI pair bracketing the private call. Returning
that actual C result lets VC4.2 emit the outer frame, saves and return exactly.
Only the existing private-call bridge remains inline assembly. The full 32-byte
body and its sole REL32 at offset14 match; no instruction payload is emitted by
a producer. This is whole-assembly to **hybrid** recovery, with no new function
match or assembly-free C/C++ credit.

The complete original FPO table has 1012 records and no record overlapping either
32-byte wrapper. The old naked body emitted a synthetic zero-frame placeholder.
The C-managed frame naturally omits it. The mandatory menu object check requires
the complete matching body and original/source FPO absence, rejecting even an
alias-bound or LNK_REMOVE placeholder. The mandatory linked check requires the
actual menu.obj function owner, complete executable extent and no overlapping
linked FPO record. Full linked-game instruction/operand auditing remains required.
No debug record is removed or synthesized for this bridge.

## Complete-owner compiler context and numeric identities

The unchanged control reproduces the accepted owner. The sole C-frame candidate
preserves all non-debug storage, publics and raw code for every protected body.
It changes code generation in five already-different bodies: ProcessPageKey,
DrawPageBackground, DrawPageFrame, InitConfiguration and ProcessControls. The
first three also change their already-different raw FPO extents/fields. Every
other raw FPO record remains identical, except the naturally absent bridge row.
These sibling differences remain unfinished reconstruction.

Nine private double names change in the same complete readonly contribution.
Each definition has the same section, offset, storage class, type, eight bytes
and original address. Fresh authenticated reads retain all nine cells and the
four protected consumer bodies. All other 66 complete owners contain no uses or
definitions of these old/new names. Reused stale identities are replaced only
with this evidence; other valid historical aliases remain.

| Previous name | Actual name | Owner offset | Original VA |
| --- | --- | ---: | --- |
| $T28120 | $T28121 | 344 | 0x479110 |
| $T28121 | $T28122 | 352 | 0x479140 |
| $T28122 | $T28123 | 360 | 0x479128 |
| $T28151 | $T28152 | 368 | 0x4791E0 |
| $T28158 | $T28159 | 376 | 0x479200 |
| $T28240 | $T28241 | 384 | 0x4793A8 |
| $T28241 | $T28242 | 392 | 0x4793C0 |
| $T28292 | $T28293 | 400 | 0x479278 |
| $T28294 | $T28295 | 408 | 0x479280 |

The CDP literal guards follow the actual zero/centisecond names while retaining
both original VAs, values and all three native operand checks. No data or address
changes. The map-only control/candidate objects have identical code/references,
frames, storage and publics. Strict comparison restores all four affected
protected consumers: GetDeltaTime, DrawNotifications, FormatLapTime and
GetVehiclePreviewDeltaTime. The complete menu owner retains107 matches and7
differences. Its comparator remains unchanged.

## Retained experiments and qualification

`build/menu-raster-bridge-c-frame/review.json` independently checks296 artifact
hashes and228 full-function comparisons. The reconstructed C7 records place
context at EBP+8 and result at EBP-4; these are reconstructed compiler variables,
not recovered historical source names. The map-only qualification is
`build/menu-raster-bridge-private-bindings-corrected/review.json` (148 artifact
hash checks and114 full-function comparisons). Reachable candidate Git trees
retain the exact source/configuration snapshots; expanded scratch checkouts and
private Wine installations have command lifetime only.

Five family terminal cases include one failure after successful compilation, before comparison, because
its future documentation path did not exist. A subsequent attempt to redefine the
immutable hypothesis was rejected before a trial began. Both failures remain
recorded; the corrected candidate uses the unchanged original hypothesis and an
existing proof. `build/menu-raster-bridge-c-frame/failure-phase-correction.json`
authenticates the failed trial object and corrects the earlier explanatory phase
description; its complete output equals the corrected candidate. No compiler/source grid or comparison relaxation was introduced.

Canonical focused comparisons, complete preservation, unchanged25-case compiler
calibration, full tests, source/data/frame audits, exports, production linking and
a fresh actual-index hook are required for adoption. Source matches and a valid
link do not establish absolute original layout, literal executable equality,
two clean target-identical builds or native release acceptance.

## Small-function queue

Prioritize smaller and simpler functions with concrete new source/compiler
hypotheses. Larger recovery remains pending. A blocked or different small body
rotates after its bounded hypotheses; it is retried when new evidence supplies
a different mechanism. Retain proofs and candidate trees, and preserve the
accepted production reference until all gates pass.

The30-byte Gfx_SelectBackend remains protected whole assembly after three fresh
complete-owner C/C++ controls: both frontend assembly controls retain34 matches;
ordinary C++ retains33 and differs at bytes1/5 (EAX versus native ECX). All33
siblings, backing/publics and frames are identical. Its read-only review is
`build/graphics-backend-small-cpp/review.json` (444 artifact hash checks and102
whole-function comparisons). This excludes that frontend hypothesis; it does not
prove original assembly or abandon the function.
