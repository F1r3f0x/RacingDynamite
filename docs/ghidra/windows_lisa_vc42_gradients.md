# Windows LISA perspective gradients: guarded VC4.2 recovery

Owner `lisa`; complete production TU `decomp/src/lisa3d.c`. Scope:
`Lisa_InitPerspectiveGradients`, RVA `0x50f90`, 847 bytes at VA
`00450f90..004512de`, authenticated code SHA-256
`6ac0f7dcc83bb64e445d026730e6c2321cd3d1a85d33e944395effba7fc21b0c`.
Target Windows PE SHA-256:
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
No extents, hashes, ownership, layout assertions or existing ABI deviation were
changed. `DEV-007` and `ADAPTED` remain; source progress is not a match claim.

The separate project-local Ghidra session reported the authenticated target
identity with `get_program_info`. Its function disassembly/xref calls for both
`00450f90` and wrapper `004516f0` failed because those function definitions are
absent. They do not establish instruction or caller evidence. Instead, direct
PE disassembly authenticates the complete tracked initializer extent and the
tracked 64-byte wrapper at `004516f0`. The wrapper calls sorter `004512e0`,
removes its stack argument, calls `00450f90` at `00451726`, then tail-jumps to
phase routine `00451470`. No guessed function address or new range is required.

## Recovered arithmetic boundaries

The initial `FILD` of signed depth0 and `FDIVR m32` of the existing unit scale
leave the extended reciprocal live across integer edge/delta setup. Only at
`00451075` is it rounded with `FSTP m64` into the reciprocal0 local. The C
wrapping arithmetic, signed comparisons of wrapped absolute lengths, and
shared delta publications remain intact.

At `004510f8..0045110e`, signed depth1 and unit are loaded separately. The
long-X zero publication lies between the unit load and `FDIV ST(1)`. Both
reciprocal1 and depth1 remain extended through the following integer setup.

The depth block at `00451165..004511fc` retains the observed `FILD`, `FXCH`,
multiply and store order. Long length spills with `FSTP m64`; upper length
spills with non-popping `FST m64` at `0045117b`. Lower length likewise uses
`FST m64` at `004511cf`, reusing the original reciprocal slot after its last
read. The source names these double locals separately without replacing
their live extended values. Wrapped depth-delta negations remain C integer
operations at their corresponding math boundaries. Binary32 depth-length
and depth-delta publications preserve their original order, including the
discarded original depth1 value at `004511e5`. The input Y reads still precede
the final lower-depth-delta store, as in the original.

Each conditional edge-slope block performs its observed signed `FILD` loads,
`FDIVR unit`, `FMUL ST(1),ST(0)`, multiply by the corresponding binary64 length,
`FXCH`, and two binary32 stores. The final `FLD upper_slope; FCOMP long_slope;
FNSTSW AX` retains the `AH & 41h` test for unordered/equal/less. The horizontal
upper-edge override remains the original integer branch.

Assembly references existing checked globals: gradient base VA `004b6390`,
lower-gradient base `0063b5d4`, long-edge scale `004b6364`, upper-edge scale
`004b6370`, sort-work base `0063b580`, and unit scale `0047aec0`. The unit is
the existing binary32 1.0 operand. New local assertions check every accessed
gradient/lower field plus the 20-byte vertex stride, depth offset 8, and
sort-work vertex-array offset 0. These bind the direct byte offsets used by
assembly; no prior assertion was removed.

This math/status assembly exception is justified by the original instructions:
VC4.2 C `long double` occupies eight bytes, so the earlier GNU-style volatile
temporary representation cannot preserve the extended reciprocal/depth stack
and deliberate binary64/binary32 rounding boundaries. There are no copied
instruction bytes, prologue, or whole-function assembly substitute. Integer
setup and branching remain typed C.

## Validation and unfinished work

The authenticated extent hash was checked directly from the target. An
independent mnemonic audit confirms the 69 explicit x87/status instructions
retain the original linear order. This audit is not an emitted-COFF comparison
and does not establish register allocation, instruction bytes, ABI, or runtime
acceptance. The historical behavioral/native evidence in
`windows_lisa_perspective_gradients.md` is not reused as a matching receipt.

Focused comparison builds the complete production TU with the pinned compiler.
It remains blocked by the unchanged precision assertion, alongside the three
pre-existing prototype warnings. Only `Lisa_DrawPerspectiveRows` still uses
the provisional extended C representation. Once recovered, inspect actual COFF
and address correspondences before claiming this initializer matches. Production
linking, original executable layout and executable equality remain unfinished.

## Complete native leaf and frame

The authenticated raw reads cover all 847 bytes and the 64-byte wrapper.
The wrapper still calls the initializer at `0x451726`. The symbolic
implementation restores the original register saves, 48-byte local frame,
ordered memory operations and x87 expressions. The complete compiler
contribution agrees after relocation resolution. The five unit-scale
operands address the binary32 value 1.0 at VA `0x47AEC0`. The existing
initialized compiler definition supplies that value.

The original FPO row describes twelve local DWORDs, no argument words,
a 32-byte prologue and four saved registers. EBP is available as scratch.
The pinned compiler emits a row with the full extent and zero frame fields
for the naked function. Completion and the staged gate require the complete
body match and authenticate both frame records. The production linker
supplies the recovered fields in the existing COFF debug contribution,
preserving its DIR32NB relocation. The PE debug-overlay check verifies the
result at the actual linked RVA.
