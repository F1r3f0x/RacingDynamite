# Retire unused source-only renderer bridges

Owner renderer; baseline375b078 has698 relocation-aware matches,386 differences,
zero blockers and168298 unique matched bytes. All41 tracked renderer functions
match. The complete source link retains1095 physical functions, including eight
temporary source-only cdecl bridges introduced while original parents/callees
still used adapted C interfaces. They have no original RVA, inventory row, address
correspondence, source header API or production export.

Fresh identity-first readonly build/renderer-bridges-retirement-ghidra.json
retains original native bodies at RVAs24EA80,24EC00,24EC40,24EFA0,24F0C0,24F1E0,
24F220,24F4D0, all four original parent bodies5CA50/5D170/5D8A0/5DFB0 and xrefs.
Target SHA2567665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Original callers use the native register interfaces directly, as reconstructed in
windows_renderer_triangle_native_matching.md. No original instruction is changed
or assigned a bridge's name/address. Historical bridge documents/receipts remain
bound to their old source/artifacts; they do not describe current public APIs.

## Complete source reference evidence

build/renderer-bridges-retirement-start.json audits every non-debug runtime COFF
section in all119 complete code owners. It finds exactly one renderer definition
for each bridge and zero incoming code or data relocations to any of the eight.
Repository source/header searches agree: only their local prototypes/definitions
remain. They have no original function/range mapping or metadata/import recipe.
The retained real cdecl span wrappers are authenticated original functions and
remain intact; only the following temporary definitions/prototypes retire:

| Source bridge | Complete compiled bytes |
| --- | --- |
| Gfx_EmitRawTriangleEdgeRecordsCursor |53 |
| Gfx_EmitCorrectedTriangleEdgeRecordsCursor |53 |
| Gfx_InitializeTriangleEdgeStepsPacket |12 |
| Gfx_BuildCorrectedTriangleEdgePacket |22 |
| Gfx_BuildRawTriangleEdgePacket |22 |
| Gfx_BuildClippedCorrectedTriangleEdgePacket |22 |
| Gfx_BuildClippedRawTriangleEdgePacket |22 |
| Gfx_ComputeTriangleGradientsState |8 |

The total is214 code bytes, before any linker alignment effects. They cannot
contribute to original executable equality. Removing their source definitions
also removes them from the strict /OPT:NOREF production link; retention policy
and comparison rules are not weakened to discard inconvenient functions.

The complete-unit trial in build/renderer-bridges-retirement-trial/ removes only
these eight COMDATs. Every surviving renderer function's complete bytes/references
remain identical. All1087 surviving functions across119 owners, non-code/COMMON
material, every original range and all698 matches must remain intact in full
completion and the normal actual-index gate. No original inventory row is deleted.
There is no added code/helper, guessed address, instruction blob, padding, source
unit split or relaxed comparator. Types, public headers and every sizeof/offsetof
assertion remain. Native interface comments and SQLite ABI notes replace stale
references to temporary bridges; historical append-only notes/runs remain intact.

## Verification and limits

Fresh focused comparisons cover all41 original renderer functions. Full completion
must preserve698 matches/386 differences/zero blockers and168298 matched bytes,
with no new original-function match claimed. It updates SQLite/both dashboards
from genuine reports. Tests, fidelity/export/audits, exact surviving code/data/
reference preservation and actual-index rebuilds are required.

Strict linking must prove all1087 current complete source functions and114 imports,
with no unresolved or duplicate symbol. All663 zero-region labels,1634848 backing
bytes and432-byte/17-view initialized renderer state remain unchanged. Complete
numeric producers/support bundles are fresh; producer objects are not linked twice.
Native validation uses actual source closure and authenticated original diagnostic
input under the documented loader adaptation from the triangle evidence. It
compares full frame, all six8408-byte workspaces, whole zero backing, initialized
state, GPR/flags and observed faults; no rendering callee or source bridge is
substituted. Paired execution uses actual complete matched source functions.
Historical tests of retired bridge APIs remain historical, not current consumers.

This removes provably extraneous linked source code; it does not establish final
section ordering/absolute layout, complete game acceptance, two clean identical
builds or exact executable equality. Different and unreviewed code remains open.
