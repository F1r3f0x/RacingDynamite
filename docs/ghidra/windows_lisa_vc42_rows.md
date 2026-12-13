# Windows LISA perspective rows: VC4.2 compilation recovery

Owner `lisa`; complete production TU `decomp/src/lisa3d.c`. The source edit
affects `Lisa_DrawPerspectiveRows`, RVA `0x537dc`, and the shared provisional
precision requirement. All 89 reconstructed LISA functions were declared for
the compilation/reference batch. No original code ranges, hashes, structure
layout assertions or comparison rules were removed or weakened.

The authenticated Windows target SHA-256 is
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
The existing row extent remains two complete ranges: RVA `0x537dc` +1111 bytes
and RVA `0x53cc8` +2174 bytes, 3285 bytes total. Its existing range-aware hash is
`0498a61cacd451b28f9c34830bf07d3a8b03283dde976cd7bf4b2a83c8bf378f`.
The independent initializer in the intervening 149-byte gap is excluded.

The separate project-local Ghidra session called `get_program_info` before row
and phase inspection. Authenticated PE disassembly independently establishes
the two row ranges and actual calls at `0045157b` and `004516d9` in the phase
routine. These calls and their existing typed C integration remain in place.

## Original control and arithmetic

Entry uses `WAIT; FNINIT; FNSTCW saved`, clears precision bits 8/9 into the
second word, then `FLDCW precision`. Opaque row completion uses `WAIT; FNINIT;
FLDCW precision; WAIT`; composited completion restores the saved word instead.
Final exit uses `WAIT; FNINIT; FLDCW saved; WAIT`. The original entry selects
PC24, composited rows restore PC64, and final exit restores CW037F after reset.
The source now names these raw operations. The obsolete CRT reset/control
proxy and GNU rounding macro are gone; the emitted row has no helper calls.
This avoids the former proxy's additional CRT/SSE bookkeeping effects.

The former provisional C `long double` temporaries are replaced by named x87
math blocks around the existing C integer control flow and samplers. Row edge
interpolation, depth ratios, reciprocal parameters, U/V/depth conversion and
fraction progression retain the observed load, `FXCH`, arithmetic, `FISTP m32`
and `FSTP m32` operations. Conversion uses the active original rounding mode,
not a C truncation/range-check helper. The original scratch publications remain.

The block sampler retains position, span, scale, U/V deltas and rounding bias
on the x87 stack across C integer loops. Opaque parameter calculation is
interleaved with samples 0/1; U-bias arithmetic occurs around samples 8/9,
V-bias arithmetic around 10/11, and the second scratch store follows the
next-U read around sample 14. In the composited loop the corresponding
operations retain their separate pair positions: parameter completion at
pair 4/5, duplicated value at 8/9, U multiply at 10/11, U bias/store at 12/13,
and V multiply/bias at 14/15 before its delayed scratch store. Integer sample,
lookup and output operations remain typed C. This is not a new runtime proof
of arbitrary aliases, fault machine state or unmasked-trap timing.

Opaque full-block tails keep the original magic-bias `FADD`/binary32-store
path; composited tails use signed `FISTP`. Short rows retain their distinct
reciprocal interpolation and DWORD prefetch, and the composited short path
performs both otherwise-unused final `FSTP` publications. Row reset empties
the retained stack as in the original. No whole-function assembly substitute,
prologue or original instruction-byte blob is used.

## Operand layout and address evidence

The named `Lisa_PerspectiveExtendedPrecision` assertion remains. Its former
requirement for an 80-bit *C temporary representation* no longer applies:
there are no C extended temporaries. It now checks the actual memory operand
formats (`sizeof(float)==4 && sizeof(double)==8`); extended intermediates live
in x87 registers. All existing structure/offset assertions remain, with 37
additional checks for direct assembly member offsets. The unused scene
conversion macro and unused CRT control declarations were also removed.

`matching.json` binds these symbols to original addresses. Each binding has a
direct original operand or immediate base; interior fields use checked types.
Addresses below are VAs. These are relocation-aware correspondences, not a
claim that production linking already places these globals correctly.

| Source symbol (without leading COFF underscore) | Original VA | First direct evidence VA |
| --- | --- | --- |
| `g_lisaSavedControlWord` | `004b6334` | `004537e0` |
| `g_lisaPrecisionControlWord` | `004b6336` | `004537f0` |
| `g_lisaPerspectiveLongEdgeScale` | `004b6364` | `004539d1` |
| `g_lisaPerspectiveShortY` | `004b6368` | `004537fc` |
| `g_lisaPerspectiveShortFraction` | `004b636c` | `00453947` |
| `g_lisaPerspectiveUpperEdgeScale` | `004b6370` | `004539e3` |
| `g_lisaPerspectiveScratch` | `004b6328` | `00453941` |
| `g_lisaPerspectiveRoundingBias` | `004b6330` | `00453cf3` |
| `g_lisaPerspectiveScale` | `004b6318` | `00453d17` |
| `g_lisaPerspectiveBlockRemainder` | `004b6310` | `00453d81` |
| `g_lisaPerspectiveBlocks` | `004b6314` | `00453d42` |
| `g_lisaPerspectiveNextPackedUv` | `004b631c` | `00453db3` |
| `g_lisaPerspectiveRowWork` | `004b63e4` | `00453995` |
| `g_lisaPerspectiveRowProgress` | `004b634c` | `00453d3c` |
| `g_lisaPerspectiveGradientWork` | `004b6390` | `00453853` |
| `g_lisaPerspectiveCurrentVertex` | `004b63d0` | `00453863` |
| `g_lisaPerspectiveShortEdge` | `004b6374` | `0045386b` |
| `g_lisaPerspectiveStartUv` | `004b6320` | `0045392d` |
| `g_lisaPerspectiveBaseUv` | `004b6388` | `00453a8e` |
| `g_lisaPerspectiveTextureContext` | `004b63c4` | `00453bf4` |
| `g_lisaPerspectiveReciprocals` | `004b6448` | `00453f42` |

For the reciprocal table, `MOV EBX,004b6448` precedes indexed float loads;
the existing 17-float table and its independent initializer corroborate its
base. This source uses an equivalent indexed memory operand with EAX as index.

## Validation and remaining limits

The pinned VC4.2 compiler now compiles the complete LISA TU. Its three existing
prototype warnings remain. Final emitted-row inspection reports one isolated
2835-byte COMDAT, 240 relocations, 201 FP/status instructions and no helper
calls. An operand audit checks 104 emitted FP memory operands and 84 register
operands against observed original widths, addresses and operations; six
indexed reciprocal operands use the verified table base. This audit does not
establish path equivalence, full function bytes, register allocation or ABI.

The row comparison remains blocked: its two original regions have no valid
complete-COMDAT mapping. The single emitted 2835-byte region is not the two
original regions totaling 3285 bytes. Do not trim, split arbitrary instruction
prefixes, map the same COMDAT twice, or include the independent gap initializer.
The original private EBX/ESI/EDI clobber convention also remains under DEV-007;
the typed C calling interface is still ADAPTED. Historical row behavioral/native
receipts are not reused as byte evidence. Production linking, original layout,
two clean identical executable builds and native game acceptance remain open.


## Superseding native fragment reconstruction

The former single-COMDAT/private-clobber limitation is resolved by the two complete
source fragments described in [native row evidence](windows_lisa_perspective_native_matching.md).
The original1111/2174-byte ranges and excluded149-byte initializer remain unchanged.
This older document/its behavioral receipts remain historical; current comparison
and native claims require the fresh manifest-bound evidence in that follow-up.
