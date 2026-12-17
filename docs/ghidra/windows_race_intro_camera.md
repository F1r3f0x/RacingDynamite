# Windows Authentic Race: Intro Camera Smoothing Logic

Current [behavioral C review](../ports/transition-wave.md): verified cases,
caller boundaries and limitations. Historical instruction matches and
implementation status below do not describe the current source.

Target: `Ignition/Ignition/IGN_WIN.EXE`
Preferred base VA: `0x00400000`

## 1. Binary Provenance & Extents

The authentic standard Windows release PE executable contains the intro camera update and smoothing routine in `.text`:

| Function | RVA / VA | Size | FPO Record | SHA-256 Digest |
|---|---|---:|---|---|
| `Race_UpdateIntroCamera` | `0x3D410` / `0x0043D410` | 297 bytes | `(297, 1, 0, 5139)` | `751164d076edba5bb7fef32c33684c295e404be11293954b2f447a7d8df99a00` |

The routine has 1 local dword allocated on stack (`sub esp, 4`), omits frame pointer (`fUseBP = 0`), preserves registers `ebx`, `esi`, `edi`, `ebp`, takes zero parameters on stack (`__cdecl void(void)`), and returns `void`.

## 2. Disassembly & Algorithmic Breakdown

### 2.1 Timer Gate Condition

The function monitors the active race countdown timer `g_RaceTimer` (`0x0054F980`):
1. Loads `g_RaceTimer` and compares with `30.0` (`0x0047A7B0`):
   - If `g_RaceTimer <= 30.0` or comparison is unordered (NaN), the function pops preserved registers and returns immediately.
2. Loads `g_RaceTimer` and compares with `120.0` (`0x0047A7B8`):
   - If the second sample is ordered and `g_RaceTimer >= 120.0`, the function returns immediately. An unordered *second* sample passes the C0 test if the clock changed after an ordered first sample. A stable NaN would have exited at the first test.

Between ticks 30.0 and 120.0 (1.0 to 4.0 seconds into the race startup phase), the smoothing interpolation is active.

### 2.2 Camera Target Interpolation & Smoothing

When inside the active window:
1. Obtains the active vehicle index:
   - `idx = g_ActiveVehicleIndex` (`0x005285C0`)
2. Locates the vehicle configuration/camera entry and racer state entry:
   - `veh = g_pVehicleConfigs + idx * 200` (`0xC8` bytes per vehicle)
   - `racer = g_pGameRacerStates + idx * 18508` (`0x484C` bytes per racer)
3. Computes the camera X target and interpolates:
   - Calculates target offset from car orientation angle and camera distance parameter:
     - `target_x = *(double *)(racer + 0x0) + cos(*(double *)(veh + 0x8)) * (double)*(int32_t *)(veh + 0x54) * -0.5`
   - Smooths the existing camera X target:
     - `*(double *)(veh + 0x78) += (*(double *)(veh + 0x78) - target_x) * -0.03333333333333333`
4. Computes the camera Z target and interpolates:
   - Calculates target offset from car orientation angle and camera distance parameter:
     - `target_z = *(double *)(racer + 0x10) + cos(*(double *)(veh + 0x8)) * (double)*(int32_t *)(veh + 0x54) * -0.5`
   - Smooths the existing camera Z target:
     - `*(double *)(veh + 0x88) += (*(double *)(veh + 0x88) - target_z) * -0.03333333333333333`
5. Copies racer status flags to the vehicle camera record:
   - `*(int32_t *)(veh + 0xAC) = *(int32_t *)(racer + 0xFC)`
   - `*(int32_t *)(veh + 0xA8) = *(int32_t *)(racer + 0xF8)`
6. Cleans up preserved registers and returns.

## 3. Mathematical Equivalence

The x87 disassembly uses `fsubr mem` followed by `fmul (-1.0 / 30.0)` and `fadd mem`:
$$\text{new\_val} = \text{old\_val} + (\text{old\_val} - \text{target}) \times \left(-\frac{1}{30}\right) = \text{old\_val} + (\text{target} - \text{old\_val}) \times \frac{1}{30}$$

This represents an exponential moving average converging toward the target position at a rate of $1/30$ per frame (or tick).

## 4. Verification Plan

1. Declare `Race_UpdateIntroCamera(void)` and `g_RaceTimer` in `decomp/include/race.h`.
2. Implement C89 logic in `decomp/src/race.c`.
3. Export `Race_UpdateIntroCamera` and `g_RaceTimer` in `tools/build_decomp.py` and `tools/verify_matching.py`.
4. Run 50 differential Unicorn emulation trials in `tools/verify_race.py`:
   - Inactive timer values (`g_RaceTimer <= 30.0` and `g_RaceTimer >= 120.0`).
   - Active timer values (`30.0 < g_RaceTimer < 120.0`).
   - Multiple vehicle indices (`0` through `5`).
   - Random values for orientation angle, position, camera distance, and flags.
   - Verified register preservation and memory state consistency.
5. Record metadata in `database/decomp.db` and synchronize outputs via `tools/workflow.py complete`.

## Source-built instruction matching

The complete race owner now emits the full 297-byte schedule. The
previous pinned C body emitted 190 bytes. The original FPO fields
are `(297, 1, 0, 5139)`. The 32 read-only bytes at VA `0x47a7b0`
hold the binary64 values 30.0, 120.0, -0.5, and -1.0 / 30.0. Original
relocation operands at `0x43d418`, `0x43d436`, `0x43d480`, `0x43d48c`,
`0x43d4cb`, and `0x43d4db` confirm all four used offsets. The ordinary
C initializer supplies this span without pointer relocations. Both
the complete-owner check and the production link verify the span.

The original direct-call and relocation scans found no incoming
reference to the entry. Ghidra identifies the image but lacks an
analyzed function object at this VA. The exact instruction comparison
uses the complete authenticated PE extent and original FPO row.

The linked gap to the following entry at RVA `0x3d540` contains seven
INT3 bytes. That following routine and original absolute placement
remain open. Private constants `$T30063` and `$T30065` replace
`$T30084` and `$T30086` under their existing original address bindings.
