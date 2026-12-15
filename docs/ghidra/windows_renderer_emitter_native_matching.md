# Native triangle edge emitters

Owner renderer; baseline ef58c85 has679 relocation-aware function matches,
405 differences and zero blocked comparisons. The original complete bodies are
RVA24F1E0+51 (Gfx_EmitRawTriangleEdgeRecords) and24F220+70
(Gfx_EmitCorrectedTriangleEdgeRecords). Their extents and fingerprints are unchanged.
The target SHA256 is
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.

Identity-first readonly Ghidra inspection in
build/renderer-emitter-native-ghidra.json authenticates both complete bodies,
the ordinary/clipped caller regions and their shared correction/increment state.
The earlier instruction/data analysis remains in windows_edge_emitters.md;
its adapted C and retired validation results are historical evidence only.
The four existing typed C parents own RVAs24EC00,24EC40,24EFA0 and24F0C0.
Their original assembly callers load V/EAX, U/ESI, X/EDX, output/EBX and count/ECX
before direct calls, and consume the advanced output pointer afterward.

## Original ABI and assembly exception

Ordinary C value/cursor calls cannot expose the original live five-register
input/output contract, EDI/EBP clobbers, terminal DEC flags or partial-fault
register state. The baseline adapted kernels compile198/202 bytes for51/70
original bytes. Symbolic naked assembly restores the actual register interface,
using existing named typed fields and correction tables. No instruction payload,
byte directive, padding, guessed binding, new original range or comparison
exception is introduced. Existing local declarations retain the complete-unit
compiler declaration context without allocating runtime locals in naked bodies.

Both bodies always execute the first record, including zero and negative counts.
Raw decrements CX only and preserves ECX's upper half; corrected decrements ECX.
Signed JG consumes the actual DEC overflow flags: raw0x8000 and corrected INT_MIN
each emit one record. Raw0x7fff emits32767 records. No positive-count guard,
loop clamp, overlap snapshot or original bug fix is added.

Each record stores U before reading its live increment, then stores V before
reading its increment. It reads X's increment before storing X. Corrected U's
bucket correction is read before U's store; V's correction is read after U's
increment. All additions wrap as32-bit words. The physical renderer backing
established in ef58c85 preserves cross-field/table aliases and existing gaps.
Raw shifts texture accumulators16 bits; corrected uses the X-selected bucket
and shifts corrected texture values8 bits. X always uses arithmetic shift16.

Two new source-owned cdecl Cursor adapters retain the existing typed interface
for the four unfinished C parents. They capture every input before calling the
actual private body, publish all five returned cursor fields in their original
order and preserve C nonvolatile registers/stack. The cursor remains disjoint
from output, as in the prior adaptation. These adapters have no invented original
RVA, original-function count or native-original-caller claim. Five local offsetof
assertions supplement the unchanged20-byte cursor-size assertion; no existing
named type, dimension or layout assertion is removed. The shared header remains
byte-identical. Its historical pointer spelling is an address-only declaration
for the original cores; no ordinary C call uses it. New adapter declarations and
assertions stay local to renderer.c to preserve other owners’ C2 declaration
context. An initial shared-header trial regressed seven established matches and
was rejected by the full gate before any matching result was recorded.

## Complete compilation and bounded verification

The complete-TU trial is retained in build/renderer-emitter-native-trial/ with
source/header/object/command/log hashes. Both full bodies compare as relocation
matches,121 original bytes total. Four parents retain C statements apart from
calling the explicit cursor adapters. The final complete build preserves the
shared header byte for byte. Nine other already-differing C siblings acquire
these pinned C2 effects despite unchanged statements:

| Routine | RVA | Prior/current bytes |
|---|---|---|
| Gfx_RasterizeTexturedTriangle | 0x5ca50 | 2195/2196 |
| Gfx_RasterizeClippedTriangle | 0x5d170 | 1873/1872 |
| Gfx_RasterizeWorkspaceATriangle | 0x5d8a0 | 2189/2190 |
| Gfx_RasterizeWorkspaceAClippedTriangle | 0x5dfb0 | 1865/1865 |
| Gfx_PrepareTransformedSprite | 0x68c70 | 1417/1416 |
| Gfx_ComputeTriangleGradients | 0x24ea80 | 1201/1200 |
| Gfx_ClipAndSplitTriangleEdge | 0x24f270 | 3567/3618 |
| Gfx_ClampTriangleEdgeRightEndpoint | 0x24f489 | 268/267 |
| Gfx_InitializeTriangleEdgeSteps | 0x24f4d0 | 961/959 |

All fifteen affected old tuples are renderer-owned: two kernels, four callers
and nine compiler effects. All118 other complete owners and1072 of1087 old
physical function/reference tuples remain unchanged. Two new cursor adapters
bring the physical total to1089. Gfx_RasterizeSpritePacket at65BB5 changed only
in the rejected shared-header trial and is unchanged in the final build; DB
notes preserve the trial and append this correction. Scope/preflight includes
all observed effects. All679 prior matches, every original range, global
correspondence, numeric backing, COMMON definition and strict comparison rule
remain intact. The nine siblings remain different, without new whole-function
execution or equality claims.

The paired probe /tmp/probe-renderer-emitter-native.py binds actual complete
renderer objects and resolves only evidenced data relocations. Original and source
lanes execute separately without service models or original fallback. It checks
instruction-start GPR/flags/physical-x87 state, complete ordered data accesses,
stack/data, live state aliases and partial faults. An independent mutable-memory
oracle verifies writes, read order, output advances, accumulators and count rules.
The full121 original bytes and every instruction start remain in the comparison.

The native observer /tmp/native-renderer-emitter.py links all119 complete code
owners with the two complete numeric data producers, three code-free metadata
objects and eight real original import libraries using pinned LINK/NODEFAULTLIB.
It executes both actual private bodies and both real cursor adapters, including
all correction buckets, low/high count halves, signed-overflow cases, live
correction/increment aliases and separate partial-record access faults. A separate
C byte/word oracle checks complete backing and returned cursor/register values.
The production diagnostic must independently verify all1089 compiled functions,
including the two new adapters, through its strict COFF companion proof.
The observer's own audit leaves six unrelated private-operand functions blocked;
all four emitter/adapter bodies are verified. Its native456 cases execute329682
records,383396706 checks and1068 state-alias writes; six separate runs check
the exact partial-record access-fault instructions and operands.

Final full completion and the actual-index gate must preserve established matches,
append genuine matching evidence and regenerate SQLite and both dashboards.
Tests, fidelity, export/audit checks and source/data/reference preservation are
required. This batch expects681 relocation-aware matches,403 differences and
zero blockers,158148 matched code bytes; unmatched functions remain unfinished.
It does not certify the full triangle parents, arbitrary cursor/output aliases,
original absolute image layout, native game acceptance, two clean identical
builds or exact executable equality.

The [reviewed complete C emitters and builders](../ports/renderer-edge-builders.md) use an explicit private emission object, preserve the original decrement-overflow branch behavior and retain the public rasterizer boundary at all original call sites. Their behavioral contracts supersede the former register/byte-layout requirement for these six definitions.
