# Windows sprite x87 recovery

Owner: `graphics_sprite`; RVA `0x571b0`, complete original145-byte
`Gfx_DrawSpriteNative`, existing complete `decomp/src/graphics_sprite.c`.
Shared header: `decomp/include/geputget.h`; remove the GNU-only conversion
macro after replacing its sole consumer. No layout assertions or ABI change.
Target SHA-256: `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.

## Original instructions and callers

Read-only project-local Ghidra identity/function/decompile/disassembly/xref
queries are retained in `build/graphics-sprite-x87-ghidra.json`. Undefined
Ghidra functions do not supersede the authenticated FPO145-byte extent.
Full original and previous493-byte COFF disassembly is retained in
`build/graphics-sprite-x87-before.txt`. The existing backend evidence documents
three-pointer cdecl dispatch RVA56d20, its53 direct callers, backend installation
at456ea6, and the transformed menu call at40b809. This batch also inspects the
authenticated instructions at those call/installer boundaries directly.

Original4571d9 loads the binary32 scale,4571db multiplies binary32
65536.0 from47aed8, and4571e1 calls46950c (`_ftol`). It retains only EAX
and reloads it with signed FILD. Angle is read once as binary32 at4571e6.
FLD ST(1), FCOS, FMUL ST(1), CALL `_ftol` preserve angle and integer scale
beneath the first conversion.4571fc publishes cosine before FXCH ST(1),
FSIN, FMULP ST(1), CALL `_ftol`. Sine is published twice, then the coefficient
pointer, then the saved cosine. The two positive sine entries are intentional.
Null transform leaves coefficient storage unchanged and clears the request's
coefficient pointer. Both paths publish the active request and call457370.

## Source and documented assembly exception

VC4.2 accepts the prior undeclared GNU builtin names as implicit external
integer-returning C calls. These are neither original callees nor valid
trigonometric implementations. The old macro also adds comparisons/modulo
operations that alter x87 status, exception order and precision.

The first conversion now uses a C float multiply and signed64 cast followed by
low32 extraction. Actual pinned COFF confirms FLD DWORD, FMUL DWORD, CALL
`__ftol` with no binary32/64 spill. The existing complete production `_ftol`
unit supplies its private ST(0)-input/EDX:EAX-result ABI. Minimal inline assembly
expresses the live x87 angle/scale stack, separate FCOS/FSIN instructions and
private calls. Ordinary pointer/return control flow remains C. The first cosine
publication stays inside the assembly block to preserve partial state if the
later sine conversion traps. No invented helper, range-reducing math library,
FSINCOS, raw instruction directive or original instruction copy is used.

Caller precision/rounding and `_ftol`'s saved/restored control word apply;
masked invalid converts to signed64 indefinite, with low32 zero. FCOS/FSIN
out-of-range operand retention and C2 status follow the hardware instructions.
Lower x87 stack entries remain below all temporary operands. These semantics
follow the inspected instructions; this batch does not claim new native
execution of the complete publisher/submission/rasterizer closure.

## Correspondence and checks

Compiler constant `$T932` is the complete immutable binary32 value65536.0:
bytes `00 00 80 47`, extent4, no relocations. Original4571db's absolute FMUL
operand and47aed8's authenticated bytes establish its correspondence. Audit
all fresh production objects for unique ownership/use of that compiler label;
never infer the address from neighboring constants. Original request12 bytes
are file-backed zero; coefficient16 and active-pointer4 bytes are loader zero.

Focused compilation uses the complete sprite and `_ftol` translation units.
The publisher becomes164 bytes versus original145, previously493; frame/local
and integer register allocation remain different. The full code region is
compared without trimming, masking arbitrary bytes or changing its extent.
Full workflow completion, HEAD match preservation, tests, fidelity/provenance
and export audits remain required. Relocation-aware function results are
separate from executable equality; production link/layout remain incomplete.

Focused report: `build/matching/7f412d2f1e9d4b1e8d9665fa57cb33a0/comparison.json`;
focused structural/data/caller audit: the adjacent `sprite-x87-audit.json`.
The audit checks all ten original/source x87 operations and their widths,
three private calls, unchanged complete conversion helper code/references,
all32 owned zero bytes and four immutable constant bytes. It is supplemental
instruction/data evidence and does not relax the complete-function comparison.
Fresh full-build and actual-index copies are audited again before committing.

## Complete publisher follow-up after40b7e0b

The current baseline has596 relocation-aware matches; the publisher remains the
same original145-byte extent. Fresh identity-first read-only originals, data,
xref and caller windows are retained in build/sprite-publisher-state-ghidra.json
and build/sprite-publisher-dependencies-ghidra.json. They authenticate the entire
publisher145, real private converter39 and submission167-byte bodies. The three
private calls still target46950C; submission still targets457370. Installer
456EA6 is a function-address publication, not a direct call. Prior documented
public dispatch/caller evidence above remains historical context.

Three previously missing state correspondences are now explicit: request12 at
4BA708, coefficients16 at50EC10 and active-pointer4 at50EBFC. The request is
file-backed zero; the latter two are PE loader-zero storage. The real submission,
list and packet consumers already reference the same source active-pointer owner.
No second request/coefficients/pointer definition, new allocation or inferred
surrounding capacity is introduced. Original publisher stores and submission
member reads corroborate the typed request layout.

The old sole-owned readonly $T932 becomes named const float
 g_nativeSpriteFixedScale=65536.0f at the same47AED8 operand address. Its entire
four bytes, flags and zero relocation count are preserved. The old private
binding is retired only after scanning every fresh production object for any
other definition/reference. This is a semantic constant rename, without extra
data or a second scale cell. All other bindings and100 other runtime units stay
unchanged; original final data/section placement is not claimed.

Four fresh complete-unit C/local forms are retained under
build/sprite-publisher-candidates: the existing mixed producer164 bytes, moving
sine publication into its assembly block155, reusing the scale local164, and
combining both155. All differ from145 and are rejected. The complete exception
uses five grouped layout assertions for actual16-byte entry arguments,24-byte
borrowed frame,12-byte request,16-byte coefficients and8-byte transform. Real
offsetof/sizeof enum operands define stack/transform accesses; no dummy local,
extra storage, source split, compiler override, padding or copied instruction
payload is used.

The rejected typed-member-in-address assembly form emitted152 bytes and wrong
self-code relocations instead of the ESI-indexed transform loads. Strict whole
comparison rejected it. Its original source/object/log and result are retained
under build/sprite-publisher-native-candidates/native.* and
type-member-result.json. The accepted enum-native producer is a complete145-byte
match with real symbolic relocations. Frame load/publication order now agrees:
position/handle are read before SUB ESP,4; request position/coefficient clear
precede PUSH ESI; handle publication and transform capture follow; angle is read
before storing the integer scale scratch; cosine publishes before sine work;
active request publishes before the real submission call. All original quirks,
private x87 live values, exceptional ordering and unconditional return1 remain.

Fresh paired execution compares complete publisher and real converter objects
with original code, full GPR/EIP/flags, ordered memory/faults, stack and x87
register/environment state. Submission is an explicit snapshot/mutation model;
no production helper is substituted, and this does not execute the real
submission/rasterizer/game closure. Finite/null-transform publication and selected
exact zero-angle numeric cases have independent raw-layout/math oracles. Float
exception/memory/alias fixtures retain concrete outcomes and do not establish
exhaustive real-CPU transcendental accuracy or native graphics/game behavior.
Full workflow,171 tests, data/ownership/history/fidelity/export audits and the
fresh actual-index gate protect all prior matches. Exact executable linking,
layout, native acceptance and whole-file equality remain unfinished.

The selected emulator produced no processor traps for the explicit unmasked/
pending-x87 fixtures in this run. Those cases compare emulated states only;
they do not verify real unmasked x87 trap delivery or its native exception frame.
This limitation does not relax the strict complete145/39-byte code comparisons.

The [reviewed complete C draw owner](../ports/graphics-sprite-draw.md) uses compiler intrinsics for cosine/sine and the authenticated signed-64 conversion helper. Scoped coefficient/ordering comparisons and the real installed native dispatch supersede the former source-frame and hand-written x87 exception for this function. Masked floating exception flags and valid incoming stack depths are checked; unmasked trap recovery and exhaustive rendered transforms remain excluded.
