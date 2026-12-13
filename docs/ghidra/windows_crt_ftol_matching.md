# Windows CRT floating-to-integer conversion

Historical initial C-local reconstruction and native proof. The current complete
frame follow-up is documented in [the frame matching record](windows_ftol_processor_matching.md).
The41-byte difference and336-match baseline below describe that earlier snapshot.

Owner `crt_float_to_integer`, `_ftol` RVA `0x6950c`, 39 contiguous bytes.
Original filenames and translation-unit boundaries are unknown. This complete
production unit owns the compiler-private ST(0) input and EDX:EAX signed64 result,
separate from public status/control APIs and floating text conversion.

Read-only Ghidra queries in `build/crt-ftol-ghidra.json` authenticate the program
identity first and establish the body `0x46950c..0x469532`, ending in RET. Following
INT3 padding is excluded. Existing game-call evidence includes Race_FormatLapTime
at `0x4407cf`, `0x4407e4`, `0x44080d` and Font_GetTextWidth at `0x456536` and
`0x456632`. The existing `__ftol` correspondence is `0x46950c`; the older general
CRT document's `0x469520` entry points inside this actual routine and is not used.

The original waits, captures the x87 control word, waits again, ORs its rounding
bits with `0x0c00`, installs truncation toward zero, converts/pops ST(0) with
signed64 FISTP, restores the saved control word and returns both result words.
It does not change exception masks or add range/NaN checks. Masked invalid values
produce the hardware indefinite integer; unmasked faults retain hardware timing.
Lower x87 stack entries remain live. C floating-to-integer operators would call
this same helper, and C cannot express its incoming x87 stack or hardware control
word operations. Inline assembly for those operations is a documented exception;
ordinary C manages locals and the integer result where the compiler permits.

This is reconstruction work, not a claim of full executable equality. Production
linking, original layout and native game smoke checks remain unfinished.

## Source comparison and native proof

The ordinary C implementation keeps the result, replacement control word and
saved control word in the original local order. A scoped frame-pointer pragma
retains the evidenced EBP-relative accesses. Only FSTCW, the subsequent WAIT,
FLDCW and FISTP require inline assembly; the OR, result loads, stack allocation
and return remain compiler-generated C. The initial O2 version is46 bytes;
reordering locals and preserving EBP gives41 bytes. Favor-size was tested and
produced the same41-byte body, so that ineffective pragma was removed.

Focused complete-unit report `17ad66803283429fae48911253839449` records an honest
41-versus39 difference. The conversion instruction sequence and local offsets
agree; compiler-generated SUB ESP,12 differs from original ADD ESP,-12 and the
MOV ESP,EBP/POP EBP epilogue differs from original LEAVE. These differences are
not patched, padded, truncated or replaced with a copied instruction blob.
The existing external `__ftol` alias is removed because this source definition
now establishes the same authenticated callee address directly.

`build/crt-ftol-native-validated/result.json` binds the complete production object
from that focused build, using the pinned compiler, actual kernel32 imports and
/NODEFAULTLIB. The test supplies no substitute runtime helper or `_fltused` cell.
Independent Python integer arithmetic derives expected signed64 results and
invalid/inexact flags for3196 raw extended80 vectors. These cover sign, zero,
subnormal/pseudo-denormal, unsupported encodings, fractions, extrema, overflow,
NaNs/infinities and seeded random significands/exponents. All12 combinations of
three valid precision settings and four incoming rounding modes pass268464
assertions. Checks include both result words, unchanged control word, invalid/
inexact status, correct x87 stack TOP and preservation of a lower1.5 stack value.

Three separate unmasked-fault executions also pass. The native probe's actual
complete helper occurs once in its PE. `fault-location-proof.json` authenticates
exception instruction addresses relative to that body: pending invalid faults
at its initial WAIT (offset6); invalid conversion and inexact conversion fault
at the restoring FLDCW (offset28). Conversion faults still expose the installed
truncation control word, matching the original instruction order; the test does
not pretend control was already restored on that exceptional path.

These are real native tests under Wine, not differential execution of the original
binary. A fresh complete-code/reference/material check must bind the full workflow
object to this actual tested object. The full queue and actual-index commit gate
must preserve all336 HEAD matches. This new function remains different despite
its behavioral validation; exact executable equality is still unfinished.
