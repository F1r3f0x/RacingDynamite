# Reviewed C vehicle-state helpers

The current complete C functions, unordered predicates, extended-value boundaries
and native caller limits are described in [the reviewed port](../ports/race-camera-state.md).
The older camera/mirror labels and matching-era criteria below are historical.
The current contracts describe concrete shared fields and retain the original
NaN branches and floating-point exception effects.

# Windows Race Vehicle Camera State and Rear-View Updater

## Overview

This document records the authentic binary analysis and C89 reconstruction of `Race_UpdateVehicleCamera` (`0x00442D70`, RVA `0x42D70`) located in `race.c` of `IGN_WIN.EXE`.

---

## 1. Binary Provenance and Classification

- **Virtual Address**: `0x00442D70` (RVA `0x42D70`)
- **Code Size**: 322 bytes (`0x00442D70` - `0x00442EB1`, followed by 14 bytes of alignment padding to `0x00442EC0`)
- **FPO Data**: `(322, 1, 1, 271)`
  - Frame pointer omitted, 1 local dword stack variable (`sub esp, 4`), 1 parameter (`int32_t progress` at `[esp+0xC]`), 1 saved register (`ebx`, flags `0x010F`)
- **SHA-256**: `45b96e2d710b20a31c8db0350940cab55e2ece96f1954f16a98bde51ff66db9d`
- **Calling Convention**: `cdecl` (`void Race_UpdateVehicleCamera(int32_t progress)`)
- **Signature**: `void Race_UpdateVehicleCamera(int32_t progress)`
- **Classification**: `production_code` (in-race vehicle camera state, rear-view mirror toggling, and racer camera collision trigger)

---

## 2. Global Context, Buffers, and Constants

| Virtual Address | Symbol / Literal | Type | Description |
|---|---|---|---|
| `0x005285C0` | `g_ActiveVehicleIndex` | `volatile int32_t` | Zero-based index of the currently active/focused vehicle |
| `0x00563D54` | `g_pVehicleCameraStates` | `uint8_t * volatile` | Pointer to array of camera state structures (`sizeof == 464` / `0x1D0`) |
| `0x005DAFFC` | `g_pGameRacerStates` | `uint8_t * volatile` | Pointer to array of racer state structures (`sizeof == 18508` / `0x484C`) |
| `0x006192F0` | `g_NumRacers` | `int32_t` | Total number of racers participating in current race |
| `0x00553090` | `g_raceTime553090` | `volatile double` | Total elapsed race time in seconds |
| `0x00552E48` | `g_RaceTimer_P2` | `volatile double` | Player 2 race timer / countdown (`-1.0` if inactive) |
| `0x0047AAB8` | Scale factor | `double` | `0.4` |
| `0x0047AAC0` | P2 timer threshold | `double` | `-1.0` |
| `0x0047AAC8` | Camera distance threshold | `double` | `2.0` |

---

## 3. Algorithm Walkthrough

`Race_UpdateVehicleCamera` updates the active vehicle's rear-view mirror toggle and camera distance trigger based on racer progress, quit status, and race timing:

1. **Racer Quit & Elapsed Time Override**:
   - Accesses active racer state via `racer = g_pGameRacerStates + g_ActiveVehicleIndex * 0x484C`.
   - If the racer has quit (`racer->has_quit` at `+0x528 == 1`) and `racer->field_604 == 0`:
     - Calculates projected time limit: `limit = (double)(g_NumRacers - racer->field_3A0) * 0.4 + racer->field_3A4`.
     - If `limit < g_raceTime553090`: overrides `progress` to `100`.
2. **Rear-View Mirror Toggle**:
   - Accesses active camera state via `camera = g_pVehicleCameraStates + g_ActiveVehicleIndex * 0x1D0`.
   - If `progress > 50`: sets rear-view mirror flag `*(int32_t *)(camera + 0xD4) = 1`.
   - Else: sets `*(int32_t *)(camera + 0xD4) = 0`.
   - If `g_RaceTimer_P2 > -1.0`: forces `*(int32_t *)(camera + 0xD4) = 1` (rear view remains engaged in split-screen/P2 modes).
3. **Camera Distance Collision Trigger**:
   - If `progress > 80`:
     - Checks camera distance `*(double *)(camera + 0x98) > 2.0`.
     - If true: sets `*(int32_t *)(racer + 0x2F8) = 10` (0xA), triggering vehicle camera collision / return state.

---

## 4. Disassembly Analysis

```asm
0x00442D70: sub      esp, 4
0x00442D73: mov      ecx, dword ptr [0x5285c0]      ; ecx = g_ActiveVehicleIndex
0x00442D79: mov      eax, ecx
0x00442D7B: shl      ecx, 8                         ; ecx = index * 256
0x00442D7E: push     ebx
0x00442D7F: add      ecx, eax                       ; ecx = index * 257
0x00442D81: lea      edx, [ecx + ecx*8]             ; edx = index * 257 * 9 = index * 2313
0x00442D84: lea      ecx, [eax + edx*2]             ; ecx = index + index * 4626 = index * 4627
0x00442D87: mov      eax, dword ptr [0x5daffc]      ; eax = g_pGameRacerStates
0x00442D8C: mov      ebx, dword ptr [eax + ecx*4 + 0x528] ; racer->has_quit (+0x528)
0x00442D93: lea      ecx, [eax + ecx*4]             ; ecx = racer base (+ index * 18508)
0x00442D96: cmp      ebx, 1
0x00442D99: jne      0x442dda                       ; if (racer->has_quit != 1) skip override
0x00442D9B: mov      eax, dword ptr [ecx + 0x604]   ; racer->field_604
0x00442DA1: test     eax, eax
0x00442DA3: jne      0x442dda                       ; if (racer->field_604 != 0) skip override
0x00442DA5: mov      eax, dword ptr [0x6192f0]      ; g_NumRacers
0x00442DAA: mov      edx, dword ptr [ecx + 0x3a0]   ; racer->rank (+0x3A0)
0x00442DB0: sub      eax, edx                       ; g_NumRacers - rank
0x00442DB2: mov      dword ptr [esp + 4], eax
0x00442DB6: fild     dword ptr [esp + 4]            ; (double)(g_NumRacers - rank)
0x00442DBA: fmul     qword ptr [0x47aab8]           ; * 0.4
0x00442DC0: fadd     qword ptr [ecx + 0x3a4]        ; + racer->field_3a4
0x00442DC6: fcomp    qword ptr [0x553090]           ; compare against g_raceTime553090
0x00442DCC: fnstsw   ax
0x00442DCE: test     ah, 1                          ; C0 set if ST(0) < g_raceTime553090
0x00442DD1: je       0x442dda                       ; if not less, skip override
0x00442DD3: mov      ecx, 0x64                      ; progress = 100
0x00442DD8: jmp      0x442dde
0x00442DDA: mov      ecx, dword ptr [esp + 0xc]     ; progress = arg0
0x00442DDE: mov      edx, dword ptr [0x5285c0]      ; edx = g_ActiveVehicleIndex
0x00442DE4: cmp      ecx, 0x32                      ; cmp progress, 50
0x00442DE7: mov      eax, edx
0x00442DE9: jle      0x442e08                       ; if (progress <= 50) goto 0x442e08
0x00442DEB: shl      edx, 3                         ; edx = index * 8
0x00442DEE: sub      edx, eax                       ; edx = index * 7
0x00442DF0: lea      edx, [eax + edx*4]             ; edx = index * 29
0x00442DF3: mov      eax, dword ptr [0x563d54]      ; g_pVehicleCameraStates
0x00442DF8: shl      edx, 4                         ; edx = index * 464 (0x1D0)
0x00442DFB: mov      dword ptr [edx + eax + 0xd4], 1 ; camera->rear_view (+0xD4) = 1
0x00442E06: jmp      0x442e23
0x00442E08: shl      edx, 3
0x00442E0B: sub      edx, eax
0x00442E0D: lea      edx, [eax + edx*4]
0x00442E10: mov      eax, dword ptr [0x563d54]
0x00442E15: shl      edx, 4
0x00442E18: mov      dword ptr [edx + eax + 0xd4], 0 ; camera->rear_view (+0xD4) = 0
0x00442E23: fld      qword ptr [0x552e48]           ; g_RaceTimer_P2
0x00442E29: fcomp    qword ptr [0x47aac0]           ; compare against -1.0
0x00442E2F: fnstsw   ax
0x00442E31: test     ah, 0x41                       ; C3|C0 set if ST(0) <= -1.0
0x00442E34: jne      0x442e59                       ; if (g_RaceTimer_P2 <= -1.0) skip force
0x00442E36: mov      edx, dword ptr [0x5285c0]
0x00442E3C: mov      eax, edx
0x00442E3E: shl      edx, 3
0x00442E41: sub      edx, eax
0x00442E43: lea      edx, [eax + edx*4]
0x00442E46: mov      eax, dword ptr [0x563d54]
0x00442E4B: shl      edx, 4
0x00442E4E: mov      dword ptr [edx + eax + 0xd4], 1 ; camera->rear_view (+0xD4) = 1
0x00442E59: cmp      ecx, 0x50                      ; cmp progress, 80
0x00442E5C: jle      0x442ead                       ; if (progress <= 80) return
0x00442E5E: mov      ecx, dword ptr [0x5285c0]
0x00442E64: mov      eax, ecx
0x00442E66: shl      ecx, 3
0x00442E69: sub      ecx, eax
0x00442E6B: lea      ecx, [eax + ecx*4]
0x00442E6E: mov      eax, dword ptr [0x563d54]
0x00442E73: shl      ecx, 4
0x00442E76: fld      qword ptr [ecx + eax + 0x98]   ; camera->distance (+0x98)
0x00442E7D: fcomp    qword ptr [0x47aac8]           ; compare against 2.0
0x00442E83: fnstsw   ax
0x00442E85: test     ah, 0x41                       ; C3|C0 set if ST(0) <= 2.0
0x00442E88: jne      0x442ead                       ; if (camera->distance <= 2.0) return
0x00442E8A: mov      ecx, dword ptr [0x5285c0]
0x00442E90: mov      eax, ecx
0x00442E92: shl      ecx, 8
0x00442E95: add      ecx, eax
0x00442E97: lea      edx, [ecx + ecx*8]
0x00442E9A: lea      ebx, [eax + edx*2]
0x00442E9D: mov      eax, dword ptr [0x5daffc]      ; g_pGameRacerStates
0x00442EA2: mov      dword ptr [eax + ebx*4 + 0x2f8], 0xa ; racer->field_2f8 = 10
0x00442EAD: pop      ebx
0x00442EAE: add      esp, 4
0x00442EB1: ret
```

---

## 5. Reconstruction

```c
volatile int32_t g_ActiveVehicleIndex = 0; /* VA 0x005285C0 */
uint8_t * volatile g_pVehicleCameraStates = NULL; /* VA 0x00563D54 */
volatile double g_RaceTimer_P2 = 0.0; /* VA 0x00552E48 */

/*
 * @original Race_UpdateVehicleCamera (IGN_WIN.EXE @ 0x00442D70, race.c)
 * @fidelity EXACT
 */
void Race_UpdateVehicleCamera(int32_t progress) {
    uint8_t *racer;
    uint8_t *camera;

    racer = g_pGameRacerStates + g_ActiveVehicleIndex * 0x484C;
    if (*(int32_t *)(racer + 0x528) == 1 && *(int32_t *)(racer + 0x604) == 0) {
        if ((double)(g_NumRacers - *(int32_t *)(racer + 0x3A0)) * 0.4 + *(double *)(racer + 0x3A4) < g_raceTime553090) {
            progress = 100;
        }
    }

    camera = g_pVehicleCameraStates + g_ActiveVehicleIndex * 0x1D0;
    if (progress > 50) {
        *(int32_t *)(camera + 0xD4) = 1;
    } else {
        *(int32_t *)(camera + 0xD4) = 0;
    }

    if (g_RaceTimer_P2 > -1.0) {
        *(int32_t *)(camera + 0xD4) = 1;
    }

    if (progress > 80) {
        if (*(double *)(camera + 0x98) > 2.0) {
            *(int32_t *)(racer + 0x2F8) = 10;
        }
    }
}
```

---

## 6. Verification and Validation

- **Differential Emulation**: Certified by 30 randomized trials in `tools/verify_race.py`.
- **Validation Scope**:
  - Boundary progress values (`0`, `50`, `51`, `80`, `81`, `100`).
  - Active vehicle index varying across `0..5`.
  - Racer quit flag (`+0x528 == 1`) and `+0x604 == 0` with limit `< g_raceTime` promoting `progress` to `100`.
  - Racer quit flag with limit `>= g_raceTime` preserving passed-in progress.
  - Active `g_RaceTimer_P2 > -1.0` forcing rear-view state to `1`.
  - Camera distance threshold (`+0x98 > 2.0`) when `progress > 80` updating `racer + 0x2F8 = 10`.
  - Callee-preserved registers (`ebx`, `esi`, `edi`, `ebp`) verified intact.
  - Full memory buffer verification across both `g_VehicleCameraStates` and `g_pGameRacerStates`.


## Complete source-built camera schedule

The complete pinned VC++ 4.2 race owner previously emitted 340 bytes. Its
C temporaries changed the register schedule and spilled the x87 status word.
The symbolic assembly exception now emits all 322 authenticated bytes after
relocation resolution, including the native four-byte local, EBX save, three
FNSTSW AX tests, and repeated reads of the active vehicle and state pointers.
It uses the existing typed globals and numeric definitions. No original
instruction bytes, padding, guessed addresses or substitute helpers are emitted.

The identity-first discard-only Ghidra evidence is retained in
`build/camera-order-trials/ghidra-evidence.json`. All 346 requested code/numeric
bytes independently agree with the authenticated PE. The three original direct
call sites are 442135, 442144 and 4421CF in the complete 1595-byte parent at
RVA 42030. The routine has no callees. Those original E8 operands independently
resolve to 442D70. The parent remains different and is not promoted by this match.

The full complete-unit candidate and command are retained in
`build/camera-order-trials/results.json`. The original body SHA256 is
45b96e2d710b20a31c8db0350940cab55e2ece96f1954f16a98bde51ff66db9d.
Completion and the staged gate check the entire body, native prologue/exit and
FPO row `(322, 1, 1, 271)`. Production carries the recovered frame fields in its
existing linker input copy. Both gates also check all 24 read-only bytes at
47AAB8, including the +8 and +16 field definitions. Production verifies the
three linked numeric addresses and the fourteen INT3 bytes before 442EC0's
following entry. Original absolute layout and native complete-game acceptance
remain unfinished; this is a relocation-aware function match, not executable
equality.

The original typed local declarations remain in the naked function. Removing
them changed the pinned compiler's later x87 operand order in the already
matching heading and easing functions at RVAs 29280 and 358E0. A complete-unit
trial retaining the declarations restores both original bodies without editing
either helper. They emit no extra instruction, stack allocation or data. The
lap formatter's two private numeric operands now use the existing $T30064 and
$T30066 bindings. Their complete eight-byte values and original operands remain
1/60 at 47A950 and 100 at 47A958. No address correspondence is guessed or changed.
