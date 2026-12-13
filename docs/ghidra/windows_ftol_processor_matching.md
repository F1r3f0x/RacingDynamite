# Windows CRT signed64 conversion frame

## Scope and original evidence

Owner `crt_float_to_integer`, `_ftol` RVA6950C, complete39-byte body at
VA0046950C..00469533. The existing source/header API retains its compiler-private
ST0 input, signed64 EDX:EAX output and ordinary RET. No original filename or
historical translation-unit boundary is inferred. No caller, shared header,
address correspondence, code extent, asset or unrelated function changes.

Authenticated Windows target SHA256:
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Identity-first read-only Ghidra evidence is in `build/ftol-function-ghidra.json`.
It establishes the complete body, including ADD ESP,-12 and LEAVE; subsequent
INT3 bytes are outside the authenticated extent and are not compared as code.

`build/ftol-all-callers-ghidra.json` pages the entire recorded1182-call xref
list and reads13 representative caller windows. A complete executable-section
E8/E9 target scan finds1185 candidates. The three additional calls are genuine
instruction boundaries in inventoried routines: VA00414E29,00429249,00429255.
Their authenticated windows are in `build/ftol-extra-callers-ghidra.json`.
The discrepancy is a limitation of the Ghidra xref database; no analysis database
changes are made. Raw candidates and recorded references are checked against
original instruction boundaries, not accepted merely because five bytes decode
as a call. Examples show floating inputs already in ST0 and consumers of EAX.

## Evidence-backed assembly exception

C cannot express an incoming live x87 register stack or the waiting-control-word
and FISTP fault timing of this compiler helper. The initial reconstruction already
used inline assembly for those hardware operations, while C generated the frame,
control-word OR and result loads. Its behavior was tested, but its41-byte body
remained different: SUB ESP,12 instead of ADD ESP,-12, and MOV ESP,EBP/POP EBP
instead of LEAVE. Prior evidence remains in
[the initial reconstruction record](windows_crt_ftol_matching.md).

Fresh complete-unit /G3,/G4,/G5,/GB trials all retain those41 bytes; historical
size/speed trials also failed to reproduce the frame. A naked mnemonic body with
ordinary O2 or only frame-pointer optimization disabled emits38 bytes because
VC4.2 removes its LEAVE. A scoped `#pragma optimize("", off)` retains the explicit
frame and all39 bytes. Reports are `build/ftol-processor-trials.json` and
`build/ftol-naked-trials.json`. No per-unit processor override is retained.

The hardware/ABI exception now owns the entire private frame in assembly, using
an asserted C layout: signed64 result at frame offset0, truncation word8, saved
word10, total12. Derived enum offsets bind EBP-relative operands to that layout.
No emitted-byte directives, opaque instruction arrays, copied binary payload,
padding, trimming, guessed mapping or comparison relaxation is used.

Algorithm: establish the EBP frame; wait and capture the control word; wait again;
set rounding bits0C00 without changing exception masks; load that truncation
control word; FISTP the signed64 result; restore the original control word; load
both result words; LEAVE and RET. Invalid masked conversions retain the hardware
integer-indefinite result. Unmasked exceptions retain their original timing and
partially installed control state. Lower x87 values remain live. No software
range/NaN substitute, successful service model or C conversion recursion is added.

## Fresh native validation

`build/ftol-frame-focus.json` binds a complete production unit whose entire
39-byte isolated COFF COMDAT has no relocations and agrees with the original.
The unique fresh native test directory is recorded in `build/ftol-native.path`;
its source, compile/link logs, result JSON and fault-location proof are retained.
The native executable links the actual full production object with pinned LINK,
real kernel32 imports and /NODEFAULTLIB. It has no substitute runtime helper,
added `_fltused` cell or original-code fallback. The complete compiled helper is
found exactly once in its executable section.

Independent Python integer arithmetic derives signed64 results and invalid/
inexact flags for3196 raw extended80 inputs: signs, zeros, fractions, normal and
subnormal/pseudo-denormal encodings, unsupported encodings, extrema, overflows,
NaNs/infinities and seeded random significands/exponents. All12 combinations of
three valid precision settings and four incoming rounding modes pass268464
assertions. Checks cover both result words, unchanged control word, invalid/
inexact status, TOP movement and preservation of a lower1.5 x87 stack value.

Three separate native unmasked executions pass: pending invalid faults at the
initial WAIT (offset6), conversion invalid and inexact faults at restoring FLDCW
(offset28). The latter expose the truncation control word, not a falsely claimed
completed restoration. The proof binds these exception addresses to the single
39-byte compiled helper. This is native execution under Wine, not complete game
acceptance or a native differential run of the original executable.

## Full-workflow boundary

The full queue and actual-index gate must preserve all491 established matches,
rebuild99 complete units and bind the resulting helper to the actual native-tested
code and non-debug runtime data. This routine can establish one additional39-byte
function match; differing/blocked functions remain unfinished. The Lisa perspective
code-region blocker, production link's17 unresolved definitions, non-code recipes,
original image placement and exact executable equality are outside this helper's
proof and remain incomplete.
