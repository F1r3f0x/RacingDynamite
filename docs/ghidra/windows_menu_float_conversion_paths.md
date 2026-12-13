# Direct menu floating-point conversion paths

Owner: `menu`, complete production `decomp/src/menu.c`. Affected roots are
Menu_DrawPageFrame, RVA `0x9FB0`, and Menu_DrawPageBackground, RVA `0xB820`.
Both remain different. The unchanged conversion callee belongs to
`crt_float_to_integer`, RVA `0x6950C`; its complete 39-byte match is preserved.

## Original instructions and conversion behavior

The identity-first Ghidra inspections described in
[the menu data evidence](windows_menu_remaining_correspondences.md) read the
complete 6127/2481-byte roots, their callers and their actual numeric operands.
The additional identity-first session at `/tmp/ignition-menu-ftol-evidence.json`
reads all 39 bytes at `0x46950C` and its incoming references. The bytes agree
independently with the authenticated PE; the helper SHA256 is
`d0a2aca68648a0ae9d5cbfae1b276d4a64d4f797fc0c60f28b64096cdfa3148c`.
The Ghidra function-manager limitation for the frame root does not alter its
complete FPO extent or the comparisons.

The original background credit calculation subtracts 1080 from the timer,
calls `_ftol` at `0x40BABB`, takes EAX and performs signed division by 168.
The original frame also calls `_ftol` directly; its fifteen static call
instructions are at `0x40A512`, `0x40ABC8`, `0x40AC17`, `0x40AC4F`,
`0x40AC7B`, `0x40ACB3`, `0x40ACDF`, `0x40AD5F`, `0x40AD97`,
`0x40ADC7`, `0x40AE0F`, `0x40AE47`, `0x40AEBC`, `0x40AEF5`,
and `0x40AF2E`. These paths have no source-style comparisons against signed64
range endpoints followed by a manual zero result.

The pinned conversion ABI consumes ST(0) and returns signed64 in EDX:EAX.
Its waiting control-word capture exposes pending x87 exceptions, sets rounding
toward zero, performs FISTP, then restores the saved control word. A masked
invalid conversion produces integer indefinite, whose low DWORD is zero.
Unmasked invalid or pending exceptions still take their hardware paths;
substituting a conditional zero can bypass those paths. The existing handwritten
helper and its frame assertions are unchanged. Its hardware/assembler rationale
remains in [the helper evidence](windows_ftol_processor_matching.md).

This batch removes the three source range guards: FRAME_FTOL's guard, the frame
credit guard and the background credit guard. The existing sequence
`(int32_t)(uint32_t)(int64_t)` retains the low DWORD produced by the pinned
compiler's real `_ftol` call. This is a verified VC4.2 lowering and ABI choice;
it is not a claim about portable C behavior for out-of-range floating casts.

## Complete-owner trials and private names

All trials compile the complete menu translation unit with pinned CL10.20.6166
and the current matching flags. `build/menu-ftol-guard-trials/results.json`
records the macro-only, full-frame and full-frame-plus-background trials.
The adopted trial changes only these two of the owner's 114 complete bodies
and their relocation references. Frame extent changes from 6410 to 5863 bytes
against 6127 original; background changes from 2001 to 1953 against 2481.
Extent proximity is not a match criterion. Both comparisons still fail.

The source retains thirteen frame and one background static `_ftol` calls.
The original has fifteen and one. The frame control flow and call scheduling
remain unfinished; this batch does not claim call-count equality.
Removal of the unused signed64 endpoint literals reduces the pointer-free
readonly contribution from 560 to 544 bytes. No data or instruction byte from
the original is copied into a producer.

Compiler-generated names change for sixteen already evidenced numeric cells.
Each new name is qualified from its complete binary64 definition, actual m64
frame uses and the original numeric cell. Old names remain historical bindings.

| New name | Previous name | Original VA |
| --- | --- | --- |
| `$T28511` | `$T28541` | `0x4791C8` |
| `$T28512` | `$T28542` | `0x4791D0` |
| `$T28514` | `$T28544` | `0x4791D8` |
| `$T28516` | `$T28546` | `0x4791F0` |
| `$T28521` | `$T28551` | `0x479208` |
| `$T28523` | `$T28553` | `0x479210` |
| `$T28522` | `$T28552` | `0x4791F8` |
| `$T28518` | `$T28548` | `0x479218` |
| `$T28526` | `$T28556` | `0x479220` |
| `$T28527` | `$T28557` | `0x479228` |
| `$T28528` | `$T28558` | `0x479230` |
| `$T28529` | `$T28559` | `0x479258` |
| `$T28530` | `$T28560` | `0x479260` |
| `$T28533` | `$T28563` | `0x479238` |
| `$T28534` | `$T28564` | `0x479240` |
| `$T28520` | `$T28550` | `0x479248` |

Fresh source and production-link proofs are retained under
`build/menu-ftol-paths/`. They check all 125 complete owners, all 1153 other
code bodies and references, the matched helper, the new numeric identities,
actual helper calls and linked numeric operands. The readonly contribution
is checked using independent public wave/tick coefficient anchors.
Workflow completion, all tests, audits, export checking and the actual-index
gate remain required.

## Explicit remaining limitations

Four current private names still lack a unique native correspondence:
`$T28416` (1080) is pooled across key/frame/background but the original uses
three distinct cells; `$T28417` (1278) is pooled across key/frame against two
native cells. `$T28517` and `$T28519` are folded source-only compound factors.
The removed signed64 endpoint names `$T28482`/`$T28483` no longer occur.

An additional known binding needs source separation: `$T28082` is zero shared
with the protected notification routine at native `0x479140`, whereas the
frame's two native zero comparisons use `0x4791B8`. Its valid notification
binding is preserved. No contextual address override is introduced to hide
that difference. The unrelated public sign-zero cell at `0x479398` is not a
replacement for either address. An absence-of-unmapped-names audit cannot
establish correctness of all previously known operands in differing routines.

The language caption remains readonly in source but writable in the original,
as documented by the previous complete-owner storage trials. Original data
placement, frame/background code, game execution and exact executable equality
remain unfinished. No comparison, extent, assertion or established match is
weakened by this batch.
