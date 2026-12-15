# Native triangle gradient setup

Renderer owner; baseline c39fb8f has688 relocation-aware function matches,
396 differences and zero blocked comparisons. Original RVA24EA80+380 is
Gfx_ComputeTriangleGradients, with unchanged range/fingerprint. Target SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Identity-first readonly Ghidra evidence is retained in
build/renderer-gradients-native-ghidra.json: complete code, shared input/output
span and four original triangle caller regions. Earlier arithmetic/interface
analysis in windows_triangle_gradients.md remains historical evidence; retired
behavioral receipts do not establish a current match.

## Original ABI and arithmetic

The original no-argument entry sets EBX to the shared vertex base and clobbers
EAX/EBX/EDX/flags, preserving ECX/ESI/EDI/EBP. A normal C no-argument value call
cannot expose that EBX result, real DIV/IDIV registers/flags or partial-fault
state. The baseline adapted C emits1212 bytes for380 original bytes. Symbolic
naked assembly restores the actual register and instruction schedule, using the
existing named vertex/scratch/gradient/correction objects. One real local cdecl
State bridge saves EBX for four still-unfinished C triangle callers. Its source
helper has no invented original RVA or extra original-function match.

The stored second height becomes1 when zero, but comparison still uses its
original captured value. Equal heights choose ratio7FFFFFFF; all other cases use
unsigned DIV(height01:0,stored height02), then SHR1. Products use the signed high
word after doubling deltas with32-bit wrapping. Interpolated-X minus delta-X is
clamped only for signed-2..2, via SAR2/OR1/SHL2, yielding-4 or+4. No area formula,
height safety guard or mathematical repair is substituted.

Each UV difference wraps before high=SAR16/low=SHL16 signed IDIV. U gradient and
all eight U correction words publish before V division. NEG of gradient INT_MIN
wraps before SAR3, preserving the original negative step. The table stores are
unrolled with six real additions, retaining every intermediate flag/state point.
All earlier scratch/gradient/table stores remain if a later divide overflows.
Existing unused locals retain complete-unit declaration context without runtime
storage in the naked body. No copied instruction data, filler, range truncation,
new address, layout-assertion removal or comparator exception is introduced.

All headers, processor choices (including existing /G5 and getter size preference),
matching mappings, numeric backing and named types stay intact. Callers use the
explicit State interface; the original declaration is an address-only private
entry. Existing temporary source bridges remain distinct from original functions
and do not establish original executable layout.

## Complete-unit scope and bounded validation

The complete source/command/object trial is retained in
build/renderer-gradients-native-trial/. The full380-byte body and verified data
relocations match. Four C triangle parents change only their call to the State
bridge. One otherwise unchanged transformed-sprite preparer also changes under
pinned complete-unit code generation and remains different. Full completion and
material/reference preservation must protect every established match and all
other complete owners; no helper-only compilation is accepted.

/tmp/probe-renderer-gradients-native.py executes original and actual complete
source objects separately. All352 focused cases pass:189 returns,163 faults
(including161 divides),98/98 instruction starts and5236 stored words. It checks
instruction-start GPR/flags/physical-x87 state, stack/data, exact ordered valid
accesses plus fault events and an independent mutable-memory integer oracle.
Cases include original zero/equal/reversed heights, denominator boundaries,
full-word inputs, partial stores, INT_MIN correction steps and readonly/noaccess
global pages. Two external mutations after U-table publication prove live V-input
and denominator rereads; they are perturbations, not original callbacks or a
concurrency certificate. No source fallback or callee model is available.

/tmp/native-renderer-gradients.py links all119 complete code owners, two numeric
data producers, three code-free metadata objects and eight original import
libraries with pinned LINK/NODEFAULTLIB. It exercises the actual private kernel
and State bridge against independent C word/signed64/unsigned64 arithmetic using
real separately audited integer runtime helpers. Separate fault runs check all
three divide sites, global-page read/write faults and nested State-to-kernel
partial stores/return stack. Observer controls occupy their own initialized data
section so page guards cannot substitute a fixture fault for a production fault.
Predicted faults skipped by the normal-return run remain explicitly separate.

Completion and the normal actual-index staged gate must regenerate SQLite and
both dashboards from genuine full comparisons. Tests, fidelity/export/audit
checks, unchanged code/data/COMMON/header/range evidence and independent full
source-to-image validation of all1095 compiled functions/114 imports are required.
The native observer's six unrelated private-operand audit blockers remain separate
from the production COFF-companion proof. Expected totals are689 relocation-aware
matches,395 differences,zero blockers and160009 unique matched bytes. Full triangle
execution, original absolute layout, native game acceptance, two clean identical
builds and exact executable equality remain unfinished.

Measured sibling effect: Gfx_PrepareTransformedSprite RVA68C70 emits1453 to1496 bytes. All six changed old tuples are renderer-owned; all118 other owners and1088 of1094 prior physical function/reference tuples must stay unchanged. One new State bridge brings the physical total to1095.

The [reviewed complete C gradient setup](../ports/renderer-texture-gradients.md) compares paired-word division, ordered publications and partial divide faults. Its native rasterizer fixture checks the gradient words and a drawn triangle.
