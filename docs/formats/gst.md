# `.GST` Ghost Car Recording Format

Windows *Ignition* saves and loads Time Attack / Ghost mode replay files under
`GHOSTS\%s.GST` (format string in [`decomp/src/race_ghost_save.c`](../../decomp/src/race_ghost_save.c)).
The struct layout is checked at compile time by [`RaceGhostSaveImage`](../../decomp/include/race_ghost_save.h)
and [`RaceCaptureRecord`](../../decomp/include/race_collision_capture.h).

## File Layout

Total size: **`0x49D4C` (302,412) bytes**, little-endian, packed (`#pragma pack(push, 1)`).

| Offset | Size | Type | Field | Notes |
| --- | --- | --- | --- | --- |
| `0x00000` | 2 | `int16_t` | `car` | Vehicle index (`*(int32_t *)g_pGamePlayers`) |
| `0x00002` | 2 | `int16_t` | `track` | Track index (`g_CurrentTrackIndex`) |
| `0x00004` | 2 | `int16_t` | `centiseconds` | Finish time truncated to `int16_t` (`time_seconds * 100.0`) |
| `0x00006` | 4 | `char[4]` | `name` | NUL-terminated player initials (formatted from `g_pGamePlayers + 0x3c`) |
| `0x0000A` | 302,400 | `RaceCaptureRecord[21600]` | `records` | Sampled vehicle poses and progress words |
| `0x49D4A` | 2 | `uint16_t` | `unused_tail` | Zero-filled calloc padding |

### `RaceCaptureRecord` (14 bytes)

| Offset | Size | Type | Field | Notes |
| --- | --- | --- | --- | --- |
| `0x00` | 2 | `int16_t` | `x` | Position X |
| `0x02` | 2 | `int16_t` | `y` | Position Y |
| `0x04` | 2 | `int16_t` | `z` | Position Z |
| `0x06` | 2 | `int16_t` | `pitch` | Pitch angle (scaled by `1/1024 = 0.0009765625` rad during playback in [`race_ghost_motion.c`](../../decomp/src/race_ghost_motion.c)) |
| `0x08` | 2 | `int16_t` | `heading` | Yaw angle (same scale) |
| `0x0A` | 2 | `int16_t` | `roll` | Roll angle (same scale) |
| `0x0C` | 2 | `int16_t` | `progress` | Track progress word |

A `.GST` file stores **sampled car poses**, not raw keyboard or joystick inputs.
It can test ghost saving, loading, animation, and rendering parity across the
original executable and the pure C build, but it cannot replay steering or
throttle inputs into the physics loop.

## Save and Load Behavior

In [`sub_004222B0`](../../decomp/src/race_ghost_save.c) (RVA `0x222B0`), a ghost
is written only when:

1. `g_gameMode527F6C == 2` (Time Attack / Ghost mode),
2. `g_variable5530B8 == 0`, and
3. the new finish time (`*(double *)(g_pGameRacerStates + 0x3a4)`) is strictly
   less than `g_ghostBestTime525E44 * 0.01`.

Before writing, the saver fills entries `[g_raceOrderingTrackIndex552F54, 21600)`
with the 12-byte pose (`x..roll`) from `g_raceOrderingTrackIndex552F54 - 1`,
leaving each record's `progress` word untouched. (Index `0` deliberately reads
the record before the buffer; this original quirk is preserved.) All seven
`int16_t` words per record are then copied into the zeroed allocation and
written via `File_Write("GHOSTS\\%s.GST", ...)`. Failure logs
`"Error while saving ghostcar!\n"` and exits with code `1`.

The seven track filenames deleted by `Menu_ResetGhostsCallback`
([`windows_file_delete.md`](../ghidra/windows_file_delete.md#L43-L50)) are:

- `CAPETHOR.GST`
- `MOOSEJAW.GST`
- `GOLDRUSH.GST`
- `SNAKEISL.GST`
- `YODELPEA.GST`
- `TOKYOBUL.GST`
- `LOSTRUIN.GST`

## Recorded Original Sample

On a local interactive run of the authenticated original `IGN_WIN.EXE`
(`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`) via
[`tools/port_play.py`](../../tools/port_play.py), finishing a Time Attack race
produced a private local ghost file (kept outside Git under
`build/ghosts/original/MOOSEJAW.GST`):

- **SHA-256:** `6f416b740f75240fefd75c1a9ef12996802cad1d59b9fc24faf4c5ee0f2acb60`
- **Size:** `302,412` bytes (`0x49d4c`), trailing bytes `0000`
- **Header:** `car=3`, `track=0`, `time_seconds=158.98`, `name='PL1'`
- **Active pose changes:** last changed at record index `11562`, followed by
  the expected constant-pose tail fill
- **Observed ranges:** `x=[-4768, 5296]`, `y=[-251, 5389]`, `z=[-4200, 4446]`,
  `progress=[0, 570]`

Loaded into the staged qualified pure C build (tree
`82515167f8a5159756136e5dfcc92c01d1bedfbc`) with
`tools/port_play.py --target build --load-ghosts`, the user observed the build
loading the ghost successfully. This observation does not establish full race
physics parity, timing equivalence, or byte-identical ghost saving between the
original and pure C builds.

## Tooling

- [`tools/port_play.py`](../../tools/port_play.py): stage and launch the
  original or qualified build without a time limit, archive newly saved `.GST`
  files under `build/ghosts/<target>/`, and optionally load original ghosts
  into the build's `GHOSTS/` folder.
- [`tools/port_ghost_diff.py`](../../tools/port_ghost_diff.py): compare two
  `.GST` files (or matching pairs under `build/ghosts/original/` and
  `build/ghosts/build/`), reporting byte equality, header/tail differences,
  active frame counts, first differing frame, and per-field max `|delta|`.
