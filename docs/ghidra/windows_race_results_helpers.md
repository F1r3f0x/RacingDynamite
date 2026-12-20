# Results prompt and speedometer children

Owner race_results_helpers covers complete3C3C0/1347 and40840/1101. Original
filenames and TU boundaries are unknown. Identity-first, read-only/discard Ghidra
transcripts build/race-results-helpers-ghidra.json and
build/race-results-data-ghidra.json authenticate both complete bodies, sole
callers43C369 and43F4F4, four six-language tables, ten binary64 coefficients and
caller windows to the pinned Windows target. Independent full instruction maps
are retained in build/race-results-43c3c0.json and race-results-440840.json.
The prompt takes no arguments; speedometer takes one signed player index.
All eleven distinct direct callees already have complete source. This closes the
last unsourced direct children of38A60 and3EF30; those two UI roots and their
viewport36990 parent still require complete implementations.

## Native behavior

The prompt scans live racer ranks into eight otherwise-unused native stack words.
Unbounded finish counts can overwrite the caller return address; no new cap or
initialization. It retains discarded width measurements, all six custom-glyph
language spellings, waiting/play-again/continue branches, live font-alignment
resets,320/640 surface configurations and overlapping result-row handles.
Network4 takes precedence. Only the nonzero local-mode branch publishes5285C8=1.
Mode3 rows use a different sprite position/background. Order-mode1 reads the next
handle and draws a second row; an index beyond result[5] reaches the neighboring
system-grid handles. The original terminal stage restores game dimensions/shade.

The speedometer bit-tests config low/high words for signed zero and honors only
pause value1. RNG comparison AH bit1 selects-0.04; otherwise+0.04, including the
exact0.5 case. One extended drift remains beneath both origin conversions. Target
speed*2.7 is smoothed by0.25 into racer+290 and clamped only above270. Hardware
FSIN/FCOS retain radii/center sums across all six private conversions. Raster
context, list and48-byte triangle packet are published in the original order,
including three delayed x87 pops. The camera-derived speed uses low32 FTOL bits
and signed absolute arithmetic, retaining INT_MIN, then %.3d formatting. All
racer/player/config/camera indices, font IDs and layout pointers remain unchecked.

## Pure C port (results-prompt-v1, results-speedo-v1)

Both `Race_DrawResultsPrompt` (`0x3c3c0`) and `Race_DrawSpeedometer` (`0x40840`) are now ported
to readable, assembly-free pure C in `decomp/src/race_results_helpers.c`,
replacing the earlier inline-assembly exception. No ABI, declaration, or shared
global ownership changes were required.

- `Race_DrawResultsPrompt` preserves the rank scan, six-language custom-glyph tables,
  waiting/play-again/continue branches, `g_SystemFonts[6]` width lookup, live
  font-alignment resets, 320/640 surface configurations, network-4 precedence,
  mode-3 row positioning, overlapping result-row handles, and terminal
  dimension/shade restoration.
- `Race_DrawSpeedometer` preserves the config signed-zero bit test, pause==1 gate,
  RNG jitter selection (`g_speedJitterMinus` / `g_speedJitterPlus`) with the
  drift product inlined into both `px`/`py` expressions to match x87
  extended-precision rounding in the jitter-plus case, target speed smoothing
  and `> 270` clamp, `sin`/`cos` needle/arc vertex geometry, 48-byte triangle
  packet publication, and camera-derived `%.3d` speed formatting.
- Behavioral contracts in `tracking/contracts/race_results_helpers.json`
  (`tests/race_results_helpers/run_prompt.py` and `run_speed.py`) verify
  `results-prompt-v1` (5 cases, 3 mutation detections, native caller) and
  `results-speedo-v1` (6 cases, 6 mutation detections, native caller) against
  the pinned Windows original.
- Limits: these contracts test isolated helper calls with stubbed graphics,
  font, background, and raster service boundaries; full native rendering and
  gameplay verification remain tracked separately in `docs/game_smoke.md`.
- Note on symbol naming: existing `sub_00XXXXXX` names are kept for this
  behavioral commit to preserve contract/relocation stability; legible renaming
  is tracked for the post-port rename pass.

## Complete source exception (historical)

Complete vintage C candidates use explicit44-byte frame views and scoped x87;
they emit1320/1053 bytes rather than1347/1101. The corrected candidate and its
exact compiler-bound diagnostic are retained in build/race-results-C-candidate.c,
build/race-results-C-probe.py and build/matching/808fc7dd7d27404580dd6cf51778ee64.
Its111 fixtures expose twelve private fault-context differences and one public
fault-address difference: null config faults at+3C in C, but+38 in the original.
The register allocation, otherwise-unused rank writes, font publications and
packet accesses are observable at faults. VC4.2 long double is eight bytes;
ordinary temporaries cannot express the retained extended stack.

Adopted symbolic inline assembly preserves the complete access/frame/control/x87
schedule and original internal scheduling NOPs. It names real C data and actual
production callees. There are no opcode payloads, _emit, manufactured padding,
partial regions, new guards or synthetic production callees. Original44-byte
frame descriptions and layout assertions remain explicit. This is a measured
compiler/fault exception, not a claim about the historical source language.
Both complete COMDATs match relocation-aware:1347/106 refs and1101/81 refs.
Original hashes:02e532b3fda472ac45ccb9d046edc4174c491ec05069f1719ef3360201b469c2
and803d05cbbb06cf0654c5e8c81f191e344a7ab112671e593d45ee4eb619e03b3f.

## Shared data ownership

Thirteen canonical HUD handle/layout/surface definitions in race.c become exact
typed extern views into the adopted shared zero region. Existing array types and
counts are preserved, including known gaps. Ten handle labels cover5286F4..5287F4;
result-row overreads reach system-grid handles in the same backing. Layout pointer
cells553770/553780 and surface cell563D40 reuse their original owners. The complete
original init2574/rebuild1233/release467/layout107-byte functions confirm these
operands, as recorded in build/race-results-canonical-global-operands.json and
[the earlier complete lifecycle inspection](windows_race_hud_lifecycle.md).
The new helpers independently reference the surface cell. No allocation capacity,
additional buffer, new original address or zero span is inferred from adjacency.
All103 previous race function bytes and relocation lists remain unchanged.

Four original six-language tables retain ASCII/custom-glyph spellings and zero
padding at30/45/30/50-byte strides (930 bytes). Ten readonly binary64 values are
0.5,0.04,-0.04,2.7,0.25,270,180,0.017453292519943334,90,3.6. The writable %.3d
format has five bytes including NUL. All1015 new initialized bytes are numeric/
string C initializers and authenticated from complete compiled objects. They do
not establish full original initialized-data placement or out-of-view extents.
Font flags, language and raster-context interiors use existing canonical types.
There are28 new correspondences and13 new zero labels,626 labels total; the
whole1634848-byte zero region and its numeric producer source remain unchanged.

## Validation and remaining work

The113-case paired diagnostic has97 returns and16 deliberately guarded faults.
It executes all662 original helper instruction starts, all16 FTOL and12 CRT RNG
starts, and17/20 normalized RNG starts (its finite-range error branch is not
observed). It checks game/fixture memory, calls, exact GPR/flags/ESP, x87
values/control/status and normalized PCs, including corrupted return addresses.
The source lane executes five actual functions and never falls back to original
executable instructions. Nine explicit graphics/font/background/raster/format
service boundaries remain; no native rendering/game claim is made.
Independent checks cover32 prompt texts,37 state restorations, a zero-radius
triangle, and result/system-grid overlap. Frame offsets, both jitter branches,
exact chance equality, languages, mode/network precedence, live pointer/count
changes, nonfinite arithmetic, precision/rounding profiles and failures are tested.

Required final completion, source/data preservation audits,191 tests, export
checks and the normal actual-index gate must pass against current inputs.
Expected progress is645 relocation matches,430 differences and1 blocker across
1076 reconstructed entries,54 unreviewed,101728 unique matched code bytes.
Different/blocked results remain unfinished. Current linking still needs22680 and
36990; their dependencies, absolute layout, initialized metadata and native
startup/menu/input/audio/race/shutdown acceptance remain incomplete. These two
function matches do not establish exact executable equality.
