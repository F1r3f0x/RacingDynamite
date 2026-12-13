# Complete integer decimal output builder

Owner: crt_float_output, complete production decomp/src/crt_float_output.c.
Declared scope: Crt_FormatExtendedDigits RVA747D0, the complete923-byte region.
Protect the matched _fltout71CC0/103 caller and binary64 expander71D30/188.
Authenticated Windows image SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Original filenames and translation-unit boundaries remain unknown.

Identity-first readonly Ghidra evidence is retained in
build/crt-decimal-builder-ghidra.json. Complete original instructions are decoded
in build/crt-decimal-builder-original.txt; the authenticated complete103-byte
_fltout caller and its call at471CED are in
build/crt-binary64-order-original.json (decimal entry). The audit reauthenticates
these instruction bytes and caller against the pinned original on every run.

The previous730-byte C builder differs in stack allocation, constant initialization,
field reads, special-value copies, exponent arithmetic, digit extraction and
shared rounding/length control flow. The original constructs extended0.1 through
twelve byte stores around its four callee-save pushes. With the final ESP base,
work occupies+16, result+28, tenth+32, saved96-bit fraction+44; by-value input is
+60, precision+72, flags+76, output pointer+80. Original sign and exponent are
separate WORD reads; significand reads remain ordered/repeated. Special cases
retain four independent copies of the real readonly string globals.

Complete-TU C experiments are retained in
build/crt-decimal-builder-candidates (48) and
build/crt-decimal-builder-refine-candidates (64). They vary constant construction,
status joins, typed or memcpy special copies, duplicate zero exits, exponent
polynomial spelling, volatile by-value input, field initialization order, byte
accesses, shift loop form, casts and trailing-zero store order. All112 differ;
eight have the correct923-byte length but at least505 differing bytes. All retain
the matched103/188-byte siblings and unit data. No C trial is installed.

The selected exception uses named semantic x86 instructions and real callee/global
symbols, no copied byte arrays, byte directives, padding, truncation or range/map
changes. It retains the existing declared local types without runtime initializers.
The separate C decimal_finish_length label prevents the pinned optimizer from
moving that shared store block after the zero-stripping tail. A single asm block
generates929 bytes with rearranged tail blocks; function-local optimization-off
experiments generate long conditional branches and also fail. The selected source
has no new pragmas or flags. Rejected assembly experiments and the selected complete
object remain in build/crt-decimal-builder-assembly*-candidates; early trial
branch-target mistakes were corrected before installation. The final candidate
matches every byte across923 bytes after the existing verified reference resolution.

The implementation retains signed exponent estimation, extended guard-word scaling,
the native truncated extended0.1 multiply, fixed/scientific precision handling,
21-digit cap,96-bit shift/add digit extraction, signed guard comparison, unsigned
cursor bounds, carry propagation and signed-byte final length indexing. It retains
negative/out-of-range precision behavior, zero-sign loss, metadata access and
write ordering; it adds no validation, rounding repair or floating-point conversion.

Fresh /tmp/native-crt-decimal-builder.py builds a new observer with pinned CL/LINK,
/NODEFAULTLIB and only KERNEL32, linking four complete actual production objects:
crt_float_output, crt_float_convert, crt_extended_arithmetic, crt_extended_scale.
It reruns independent arbitrary-width integer expansion/extended arithmetic/decimal
oracles and mathematically regenerated power factors. All6192 cases/600057 checks
pass:1836 binary64 patterns including six overlap offsets,2520 raw extended
precision/flag cases,1836 real _fltout calls. Cases include signed zero, subnormal,
normal, extreme exponent, special payload, precision INT_MIN..INT_MAX and whole
26-byte output comparisons. Both real COMMON records start zero. No CRT helper,
global, default runtime or _fltused substitute is supplied.

The native receipt binds the fresh manifest, all four complete object hashes,
observer/oracle/vector/check files, link map and actual executable. The unique
188-byte converter is verified directly in an executable section. The complete
923-byte builder is independently resolved against actual public addresses from
the pinned linker map and compared in its executable section, including all real
callee/global operands. The audit rechecks receipt/artifact hashes and comparisons.
This is native source-component evidence under Wine, not original-binary differential
execution, complete native fault-state coverage, original helper instruction equality
or whole-game acceptance. Remaining differing helper implementations retain that
status; matching this caller does not certify their complete instructions.

Full and actual-index gates preserve all545 previous matches and add747D0:
546 relocation-aware matches/482 differences/one blocker among1029 reconstructed;
1130 inventory candidates include101 unreviewed. This adds923 matched code bytes,
for52044 total. All99 complete production units compile;98 unrelated runtime objects,
all existing header/layout assertions, immutable data and COMMON extents are audited.
The actual staged objects receive fresh comparisons and native execution; all99
runtime section records must equal the final tested full build. Database and both
dashboards are synchronized by workflow completion. Production linking remains
unfinished with12 unresolved definitions and no duplicate definitions. No exact
executable equality or original production-layout claim is made.
