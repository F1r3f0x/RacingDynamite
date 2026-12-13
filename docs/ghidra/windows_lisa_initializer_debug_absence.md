# Native initializer debug records

Baseline b75f886 has730 relocation-aware matches,73 differences and zero comparison
blockers among803 source functions. This batch changes non-executable metadata
only. Complete source owners, instructions, references, data and all accepted
source forms remain protected:315 C/C++,24 hybrid and391 assembly-backed matches.

## Scope and authenticated evidence

All ten entries belong to the complete `decomp/src/lisa3d.c` owner. Every body
already matches in baseline b75f886:

| Symbol suffix after Lisa_InitRasterizer | RVA | Complete bytes | Original FPO |
| --- | --- | --- | --- |
| Tables | 4F070 | 121 | absent |
| WidthStepsC | 4F1E4 | 23 | absent |
| WorkspaceA | 4FF20 | 56 | zero parameters |
| ReciprocalAddressA | 50684 | 15 | absent |
| WidthStepsA | 51730 | 23 | absent |
| WorkspaceB | 52010 | 56 | zero parameters |
| Dispatch | 52770 | 136 | zero parameters |
| ReciprocalAddressB | 52EBC | 15 | absent |
| PerspectiveTables | 53C33 | 149 | absent |
| WidthStepsB | 5498C | 23 | absent |

The original SHA256 is
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
The original debug overlay has no overlapping FPO records for seven entries,
369 code bytes. Each of the other three has exactly `(RVA,size,0,0,0)`: zero
local/parameter words and zero prologue/save flags,248 code bytes. Absence and
a present zero-parameter frame remain distinct. The schema2 recipe pins all617
complete bytes and individual fingerprints. No extent or comparison is trimmed.

Identity-first read-only Ghidra receipt
`build/workspace-header-context-evidence/original-evidence.json` has124 responses,
SHA256 `248ff11e9dfa978f381c65bdcb610a87b9a7cb26d20bc3ebcc2eadc0a039ddb3`.
It includes complete initializer bodies, references and actual caller windows;
memory reads were checked independently against the authenticated image.
`build/workspace-return-c-adoption/native-callback-frame-evidence.json` records
the original frame inventory. Analysis changes were discarded.

The dispatcher uses EAX width, EBX height and ESI mode, saves the complete
register set and invokes an address-only callback table. Width callbacks multiply
the live width and write their existing step fields; reciprocal callbacks publish
the existing reciprocal-table address. Ordinary stack callers use the two actual
register adapters at3E6A0 and2BE0. Workspace callbacks allocate and reuse their
existing buffers, retaining unchecked failure behavior. Dispatch publishes eight
actual span-entry addresses and retains untouched slots. PerspectiveTables saves
and restores the x87 control word and populates its existing tables. The legacy
three source formals describe
conceptual register inputs; they are not evidence of three original stack words.
Original source language and compiland boundaries remain unknown.

## Narrow link treatment

The pinned compiler emits ten `.debug$F` records with values
`(0, complete_size, 0, 3, 0)`, flags42101048 and exactly one DIR32NB relocation
to the respective function. `tools/lisa_initializer_debug.py` requires the
authenticated original, complete matching bodies and22 established state/callee
correspondences before qualifying these records. On a complete-owner link copy,
bind_fpo_records changes seven LNK_REMOVE flag bytes, omitting112 linked debug
bytes, and three parameter-count bytes from3 to0 for the retained records. These
are ten non-runtime bytes. Original compiler objects, all instruction/data
payloads, symbols and relocation records remain intact. The existing
independently qualified shaded-row omission remains mandatory.

The shared debug audit authenticates each omission instead of accepting arbitrary
discarded records. The linked check requires absence for seven entries and exactly
the native fields for three, verifies the actual code owner and reports actual
linked RVAs. The separate mandatory
source-to-linked code check retains every instruction and reference. Completion,
actual-index validation and input hashes bind the recipe and evidence. An adopted
component cannot disappear from the staged index.

Workspace callbacks and Dispatch cannot be omitted: their original records are
present and remain so. PerspectiveTables qualifies for absence after checking
its current149-byte matching body. Earlier controlled C/prototype trials that
changed initializer extents are not the current production source. Current objects
and tracking determine this scope. Prototype/high-level recovery remains unfinished.

## C/C++ recovery and remaining limits

The independent [workspace C investigation](windows_lisa_workspace_c.md) found
matching local C replacements, but full preservation rejected their compiler-context
effects on other owners. The protected source implementations remain in production.
Failed C/C++ trials do not prove original assembly or original language. This
metadata batch claims no new function match or C/C++ recovery.

Validation receipts are retained under `build/initializer-debug-adoption`.
Required qualification includes focused complete-function comparisons, full
completion, the twenty-case compiler calibration, tests, code/data/public/frame
preservation, fidelity and export checks, a pinned-default-library link and the
normal staged/commit gate. Absolute placement, remaining high-level recovery,
original executable metadata/layout, two clean identical release builds and native
whole-game smoke acceptance remain open. A successful link or FPO check does not
establish literal executable equality.
