# Complete results UI root

Owner race_results_ui covers the contiguous14688-byte root at RVA38A60.
Original SHA256 d32d1479a5e49c597807e55a4cef8a9b9bce594d357ba9896b9b13d962eee9ba.
Identity-first read-only/discard transcripts build/race-results-ui-ghidra.json
and build/race-results-ui-data-ghidra.json retain the full instructions, sole
caller437EB2 and complete data reads. An independent Capstone map accounts for
3983 instructions and16 actual direct callees, all already sourced. The caller
passes no arguments and ignores the result. Active human racers cause an early integer0 return;
otherwise native return is height-1 after restoring the raster context.
Original filename, source language and TU boundaries remain unknown.

## Native frame and assembly exception

The220-byte consumed frame has a Point2D at0, an untouched word at8, half-height
at12, eight initialized rank words at16, four swap-name bytes at48, eighth-height
at52,48 text bytes at56, nine score/scratch words at104 and two40-byte menu texts
at140/180. These are observed views, not string capacities or safe array bounds.
The unbounded rank writes and sprintf swaps intentionally cross these views.
REP STOSD initializes only the eight rank words and retains incoming DF.

This root uses a documented original-evidence symbolic assembly exception for
the entire native frame/access/flag/private-x87 schedule. It preserves unaligned
split-word record swaps, observable failure contexts, untouched stack values,
unchecked input indices, native integer overflow and extended FSIN/FTOL equations.
VC4.2 long double is binary64 (asserted in the complete source); normal C values
cannot express the extended ST(0) argument. The pinned compiler's complete C
frame/access/x87 failures are separately measured in windows_race_player_hud.md;
no C implementation or C match of this root is claimed. The source names real
C data and actual production callees. There are no opcode payloads, copied
instruction arrays, _emit, fake padding, trimmed extents or added guards.
Ghidra's cached signatures sometimes invent EDX arguments/64-bit text widths;
actual original stack operations and known source ABI take precedence.

## State and data

Page state uses the canonical PlayerCarChoice cell5530A8. States0/2/4/6 publish
1/3/5/7 before rendering. State8 renders two-player totals. All font-alignment
stores,320/640 reinterpretations of the same surface, shade-pointer changes,
partial status publications and repeated live state reads retain original order.
The scene-resolution call happens before the active-human early-return check.

The ranked-player view begins525E70; its preceding word525E6C is the existing
scenery-particle pointer. The totals view begins553040 and sorts through the
preceding word55303C. Both are unbounded views into the adopted whole zero
region; no allocation extents are inferred. Shared finish transform563D70,
finish X/Y arrays552D90/552DF0, timers6192A0 and all existing HUD handle arrays
retain canonical owners. Credit sprite5287E8 becomes an exact typed external
view in the whole shared backing, preserving its adjacency to alternate/tall
handles. State word601664 is cleared only on the native successful branch.

Record writes use the canonical packed1431-byte game-saved-settings copy at
6393A0. Championship progression, best times and names are written at original
unaligned offsets and120-byte track strides; overlapping4-byte name copies
and split binary64 swaps remain native. No replacement settings or repaired
name/record layout is introduced. Retry/quit reuse the already exact1260-byte
pause-menu table. The points word table is the existing nine-word ghost-save
view including its preceding floating-constant tail; rank0 is not repaired.

New strings are full original six-language tables with original custom glyphs,
NUL padding and strides. Numeric coefficients are typed binary64 initializers.
The complete default-profile source emits14726 bytes/1196 references. Original
count-one shift encodings are shorter; the complete-owner /G5 experiment in
matching.json tests those native forms without altering other owner profiles.
All103 existing race function bytes and relocation lists remain unchanged after
externalizing the canonical credit-sprite definition. New source data adds
5100 string bytes and136 numeric bytes; the whole existing1260-byte pause table
also independently agrees with the original.

The /G5 whole-owner build emits the original14688-byte isolated COMDAT with1196
verified references and no differing instruction/operand bytes. There are32 new
global correspondences and four zero-region views,634 labels total. Numeric zero
producer bytes, the whole1634848-byte backing and all existing labels stay intact.

## Validation scope and unfinished work

The218 paired machine-code fixtures have203 returns,14 deliberately guarded
faults and one bounded nonreturning observation. They execute all3983 original
parent instruction starts, all373 prompt-child starts, all16 FTOL and12 CRT RNG
starts, and17/20 normalized RNG starts (its error path is not observed). Source
execution runs five actual functions and cannot fall back to original executable
instructions. Thirteen explicit graphics, formatting, audio and resolution
service models remain; this is not native game/rendering/audio acceptance.

Compare full game/fixture memory, ordered call arguments and text, GPR/flags/ESP,
x87 values/control/status and normalized fault PCs. Thirty-seven complete typed
source-data records (7494 bytes) authenticate all new initializers and the reused
text/points/RNG tables. Record probes include both local players, all seven valid
track records and the unchecked next record view,14-character names overflowing
four-byte swap fields, precision/rounding profiles, inherited DF, signed geometry,
page/rank bounds, readonly pages and live callback changes. There are380
independent oracles:201 context restorations, two early returns,41 transitions,
81 surface clears,24 localized titles,16 record sorts, six total-score sorts,
eight difficulty unlocks and a live-rank publication.

With ghost ordering enabled and six racers, the original row loop repeatedly
resets its cursor to0/1 rather than advancing through the larger racer count.
A200000-instruction bounded observation agrees in both lanes; valid one-racer
ghost cases return. Production code receives no new guard, cap or timeout.
A service callback that changes the rank table between the two-player selections
also demonstrates the original live lower-player read; no copied snapshot is added.

All1079 prior source function bodies, complete bytes and relocation lists must
remain preserved. Required full completion,191 tests, source/data/DB audits,
export checks and the normal actual-index rebuild gate bind the final inputs.
Expected progress is647 relocation matches,430 differences and1 blocker among
1078 reconstructed functions;52 inventoried routines remain unreviewed. This
closes the last unsourced direct child of viewport36990, whose complete5784-byte
body remains unsourced. Collision coordinator22680/3989 also remains unsourced.
Lisa_DrawPerspectiveRows537DC is still the sole unproved complete-region map.
Complete linking, original executable layout/metadata, whole-image equality,
two independent clean links and native game acceptance remain unfinished.

## Pure C port

`Race_UpdateResultsUi` (`0x38a60`) is now implemented in readable assembly-free pure C in
`decomp/src/race_results_ui.c` (12,200 bytes compiled under pinned VC4.2 `/TC`,
down from 14,688 bytes of original assembly and 4,297 source lines to 1,195 lines).
The port preserves:

- Optional `g_ScreenSizeSetting` reset and `Race_ConfigureScreenResolution` call before the active-human early-return `0` gate.
- Page transitions `0 -> 1`, `2 -> 3`, `4 -> 5`, `6 -> 7`, and `8` two-player totals, including font alignment toggles, `0x25800`-byte surface clears, `320`/`640` dispatch reconfigurations, `g_raceNetworkState[0] == 4` waiting-host banner, `g_gameMode == 3` elimination layout, and `g_SystemFonts[6]` measurement on the `game_mode == 0` continue prompt.
- Live `g_CurrentTrackIndex` reads, unaligned split-word 32-bit record swaps, and overlapping 4-byte `sprintf` name copies in `g_gameSavedSettings`.
- All 12 `_g_raceGhostStyleScores` (+28) consumers checked by `tools/ghost_scores_storage.py` and all 27 `push offset _g_logStringFormat` sites checked by `tools/menu_label_layout.py`.
- x87 unordered (`<` and `<=`) float comparisons via explicit NaN bit checks, inline `fsin` rejection-wave calculation (zero external `_sin` import), trophy scaling, particle loop side effects, and the original `ebx` loop-cursor reset (`i = slot;`) inside the ghost-ordering branch.
- Full 8-field `g_menuRasterContext` restoration, `g_raceNetworkState[0] == 2` suppression of `Race_DrawResultsPrompt`, and native `g_gameHeight - 1` return value.

Differential verification (`race-results-ui-v1`, `tests/race_results_ui/run.py`)
binds the 7 static helper routines out of the compiled `race_results_ui.obj` alongside
`_Race_UpdateResultsUi` and passes 20/20 cases byte-for-byte against original `0x438a60`,
19/20 mutation detections (return `height - 1` vs `height`; the early-return case
is unaffected), and native caller `0`/`86`.
