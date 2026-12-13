# Writable CRT format descriptors and decimal factors

The double and single conversion wrappers (RVAs 0x71aa0 and 0x71ac0,
crt_float_convert.c) pass six signed descriptor fields to the conversion
core. Their HIGHLOW operands at entry +5 refer to consecutive 24-byte
descriptors at VAs 0x4bc698 and 0x4bc6b0. The format controls precision,
exponent limits, field width and bias.

The scaling wrapper (RVA 0x764f0, crt_extended_scale.c) selects two arrays
of 29 packed twelve-byte factors. HIGHLOW operands at +7 and +24 hold
0x4bc910 and 0x4bca70. These pointers precede the first records by eight
elements because the loop advances the row before indexing it. The first
records are at 0x4bc970 and 0x4bcad0. Four zero alignment bytes follow
the positive array. The existing exact-ratio recipe reconstructs the
guard word, rounded significand and signed biased exponent in both arrays.

Both pairs reside in initialized, writable, non-executable .data in the
authenticated PE. The compiler previously put their const definitions in
.rdata. Writable definitions in the same two complete translation units yield
the original pair spacing without explicit padding. All consumer interfaces
continue to take read-only pointers. The link audit compares both complete
spans against the semantic records and checks all four relocated references,
including the negative addends. Placement relative to other .data objects
remains a separate executable-layout problem.
