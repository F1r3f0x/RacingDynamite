# Windows LISA opcode21 batch emitter

For the current [pure C review and limits](../ports/lisa-op21-batch.md), see the behavioral contract.
The reconstruction and native matching notes below are historical.

Owner: `lisa`, complete production `decomp/src/lisa3d.c`.
Affected body: RVA4D550 (1617 original bytes). Selector RVA4B480 and dispatcher
RVA4C1F0 are inspected, unchanged callers. Original source filename unknown.

Evidence is authenticated Windows IGN_WIN.EXE, SHA256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Identity-first Ghidra inspection, original instructions, callers and individual
scratch reads/xrefs are retained in `build/lisa-reset-emitter-ghidra-next.json`
and `build/lisa-op21-batch-raw-next.json`. Scope is source reconstruction and
address recovery; the function remains unfinished until strict matching passes.

The default slot21 leaf consumes 44-byte opcode21 input records. It emits opcode17
36-byte affine packets or opcode20 68-byte perspective packets. Reset state1
selects mip offsets -5/-4/-3 using wrapped screen/UV area comparisons; all other
reset values select -5. Perspective requires camera+58 nonzero, depth<=720 and
signed material<100,200,300..302. Depth<=480 retains vertex depths;481..720 blends
toward signed z-sum/3 with a binary32 coefficient. The existing private ST0 `_ftol`
interface requires hardware FILD/FMUL and original binary32 spill instructions,
as in the already reconstructed scene emitter. No copied instruction bytes.

Depth buckets subtract80 plus84(material210) or92(other material>=100), then
clamp0..5999. Next low opcode byte is inspected before count; continue only when
it is21 and remaining>=3, decrementing only on continuation. Bounds-rejected
runs skip the first-vertex shortcut. Ordered scratch, packet and bucket stores
are retained. Fourteen new DWORD cells are bound only from absolute operands in
the original complete function, retaining existing canonical shared storage.
Scoped global optimization disabling preserves volatile access order with the
pinned compiler; this is a compiler workaround, not a historical flag claim.

The explicit new correspondence/storage ledger (each4 bytes, initially zero):

| Source suffix (`g_lisaOp21Batch`) | Original VA |
| --- | --- |
| CachedVertices | 004CDC3C |
| SecondVertexWord | 0050DD9C |
| ThirdVertexWord | 004CDC88 |
| BoundScratch | 004CDC4C |
| FirstVertexWord | 004CDD10 |
| BoundOrArea | 0050DDCC |
| Depth | 004CDC44 |
| ScreenArea | 0050DD84 |
| UvOrSelectedMip | 0050DDAC |
| Material | 004CDC98 |
| ActivePacket | 0050DDF0 |
| MeanDepth | 0050DD64 |
| DepthBlend | 0050DDE8 |
| ThirdDepth | 0050DD20 |

The initial C body compiled to 3,342 bytes against 1,617 in the original.
That full-unit build checked the existing functions, storage and common symbols
against commit `7bc8975`.

Fresh component execution retained with the focus manifest as
`lisa-op21-paired.json` covers1492 cases/2325 polygons:984 emitted,1341 rejected;
mips[-5,-4,-3]=619/3/362; affine820/perspective164; direct-depth121/blended43.
All1492 ordered input-read and output-write traces agree, including scratch.
The real original `_ftol` executes in the reference and the real compiled source
helper in the candidate:129 calls each, no callee models or original-code fallback.
An independent wrapped-integer/packet/bucket oracle checks all128KB fixture bytes,
saved registers, stack, polygon cursor and remaining count. The depth oracle uses
exact rational products of binary32 coefficients and signed truncation. Cases
include camera on/off, material and depth thresholds, all reset classifications,
negative/zero/exhausted counts, rejected runs, overflow and wrapped vertex indices.
This is component execution with disjoint canonical fixtures, not native rendering,
arbitrary alias/concurrency validation, original layout or executable equality.

Full workflow completion, the163-test suite, fidelity/DB/export checks and the
actual-index commit gate are required for this batch. The database and dashboards
record the real differing result, preserving every previous match. A fresh
production-link diagnostic must resolve this definition; the other unresolved
functions and perspective-row range blocker remain unfinished.

## Complete native body and frame

The identity-first Ghidra read agrees with all 1,617 bytes of the
authenticated original. The selector publishes this entry to slot 21 at
VA `0x44B4ED`. The dispatcher calls the selected slot through
`0x49C8E0` at VA `0x44C27E`.

The complete register and x87 schedule preserves the distinct slot 21
scratch stores, depth blend, packet and bucket order, and the counter
publication before the common return. It uses the authenticated
binary32 factor at VA `0x47AEA0` and the original private x87 conversion
entry. Under the pinned compiler, the entire COMDAT and its verified
references agree with the original.

The original FPO row specifies thirteen local DWORDs, zero argument
words, a 19-byte prologue and four saved registers. The production
frame recipe verifies the native code, the original record and the
compiler's empty frame fields. The existing COFF debug contribution
carries the recovered fields at the linked RVA.
