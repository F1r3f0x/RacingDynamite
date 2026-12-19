# Windows race hotkey reconstruction

## Pure C behavior at RVA 0x20EB0

The [review](../../tracking/behavior/0x20eb0.json) and
[dispatcher replay](../../tests/race_hotkeys/run.py) supersede the historical
assembly exception below. Both arrows share one CD selection path. Left wins
when both are held. With media present, mode zero selects the course track
capped at the track count. Mode −1 truncates the scaled random sample plus
one, even with zero tracks. The VC4.2 C expression keeps the product on the
x87 stack until conversion.

Sampling the race timer before comparing it to the named −1.0 sentinel
preserves x87 C0 on either side of the threshold. Enter in results state 1
stores state 2 and the value 6 at 0x553280 before advancing the camera.
State 3 clears 0x553070 before writing the last racer index and camera.
The replay checks these stores, held-key order, prompt responses, buffer
clears and playback requests. It models external services and uses controlled
random samples. The [native caller](../../tests/race_hotkeys/caller.c) checks
repeat suppression, release, extended Enter and cancellation. Actual CD
playback, graphics, timing and race completion remain outside this review.

## Historical reconstruction

Owner: input, complete production decomp/src/input.c. Scope is the complete
RVA20EB0+3342 body, with shared state supplied by race, platform, game_state,
audio, menu, race_state_reset and the existing packed game settings. Baseline
8638034 has417 relocation-aware matches,463 different,two blocked among882
reconstructed functions. This batch adds the full handler; it does not reconstruct
or split the original application translation-unit layout.

## Authenticated instructions, callers and state

Target SHA2567665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
The original3342-byte FPO extent hash is
ac1ffd9a0ffb98fcfd32bfb52c9e80b6b15376e1088d76a6865f0f1e012ebeb2.
Identity-first Ghidra receipts are build/input-hotkeys-ghidra-next.json and
build/input-hotkeys-tail-ghidra-next.json. Both disassembly pages cover all796
instructions; the second page reports has_more=false. Caller xrefs are the two
original Game_StateDispatcher CALLs417832 and4179E7, with surrounding raw reads
retained. Capstone independently decodes every byte in the full original extent
in build/input-hotkeys-original-next.asm. No original instruction bytes are
installed in production objects.

The earlier dependency analysis is superseded: all fourteen direct callees now
have source definitions. The handler uses real Input_ReadHeldNative,
Screenshot_SaveTGA, Race_ConfigureScreenResolution, Race_SelectHudLayout,
Race_RebuildHudAssets, Race_InitGraphicsScene, Race_RecalculateStandings,
Timer_GetDeltaTime, Audio_SilenceOutputThunk, Audio_CheckCDMediaPresent,
Audio_InitCDTracks, Audio_PlayCDTrack, Random_GetUnitFloat and compiler-private
_ftol. Zero stack arguments and ordinary RET establish the source entry ABI;
incidental EAX is not declared as an output. The duplicate DOS-era hotkey body was removed from dormant main.c so the
ownership gate sees one Windows definition. Its original text is retained in Git
history and a build receipt. The remainder of main.c is untouched; it is not a
production translation unit, Windows evidence or part of this implementation.

Existing canonical storage is reused. Loaded settings offsetsF7 and593 retain
DWORD music/language views, including their unaligned addresses639497/639933;
there are no new scalar copies. Network mode/phase alias the original12-byte
raceNetworkState at552F10. Existing RaceStandingFields supplies rank39C,
finish-group3A0 and quit/finish528 with assertions; record stride484C is explicit.
The original4BEC access is second racer plus3A0. No guessed racer-array capacity,
null check or new input-range validation replaces original memory accesses.

The only new writable state is the canonical four-byte race-owned word563D68.
Identity-first xrefs and raw producer reads are retained in
build/input-hotkey-state-ghidra-next.json and the tail receipt. Original DWORD
writes4396DC/4397E5/4398FC/439A0C/439A80 belong to the unreconstructed results
producer38A60; reads42133C/4213D0 and441FC3 share it. Loader zero fill is checked
through the target's mapped virtual image, not assumed file bytes. The full
results producer and vehicle-controls bodies remain unreconstructed.

## Source behavior and compiler constraints

Held-key responses must equal1; bytes2/255 do not count as pressed. Key scans
remain ordered and short-circuited, including Enter/extended Enter and the repeated
language-specific confirmation scans. The shared last-key word suppresses actions
and is cleared only when no recognized key path set the local flag. Confirmation
and pause branches retain their original asymmetric updates; the N action does
not set last-key to31. Signed wrap tests, 32-bit dimension products, byte tails and
in-place racer state changes retain original behavior without bounds correction.

Pause/resume clears exactly the positive signed width*height byte count, using
DWORD writes followed by the remaining bytes. Real timer results are discarded.
Two random music paths preserve CALL Random_GetUnitFloat, FILD signed track count,
FMULP, FADD1.0, CALL _ftol without storing ST(0) as a C float/double temporary.
This small inline-assembly exception uses the existing compiler-private x87 input
ABI; ordinary C temporaries would round the extended intermediate too early.
The remaining handler is ordinary vintage C.

The source -1.0 literal is important: naming a const object caused VC4.2 to reverse
the FCOMP operands and change x87 C0. Reordering the equality expression did not
fix that. Using the literal restores original operand order and all observed x87
status bits. The rejected trial receipts remain in build. The compiled literal
$T25149 is unique across the94 complete objects and its8 bytes agree with the
original479A20 operand. Named immutable1.0 g_inputHotkeyOne agrees with479A28.
The compiler retains4 alignment bytes and both8-byte cells in input's enlarged
readonly section; their current source order is not an original linker-layout
claim. No generated bytes or padding are trimmed.

## Recovered address correspondences

All new mappings below name existing canonical definitions or the explicitly
owned new cells. Instruction operands, existing authenticated timer/standings
records, packed settings views and compiled scalar extents are audited. Private
compiler literal identity is checked for uniqueness, not guessed from its name.

| COFF symbol | Original VA |
|---|---|
| `_g_ScreenSizeSetting` | `0x00527F28` |
| `_g_variable527F70` | `0x00527F70` |
| `_g_variable5285C8` | `0x005285C8` |
| `_g_gameQuittingPlayerIndex` | `0x0054F9A8` |
| `_g_CurrentCdTrackNumber` | `0x00552E54` |
| `_g_ChampionshipCredits` | `0x00552F28` |
| `_g_gameHostQuitFlag` | `0x005532AC` |
| `_g_variable563C18` | `0x00563C18` |
| `_g_gameHostRestartFlag` | `0x00563CE4` |
| `_g_CinematicCameraAngleState` | `0x00563D20` |
| `_g_raceResultsSelection563D68` | `0x00563D68` |
| `_g_raceExitFlag563D88` | `0x00563D88` |
| `_g_variable5DAFF8` | `0x005DAFF8` |
| `_g_raceCdTrackTable497EB8` | `0x00497EB8` |
| `_g_inputHotkeyOne` | `0x00479A28` |
| `_g_timerFrameDeltaAccumulator` | `0x00603AD0` |
| `_g_timerFrameRateEstimate` | `0x00494984` |
| `_g_raceTime553090` | `0x00553090` |
| `_g_raceFallbackOrder` | `0x004972B0` |
| `_g_raceOrderingResult6035E0` | `0x006035E0` |
| `$T25149` | `0x00479A20` |

## Verification and remaining work

Focused full-unit VC4.2 compilation yields3506 bytes against3342: different,
not a function match. No padding, truncation, branch patch, original-code blob,
removed assertion or relaxed matcher is used. The full workflow must preserve all
417 established matches and export authoritative SQLite plus both dashboards.

Component evidence is retained beside the focused manifest as
input-hotkeys-component-audit-next.json. It compares4720 original/source cases:
4334 full handler returns and386 bounded prefixes. Actual source held-key, timer,
_ftol and standings bodies execute, across four complete production objects;
65738 held-key entries,122 timer calls,67 ftol calls and6 standings calls are
observed. Mutable state, call order, x87 control/status/tag and ABI agree, with
2799 independent no-exact-one-key reset checks. The final source has no observed
x87 condition-code difference; rejected named-constant trials are not successes.

Prefix cases stop before117 screenshot,180 resolution,85 graphics-scene and4 CD
media-check entries. No helper or API return is fabricated and there are no
service models. These are explicitly bounded observations, not full subsystem
integration successes. Random-track instruction chains and literal data are
statically audited; their post-CD execution is not covered by these cases.
Native gameplay/input/audio/graphics, invalid pointers, asynchronous mutation and
exhaustive key sequences remain outside this evidence. The handler stays unfinished
until full relocation-aware matching and production integration are achieved.

A batch audit verifies every old function's instruction bytes and normalized
relocations, preserving local numeric-label renaming while checking the same
section/value/data targets. Existing94 units retain their prior runtime material,
except the documented input readonly append and one four-byte race COMMON symbol.
Complete workflow,163 repository tests, fidelity, provenance, import/factor data,
export checks and the actual-index rebuild gate are required before commit.
The two discontiguous code-region blockers, remaining missing production callees,
original executable layout and byte-for-byte executable equality remain open.
