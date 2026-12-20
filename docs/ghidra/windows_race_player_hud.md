# Complete player HUD root

Owner race_player_hud covers complete RVA3EF30/6284 (SHA256
c07b89cd7de8874b5fcadfc1a02d3a258172074369afba24d5b67706fdc6e09a).
Identity-first read-only Ghidra transcripts build/race-player-hud-ghidra.json
build/race-player-hud-details-ghidra.json and
build/race-player-hud-lifecycle-ghidra.json retain all instructions, callers
437BA7/437E0C and initialized data evidence. Independent Capstone traversal
accounts for1673 instructions and12 actual direct callees, all already sourced.
The caller passes a signed player index and a second raw DWORD; the latter is
forwarded to40840, whose body does not consume it. Original filenames unknown.

The native frame has132 bytes: racer offset, Point2D, unused gap, top, temporary,
bottom, player offset, progress height, eight binary64 scratch/progress values
and32 text bytes. Double index8 overlaps text; index12 reaches the return address.
No cap, bounds checks or invented object extent may be introduced.

The road-icon instruction at43FCCC uses497D74 + style*80 + icon*4. This is four
bytes before the80 initialized words497D78..497EB8, immediately after the last
word of the existing112-byte wide coordinate record. Its unchanged numeric
initializer moves intact to the new owner; the old owner retains an exact typed
extern. Defining new data before old C bodies changes VC4.2 register scheduling,
so the new table must not be inserted into the existing production owner. Original rebuild41F4F1 and init41EA71 independently publish497D08 into
coordinate-pointer553780;41F4E7/41EA67 publish the asset-table pointer563D8C.
The following independently owned CD-track data begins497EB8. Retain all four observed20-word rows and the
preceding coordinate word in one compiler contribution; do not duplicate it.
A table declaration describes this initialized span, not a runtime range check.

New zero views552D90/552DF0 are indexed with player*40 + six DWORD steps; their
allocation ends remain unknown. A GfxSpriteTransform at563D70 has binary32 scale
and zero angle. The existing canonical HUD asset-table pointer563D8C becomes
an exact typed external view of the whole shared zero backing. Existing buffers,
handle arrays, settings language+593, raster context and timer flags retain
canonical owners and types. Numeric constants and original custom-glyph warning
strings are C data initializers, never instruction payloads.

## Measured source exception

The complete vintage C candidate with scoped private conversions compiles to5734
bytes/310 references, rather than6284. It is retained with its explicit packed
frame in build/race-player-hud-C-candidate.c and .h. The original compiler-bound
build is build/matching/92a047f4b547416cab3515d9214e54cf. Its265 paired fixtures
have250 returns/15 guarded faults: all250 successful x87 exit states and all15
fault register contexts differ. Four NaN countdown cases differ publicly; the
13-racer fixture also differs publicly because native progress[12] overwrites
its return address while the compiler relocates the C frame among other locals.
No successful comparison is inferred from these candidate results. The full
probe/result are archived with that candidate. VC4.2 long double has eight bytes;
one extended jitter operand spans four private FTOL calls and the status flags
and temporary slots have additional lifetimes invisible to ordinary C values.

The adopted complete symbolic schedule retains every original instruction and
native memory/control/x87 access order, including original scheduling NOPs,
uninitialized/overflowing locals and otherwise unused final position writes.
It names actual C data and twelve production callees. There are no instruction
payloads, copied opcode arrays, _emit, fake padding, trimmed regions or guards.
The scope is a measured frame/fault/private-x87 exception; historical source
language and filename remain unknown.

## Behavior and data

Config high DWORD is read before low; only exact signed zero or pause1 disables
jitter. RNG C0 chooses negative drift, including unordered; otherwise positive,
includingexact0.5. Lap clocks snapshot text coordinates/font before formatter
calls. Countdown sentinel equality tests C3 and includes unordered. Mode3 retains
current/total rank, localized last-place notifications, live player targeting,
reverse progress traversal and the extra player1 draw. A negative road uses the
alternate half of its24-byte record, with two's-complement magnitude including
INT_MIN. Warning flash uses the original signed division/modulus, unclamped
indices and pause/network conjunction.

Power target is racer+27C times4 with32-bit wrapping; two sequential C0/C3 tests
smooth racer+280, with split high/low clamps. Only colors0/1/2 overwrite the
scratch divisor with4.2/2.1/1; unsupported colors reuse its previous words.
The renderer publishes two48-byte triangles with command15/color215, retaining
all live packet/list accesses. The speed child prepares its shared raster
context; the parent deliberately retains it. Three countdown sounds convert
racer Z then X using FTOL low32 and then binary32 integer conversion, before
publishing the beep phase. Finish panels share one binary32 transform; six
40-byte-stride timer slots consume RNGs and publish X/Y/timers, but the final
point assignments intentionally have no additional draw call.

Fifteen binary64 constants120 bytes, nine writable string records175 bytes and
one80-word icon table320 bytes use ordinary C initializers. The combined432-byte
wide-coordinate/icon contribution must retain its canonical adjacency. Four zero
views add no runtime storage outside the existing1634848-byte backing. All old
function bodies, types, arrays, mappings and assertions must remain intact.

## Complete-unit processor experiment

The default assembler profile emits all sixteen SAR EAX,1 instructions with the
three-byte immediate-count encoding, giving6300 bytes after symbolic operands
are expressed in VC4.2's required base-first syntax. Original signed halving uses
the two-byte count-one encoding at every site. The complete-owner /G3 trial also gives6300 bytes. The existing color owner
shows that /G5 emits native count-one SAR instructions; a complete HUD-owner /G5
experiment is recorded in matching.json. Existing unit profiles remain intact.
This tests the whole new unit, with no instruction payload or replacement bytes.

## Validation scope

The adopted complete COMDAT matches6284 bytes with372 verified references.
The285 paired fixtures cover all1673 parent instruction starts, all289 speed
child starts, all16 FTOL and12 CRT RNG starts, plus17/20 normalized RNG starts.
The RNG error path is not observed. Five actual source functions execute; nine
explicit graphics/font/format/sound/notification service models remain. Source
execution cannot fall back to original executable instructions.

The fixtures compare game/fixture memory, service arguments/packets/text, exact
GPR/flags/ESP and x87 values/control/status, plus normalized fault PCs. They
include15 deliberate failures, nonfinite values, all six languages, four road
styles, live callbacks, phase boundaries, invalid indices/colors, overlapping
stack writes, signed direction, both jitter signs and exact RNG0.5. There are102
independent checks: six warning strings,53 countdown/beep phases,16 road icons,
25 finish RNG streams, a clock panel and a two-triangle packet. These are paired
component diagnostics, not execution of production rendering, audio, the full
viewport or complete game.

All1078 previous complete function bodies/bytes/relocation lists and old header
assertions must remain preserved. Required full workflow, source/data/DB audits,
191 tests, export checks and the normal actual-index rebuild gate bind current
production inputs. Expected progress is646 relocation matches,430 differences
and1 blocker among1077 reconstructed functions;53 inventoried routines remain
unreviewed. This root closes one of the two unsourced direct children of36990.
Results UI38A60/14688 and its viewport parent36990/5784 remain unsourced, as does
collision coordinator22680/3989. Lisa_DrawPerspectiveRows537DC remains the sole
region-map blocker. Complete production linking, original absolute layout,
whole-image equality, two independent clean links and native game acceptance
are still unfinished.

## Pure C behavioral port (0x3ef30)

`Race_DrawPlayerHud` in `decomp/src/race_player_hud.c` has been ported from inline
x86 assembly to pure assembly-free C compiled under pinned VC4.2 `/TC /O2 /Gy
/Z7 /G5`. The `.RTEXT$V5` adjacency between `g_raceHudAssetCoordinateWide[28]`
and `g_hudRoadIcons[80]` is preserved so the base-1 road-icon lookup continues
to read immediately before `g_hudRoadIcons` when needed.

Preserved behaviors and edge cases:
- Signed-zero shake config or exact `g_racePaused == 1` suppression, live
  `g_pGamePlayers` reloads, and x87 C0/C3 unordered comparisons via explicit
  IEEE-754 NaN bit checks (`HUD_IS_NAN`, `HUD_NONZERO`, `HUD_EQ_OR_UNORD`,
  `HUD_LT_OR_UNORD`).
- Lap-clock coordinate/font snapshots before `Race_FormatLapTime`, mode 3
  current/total standings and rank selection, sequential power-level smoothing
  with split DWORD clamps, font-color divisor overlay (`0`, `1`, `2`), and
  ordered live writes for the two 48-byte power triangles.
- Warning flash animation with `g_racePaused == 0 || g_raceNetworkState[0] != 2`
  gating, signed road direction lookup and icon clamping, mode 3 last-place
  localized notifications, elimination progress bars, player-1 extra progress
  publication, countdown panels and spatial sounds, finish-panel gating
  (`HUD_IS_NAN(g_RaceTimer) || g_RaceTimer >= 0.0`, caught during differential
  testing), shared `g_hudFinishTransform`, six particle timer slots, and
  unconditional `Race_DrawNotifications()`.
- `Race_DrawSpeedometer` receives `player_index` (its sole consumed parameter); the
  unused `forwarded_word` parameter is retained on `Race_DrawPlayerHud` for ABI
  compatibility.

Verified under contract `race-player-hud-v1`
(`tests/race_player_hud/{caller.c,run.py}`,
`tracking/contracts/race_player_hud.json`,
`tracking/behavior/0x3ef30.json`): 13/13 differential cases passed against
`0x43ef30` (including NaN timer/power finish gating, shake, smoothing,
warnings, road icons, mode 3 elimination, and finish particles), 11/13 detected
the `g_pShadeTable + 1` mutation, and the native caller passed
(candidate exit `0`, negative exit `86`).
Evidence: `build/race-player-hud/a22a719839f2444b87b0d7a1714e9540/result.json`
linked against `build/production-link/cb24385438534121a4b582c7f4c3d16a/result.json`.

Exclusions: end-to-end gameplay rendering/audio, unmasked x87 exception traps,
and intentional stack-overflowing progress arrays (`>= 9` racers).
