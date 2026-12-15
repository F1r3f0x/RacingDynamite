# Reviewed C vehicle-state helpers

The current complete C functions, unordered predicates, extended-value boundaries
and native caller limits are described in [the reviewed port](../ports/race-camera-state.md).
The older camera/mirror labels and matching-era criteria below are historical.
The current contracts describe concrete shared fields and retain the original
NaN branches and floating-point exception effects.

# Windows Race Camera Zoom and Smoothing Updater

## Overview

This document records the authentic binary analysis and C89 reconstruction of `Race_UpdateCameraSmoothing` (`0x00444C20`, RVA `0x44C20`) located in `race.c` of `IGN_WIN.EXE`.

---

## 1. Binary Provenance and Classification

- **Virtual Address**: `0x00444C20` (RVA `0x44C20`)
- **Code Size**: 499 bytes (`0x00444C20` - `0x00444E12`, followed by 13 bytes of alignment padding to `0x00444E20`)
- **FPO Data**: `(499, 6, 1, 5148)`
  - Frame pointer omitted, 6 local dwords (`sub esp, 0x18`), 1 parameter (`int32_t delta_time` at `[esp+0x24]`), 4 saved registers (`ebx`, `esi`, `edi`, `ebp`, flags `0x141C`)
- **SHA-256**: `b5d3e5df6ede097856413efcf78eec2e7eddd7300a84bea26adf4b4567b4cf23`
- **Calling Convention**: `cdecl` (`void Race_UpdateCameraSmoothing(int32_t delta_time)`)
- **Signature**: `void Race_UpdateCameraSmoothing(int32_t delta_time)`
- **Classification**: `production_code` (in-race vehicle camera zoom calculations, dynamic speed scaling, and exponential smoothing filter)

---

## 2. Global Context, Buffers, Tables, and Constants

| Virtual Address | Symbol / Literal | Type | Description |
|---|---|---|---|
| `0x005285C0` | `g_ActiveVehicleIndex` | `volatile int32_t` | Zero-based index of the currently active vehicle |
| `0x005DAFFC` | `g_pGameRacerStates` | `uint8_t * volatile` | Pointer to array of racer state structures (`sizeof == 18508` / `0x484C`) |
| `0x00552FFC` | `g_pGamePlayers` | `uint8_t * volatile` | Pointer to array of player state structures (`sizeof == 76` / `0x4C`) |
| `0x00563D54` | `g_pVehicleCameraStates` | `uint8_t * volatile` | Pointer to array of camera state structures (`sizeof == 464` / `0x1D0`) |
| `0x00492418` | `g_carSpeedThresholds492418` | `double[12]` | Per-car-model speed threshold for camera dynamic zoom scaling |
| `0x00492478` | `g_carSpeedScales492478` | `double[12]` | Per-car-model speed divisor/scale factor |
| `0x004924D8` | `g_carCameraDivisors4924D8` | `int32_t[12]` | Per-car-model camera smoothing filter time constants |
| `0x0047AC30` | Scale factor | `double` | `0.01` (milliseconds/ticks to seconds conversion) |
| `0x0047AC38` | Factor multiplier | `double` | `4.0` |
| `0x0047AC40` | Smoothing rate | `double` | `0.1` |
| `0x0047AC48` | Base zoom factor | `double` | `0.3` |
| `0x0047AC50` | Nominal zoom scale | `double` | `5.0` |
| `0x0047AC58` | Zero threshold | `double` | `0.0` |
| `0x0047AC60` | Divisor halving factor | `double` | `0.5` |

---

## 3. Algorithm Walkthrough

`Race_UpdateCameraSmoothing` computes and updates the vehicle's dynamic camera zoom and smoothing interpolation towards the current vehicle speed:

1. **Racer Field 0xB0 Smoothing Filter**:
   - Accesses active racer state via `racer = g_pGameRacerStates + g_ActiveVehicleIndex * 0x484C`.
   - Computes low-pass exponential filter on racer field `+0xB0`:
     `racer->field_B0 += (racer->field_A8 * 0.01 * (double)delta_time * 4.0 - racer->field_B0) * 0.1;`
2. **Car Model & Parameter Selection**:
   - Accesses player state via `player = g_pGamePlayers + g_ActiveVehicleIndex * 0x4C`.
   - Reads car model index `car_model = *(int32_t *)player`.
   - Divisor initialized from table: `divisor = (double)g_carCameraDivisors4924D8[car_model]`.
   - If `player->field_4 == 1` (police pursuit mode):
     - Uses fixed police vehicle parameters: `speed_threshold = 40.0`, `speed_scale = 90.0` (matching car model index 11).
   - Else:
     - Uses model tables: `speed_threshold = g_carSpeedThresholds492418[car_model]`, `speed_scale = g_carSpeedScales492478[car_model]`.
3. **Speed Scaling Factor**:
   - If `abs(racer->speed) < speed_threshold`:
     `factor = (speed_threshold - racer->speed) / speed_scale + 0.3;`
   - Else:
     `factor = 0.3;`
4. **Target Zoom Delta**:
   - `zoom_delta = (delta_time * 0.01) * (5.0 / racer->field_148) * factor;`
   - If `zoom_delta == 0.0`: `divisor *= 0.5;`
5. **Camera Zoom State Update**:
   - Accesses active camera via `camera = g_pVehicleCameraStates + g_ActiveVehicleIndex * 0x1D0`.
   - If `player->field_4 == 1 || player->field_8 > 0` (police mode or special camera override):
     - Direct instant assignment: `*(double *)(camera + 0xAC) = zoom_delta;`
   - Else:
     - Exponential smoothing filter:
       `*(double *)(camera + 0xAC) += (zoom_delta - *(double *)(camera + 0xAC)) / divisor;`

---

## 4. Disassembly Analysis

```asm
0x00444C20: sub      esp, 0x18
0x00444C23: mov      ecx, dword ptr [0x5285c0]      ; g_ActiveVehicleIndex
0x00444C29: mov      eax, ecx
0x00444C2B: shl      ecx, 8                         ; index * 256
0x00444C2E: push     ebx
0x00444C2F: push     esi
0x00444C30: add      ecx, eax                       ; index * 257
0x00444C32: fild     dword ptr [esp + 0x24]         ; delta_time
0x00444C36: push     edi
0x00444C37: lea      edx, [ecx + ecx*8]             ; index * 2313
0x00444C3A: push     ebp
0x00444C3B: nop
0x00444C3C: lea      ecx, [eax + edx*2]             ; index * 4627
0x00444C3F: mov      eax, dword ptr [0x5daffc]      ; g_pGameRacerStates
0x00444C44: fstp     qword ptr [esp + 0x10]         ; delta_sec
0x00444C48: fld      qword ptr [eax + ecx*4 + 0xa8] ; racer->field_A8
0x00444C4F: fmul     qword ptr [0x47ac30]           ; * 0.01
0x00444C55: lea      ecx, [eax + ecx*4]             ; racer base
0x00444C58: mov      dword ptr [esp + 0x20], 0x33333333 ; factor low dword (0.3)
0x00444C60: fmul     qword ptr [esp + 0x10]         ; * delta_sec
0x00444C64: fmul     qword ptr [0x47ac38]           ; * 4.0
0x00444C6A: fsub     qword ptr [ecx + 0xb0]         ; - racer->field_B0
0x00444C70: fmul     qword ptr [0x47ac40]           ; * 0.1
0x00444C76: fadd     qword ptr [ecx + 0xb0]         ; + racer->field_B0
0x00444C7C: fstp     qword ptr [ecx + 0xb0]         ; store racer->field_B0
0x00444C82: mov      ecx, dword ptr [0x5285c0]
0x00444C88: mov      ebx, dword ptr [0x552ffc]      ; g_pGamePlayers
0x00444C8E: mov      dword ptr [esp + 0x24], 0x3fd33333 ; factor high dword (0.3)
0x00444C96: lea      edx, [ecx + ecx*8]             ; index * 9
0x00444C99: lea      ecx, [ecx + edx*2]             ; index * 19
0x00444C9C: mov      esi, dword ptr [ebx + ecx*4]   ; player->car_model (stride 76)
0x00444C9F: mov      edx, dword ptr [ebx + ecx*4 + 4] ; player->field_4
0x00444CA3: lea      ecx, [ebx + ecx*4]             ; player base
0x00444CA6: cmp      edx, 1                         ; is_police == 1?
0x00444CA9: fild     dword ptr [esi*4 + 0x4924d8]   ; (double)g_carCameraDivisors4924D8[car_model]
0x00444CB0: je       0x444d01                       ; if police, goto 0x444d01
0x00444CB2: fstp     qword ptr [esp + 0x18]         ; divisor
0x00444CB6: mov      edi, dword ptr [0x5285c0]
0x00444CBC: mov      eax, edi
0x00444CBE: shl      edi, 8
0x00444CC1: add      edi, eax
0x00444CC3: lea      ebx, [edi + edi*8]
0x00444CC6: lea      edi, [eax + ebx*2]
0x00444CC9: mov      eax, dword ptr [0x5daffc]
0x00444CCE: shl      edi, 2                         ; edi = active_idx * 18508
0x00444CD1: fld      qword ptr [eax + edi + 0x118]  ; racer->speed
0x00444CD8: fabs                                    ; fabs(speed)
0x00444CDA: fcomp    qword ptr [esi*8 + 0x492418]   ; compare with g_carSpeedThresholds492418[car_model]
0x00444CE1: lea      ebx, [eax + edi + 0x118]
0x00444CE8: fnstsw   ax
0x00444CEA: test     ah, 1                          ; C0 set if fabs(speed) < threshold
0x00444CED: je       0x444d53                       ; if not less, skip factor recalculation
0x00444CEF: fld      qword ptr [esi*8 + 0x492418]   ; threshold
0x00444CF6: fsub     qword ptr [ebx]                ; threshold - racer->speed
0x00444CF8: fdiv     qword ptr [esi*8 + 0x492478]   ; / g_carSpeedScales492478[car_model]
0x00444CFF: jmp      0x444d49
0x00444D01: fstp     qword ptr [esp + 0x18]         ; divisor
0x00444D05: mov      eax, dword ptr [0x5285c0]
0x00444D0A: mov      esi, eax
0x00444D0C: shl      eax, 8
0x00444D0F: add      eax, esi
0x00444D11: lea      ebx, [eax + eax*8]
0x00444D14: mov      eax, dword ptr [0x5daffc]
0x00444D19: lea      ebp, [esi + ebx*2]
0x00444D1C: lea      esi, [eax + ebp*4 + 0x118]
0x00444D23: lea      edi, [ebp*4]
0x00444D2A: fld      qword ptr [esi]                ; racer->speed
0x00444D2C: fabs                                    ; fabs(speed)
0x00444D2E: fcomp    qword ptr [0x492470]           ; compare with 40.0
0x00444D34: fnstsw   ax
0x00444D36: test     ah, 1                          ; C0 set if fabs(speed) < 40.0
0x00444D39: je       0x444d53
0x00444D3B: fld      qword ptr [0x492470]           ; 40.0
0x00444D41: fsub     qword ptr [esi]                ; 40.0 - racer->speed
0x00444D43: fdiv     qword ptr [0x4924d0]           ; / 90.0
0x00444D49: fadd     qword ptr [0x47ac48]           ; + 0.3
0x00444D4F: fstp     qword ptr [esp + 0x20]         ; factor
0x00444D53: fld      qword ptr [0x47ac50]           ; 5.0
0x00444D59: fld      qword ptr [esp + 0x10]         ; delta_sec
0x00444D5D: fmul     qword ptr [0x47ac30]           ; * 0.01
0x00444D63: mov      eax, dword ptr [0x5daffc]
0x00444D68: fxch     st(1)
0x00444D6A: fdiv     qword ptr [eax + edi + 0x148]  ; 5.0 / racer->field_148
0x00444D71: fmulp    st(1)                          ; (delta_sec * 0.01) * (5.0 / racer->field_148)
0x00444D73: fmul     qword ptr [esp + 0x20]         ; * factor
0x00444D77: fcom     qword ptr [0x47ac58]           ; compare with 0.0
0x00444D7D: fstp     qword ptr [esp + 0x10]         ; zoom_delta
0x00444D81: fnstsw   ax
0x00444D83: test     ah, 0x40                       ; C3 set if zoom_delta == 0.0
0x00444D86: je       0x444d96
0x00444D88: fld      qword ptr [esp + 0x18]         ; divisor
0x00444D8C: fmul     qword ptr [0x47ac60]           ; * 0.5
0x00444D92: fstp     qword ptr [esp + 0x18]         ; divisor *= 0.5
0x00444D96: cmp      edx, 1                         ; player->field_4 == 1?
0x00444D99: je       0x444ddc                       ; if police, goto 0x444ddc (direct assignment)
0x00444D9B: mov      eax, dword ptr [ecx + 8]       ; player->field_8
0x00444D9E: test     eax, eax
0x00444DA0: jg       0x444ddc                       ; if player->field_8 > 0, direct assignment
0x00444DA2: mov      ecx, dword ptr [0x5285c0]
0x00444DA8: mov      eax, ecx
0x00444DAA: fld      qword ptr [esp + 0x10]         ; zoom_delta
0x00444DAE: shl      ecx, 3
0x00444DB1: sub      ecx, eax
0x00444DB3: lea      ecx, [eax + ecx*4]
0x00444DB6: mov      eax, dword ptr [0x563d54]      ; g_pVehicleCameraStates
0x00444DBB: shl      ecx, 4                         ; index * 464 (0x1D0)
0x00444DBE: fsub     qword ptr [ecx + eax + 0xac]   ; zoom_delta - camera->field_AC
0x00444DC5: lea      eax, [ecx + eax + 0xac]
0x00444DCC: fdiv     qword ptr [esp + 0x18]         ; / divisor
0x00444DD0: pop      ebp
0x00444DD1: pop      edi
0x00444DD2: pop      esi
0x00444DD3: pop      ebx
0x00444DD4: fadd     qword ptr [eax]                ; + camera->field_AC
0x00444DD6: fstp     qword ptr [eax]                ; camera->field_AC += delta / divisor
0x00444DD8: add      esp, 0x18
0x00444DDB: ret
0x00444DDC: mov      edx, dword ptr [0x5285c0]
0x00444DE2: mov      ecx, dword ptr [0x563d54]
0x00444DE8: mov      eax, edx
0x00444DEA: mov      ebx, dword ptr [esp + 0x10]    ; low dword of zoom_delta
0x00444DEE: shl      edx, 3
0x00444DF1: sub      edx, eax
0x00444DF3: lea      edx, [eax + edx*4]
0x00444DF6: mov      eax, dword ptr [esp + 0x14]    ; high dword of zoom_delta
0x00444DFA: shl      edx, 4
0x00444DFD: pop      ebp
0x00444DFE: pop      edi
0x00444DFF: pop      esi
0x00444E00: mov      dword ptr [edx + ecx + 0xb0], eax ; camera->field_AC high dword
0x00444E07: mov      dword ptr [edx + ecx + 0xac], ebx ; camera->field_AC low dword
0x00444E0E: pop      ebx
0x00444E0F: add      esp, 0x18
0x00444E12: ret
```

---

## 5. Reconstruction

```c
double g_carSpeedThresholds492418[12] = {
    20.0, 40.0, 40.0, 40.0, 40.0, 130.0, 40.0, 40.0, 130.0, 40.0, 40.0, 40.0
}; /* VA 0x00492418 */
double g_carSpeedScales492478[12] = {
    90.0, 90.0, 90.0, 80.0, 80.0, 205.0, 90.0, 80.0, 205.0, 80.0, 80.0, 90.0
}; /* VA 0x00492478 */
int32_t g_carCameraDivisors4924D8[12] = {
    14, 6, 16, 11, 9, 7, 10, 8, 9, 5, 5, 1
}; /* VA 0x004924D8 */

/*
 * @original Race_UpdateCameraSmoothing (IGN_WIN.EXE @ 0x00444C20, race.c)
 * @fidelity EXACT
 */
void Race_UpdateCameraSmoothing(int32_t delta_time) {
    uint8_t *racer;
    uint8_t *player;
    uint8_t *camera;
    int32_t car_model;
    double delta_sec;
    double factor;
    double divisor;
    double speed_threshold;
    double speed_scale;
    double racer_speed;
    double abs_speed;
    double zoom_delta;

    racer = g_pGameRacerStates + g_ActiveVehicleIndex * 0x484C;
    delta_sec = (double)delta_time;
    *(double *)(racer + 0xB0) = (*(double *)(racer + 0xA8) * 0.01 * delta_sec * 4.0 - *(double *)(racer + 0xB0)) * 0.1 + *(double *)(racer + 0xB0);

    factor = 0.3;
    player = g_pGamePlayers + g_ActiveVehicleIndex * 0x4C;
    car_model = *(int32_t *)player;
    divisor = (double)g_carCameraDivisors4924D8[car_model];

    if (*(int32_t *)(player + 4) == 1) {
        speed_threshold = 40.0;
        speed_scale = 90.0;
    } else {
        speed_threshold = g_carSpeedThresholds492418[car_model];
        speed_scale = g_carSpeedScales492478[car_model];
    }

    racer_speed = *(double *)(racer + 0x118);
    abs_speed = (racer_speed < 0.0) ? -racer_speed : racer_speed;
    if (abs_speed < speed_threshold) {
        factor = (speed_threshold - racer_speed) / speed_scale + 0.3;
    }

    zoom_delta = (delta_sec * 0.01) * (5.0 / *(double *)(racer + 0x148)) * factor;
    if (zoom_delta == 0.0) {
        divisor *= 0.5;
    }

    camera = g_pVehicleCameraStates + g_ActiveVehicleIndex * 0x1D0;
    if (*(int32_t *)(player + 4) == 1 || *(int32_t *)(player + 8) > 0) {
        *(double *)(camera + 0xAC) = zoom_delta;
    } else {
        *(double *)(camera + 0xAC) += (zoom_delta - *(double *)(camera + 0xAC)) / divisor;
    }
}
```

---

## 6. Verification and Validation

- **Differential Emulation**: Certified by 30 randomized trials in `tools/verify_race.py`.
- **Validation Scope**:
  - Low-speed smoothing condition (`abs_speed < speed_threshold`) with dynamic factor computation.
  - High-speed threshold exceeding condition (`abs_speed >= speed_threshold`) maintaining base `factor = 0.3`.
  - Police pursuit mode override (`player->field_4 == 1`) using police car model parameters and direct zoom assignment.
  - Special player override flag (`player->field_8 > 0`) invoking direct zoom assignment.
  - Zero delta time (`delta_time == 0`) with zero zoom delta and divisor halving.
  - Callee-preserved registers (`ebx`, `esi`, `edi`, `ebp`) verified intact.
  - Full memory buffer verification across `g_pGameRacerStates` and `g_pVehicleCameraStates`.


## Complete source-built x87 schedule

The complete pinned VC++ 4.2 race translation unit emitted 527 bytes with the
previous mixed C/assembly implementation. The native 499-byte body reserves
24 bytes and saves EBX, ESI, EDI and EBP. Its two paths restore registers at
different points relative to the final floating-point store or paired DWORD
stores. The symbolic assembly exception preserves those fault-visible orders,
the repeated active-vehicle and state-pointer reads, all x87 operations and
FNSTSW AX tests. It retains the original C local declarations without adding
storage or instructions. No original code is copied or patched.

Identity-first discard-only Ghidra inspection is retained in
`build/smoothing-schedule-trial/ghidra-evidence.json`. Its 875 requested bytes
cover the complete body, caller context, seven read-only constants and three
writable tables. Every read independently agrees with the authenticated PE.
The original E8 at VA 442337 calls 444C20 from the complete parent at RVA
42030. The smoothing function has no callees; that parent remains different.
The complete-unit trial command and comparisons are retained in
`build/smoothing-schedule-trial/results.json`.

Completion and the actual-index gate require the entire matching body and
FPO row `(499, 6, 1, 5148)`, including both distinct epilogues. Production
binds the existing linker input's FPO metadata to this verified frame. The
linked entry must retain thirteen INT3 bytes before the next original entry
at RVA 44E20. All earlier frame and comparison assertions remain mandatory.

The same checks authenticate all 56 read-only bytes at 47AC30 and the seven
public field offsets, plus all 240 writable bytes at 492418..492508. The
three existing numeric arrays retain offsets 0, 96 and 192 and their original
96/96/48-byte initialized contributions. Both the compiled owner and actual
linked image must preserve those bytes, flags, pointer-free initializers and
relative labels. The original source arrays and their twelve-element types
remain unchanged; no new backing object or metadata producer is added.

The pinned compiler renumbers the unchanged lap formatter's private constants.
Its native DIR32 operands at 4407C6 and 440806 address 47A950 (1/60) and
47A958 (100). The new complete object uses $T30062 and $T30064 with zero addends
and the same full eight-byte values. All other 124 complete owners have no
references to either private name. These evidence-backed name bindings replace
the prior $T30064/$T30066 context; the two addresses and numeric values do not
move. Full-queue regression checks preserve every established function match.

This proves the complete function and bounded relative numeric/frame layout.
Original absolute placement, native complete-game execution and byte-for-byte
executable equality remain unfinished.
