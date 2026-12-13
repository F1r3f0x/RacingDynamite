# Windows CRT binary scaling and adjacent-value selection

This batch owns `ldexp` at RVA `0x76640` (629 bytes) and `_nextafter`
at RVA `0x75D80` (773 bytes), in the complete direct production unit
`decomp/src/crt_binary_scale.c`. Historical source filename and translation-unit
boundaries are unknown. No previous production unit is split or modified.
The prior committed baseline is `6e75f1e`: 377 relocation-aware matches,
458 different and two blocked among 837 reconstructed functions.

## Authenticated original and spelling

`build/crt-binary-scale-next-ghidra.json` retains nine successful project-local
Ghidra requests: authenticated program identity first, then metadata, full
instructions, decompilation and complete xrefs for each entry. The program is the
915968-byte Windows target, SHA-256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Ghidra reports no direct caller xrefs for either entry. An independent scan of
authenticated inventory code finds a24-byte wrapper at RVA `0x75C40`, which pushes
the original exponent/high/low arguments, calls `ldexp` at VA `0x475C4F`, cleans
12 argument bytes and returns. Its complete instructions and call context are
retained by the fresh batch audit. This demonstrates incomplete Ghidra caller
coverage; the empty xref result is not an absence-of-callers claim. No direct
caller of `_nextafter` is found in this scan; indirect use remains possible.
Original instructions are independently decoded in
`build/crt-binary-scale-original-next.txt`; original extents are unchanged.

The pinned SDK declarations in `MATH.H` and `FLOAT.H` and the pinned `LIBC.LIB`
linker index corroborate C spellings `ldexp` / `_nextafter`, respectively COFF
`_ldexp` / `__nextafter`. The old inventory labels already had COFF decoration;
this batch explicitly corrects their source names rather than adding underscore
aliases. The read-only library authentication in
`build/crt-binary-scale-library-identity-next.json` checks the locked archive
SHA-256 `2605dee35360600b9794f14138d44d2a89aab5d7346d7694a6dac3ecde574370`,
unique index entries, complete member extents and every relocation. Using the
original callee/data addresses reproduces both complete authenticated functions.
The member hashes are
`53a2cd679e700f7bfa55bfc89db0b907288e2e325ffae78357150c532d2de9bf`
and `7ac4401d5bbbe3d5a96865439abb1801f58267e511906e78ea79851c27654ecd`.
No library object is linked into the reconstruction or component fixture, and no
original/library instruction bytes are copied into production source.

The original calls resolve to raw control `0x4755B0`, classification `0x475A70`,
decomposition `0x475AE0`, exponent replacement `0x4759A0`, sign copy `0x475BF0`,
quiet-NaN handling `0x474BC0` and binary exception routing `0x474CF0`. These
are existing complete source-built helpers. The infinity operand at `0x4BC940`
is existing `crt_fp_exception` storage. This batch introduces no storage or
new global address correspondences and does not alter the matching policy.

## Preserved algorithms and quirks

Both routines temporarily select raw x87 control `0x133F` with mask `0xFFFF`,
retaining/restoring the original raw control through the actual helpers.
Classification uses integer binary64 fields before floating comparisons.

`ldexp` preserves infinities and signed zeros, routes quiet NaNs through operation
25, and routes signaling NaNs through invalid handling with the original `1+x`
operand order. Finite values decompose to fraction/power. The signed intrinsic
`abs(exponent) > INT_MAX` guard is ineffective even for `INT_MIN`; the subsequent
addition explicitly wraps in 32 bits. It must not be replaced by saturation or an
unsigned absolute-value comparison. Overflow thresholds 2560/1024 and underflow
thresholds -2557/-1021 select the original ±1536 exponent adjustment and exception
flags `0x11`/`0x12`. The extreme underflow route passes positive zero even for
negative input. Ordinary results spill to binary64 before raw control restoration.

`_nextafter` preserves original signaling/quiet-NaN precedence, `toward+number`
operand order and operation38. Equality returns the original first operand,
including the sign of zero. Zero-to-nonzero stepping constructs the signed minimum
subnormal by integer fields. Other steps increment/decrement the full 64-bit
representation through explicit low-word carry/borrow. Subnormal results take the
original scaled underflow route; exact zero results do not. Infinite step results
take the original scaled overflow route, including the original decomposition of
infinity. There is no modern runtime or standards-based correction of these paths.

## Compiler and focused evidence

The complete six-unit dependency build
`build/matching/26b9c6f47e2c42f8bfbe337ac3be00b5/build.json` uses pinned VC++4.2,
10.20.6166, with the existing candidate profile. Its focused comparison has
25 relocation-aware matches and seven differences, including both new routines:

| RVA | C definition | Original / source bytes | Result |
| --- | --- | --- | --- |
| `0x76640` | `ldexp` | 629 / 629 | relocation_match |
| `0x75D80` | `_nextafter` | 773 / 773 | relocation_match |

All 23 previously established matches in this dependency build are preserved.
The first natural C candidate was 660/791 bytes. A switch for the special-value
classification, an OR-based zero test, a separate computed exponent, and scalar
fraction temporaries reduced redundant spills. The final conditional expression
and nested overflow sign-copy call reproduce original register/argument scheduling.
No assembly, padding, instruction emission, borrowed tails or range changes are used.

`crt-binary-scale-component-audit.json` in that build binds the actual six object
hashes. It compares 9,728 original/source executions, 4,287 binary exception routes,
12 x87 precision/rounding controls, sticky flags, NaN payload/sign cases, signed
zeros, subnormal boundaries, infinities, random binary64 patterns and extreme
32-bit exponents. Every third case retains two live x87 values. Comparisons include
80-bit return, complete x87 status/control/tag, errno/policy, parameter bytes,
callee arguments and math-error records, preserved registers and stack cleanup.
Actual source-built callees execute; no service is modeled. Hardware exception
masks remain set, so the unmasked OS bridge is outside this component scope.
This is emulation evidence, not a new native or whole-CRT certification.

## Full gates and remaining scope

The batch requires fresh workflow completion and actual-index rebuilding to
protect every previously established match, alongside the full test suite,
fidelity/DB audits, synchronized exports and whitespace checks. Full fresh object
audits compare all previous84 complete units/838 definitions with the committed
baseline, including code, initialized/uninitialized data and relocations outside
COFF debug sections. Production linking uses all85 code units plus existing
code-free SEH metadata and eight authenticated DLL import libraries.

Both new functions remain relocation-aware function matches, not proof of exact
executable equality. Previously different helpers, two multi-range blockers,
missing production definitions, original link layout, complete non-code recipes
and release/native game certification remain unfinished.
