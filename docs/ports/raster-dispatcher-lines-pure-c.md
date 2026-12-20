# Final Raster Dispatcher, Quad, and Line Pure C Ports

This batch converts the final 7 remaining functions (`6` assembly, `1` hybrid) to
assembly-free pure C compiled with pinned Visual C++ 4.2 `/TC`, completing the
803/803 Windows pure C port in `RacingDynamite-port`.

## Functions Ported

| RVA | Symbol | Owner | Original Size | Pure C Size | Contract |
| --- | --- | --- | ---: | ---: | --- |
| `0xc720` | `Menu_ExecuteRasterCommands` | `decomp/src/menu.c` | 32 B (hybrid) | 14 B | `menu-execute-raster-v1` |
| `0x38030` | `Race_ExecuteRasterCommands` | `decomp/src/race.c` | 32 B (asm) | 14 B | `race-execute-raster-v1` |
| `0x4f0e9` | `Lisa_ExecuteRasterCommands` | `decomp/src/lisa3d.c` | 250 B (asm) | 519 B | `lisa-raster-dispatcher-v1` |
| `0x4f1fb` | `Lisa_DrawRasterLookupLine` | `decomp/src/lisa3d.c` | 3,357 B (asm) | 41 B + shared helper | `lisa-lookup-line-v1` |
| `0x51747` | `Lisa_DrawRasterFlatLine` | `decomp/src/lisa3d.c` | 2,242 B (asm) | 1,001 B | `lisa-flat-line-v1` |
| `0x549a3` | `Lisa_DrawRasterShadedLine` | `decomp/src/lisa3d.c` | 3,235 B (asm) | 41 B + shared helper | `lisa-shaded-line-v1` |
| `0x55648` | `Lisa_DrawRasterTransformedQuad` | `decomp/src/lisa3d.c` | 631 B (asm) | 468 B | `lisa-raster-quad-v1` |

## Key Implementation Details

- `decomp/include/lisa3d.h` updates declarations for `Lisa_ExecuteRasterCommands`,
  `Lisa_DrawRasterFlatLine`, `Lisa_DrawRasterShadedLine`, and
  `Lisa_DrawRasterLookupLine` to typed C signatures while preserving the
  `LISA_RASTER_DISPATCH_BYTE_VIEW` guard used by `decomp/metadata/lisa_command_tables.c`.
- `Lisa_ExecuteRasterCommands` initializes all clip and context globals identically
  (including signed-safe shifts and `right_end`/`bottom_end` bounds) and dispatches
  opcodes `0..22` via a typed C `switch` statement, returning `0` on `NULL`
  terminator and `-1` on invalid opcodes (`3..6`, `8..10`, `14`, and default).
- `Race_ExecuteRasterCommands` and `Menu_ExecuteRasterCommands` forward directly
  to `Lisa_ExecuteRasterCommands(context)`.
- Exact integer math helpers (`Lisa_Sar8`, `Lisa_MulHi32`, `Lisa_Mul16_16`, and
  `Lisa_ClipRatio31`) avoid VC4.2 `__int64` runtime calls while matching signed
  32×32→hi32, 32×32→middle32 (16.16), and 31-bit clipping ratio arithmetic across
  all signed extremes.
- `Lisa_DrawAttributeLine` shares clipping and Bresenham traversal between
  `Lisa_DrawRasterShadedLine` and `Lisa_DrawRasterLookupLine`, preserving:
  - `shade_start`/`shade_end` swap when `x0 > x1`,
  - `Lisa_DrawRasterShadedLine` low-byte carry from `current_shade` into `bh` when
    adding `g_lisaRasterCommandLookup`,
  - `Lisa_DrawRasterLookupLine` destination-pixel indexing
    `((base & 0xffff0000u) | (((shade >> 8) & 0xffu) << 8) | *pixel)`,
  - 16-bit wrapping of `shade` on `shade += shade_step`,
  - 16-bit Bresenham divisor/quotient/fraction semantics with `err = 0x7fffu`,
  - exact horizontal lines entering the downward branch (`dy = 1`),
  - and all clip/cull global updates in `g_lisaFlatLineClipWork`,
    `g_lisaFlatLineSteps`, `g_lisaFlatLineColor`, `g_lisaShadedLineWork`,
    `g_lisaShadedLineSteps`, `g_lisaLookupLineWork`, and `g_lisaLookupLineSteps`.
- `Lisa_DrawRasterTransformedQuad` computes the four vertices into
  `g_lisaRasterQuadWork` and submits both triangles via `Lisa_SubmitQuadTriangle`
  to `Lisa_DrawRasterCompositedTriangle`.

## Tooling and Test Compatibility Updates

- `tools/lisa_command_tables.py`: `bind_packet_loop(raw)` now returns `bytes(raw)`
  unchanged when the legacy assembly `$next_command$` label and
  `_Lisa_RasterPacketLoop` external reference are absent from `lisa3d.obj`.
  Historical asm snapshots retain their original behavior.
- `tests/lisa_lookup/dispatch.py` and `tests/lisa_lookup/oracle.py`: detect the
  pure C `switch`-based `Lisa_ExecuteRasterCommands` (`pure_c_hub`) so the 7
  `lisa_lookup` contracts verify full pixel/memory/work/active/visits/status/fault
  equivalence without requiring the obsolete assembly `g_lisaRasterCommandDispatch`
  table read or `hub + 0x94` loop-resume jump target.

## Verification

Production link for this batch: `build/production-link/7b9281dd1feb43e2bdbfb1a0dd6baca8/result.json`.

New differential contracts (all passing against `IGN_WIN.EXE`, mutation detected,
native caller passing):

- `lisa-raster-quad-v1`: 8/8 cases, 8/8 mutation detections, native `0`/`1`
- `lisa-flat-line-v1`: 41/41 cases, 23/41 mutation detections, native `0`/`1`
- `lisa-shaded-line-v1`: 41/41 cases, 41/41 mutation detections, native `0`/`1`
- `lisa-lookup-line-v1`: 41/41 cases, 41/41 mutation detections, native `0`/`1`
- `lisa-raster-dispatcher-v1`: 12/12 cases, 9/12 mutation detections, native `0`/`2`
- `race-execute-raster-v1`: 4/4 cases, 4/4 mutation detections, native `0`/`1`
- `menu-execute-raster-v1`: 4/4 cases, 4/4 mutation detections, native `0`/`1`

Refreshed reviews (85 reviews pinned to `tools/lisa_command_tables.py`):

- 78/85 replayed with byte-for-byte identical `cases_sha256` and native exit codes.
- 7/85 (`tests/lisa_lookup/*`) replayed and passed all 2,645 cases after updating
  `dispatch.py`/`oracle.py` for `pure_c_hub`.

Dependent caller checks:

- `tests/menu_car/run.py`: 5,808/5,808 passed, 4,584 mutations detected, native passed.
- `tests/menu_script_frame/run.py`: 293/293 passed, 288 mutations detected, native passed.
- `tests/menu_script_build/run.py`: 293/293 passed, 234 mutations detected, 1,056 native scenarios passed.
- `tests/race_viewport_main/run.py`: 12/12 passed, 1 mutation detected, native passed.
- `tests/race_player_hud/run.py`: 13/13 passed, 11 mutations detected, native passed.
- `tests/race_results_helpers/run_speed.py`: 6/6 passed, 6 mutations detected, native passed.

## Remaining Limits and Follow-ups

- Gameplay verification remains tracked separately per `docs/game_smoke.md`.
- Symbol renaming to replace remaining `sub_00XXXXXX` identifiers with legible
  names (preserving frozen `tracking/baseline.jsonl`) is queued as a separate
  follow-up after this 803/803 milestone.
