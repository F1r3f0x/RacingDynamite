# Windows Menu Debug Visualization and Radar Subsystem

## Overview

This document records the reverse engineering and verified C89 reconstruction of four debug plotting and telemetry visualization routines in `IGN_WIN.EXE`:

1. `Menu_DrawDebugPointStub` (`0x004160A0`, RVA `0x160A0`, 1 byte)
2. `Menu_DrawDebugCrosshair` (`0x00414E00`, RVA `0x14E00`, 61 bytes)
3. `Menu_DrawDebugRacerBars` (`0x00414DA0`, RVA `0x14DA0`, 91 bytes)
4. `Menu_DrawDebugTrackRadar` (`0x00414C70`, RVA `0x14C70`, 303 bytes)

These routines constitute a dedicated development-time telemetry and overlay plotting subsystem embedded directly in `menu.c`. In retail builds, the underlying point-plotting primitive was stubbed out to an empty `ret` instruction at `0x004160A0`, leaving the high-level geometric projection and telemetry loops compiled into the binary without stripping.

---

## 1. `Menu_DrawDebugPointStub` (`0x004160A0`, RVA `0x160A0`)

### Binary Provenance & Signature
- **VA**: `0x004160A0` (RVA `0x160A0`)
- **Size**: `1` byte (`0x004160A0..0x004160A0`)
- **FPO**: `(1, 0, 3, 0)` -> 1 byte total size, 0 local dwords, 3 parameter dwords (`x, y, color`), standard return
- **Instruction SHA-256**: `ae3f4619b0413d70d3004b9131c3752153074e45725be13b9a148978895e359e`
- **Calling Convention**: `__cdecl` (`void Menu_DrawDebugPointStub(int32_t x, int32_t y, int32_t color)`)

### Behavior
- Directly executes `ret` (`0xC3`), serving as the no-op target for debug rasterization.
- Called exclusively by `Menu_DrawDebugCrosshair`, `Menu_DrawDebugRacerBars`, and `Menu_DrawDebugTrackRadar`.

---

## 2. `Menu_DrawDebugCrosshair` (`0x00414E00`, RVA `0x14E00`)

### Binary Provenance & Signature
- **VA**: `0x00414E00` (RVA `0x14E00`)
- **Size**: `61` bytes (`0x00414E00..0x00414E3C`)
- **FPO**: `(61, 0, 4, 0)` -> 61 bytes total size, 0 local dwords, 4 parameter dwords (`double` 2 dwords, `int16_t` 1 dword, `uint8_t` 1 dword)
- **Instruction SHA-256**: `f235865debf24599ace28bba0470fa40d316e57e2f2ab5fc2aa16648df60a074`
- **Calling Convention**: `__cdecl` (`void Menu_DrawDebugCrosshair(double x_offset, int16_t y, uint8_t color)`)

### Behavior & Layout
- Evaluates a fixed baseline crosshair anchor at `(160, 180)` with color `-120`:
  `Menu_DrawDebugPointStub(160, 180, -120);`
- Multiplies `x_offset` by `0.5` (`qword ptr [0x00479778]`), truncates to integer via `_ftol`, adds screen horizontal center `160`, and plots the targeted coordinate:
  `Menu_DrawDebugPointStub((int32_t)(x_offset * 0.5) + 160, (int32_t)y, (int32_t)color);`

---

## 3. `Menu_DrawDebugRacerBars` (`0x00414DA0`, RVA `0x14DA0`)

### Binary Provenance & Signature
- **VA**: `0x00414DA0` (RVA `0x14DA0`)
- **Size**: `91` bytes (`0x00414DA0..0x00414DFA`)
- **FPO**: `(91, 0, 0, 780)`
- **Instruction SHA-256**: `0581bd3b2a0cceb1a70cc40b9c62ce8a945c1daae8f896312de1cb5e7ba11bdf`
- **Calling Convention**: `__cdecl` (`void Menu_DrawDebugRacerBars(void)`)

### Behavior & Layout
- Inspects active vehicle count `g_NumRacers` (`0x006192F0`).
- Iterates over each racer `racer_idx` from `0` to `g_NumRacers - 1`:
  - Accesses telemetry structure `g_pRacerStats` (`0x0063A018`) with stride `0x7C` (124 bytes per racer).
  - Reads signed 32-bit integer metric at offset `+0x54` and divides by 2 toward zero (`cdq/sub/sar`).
  - Draws a vertical bar column of points starting at Y=50 moving upward (`50 - row`) with color index 63 (`0x3F`):
    ```c
    int32_t bar_height = *(const int32_t *)(g_pRacerStats + racer_idx * 0x7C + 0x54) / 2;
    int32_t row = 0;
    while (row < bar_height) {
        Menu_DrawDebugPointStub(racer_idx, 50 - row, 0x3F);
        row++;
        bar_height = *(const int32_t *)(g_pRacerStats + racer_idx * 0x7C + 0x54) / 2;
    }
    ```

---

## 4. `Menu_DrawDebugTrackRadar` (`0x00414C70`, RVA `0x14C70`)

### Binary Provenance & Signature
- **VA**: `0x00414C70` (RVA `0x14C70`)
- **Size**: `303` bytes (`0x00414C70..0x00414D9E`)
- **FPO**: `(303, 3, 1, 5142)` -> 303 bytes total size, 3 local dwords, 1 parameter dword (`vehicle_index`)
- **Instruction SHA-256**: `ed93297b461c84a66f2228d769beea0ffeeaa280d3665361ddee59ab234dc3bb`
- **Calling Convention**: `__cdecl` (`void Menu_DrawDebugTrackRadar(int32_t vehicle_index)`)

### Behavior & Layout
- Reads reference vehicle state through `g_pGameRacerStates` (`0x005DAFFC`) at offset `vehicle_index * 0x484C`:
  - `veh_x = *(double *)(veh + 0x00)`
  - `veh_z = *(double *)(veh + 0x10)`
- Reads road spline sequence count `g_TrackSplineCount` (`0x005287F8`) and spline pointer table `g_pTrackSplinePointers` (`0x0063A024`).
- Iterates over each track section `i`:
  - Retrieves NULL-terminated pointer array `node_list = g_pTrackSplinePointers[i]`.
  - For each active road node in the array:
    - Left rail vertex `(x1, z1)` at node offsets `+0x1A` and `+0x1E`:
      - Projects world coordinate relative to vehicle: `((z1 - veh_z) * 0.0625 + 100.0)` and `((x1 - veh_x) * 0.0625 + 160.0)`.
      - Plots left rail point with color `63` (`0x3F`).
    - Right rail vertex `(x2, z2)` at node offsets `+0x22` and `+0x26`:
      - Projects world coordinate relative to vehicle: `((z2 - veh_z) * 0.0625 + 100.0)` and `((x2 - veh_x) * 0.0625 + 160.0)`.
      - Plots right rail point with color `0`.
- Finally plots the vehicle icon marker at screen center `(160, 100)` with color `-120`:
  `Menu_DrawDebugPointStub(160, 100, -120);`

## C port controls

The [bar review](../../tracking/behavior/0x14da0.json) checks the stats base
and signed metric again after each point. The count is live between racers.
The [radar review](../../tracking/behavior/0x14c70.json) checks the vehicle
offset per nonempty section, vehicle base per rail, and table and row pointers
after each node. Empty sections still lead to the final icon. The original
point routine just returns, so neither plot changes the framebuffer.

The [differential tests](../../tests/menu_plots/plots.py) observe ordered reads
and point arguments. Pointer, metric, index and count changes at a point
boundary are test inputs. No direct calls to these two entries were found.
Linked C callers place a guard page after the last record or table slot to
catch an inclusive outer bound. This covers valid synthetic lists and selected
masked x87 modes, without establishing indirect callers, fault timing, or
execution in gameplay. The [earlier schedule study](windows_menu_debug_schedule.md)
describes the previous assembly implementation.
