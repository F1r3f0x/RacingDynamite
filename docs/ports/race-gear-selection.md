# Automatic gear selection

`Race_SelectAutomaticGear` remains in the complete [race C owner](../../decomp/src/race.c),
with its existing `void __cdecl(int32_t player_index)` interface in
[the gear header](../../decomp/include/race_gear_selection.h). The keyboard,
collision coordinator and joystick callers pass the player index. Ownership,
declarations, shared backing and build inputs remain applicable. Qualification
checks the pinned VC4.2 `/TC /G5` invocation and replays the existing ledger.
[Behavioral review](../../tracking/behavior/0x44e20.json),
[differential fixture](../../tests/race_gear/oracle.py) and
[native keyboard control](../../tests/race_gear/caller.c).

The camera speed is multiplied by the original double `3.6` and converted by
the locked compiler FTOL helper. Only the signed low DWORD is used. Its absolute
value wraps in 32 bits, and only values above 199 are clamped. Consequently,
`INT_MIN` remains negative and the doubled curve offset wraps to element zero.
The signed 16-bit reads always use model-zero torque rows two and one, in that
order, regardless of the supplied player. Their 400/800-byte offsets lie in
the canonical eleven-model, three-row, 200-short backing.

When row one is greater, gear one wins. Otherwise the routine repeatedly reads
the cached angle address. It chooses gear two when the first read exceeds the
low threshold and the second does **not** compare greater than or equal to the
middle threshold, or when the later read exceeds the high threshold. A NaN on
the second read takes the first gear-two branch; unordered first/high reads do
not pass their greater-than gates. This distinction matters when a later read
differs from the first. The four original double values are authenticated as a
complete 32-byte span, with original shared identities retained.

An unchanged gear resets the player's counter without reading its old value;
a changed gear increments it modulo 32 bits. A fresh player root supplies the
counter before its signed limit. Only `limit < counter` permits publication.
The routine then reloads the racer root and gear. A changed gear with AI flag
other than one calls the real spatial sound entry with bank zero, group four,
sample two, zero loops, volume `0xd000`, frequency 22000 and zero priority.
It converts source Z to a signed low integer before loading X, rounds that
integer to float, then converts X and rounds it to float. An unreadable X must
fault before the Z-to-float rounding. The final gear store uses a newly read
racer root, including after the sound call.

The 5,208 reviewed original/C cases include 4,824 returns and 384 first
faults. The counter-step mutation changes 3,600 final states. The 4,320 native
original/C comparisons pass, and the native mutation fails immediately.
The tests compare complete supplied memory, ordered shared reads,
writes and sound arguments, actual FTOL operands/control/exception flags,
return ABI and defined x87 state. They cover masked precisions/rounding modes,
two live-stack depths, nonfinite/boundary values, signed counter overflow,
root/field aliases, scripted changes between accesses, readonly pages and first
faults. Scripted interference is applied after the preceding memory instruction.
The initial C trial's split double copies changed fault addresses/access order
and remains rejected; direct floating expressions and a paired-sign X capture
preserve the observed load/conversion phases.

Native controls compare original instructions and C through the measured
keyboard CALL and four-byte cleanup, with a guarded argument/return frame.
The complete caller, readonly numeric contribution, locked FTOL and real
spatial-sound and `Audio_PlaySoundRequest` bodies/relocations are authenticated
in each native image. The sound backend is disabled using its existing game
flag: the full request and floating calculations run, with no bank/device or
audible-output claim. The function-scoped counter-step mutation must fail both
the differential and native controls.

This accepts only the selector. The three parents, hybrid sound dependency,
full input routing, earlier argument construction, subsequent continuation,
arbitrary concurrent mutation/MMIO, private stack/code aliases, exception
register context and unmasked trap delivery remain outside this scope.
Fault cases are model coverage, not native exception-recovery coverage. One
whole-game scenario cannot establish exhaustive physics, assets, tracks,
multiplayer, pixel, timing or audio fidelity. Historical machine-code studies
remain in [the original investigation](../ghidra/windows_vehicle_control_leaf.md).
Use `python tools/port_status.py` for current dispositions and counts.
