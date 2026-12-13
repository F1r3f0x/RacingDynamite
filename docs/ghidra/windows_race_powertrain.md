# Vehicle powertrain reconstruction

Owner: the complete race.c translation unit. RVA42670 covers1778 bytes,
VA00442670..00442D61. The two-argument cdecl function is called at4420E8 by
the four-argument vehicle control sink42030. The original caller pushes mode0
and a negated control word; the additional mode1 path is retained. The original
source filename and return value are unknown; no caller consumes a return value.

Identity-first read-only build/powertrain-data-ghidra.json binds the authenticated
SHA2567665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782,
all475 original instructions, caller xrefs, the64-byte caller window,144 bytes
of numeric operands and1176 bytes of parameter/divisor data. The complete native
listing remains build/powertrain-powertrain-original.txt. No analysis changes are
saved. build/powertrain-style-ghidra.json traces style/settings users and the
separate damage-divisor table492A08. Native championship transitions at439BCB,
439BFD,439C2E publish styles3,2,1; saved settings/default selection supplies0.
The ordinary consumed speed-divisor view is four mutable doubles4929E8..492A07:
1,1.15,1.3,1.3. Invalid settings remain unchecked through modulo32 addressing;
this is not a recovered allocation boundary or invented index clamp.

The parameter view at492568 is twelve96-byte records, each three eight-DWORD
curve descriptions. Eleven model records and the alternate driver record are
independently authenticated by the producer's eleven-slot/three-row loop and
alternate absolute operands; see windows_race_torque_storage.md. Powertrain
reads DWORD+16 of each32-byte row, with model*96+gear*32 or alternate+gear*32.
The complete1152 mutable initialized bytes are numeric C initializers. Existing
canonical torque backing54F9F0 is reused without overlapping definitions.
The flag4949C0 is a mutable DWORD initially1. Existing style563CE8, ordering
elapsed5285D8, timer552E48, race time553090 and player/racer/camera backing are
reused. New correspondences bind operand identity, including equal constants at
distinct addresses. Gaps47AA60/68 are not allocated as source constants: the
native uses FLDZ and immediate words for the negative force instead.

The full control flow retains device2/mode1 throttle transformation, finish
suppression, signed low32 abs and upper-only199 clamp, sliding impulse, torque
recovery counters, periodic boost, reverse-gear fixed force, camera-force
interpolation/coast, wheel impulse and distinct local/AI RPM updates. Modulo32
integer arithmetic and low64 word publications retain original overflow and
alias behavior. The boost timestamp writes high then low DWORD. The final
local finish decay is absent on the AI branch, as in the original.

Scoped x87 assembly retains live intermediates, native comparison status bits,
integer conversion ABI and instruction ordering. In particular the ratio is
compared before its binary64 spill; the force path keeps its first FILD live
across the signed integer sum; unordered C0/ZF behavior is not replaced with
ordinary sanitized floating comparisons. All control flow and indexing stay
C89. These are symbolic instructions with typed storage, not copied instruction
bytes, forced padding, or manufactured matching claims. Complete-unit comparison
and fresh original/source component execution are required before recording the
function as reconstructed. A different result remains unfinished, and neither
component checks nor global correspondences certify final link/image equality.

## Whole-unit and component evidence

The retained focused complete-unit build is
build/matching/d59704c640b14479a2d548d6a823df31/build.json. Powertrain is2102
bytes versus1778 original and remains different. build/powertrain-paired3.log
and the adjacent powertrain-paired.json bind625 paired cases,13 deliberate faults
and538 independently modeled finite cases. The probe executes actual race and
CRT conversion objects from two complete units, without successful service models
or execution of original instruction sections on the source side. Full measured
x87 control/status/tag/eight physical registers agree, as do ordered game reads,
writes, conversion calls, faults, final game data, cdecl cleanup and preserved
registers. General processor state differs in103 cases; this is not an exact
function claim. Tests include device/mode transformations, all11 models/three
gears/four styles, signed WORD extrema, wrapped recovery counters, comparison
boundaries/NaNs/infinities, boosts, finish/AI divergence, alternate rounding and
precision, nonempty FP stacks, aliasing and mutation of active/pointer/curve/style
state during the actual conversion call. Late guards test the parameter FILD
with a live ratio numerator and the force sum read with its first integer live.
Unmasked native exception/whole-game acceptance remain unproven.

The independent oracle uses rational arithmetic with explicit64-bit x87 and
53-bit spill rounding, signed modulo32 operations and the original numeric
parameter data. It checks force, RPM and recovery counters against closed-form
native behavior, separately from instruction execution; it uses no source service
models. Source and original traces are compared directly without tolerance.

A whole-unit ordinary-C ratio trial is retained at
build/matching/ebfe3463111f4e0485904320bab1d6e7/build.json. It removes the two
live numerator FILDs and uses scratch.value=(double)index/(double)*parameter,
then !(scratch.value>limit) for the unordered-inclusive branch. It preserves
case0 game effects but changes a physical x87 register; the fresh failure is
build/powertrain-c-ratio-paired.log. That alternative is rejected. The retained
symbolic FILD/FDIVP/FCOM-before-spill sequence preserves the native state. The
initial nonvolatile counter trial also reverses native520-before51C reads in
case312; build/powertrain-paired.log records that failure. A volatile count local
fixes that schedule. Earlier production functions and layout assertions are
preserved; no padding, instruction bytes or comparison exceptions are introduced.

The style publication windows and the last divisor are additionally authenticated
in identity-first build/powertrain-style-bounds-ghidra.json. They establish the
ordinary four-entry consumed view without asserting a complete allocation.
The production control sink42030 remains unsourced. This batch removes its last
unsourced direct child, but does not provide a reduced parent or close the13
remaining unresolved production-link symbols by substitutes.
