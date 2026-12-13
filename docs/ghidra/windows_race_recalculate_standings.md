# Race_RecalculateStandings (0x00440C90)

## Provenance and extent

- Target: `Ignition/Ignition/IGN_WIN.EXE`; local SHA-256
  `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
- Ghidra reports `FUN_00440c90` at VA `0x00440C90`, RVA `0x40C90`, with body
  through `0x004410B9` inclusive (1066 bytes). This agrees with the authentic
  FPO candidate extent in `.text`.
- The complete local PE extent hashes to
  `b5ff7325c5ca1f8e3b40cd94ef48b1cf770633c14d15d75616900e2508f6ef22`, matching
  the active Windows inventory.
- Ghidra displays `undefined __stdcall FUN_00440c90(void)`. The body has no
  explicit stack arguments and exits through plain `RET`; with no arguments,
  this does not distinguish cdecl from stdcall or establish the return type.
  It preserves EBX, ESI, EDI and EBP.
- The user-provided operating assumption is that authentic `IGN_WIN.EXE` is
  open in Ghidra. The bridge reports the function and its callers; this is not
  an automated program-identity check.

## Callers and observed behavior

Ghidra's read-only xrefs report calls from `Input_ProcessRaceHotkeys` at
`0x004214A3` and `Race_ResolveVehicleCollisions` at `0x0042298A`. The body
recalculates per-racer ordering from the live racer array at
`g_pGameRacerStates` (`0x005DAFFC`) using its `0x484C` stride. It makes no
external calls.

The first phase computes an integer progress key for each racer. For active
racers, the key combines lap count, the absolute current road-node index, a
track-dependent multiplier, and a per-racer value at `+0x608`. A condition on
`+0x378` can remove the road-node contribution. For racers whose quit/finished
flag at `+0x528` is one, the key instead combines lap count, racer count,
`+0x3A0`, the same track multiplier, and `+0x608`; the Time Trial branch uses
the opposite sign. In the non-Time-Trial branch, a comparison between two
double globals can subtract 11 from the key. The full key array is bubble-sorted
descending, swapping racer indices with it, and the resulting one-based order
is written at `+0x39C`.

A second phase finds pairs of finished racers whose `+0x3A0` values match.
For each matching group, it sorts all racers' doubles at `+0x3A4` ascending
and writes one-based positions back to `+0x3A0`. Existing Windows lap-timing
evidence identifies `+0x3A4` as the race-time snapshot. This phase's treatment
of racers outside the matching finished group is retained as observed: the
whole-race temporary order is written back whenever a pair triggers the sort.

Two later overrides are also present. When the comparison condition on the two
double globals is met and racer zero is active, a fixed order table at VA
`0x004972B0` replaces all `+0x39C` values with table entries plus one. When
global `0x00553068` equals one and racer zero is active, a comparison of the
first sorted key against a signed 16-bit value in the track table at
`0x00563D7C` can set racer zero's `+0x39C` to one or two and write one or two
to global `0x006035E0` before returning.

## Field and state limits

The following meanings are supported by independent Windows evidence or by
this body's direct use:

| Address/offset | Supported interpretation | Evidence and limit |
|---|---|---|
| `0x006192F0` | Racer count | Loop bound; race evidence says typically 1–8. |
| `0x005DAFFC` | Racer-state array pointer | Network and race routines use the same `0x484C` stride. |
| racer `+0x364` | Current road-node index | Authenticated Windows code elsewhere reads this as a track-node index; this routine uses its absolute value. |
| racer `+0x374` | Completed-lap count | `Race_UpdateLapTimes` compares it with the race lap limit. |
| racer `+0x378` | Unresolved gate | Tested for zero before suppressing node progress; no trustworthy Windows semantic name established. |
| racer `+0x39C` | Overall order written by this routine | Also read as rank by `Race_UpdateLeader`; no broader layout claim is made. |
| racer `+0x3A0` | Tie-group input and finish-time order output | The same field is read before and written during tie ordering; its lifecycle and wider meaning remain unresolved. |
| racer `+0x3A4` | Race-time snapshot | Independently named by Windows lap-timing evidence; sorted ascending here. |
| racer `+0x528` | Quit/eliminated flag | Confirmed by Windows lap-timing and network-event evidence. |
| racer `+0x608` | Progress-key contribution | Directly observed input; semantic field name is unresolved. |

The active track spline-section count is already named at VA `0x005287F8`.
The comparison uses the binary64 constant 250.0 at VA `0x0047A9B8`. The
fallback data at VA `0x004972B0` is eight DWORDs initially set to
`[0,1,2,3,4,5,6,7]`. The saved-settings loader at RVA `0x19260` mutates this
same table, so standings must read its live values.
Global roles remain address-backed for `0x005285D8` (elapsed-time comparison),
`0x00553068` (special order mode), `0x00563D7C` (track-record table), and
`0x00552F54` (track-record index); their wider initialization/lifecycle is not
established here. The older `VehicleState` layout in `docs/ghidra/structs.md`
is DOS evidence and is not a valid Windows structure definition.

## C89 reconstruction and differential validation

`Race_RecalculateStandings` is implemented in `decomp/src/race.c` under the
existing `race` owner. The partial `RaceStandingFields` record names only
fields directly consumed or written by this routine. In particular, the
binary64 at `+0x3A4` is represented as two DWORDs in the view because its
authentic address is only four-byte aligned; reading it for tie sorting uses
the verified byte address. Natural eight-byte C alignment had shifted later
fields and was caught by differential testing before acceptance.

`uv run python tools/verify_race.py` compiles the complete production
`race.c` translation unit with the provisional GCC `-m32 -std=c89 -pedantic-errors
-Wall -Wextra -Werror -O2` validation settings, links a focused validation DLL,
and compares the C body with the authentic PE body in Unicorn. The latest run
passed 2,203 total race-suite trials, including 96 standings cases covering zero
through eight racers, signed and boundary values, elapsed-time branches,
time-trial scoring, matching finish groups, fallback ordering, special result
overrides, randomized fallback-table values, racer-record bytes, result/reset
globals, and callee-saved registers.
The verifier records compilation and emulation results independently.

This is an emulated component result, not native invocation through the game's
race loop. No rebuilt playable executable, native race, or whole-game startup,
menu, rendering, input, audio, results, and menu-return validation is claimed.
The original compiler remains unidentified; the provisional compiler and its
flags are not evidence of original code generation. The zero-argument body
does not distinguish the original calling convention or return type, and
linked instruction equality is not claimed.

## Tracking and next evidence

RVA `0x40C90` is reconstructed and assigned to the existing `race` owner based
on the bounded body and differential contract above. The unknown gate at
`+0x378`, finish-order lifecycle of `+0x3A0`, progress adjustment at `+0x608`,
and several global initialization paths remain limitations; they are not
required to assert their unverified wider semantics. Native integration into a
rebuilt game is the next acceptance boundary.
