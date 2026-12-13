# Windows inverse-palette row/read lifetime refinement

## Historical C read-order refinement (current register update below)

Owner `math3d`, existing complete production `decomp/src/math3d.c`.
Affected RVA64B80, original122-byte extent; unchanged caller RVA63CD0.
Windows IGN_WIN.EXE SHA256:
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
No header, ABI, assertion, compiler flag, address correspondence or range changes.

Original instructions load both row pointers before the signed width guard,
then read green(src+1),red(src),advance source by3,read blue(source-1),lookup
and store one palette index. The retained C gives both row cursors row scope,
loads green before red, and expresses the blue load after source advancement.
This emits122 bytes instead of123 and restores original ordered input reads.
The complete extent now compares, revealing32 instruction/operand differences,
beginning at18h (source/destination register assignments and inner scheduling).
This remains a differing function, not a relocation-aware match or exact image.

Identity-first Ghidra inspection is retained in
`build/quantize-operands-ghidra-next.json`. Its500-instruction caller display is
partial; the separate identity-first `build/quantize-operands-raw-next.json`
contains authenticated complete122/3760-byte callee/caller ranges and full xrefs.
Original bytes and all direct call contexts are independently decoded in the batch
audit. The old source reads red before green. At a protected source boundary,
the retained source now faults first on the original green-byte address.
Fault scratch registers/flags and arbitrary exception context remain unproven.

Forty-two full-unit compiler experiments cover row lifetimes, channel widths,
volatile reads, expression placement, definition order and CPU settings. None
adds a match. Moving before the vector unit or selecting/G5 regresses established
vector matches and is rejected. Production flags and definition order stay intact.
The other17 math bodies, relocations and all immutable/writable data are audited
against commit3a7c517, including unchanged private `$T642` operand identity/data.
All12 established vector matches must remain current. No byte patches, assembly
rewrite, padding, truncation or manufactured regions are introduced.

Fresh paired component execution uses real complete original, retained and HEAD
baseline code. Receipt `quantize-operands-paired.json` accompanies the focus build.
513 fixtures cover39216 pixels and all32768 inverse-palette indices. All513
original/retained ordered read/write traces agree with an independent live-byte
oracle for the full256KB fixture. The old source has193 differing read traces.
Cases cover signed width/height guards, stride direction/zero/overlap, destination
aliasing source and mutable lookup data, low channel bits and guarded boundaries.
Saved registers, stack and FPU state are checked. Five paired memory faults agree
on access/address/width; no callee models or original-code fallback are used.
This bounded component proof does not establish arbitrary asynchronous behavior,
volatile scratch-register/flag equality or instruction equality.

Native complete-unit validation under Wine uses the pinned compiler and LINK,
actual current math3d and float-to-integer objects, real kernel32 imports and
/NODEFAULTLIB. There are594 cases:99 fixtures under six x87 controls, independent
live alias oracle, full64KB outputs and unchanged FP status/tags. Receipt:
`build/quantize-native/506a983aecb049d7ba56d01983155207/result.json`.
The fixture-only fltused datum is unreferenced; it replaces no production runtime
or storage. No service models, helper replacements or original instruction bytes
enter the native executable. Native whole-game rendering remains unverified.

Workflow completion,163 tests, fidelity/DB/export checks, production-link diagnostic
and actual-index rebuild gate are required. The database and both dashboards must
retain the real differing result and every established match. Complete link,
original executable layout, two clean identical builds and native game acceptance
remain unfinished.


## Current complete122-byte register reconstruction

Fresh identity-first read-only evidence is `build/quantize-register-ghidra.json`
and its log. It authenticates the Windows SHA256 above, all48 instructions in the
complete122-byte extent and the sole recorded call at4647FB, with72 surrounding
caller bytes. No caller/source pipeline body is replaced. The prior current C
object from commit0d4b500 still has32 operand differences after the successful
read-order refinement. Historical failed C trials remain diagnostics, not reused
component-success receipts.

The documented byte-scratch/register exception retains the public seven-argument
cdecl interface, signed gates and green/red/blue/lookup/store ordering. Native ESI
holds the source row, EAX the advanced destination and EBP the live palette base;
CL/DL/BL retain the observed masked channel lifetimes. It updates source and
destination argument slots after each row, even for nonpositive widths. No guard,
clamp, copied palette, source snapshot or deferred output publication is introduced.
The complete122-byte COMDAT matches without relocations, padding, byte directives,
truncation or added helper calls. A typed52-byte borrowed stack view describes the
four saved registers, row counter, return address and seven argument slots; all
sizes/offsets are asserted and no frame/backing object is allocated by that type.

Seventeen complete-unit frame/assertion candidates are retained under
`build/quantize-frame-candidates/`. The chosen grouping preserves all17 other
complete instruction bodies, including the established clear and vector matches.
A combined final assertion retains all remaining parameter-offset checks. Grouping
is a pinned-compiler stability constraint, not historical source attribution.
Private immutable labels in two unedited helpers change spelling by two; audits
bind every renamed symbol to the same section offset/data and unchanged operands.
No dummy local, emitted storage or modified compiler setting is used.

The existing65536.0f correspondence changes from dead `$T642` to actual `$T640`,
with the same VA47AEF8. Fresh identity-first
`build/quantize-register-coefficient-ghidra.json` authenticates the complete996-byte
original modulation function and four constant bytes. Its FMUL operands at464C32,
464C5E,464C79,464C94,464D98 and464DAE name47AEF8. The compiled private cell is readonly,
exactly four semantic bytes, has no relocations, retains its old source-section
offset and has a unique owner across all99 current objects. The old spelling is
absent, and no other address/profile/range definition changes. Modulation retains
its complete976-byte source body and remains different from996, not newly matched.

Fresh bounded execution uses the actual compiled quantizer and authenticated leaf
at its verified placement. Only each lane's complete122-byte body is installed;
no helper/service models or original-code fallback exist. All614 cases agree on
ordered CPU accesses, faults, full fixture data, stack, GPR/EFLAGS/EIP and physical
x87 state. There are29 faults,585 ordinary returns,549 independent live-byte buffer
and caller-cursor-slot oracles,332 no-pixel-access oracles and39720 tested pixels.
All32768 palette indices are covered. Fixtures include low channel bits, mutable
source/destination/table aliases, signed gates/strides, partial and readonly faults,
readonly argument updates, stack-overlapping output, flags and six x87 controls
with four physical stack depths. The guard/stack-overlap fixtures are direct paired
checks; ordinary fixtures have independent live-byte and argument-slot oracles.
Eight actual prior-C fault-register witnesses retain the previous body/object hash.
Each new receipt binds the current manifest/object/probe. This is component proof,
not native full-lightmap/game acceptance or executable linking/layout equality.

Full and actual-index audits preserve all510 established matches,98 other runtime
units,17 other math instruction bodies, exact source data/COMMON and headers. Only
the five private immutable spellings change in references; their bytes/offsets and
verified correspondence are retained. The database and both dashboards are exported
together. This leaf adds122 matched code bytes. The existing region blocker,
differing lighting dependencies, eleven unresolved production-link symbols and
original executable layout/equality remain unfinished.
