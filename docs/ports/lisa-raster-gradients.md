# LISA shared raster gradients

The original initializer selects the fixed triangle backing at entry; incoming
EBX is not an input. It has no stack arguments. Six original byte reads precede
the arithmetic and remain in the C body; their purpose is unestablished. The
entry also preserves the original Y1/Y0/Y2 read order, using that one cached Y0
for both differences. [Complete comparison](../../tests/lisa_gradient/oracle.py)

Equal height differences select `0x7fffffff`, including the all-zero case.
Otherwise the ratio is half the paired unsigned quotient, preserving zero and
quotient-overflow faults. Doubled coordinate differences wrap before signed
multiplication. The horizontal denominator is published after V0/V2 reads;
the interpolated V is published after U0/U2 reads. These input caches and
publication points are checked with controlled changes to shared words.

The denominator test XORs the sign word with the value. For negatives it is
one less than the mathematical magnitude: -4 still selects saturation and
-65,537 still uses the reciprocal path. Small spans reuse one signed reciprocal
for both U and V. Large spans use signed paired division, publishing all U
corrections before the V inputs and a fresh denominator are read. The C code
retains the original faults, including a zero denominator at that later read.

Each component publishes seven cumulative arithmetic-shift corrections. Slot
zero of each eight-word table is preserved, including nonzero initial values.
The packed column/fraction steps use the cached negative U and V gradients;
they do not reread the published gradient words. Column publication is one byte,
followed by the fraction word, then the seven V corrections. The surrounding
unknown bytes remain untouched.
[Behavioral review](../../tracking/behavior/0x24e000.json)

The C arithmetic uses authenticated pinned `allmul` and logical-right-shift
`aullshr` bodies. The [runtime loader](../../tests/lisa_gradient/runtime.py)
checks the locked archive, member, public symbol, section and code bytes;
native links check the actual providers. The production owner is compiled
with `/TC`, and all three game parents now make ordinary C calls.

The [original parent runner](../../tests/lisa_gradient/original_pixels.py)
renews 84 frozen pixel planes and the expected correction tables, gradients,
denominator and packed steps. Both original call sites in every parent are
reached; each frame calls the initializer once. The
[native fixture](../../tests/lisa_gradient/caller.c) checks every pixel and all
21 gradient/correction words after real composited, wrapped-UV and textured
parent calls. Its function-scoped correction mutation fails the native state
check. Native pixel values are constant; this adds shared U/V evidence without
a general texture or compositing fidelity verdict.

The comparison checks complete shared pages, ordered byte/word reads and
stores, random preserved fields, signed thresholds, division failures,
read/write protection faults and controlled changes at publication/read
boundaries. Normal C nonvolatile registers, stack and DF are checked. Private
stack/code aliases, incidental scratch registers/flags, exception recovery,
concurrency, exhaustive geometry/assets and whole-game fidelity are excluded.
The older 322-case reconstruction was a separate non-native test. The [clipped packet/viewport family](lisa-clipped-raster-packets.md) now has C
contracts. Span-row/dispatch dependencies remain open; replay these original
pixel and gradient words when their complete C interfaces are available.
