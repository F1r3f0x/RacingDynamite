# Complete format-directed integer conversion core

Owner: crt_float_convert, complete production decomp/src/crt_float_convert.c.
Declared scope: Crt_ConvertExtendedCore RVA718D0, all459 bytes. Original filenames
and TU boundaries remain unknown. Authenticated Windows image SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.

Identity-first readonly memory/xref evidence is retained in
build/crt-extended-core-ghidra.json. Complete independent instruction decoding
and both24-byte public caller windows are in build/crt-extended-core-original.json.
Double wrapper71AA0 calls at471AAF; single wrapper71AC0 calls at471ACF. The audit
reauthenticates all459 instruction bytes,157 starts, both56-byte windows and calls.

The previous C also generated459 bytes, but73 bytes differed: exponent/sign/format
register rotation, sign/low/high field-read order, conditional compare operands,
normal-path argument setup and the early register restores between output stores.
The original keeps exponent in EBX, sign in ESI and format in EDI. After its four
saves and24-byte frame, mantissa is+16, saved mantissa+28, input argument+44,
output+48, format+52. Original input reads are sign WORD, low DWORD, high DWORD,
then guard WORD. Binary64 output restores EBP/EDI/ESI before the high-DWORD store
and restores EBX before the low-DWORD store. These surviving states matter on
faults even where ordinary C results agree.

Complete-unit C trials are retained in build/crt-extended-core-candidates (128)
and build/crt-extended-core-names-candidates (108). Forms vary signed/unsigned
32-bit local ranks, declaration/initialization order, compare spelling, input
assignment order, local format aliases and meaningful local/parameter names.
All236 differ; many retain459-byte length, with no match accepted on length.
Sources, exact commands, objects and comparisons remain available. No trial
changes production headers, flags, original ranges or symbol correspondences.

The selected exception uses named symbolic x86 instructions and actual real
callee references. All original local types remain declared without runtime
initializers; no byte arrays/directives, padding, truncation, replacement helper,
new flags, guessed address or relaxed comparison is introduced. The complete
459-byte COMDAT agrees after the existing verified reference resolution. Status
0/1/2, exponent-zero handling, original sticky-bit quirks, overflow/underflow,
denormal restoration/shift/round sequence, masked shifts, sign composition and
width-selective output stores are preserved. Unsupported widths write nothing.
No corrected IEEE special handling, clamps, validation or hardware FP conversion
is added. Every one of the ten other owner function tuples is unchanged.

Fresh /tmp/probe-crt-extended-core.py executes3680 paired original/source states:
3612 returns,68 faults,3584 independent arbitrary-width conversion/status/untouched
byte oracles,2688 input/format/output alias cases and24 unsupported-width cases.
All157 original core instruction starts are reached. The source lane loads nine
complete actual source functions only: core, zero test, clear, copy, round, shift,
sticky tail, increment and carry. Every reference is resolved to the actual source
body; there is no service model, callee stub or original-code fallback. Ordered
accesses and read values, faults, all GPR/EIP/EFLAGS, physical x87/control/status/tag,
whole stack and surrounding data agree. Cases cover both real formats, exponent
boundaries, signs, random/subnormal/special significands and guards, unaligned
inputs, output aliases to input/format, unsupported widths and protected input,
format, output, argument and call-stack storage. Separate binary64 guard cases
exercise the high/low-store restore boundaries. The prior C has3520 binary-state
differences including44 at faults, with no normal output-byte differences; these
are not claims of3520 numerical bugs. This emulated paired evidence does not
certify native OS fault delivery or whole-game behavior.

Fresh /tmp/native-crt-extended-core.py builds a new pinned CL/LINK observer and
links the complete actual conversion unit with /NODEFAULTLIB and only KERNEL32.
Independent arbitrary-width bit arithmetic reruns9692 extended inputs through
38768 real conversions (19384 ordinary/19384 aliases), plus51072 direct mantissa
operations (29412 shifts/21660 rounds), totaling469004 checks. It executes real
wrappers/core/helpers with no substitute runtime, original instructions or marker
symbol. The complete actual linked bodies of all eleven functions (1159 bytes)
are independently resolved against linker-map public addresses and compared in
executable sections. The unique native receipt binds current inputs/full object,
observer, vectors/direct vectors, counts, map and executable hashes. These are
fresh component tests under Wine, not original-binary differential execution,
complete native exception coverage or game acceptance.

Full and actual-index gates preserve all548 previous matches and add only718D0:
549 relocation-aware matches/479 differences/one blocker among1029 reconstructed,
1130 inventory/101 unreviewed. This adds459 matched bytes for52848. All99 complete
units compile;98 unrelated runtime objects, the ten other owner tuples,48 readonly
descriptor bytes and all headers/assertions/maps/ranges are audited. Actual staged
objects receive fresh comparisons, paired/native execution and audit; all99 runtime
section records must equal the final tested build. Workflow completion exports DB
and both dashboards. No compilation or mapping blocker is resolved by this match.
Production linking remains12 unresolved definitions with no duplicates; complete
original layout/non-code metadata and source-built executable equality are unfinished.
