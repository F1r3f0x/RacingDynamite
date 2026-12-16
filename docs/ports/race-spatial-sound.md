# Race spatial sound

`Race_PlaySpatialSound` is a complete assembly-free definition in the existing
[race C owner](../../decomp/src/race.c). It retains the signed result and
`__cdecl` interface: seven integer words followed by two floats, with nine
caller-cleaned slots. Ownership, declarations, shared storage and build inputs
remain applicable. The measured pinned VC4.2 invocation uses `/TC /O2 /Gy /Z7 /G5`.
[Reviewed contract](../../tracking/behavior/0x3e710.json),
[differential fixture](../../tests/race_spatial_sound/oracle.py) and
[native gear caller control](../../tests/race_spatial_sound/caller.c).

Ordinary playback uses the leader's X/Z double positions. Once the race timer
compares at least 120, a finished first player in single-screen mode, or two
finished players in split-screen mode, selects the track flyby camera instead.
The camera index is `track * 3 + camera`, with 20-byte records and X/Z floats
at offsets zero/eight. These indices retain the original 32-bit wrapping
arithmetic and have no added bounds checks. Listener selection preserves live
flag/root reads; it does not cache the entire configuration across phases.

Source X/Z are captured before listener subtraction. Z is read and subtracted
before X; the differences remain in floating evaluation until X has been read.
An unreadable X must fault before rounding the Z difference to a double. The
absolute double deltas are scaled by the original double `0.8` when their
magnitudes are not both zero. Their squared sum is tested before its double
capture. A positive sum uses its square root; zero or unordered uses the captured
sum itself. The factor is `(1500 - distance) * (1 / 1500)`, using the original
stored numeric values. Only the first factor is clamped when below zero.

Split-screen flag one with split mode zero also measures the second racer.
Its factor replaces the first whenever the first does not compare greater
than or equal to it, including unordered comparisons. There is no second
negative clamp. Thus a NaN first factor can select a negative finite second
factor and produce negative volume. The C implementation preserves this
behavior, along with nonfinite conversions and invalid-index faults.

The function writes bank, group, sample and loop count to the shared request,
converts signed volume times the selected factor through the locked compiler
FTOL helper, then writes volume, frequency and priority. The eighth DWORD,
retention mode, is left intact. It passes the request to `Audio_PlaySoundRequest`
and returns that function's result, including controlled nonzero results in the
differential tests. No extra request reset or volume normalization is introduced.

The [private reviewed result](../../build/race-spatial-sound/59ed7bd63338466cb53728bd96009f36/result.json)
contains 5,712 identical-input original/C comparisons: 5,496 returns and 216
first faults. They compare complete supplied memory, ordered shared accesses,
request bytes and call ordering, actual FTOL operands/control/exception flags,
EAX, normal return ABI and defined x87 state. The fixture includes three masked
precisions, four rounding modes, empty or two-value incoming floating stacks,
sticky flags, timer/index/coordinate boundaries, NaNs, denormals, invalid roots,
readonly requests and scripted changes applied after the triggering access.
Guarded racer-X and camera-X cases expose premature rounding before a fault.
The priority-plus-one mutation changes all 5,496 normally returning final states.

The native control compares 5,016 original/C pairs through the actual accepted
gear caller's CALL and 36-byte cleanup. It authenticates the complete linked
root, caller, real audio provider, locked FTOL and actual private numeric storage.
The native mutation fails immediately. Real audio code runs with the ordinary
disabled-backend flag, returning before bank/device access. These controls check
the complete three-racer, camera and request buffers, configuration, result,
numeric values, guarded return frame and defined floating state. They exclude
earlier gear routing/argument construction and later publication. Native fault
recovery, synthetic interference and arbitrary audio results are model-only
coverage; there is no bank, mixing, device or audibility verdict.

Source snapshots and the original inspection remain reachable through
`refs/candidates/port-race-spatial/reviewed-v2` and the
[private original inspection](../../build/race-spatial-next/original-inspection-v1.json).
The historical [machine-code investigation](../ghidra/windows_race_spatial_sound.md)
is retained. Changes to generated siblings earn no additional acceptance;
qualification freshly links the actual index and replays the complete ledger.
The separate [whole-game controls](../game_smoke.md) on `8c62ecd` predate this
sound body. No exhaustive tracks, multiplayer, timing, pixel or audio fidelity
is established. Use `python tools/port_status.py` for live counts and dispositions.
