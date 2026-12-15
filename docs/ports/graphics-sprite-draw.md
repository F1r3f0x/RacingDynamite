# Windows native sprite draw publisher

Draw publishes position, clears the coefficient pointer and publishes the handle.
A nonnull transform first converts binary32 scale times 65,536 to signed 64 bits,
keeps the low word and reloads it as signed. Angle is captured once after that
conversion. Hardware cosine and sine use that integer scale. Cosine is published
before the sine conversion; sine is stored twice with the same sign, followed by
the coefficient pointer and the saved cosine. Both paths publish the active
request, call submission and return one.
[Original arithmetic and storage](../ghidra/windows_sprite_x87_matching.md)

The complete C owner uses the pinned compiler's cosine/sine intrinsics and signed
64-bit casts. Its three conversion calls bind to the unchanged authenticated
CRT helper. Masked invalid/out-of-range conversions retain the original signed
64-bit indefinite result's low word, zero. The original positive-sine duplicate
and large-angle hardware behavior are preserved. No range-reducing math helper
or hand-written instruction body is introduced.

The [comparison](../../tests/sprite_draw/oracle.py) checks publication and conversion
order, complete coefficient words, aliases, first faults, null transforms,
zero/subnormal/extreme/infinite/NaN inputs, all three x87 precision settings and
four rounding modes, exception flags, control word and preserved live stack
entries. Conversion callbacks change the live angle or published cosine to
check the original reload and cached-result schedule. All tests mask floating
exceptions and provide room for the original three temporary stack values.

The [native fixture](../../tests/sprite_draw/caller.c) checks original zero values
and the scale constant, installs the actual dispatch table, verifies its draw
pointer and runs the frozen pixel/identity-transform cases through the real
indirect caller. A separate direct ABI probe is also executed. The [link check](../../tests/sprite_draw/native_indirect.py)
verifies the tested body and CRT provider, the complete dispatch/installer code,
the slot used by its indirect call and the installed target address. The scoped
return-value mutation fails through that real dispatch path.
[Reviewed contract](../../tracking/behavior/0x571b0.json)

Private frame addresses and unused scratch condition flags, unmasked floating
traps/recovery, invalid incoming stack capacity and exhaustive rendering or
gameplay fidelity are excluded. Native transformed coverage uses the supplied
identity transform; numerical comparisons cover the wider coefficient domain.
