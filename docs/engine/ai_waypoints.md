# Ignition (1997) Track Splines & AI Waypoint Subsystem (`IGN_WIN.EXE`)

## Overview

AI navigation, checkpoint timing, and road-progress tracking in `IGN_WIN.EXE` combine three track asset files with four active C modules:

1. **`.PLC` ([plc.md](../formats/plc.md)):** Placed objects, 12-bit archetypes, and packed segment flags.
2. **`.MSH` ([msh_tri.md](../formats/msh_tri.md)):** Local submesh vertices used to derive road rails.
3. **`.TRI` ([tri.md](../formats/tri.md)):** 500-byte road-chunk records giving rail vertex indices and fork-split flags.

---

## 1. Segment Flag Unpacking (`Race_InitTrackSegments`, VA `0x0041B360`)

During race loading, [`Race_InitTrackSegments`](../ghidra/windows_race_init_track_segments.md) allocates `g_TrackSegmentTable` (`count × 12` bytes), unpacks bits `12..15`, `16..23`, and `24..31` of each `.PLC` record's `model_type` DWORD into the table, and masks `model_type &= 0x0FFF` in place.

---

## 2. Road Chunk Sequencing (`decomp/src/race_road_sequence.c`)

Track road segments are ordered into `g_pTrackRoadSequence` (VA `0x00552F60`, 24 bytes per section — supporting mainline and fork branches). `g_roadPlacementLookup` (12-byte `RaceRoadPlacementIndex` entries) maps `.PLC` placement indices back to ordered road sections.

---

## 3. Spline Construction (`Race_LoadTrackSplines`, VA `0x00414E40`)

Implemented in [`decomp/src/track_spline_load.c`](../../decomp/src/track_spline_load.c):

1. Allocates `g_pRacerStats` (`g_NumRacers × 124` bytes) and copies the compiled-in 11-row × 9-double `g_trackSplineModelTuning[11]` table (scaling `values[0]` by `0.7` for tier `1` or `0.4` for tiers `2`/`3` per `ign_win.btz` `+0x00C`, and truncating `values[8]` to `int32_t`).
2. Allocates the `TrackSplineNode` pool (`1,500 × 75` bytes, [`track_spline_load.h`](../../decomp/include/track_spline_load.h#L7-L13)) and reads `<TRACK>.TRI` (`g_pActivePLC[0] * 500 + 4` bytes, ignoring the 4-byte header word).
3. Calls `Menu_ComputeTrackCentroid` (VA `0x00415EE0`) and `Menu_FindTrackSplineNode` (verified in [menu-spline-helpers.md](../ports/menu-spline-helpers.md)) while emitting 75-byte nodes with `+0x6400` (`25,600`) added to X and Z. Fork records (`split == 1` or `2`) emit two nodes joined at the midpoint.
4. A second pass fills `float heading[8]` (`+42..+73`) and four inset coordinates (radius `18.0`).

Diagnostic helper `Menu_DumpAISplineLists` (VA `0x004161C0`, `decomp/src/menu.c:4353`) dumps `g_pTrackSplinePointers` to `ailists.txt` (see [misc_formats.md](../formats/misc_formats.md)).

---

## 4. AI Setup & Runtime Control (`race_ai_setup.c`, `race_ai_control.c`)

* **Setup:** [`decomp/src/race_ai_setup.c`](../../decomp/src/race_ai_setup.c) initializes per-racer AI flags from `g_pGamePlayers`.
* **Per-tick control:** [`decomp/src/race_ai_control.c`](../../decomp/src/race_ai_control.c) reads the active road section (`racer + 0x364`), evaluates lateral progress (`stats + 0x58`), picks fork rails at `g_aiDecisionPoints` using `stats + 0x20` and a random sample (`stats + 0x6C`), computes curvature/slope speed limits against `g_pRacerStats` weights (`+0x00`, `+0x10`, `+0x18`, `+0x38`, `+0x40`), runs stuck/recovery steering (`stats + 0x60`), and triggers turbo when `racer + 0x534 == 100.0`, grounded, and straight.
