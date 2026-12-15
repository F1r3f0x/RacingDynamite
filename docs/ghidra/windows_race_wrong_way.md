# Windows Authentic Race: Wrong-Way Orientation Tracking & Warning Timer

Target: `Ignition/Ignition/IGN_WIN.EXE`
Preferred base VA: `0x00400000`

The current [complete C recovery and behavioral limits](../ports/race-wrong-way.md)
supersede the historical reconstruction plan below. Original numeric bits,
discarded-load FP effects and the lack of a lower timer clamp are verified by
the linked evidence there; no physical timer unit is established.

## 1. Binary Provenance & Extents

The authentic standard Windows release PE executable contains the in-race wrong-way orientation tracking and timer routine in `.text`:

| Function | RVA / VA | Size | FPO Record | SHA-256 Digest |
|---|---|---:|---|---|
| `Race_UpdateWrongWayWarning` | `0x3EDF0` / `0x0043EDF0` | 311 bytes | `(311, 2, 3, 528)` | `e7d416e88ae8a30fb8c55c0a5a32dd5ad9e506b7309969bc93da6862467df290` |

The routine allocates 2 local dwords on stack (`sub esp, 8`), preserves registers `esi` and `edi`, takes 3 parameter dwords on stack (`int32_t vehicle_index` and 64-bit `double delta_time`), and returns `void`.

## 2. Disassembly & Algorithmic Breakdown

### 2.1 Track Orientation Extraction

1. Obtains the racer record pointer:
   - `racer = g_pGameRacerStates + vehicle_index * 18508` (`0x484C` bytes per racer)
2. Reads the active track spline/road segment index:
   - `seg_idx = *(int32_t *)(racer + 0x364)`
3. Extracts track tangent angle:
   - If `seg_idx >= 0`:
     - Reads forward road sequence tangent:
       `track_angle = *(double *)(g_pTrackRoadSequence + seg_idx * 24 + 4)`
   - If `seg_idx < 0`:
     - Reads reverse road sequence tangent:
       `track_angle = *(double *)(g_pTrackRoadSequence + (0u - (uint32_t)seg_idx) * 24 + 16)`
4. Aligns and normalizes track angle:
   - `track_angle = Math_WrapRange(track_angle - 1.5707963267949, 6.2831853071796)` (stored binary64 values approximating the angular offset and period).

### 2.2 Vehicle Heading & Angular Difference

1. Normalizes car rotation angle:
   - `car_angle = Math_WrapRange(*(double *)(racer + 0xF8), 6.2831853071796)`
2. Computes the absolute angular difference:
   - `diff_angle = fabs(track_angle - car_angle)`

### 2.3 Wrong-Way Evaluation & Timer Update

1. Compares `diff_angle` with threshold sector:
   - Lower bound: $2\pi/3 \approx 2.0943951023932$ radians ($120^\circ$)
   - Upper bound: $4\pi/3 \approx 4.1887902047864$ radians ($240^\circ$)
2. If `diff_angle > 2.0943951023932 && diff_angle < 4.1887902047864`:
   - Vehicle is facing against the race direction (wrong way).
   - Increments warning timer:
     - `timer = (int32_t)((double)*(int32_t *)(racer + 0x580) + delta_time)`
     - `*(int32_t *)(racer + 0x580) = timer`
     - After conversion/publication, a fresh root is read. If its signed timer exceeds 120, it is set to 120. No four-second interpretation is verified.
3. Otherwise (vehicle is facing in a valid forward/side direction):
   - If `*(int32_t *)(racer + 0x580) > 0`:
     - Decrements warning timer:
       - `*(int32_t *)(racer + 0x580) = (int32_t)((double)*(int32_t *)(racer + 0x580) - delta_time)`
     - No lower clamp follows: native original and C timer 1/delta 2 return -1.
       Conversion uses the original signed-64 CRT helper's low DWORD, including
       exceptional/out-of-range behavior; the expressions above are schematic.
4. Cleans up stack and preserved registers, returning `void`.

## 3. Historical reconstruction plan

1. Declare `Race_UpdateWrongWayWarning` and `g_pTrackRoadSequence` in `decomp/include/race.h`.
2. Implement exact C89 logic in `decomp/src/race.c`.
3. Export `Race_UpdateWrongWayWarning` in `tools/build_decomp.py` and `tools/verify_matching.py`.
4. Run 50 differential Unicorn emulation trials in `tools/verify_race.py`:
   - Positive track segment indices (`seg_idx >= 0`).
   - Negative track segment indices (`seg_idx < 0`).
   - Forward heading angles ($\Delta\theta < 120^\circ$).
   - Reverse/wrong-way heading angles ($120^\circ < \Delta\theta < 240^\circ$).
   - Timer increase clamping at 120 and uncapped decay, including negative results.
   - Verification of caller registers `esi` and `edi`.
5. Record metadata in `database/decomp.db` and synchronize outputs via `tools/workflow.py complete`.

## Historical symbolic-assembly comparison

Ghidra confirms the dispatcher call at VA `0x41779d`. The earlier pinned `/TC`
owner emitted a 297-byte symbolic assembly body for the 311-byte original. That
was not a pure C acceptance. The native symbolic
body preserves the signed road-sequence indexing, x87 comparisons
and timer conversion order. Both exit paths discard the remaining x87
value. The clamping path publishes 120 between register restores.

The original read-only span at VA `0x47a888` contains four binary64
cells. The three relocated memory operands reference offsets zero,
16 and 24. The period cell at offset eight is retained in the typed
initializer. The object and production link verify all 32 bytes.
The FPO record describes a 16-byte prologue, two saved registers,
two local DWORDs, and three argument DWORDs.
