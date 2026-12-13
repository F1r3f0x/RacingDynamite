# CRT Pentium FDIV hardware probe

Owner `crt_fdiv_probe`, existing 79-byte FPO routine at RVA `0x6bbf0`.
Complete production source: `decomp/src/crt_fdiv_probe.c`.
The startup fallback at RVA `0x6bc40` already calls the correct cdecl source
spelling `_ms_p5_test_fdiv`; its complete production unit is unchanged.
Target SHA-256: `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.

Read-only project-local Ghidra identity/instructions/callers are retained in
`build/crt-fdiv-probe-ghidra.json/log`, with `get_program_info` first.
The original uses 24 local bytes: binary64 numerator 4195835, divisor 3145727,
and a stored binary64 difference. It performs FLD numerator, FDIV divisor,
FMUL divisor, FSUBR numerator, FSTP difference, FLD1, FCOMP difference, then
FNSTSW AX and tests C0. It returns 1 when C0 is set, otherwise 0. This includes
unordered comparisons; an ordinary C greater-than test is not equivalent.
It leaves the caller's control word unchanged and retains hardware exception
and status behavior. It has no original callee or global data reference.

## Source and assembly exception

The four local DWORD values encode exact integer-valued binary64 operands,
not original instruction bytes. Ordinary C assignments construct the data;
compile-time width assertions retain the i386 layout. Explicit hardware
instructions retain the one-slot x87 working depth, memory operands, stored
binary64 intermediate, status test and EAX result. Do not replace them with
constant-folded arithmetic, a stubbed CPU result or a range/status-normalizing
math helper. This is a hardware probe, not general-purpose division code.

[Microsoft's inline-assembly return convention](https://learn.microsoft.com/en-us/cpp/assembler/inline/writing-functions-with-inline-assembly)
allows a scalar result in EAX without a C return statement; its documented
no-return warning can occur at higher warning levels. The pinned compiler's actual emitted object and
native typed C calls must establish its behavior here. No compiler warning is
suppressed and no stack prologue, instruction padding or original code bytes
are inserted by hand.

The inventory's formerly unsourced `__ms_p5_test_fdiv` spelling is normalized
to the actual C spelling `_ms_p5_test_fdiv`. Remove the old external-only COFF
alias when the source-backed canonical binding establishes the same 46bbf0
address; original extent/fingerprint/ABI are preserved.
Native correct-hardware and floating-state/error-path validation, full function
comparison and HEAD match preservation remain required. Broken historical
Pentium hardware and complete startup/game execution remain unproven.

## Focused comparison and fresh native execution

`build/matching/ab1ea6988d8c4481bfd5deb5d57ea1ae/comparison.json` matches the
entire 79-byte routine. Its actual complete source COMDAT has no relocations,
external callees, external globals or immutable global data; all operand storage
is local. The compiler supplies the prologue/epilogue and emits the C data
assignments. Neither instruction bytes nor hand-selected stack offsets are copied
or patched into the object.

Fresh native report:
`build/crt-fdiv-probe-native/2b301407aa144a64bc12238f6ceaa7b1/result.json`.
The actual complete production unit links with kernel32 and `/NODEFAULTLIB`.
648 cases pass 29,737 assertions across 24/53/64-bit precision, four rounding
modes, zero through eight live x87 stack entries, clean/invalid/divide-by-zero
sticky flags and both incoming direction flags. Tests check typed C invocation,
exact EAX, ESP/nonvolatile registers, unchanged control word, exact status/tag
words and every retained lower-stack register byte. The normal modern-hardware
result is0: even at 24-bit precision the combined rounding error is below 1.
With a full caller stack, overflow produces unordered comparison, return 1 and
the original lost bottom slot; it is not silently treated as a C false compare.

Three real unmasked floating-point faults are validated: inexact division traps
at the following FMUL (offset 43, status C000008F), a caller's pending invalid
traps at the first FLD (offset 35, C0000090), and stack overflow traps at FDIV
(offset 39, C0000092). The recorded control/status and x87 error pointers accompany
the native function locations. No exception/status clear or control-word reset
is added to production.

Fresh full-build and actual-index object audits must bind the complete native-
tested code/material and confirm all prior production units unchanged. Matching,
unit/fidelity/provenance/data/export checks and production-link diagnostics remain
required. Correct modern hardware does not exercise historical broken Pentium
silicon; function matching is distinct from executable layout/equality.
