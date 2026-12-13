# Menu span C recovery and complete-owner context

Recover `Menu_FillSpan`, RVA16D0/89, in the complete production menu owner using
the pinned C/G5 frontend. Historical language and original file order remain
unknown. The authenticated Windows image SHA256 is
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`;
the complete original span SHA256 is
`81bc6e4ddc2570ad34d82372e13f668fd031d99d79d3da093bd5e5df22cb0ea0`.
The prior assembly remains reachable in parent revision2dbc0056.

## Original contract and compiler-generated body

Identity-first read-only Ghidra inspection and independent PE authentication cover
the complete span, its caller11C0, and the smaller private audio dependency68FDE.
The original reads mode then count before selection. Nonpositive counts do not
read the destination/color slots. Mode1 caches the selected remap-cell address
and reloads its byte before each forward byte store; remap/output aliasing stays
observable. The raw branch sign-extends the low color byte and performs the native
DWORD/tail REP stores with inherited DF, without CLD or alignment repair.
Unchecked pointers, lazy reads, partial-fault state, arithmetic flags and original
bugs are preserved by the complete instruction/reference match.

The C implementation uses the actual destination/count formals as loop state and
a direct volatile byte assignment with post-increment. A separate destination
temporary initially caused an extra EBX save. Removing it recovered89 bytes;
using the count formal restored the native prologue/mode/count schedule. The
direct assignment restored the remaining load-before-increment schedule. VC4.2
naturally emits the original NOP; there is no source assembly, empty barrier,
padding, instruction payload or substitute helper. The natural raw FPO fields
are `(extent89, locals0, parameters3, flags0106)`, identical to the unique original
record. Existing borrowed frame types, constants and layout assertions remain.

Evidence is retained under `build/menu-span-current-context-20261203/` and the
`menu-span-shared-destination`, `menu-span-shared-count` and `menu-span-direct-store`
trial directories dated20261203. Source snapshots use immutable candidate refs.
The explicit volatile count-read control emitted identical code; the G3 control
retained the wrong entry/allocation and removed the native NOP. These rejected
hypotheses establish neither function completion nor historical compiler settings.

## Protected owner regressions and causal controls

The matching span initially regressed point2210/64 and notification4380/99
instructions, with additional private numeric-reference mismatches. Swapping the
point's two real declarations, reversing relational operand spelling and using
nested success conditions all emitted the same incorrect point comparisons.
None of those point changes is adopted.

Rotating the three existing notification declarations to timer,row,text restores
native text=EBX,row=EDI,timer=ESI while preserving initialization, induction, live
x87 updates and real calls. Moving the unchanged span definition to the end of
the owner restores point comparisons but regresses filterE690/27 and loaderCD60/145.
Placing it after notifications and before the existing resolution declaration
preserves both observed groups. No point/filter/loader source statements change.
The span's frame types/constants stay at their existing positions; its existing
public prototype covers all callers. This is a complete-owner compiler-context
correction, not Phase B link placement or a claim about historical file order.

The middle-placement source snapshot is
`refs/candidates/menu-span-middle-context-20261203/middle-definition`, tree
`1bc16be07d22d603aaf7061f34331399a130fafb`. Its retained production-path manifest is
`build/matching/ad441afe786643d39f6cb267cfec49fd/build.json`. The evidence-bound
numeric review checks all114 functions and preserves107 matches, with the same
seven unfinished functions. Seven already-different instruction bodies change
compiler output; none gains recovery credit. All29 resolved non-code contributions
remain identical in size, flags, bytes and relocations. The source public symbols,
all original values/zero cells and existing layout assertions remain protected.

## Current compiler-private numeric identities

These are reconstruction compiler labels, not authenticated original symbol names.
Complete readonly backing, actual COFF offsets/addends and native instruction
operands authenticate the current identities independently of the label spelling.

| Current label | Original VA | COFF cell offset | Meaning |
| --- | --- | --- | --- |
| `$T28131` | `0x479110` |344|timer scale0.036|
| `$T28133` | `0x479128` |360|timer clamp10.799999999999999|
| `$T28132` | `0x479140` |352|existing zero|
| `$T28307` | `0x479278` |400|lap formatter scale|
| `$T28309` | `0x479280` |408|lap formatter multiplier100|
| `$T28255` | `0x4793A8` |384|preview timer scale|
| `$T28256` | `0x4793C0` |392|preview timer clamp12|
| `$T28173` | `0x479200` |376|existing0.01 cell|

The current `$T28131` name collides with an older reconstruction label for the
0.01 cell. Correct only its active correspondence to the current proven0.036
cell; the original0.01 value remains at the same complete compiled offset and
is now named `$T28173`. Historical mappings and receipts remain in Git/evidence.
No original symbol, cell or value is discarded. No other current complete owner
references these eight current names. The CDP guard follows the actual zero/0.01
identities while retaining native addresses, values, ownership/storage/operand
checks and every negative test. Other old correspondence entries remain unless
their currently emitted cell independently contradicts the claimed address.

Final self-review found six such contradicted active aliases: `$T28166`,
`$T28573`, `$T28572`, `$T28570`, `$T28568` and `$T28567`. In this candidate
they all serve the already-different page-frame function. For example,
`$T28166` now contains1.0, whereas its old0x479200 mapping contains0.01.
Remove these six active mappings without guessing replacement addresses.
All25 numeric cells, including the unused zero cell, remain byte-identical
at their actual compiled offsets; the original0.01 cell is still correctly
bound by `$T28173`. These are compiler-private correspondence corrections,
not removal of original symbols, data or historical evidence. The full67-owner
symbol scan confines all six names to menu.c.

The authenticated cell audit and predeclared complete-owner correction are in
`build/menu-span-binding-correction-20261203/`. The initial staged build was
interrupted before commit when this issue was found; it grants no acceptance.
The corrected frozen inputs require fresh qualification of every normal gate.

The detailed proof is
`build/menu-span-middle-context-20261203/numeric-identity-review.json`. An earlier
numeric audit stopped on historical-name conflicts; its failed receipt and the
corrective evidence review remain under `build/menu-span-causal-review-20261203/`.
Evidence-only rebinding did not record or accept any match. Production bindings
must pass a fresh complete-owner build and all normal qualification gates.

## Qualification and remaining scope

The corrected adoption record is `build/menu-span-c-adoption-corrected-20261203/`;
the interrupted initial record remains in `build/menu-span-c-adoption-20261203/`.
Required gates are
fresh focused comparison, full completion and preservation, the unchanged25-case
calibration with two baselines, required tests/audits/exports, production linking,
linked native-frame inspection and normal actual-index verification and hook.
No historical success or retired behavioral-validation receipt substitutes for
those gates. Assembly reference removal is accepted only after they pass.

Expected accepted totals are733 relocation matches and70 different functions;
357 assembly-free C/C++ functions/34235 bytes,30 hybrid/2755 bytes and346 whole
assembly/232114 bytes. The matched union remains269104 bytes. This is89 additional
C/C++ bytes and zero new relocation-aware function matches. Smaller blocked roots
remain unfinished in the target-order evidence, including the private audio ABI.
Complete source/code coverage, final image placement/metadata, literal equality,
two clean independent original-identical builds and required native smoke checks
remain unfinished. A matched span or successful production link is insufficient.
