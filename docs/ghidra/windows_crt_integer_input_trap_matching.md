# Windows CRT integer input, byte classification and floating trap

This batch owns RVAs6a010 (164 bytes),6a0c0 (14),6e480 (18),6e4f0 (58)
and71530 (11). Complete production owners are crt_integer_input, crt_multibyte
and the existing crt_float_format unit. Original filenames remain unknown.
Authenticated instructions and14 direct inventoried calls are retained in
build/crt-integer-input-trap-original.txt and its callers JSON. The shared
byte-type helper has11 direct inventoried caller contexts under
build/crt-multibyte-type-. Read-only Ghidra sessions verified program identity
before decompilation; corresponding JSON/log artifacts retain the actual results.

The floating entry calls the real _amsg_exit(2) and can return if the original
runtime exit callback returns. It is the same471530 target already authenticated
in the six startup floating-dispatch cells. No FP initialization or fallback
conversion is invented.

atol skips table-classified whitespace, accepts one optional sign, accumulates
table-classified digits as unsigned byte minus ASCII zero, and stops at the first
non-digit. When multibyte maximum exceeds1 it calls the real _isctype with masks8
and4; otherwise it uses the mutable classification pointer. Accumulation and
negation wrap modulo32 with no overflow checks or errno writes. Custom table
entries can classify non-ASCII bytes as digits; their unsigned byte values are
preserved. atoi forwards to atol and returns the same32-bit result. Empty input,
standalone signs and no digits yield zero; no base prefixes or digit validation
beyond the native classification test are added.

_ismbblead forwards the full argument and masks0/4 to the shared helper. The helper
truncates its first argument to an unsigned byte, then tests the separate8-bit
multibyte flags before optionally testing character flags. That second test reads
the fixed g_crtCharacterTypes array directly at byte+1, not the mutable class
pointer. Return is boolean0/1, not the original flag bits. The257-byte multibyte
table at4bbf58 is initially all zero, authenticated in
build/crt-multibyte-initial-table-evidence.json. Source supplies that real writable
backing; original __initmbctable/_setmbcp setup remains separate unfinished work.
The lookup is not replaced with a constant false return or a fabricated code page.

Prior complete-unit matches, data assertions and compiler profile remain protected.
Address correspondences for the new source definitions replace external-only
bindings. Focused and full workflow comparisons determine instruction equality;
source reconstruction is distinct from complete executable linking and equality.

Focused complete-unit comparisons match all five extents (265 bytes total).
A named classification temporary preserves the original58-byte helper register
lifetimes; no forced registers, masks or copied executable bytes are used.
build/crt-multibyte-table-check.json verifies all257 initial bytes and the actual
COMMON backing size; the loader-zero initialization corresponds to the original
file-backed zero contents. Original file/section layout remains unfinished.
Native integration still requires the actual complete CRT dependency closure;
no copied per-function source variant, substitute classification state, host CRT
or runtime-pass receipt is introduced for this batch.
