# Windows Race Leader Vehicle Tracking Engine

Current [behavioral C review](../ports/transition-wave.md): verified cases,
caller boundaries and limitations. Historical instruction matches and
implementation status below do not describe the current source.

## Overview

This document records the authentic binary analysis and C89 reconstruction of `Race_UpdateLeader` (`0x00438050`, RVA `0x38050`) located in `race.c` of `IGN_WIN.EXE`.

---

## Open behavior when no racer qualifies

The historical C sketch below initializes the candidate index to zero.
The [production assembly](../../decomp/src/race.c) and authenticated original
instead read the prior word four bytes below entry ESP. If the scan never
replaces that word, it can affect both the leader and the debounce counter.

An original-only check of `0x438050` used one finished racer (field
`+0x528 = 1`), leader 0 and counter 20. With entry ESP minus four seeded
to 0, the function returned 2 and reset the counter to 0. Changing only
the seed to 1 or `0x12345678` returned 2, wrote the seed as leader and
raised the counter to 21. Modes 0 and 3 both exhibited this result.
The [viewport caller](../../decomp/src/race_viewport.c) at `0x4372e8`
resets the leader on the count-plus-one path, but that reset does not
undo the counter change.

Keep this function open. Revisit when the incoming word can be sourced
from the viewport call paths in defined C and the next frame's debounce
state can be compared with the original. These controlled seeds establish
sensitivity to stack contents. Their frequency during a race is unknown.

## 1. Binary Provenance and Classification

- **Virtual Address**: `0x00438050` (RVA `0x38050`)
- **Code Size**: 303 bytes (`0x00438050` - `0x0043817E`, followed by 2 bytes of alignment padding to `0x00438180`)
- **FPO Data**: `(303, 1, 0, 783)`
  - Frame pointer omitted, 1 local dword stack variable (`sub esp, 4`), 0 parameters, 3 saved registers (`ebx`, `esi`, `edi`, flags `0x030F`)
- **SHA-256**: `9483d73816a31e8146f245c5b8de22cb8110ce989d88c0e6bea405bbbbb9ca28`
- **Calling Convention**: `cdecl` (`int32_t Race_UpdateLeader(void)`)
- **Signature**: `int32_t Race_UpdateLeader(void)`
- **Classification**: `production_code` (in-race race leader determination, Time Trial rank selection, and 20-tick position debounce filter)

---

## 2. Global Context and Variables

| Virtual Address | Symbol / Literal | Type | Description |
|---|---|---|---|
| `0x00527F6C` | `g_gameMode527F6C` | `volatile int32_t` | Active game mode (0: Championship, 1: Single, 2: Multiplayer, 3: Time Trial) |
| `0x006192F0` | `g_NumRacers` | `int32_t` | Total number of participating vehicles in current race |
| `0x005DAFFC` | `g_pGameRacerStates` | `uint8_t * volatile` | Pointer to array of racer state structures (`sizeof == 18508` / `0x484C`) |
| `0x004949A4` | `g_leaderVehicle4949A4` | `int32_t` | Zero-based index of the confirmed current race leader vehicle |
| `0x004949A8` | `g_leaderDebounceTimer4949A8` | `int32_t` | Debounce tick counter (requires 20 consecutive ticks to switch leader) |

---

## 3. Algorithm Walkthrough

`Race_UpdateLeader` identifies the leading racer and filters momentary position flickering via a 20-tick debounce filter:

1. **Leader Search by Game Mode**:
   - **Standard Modes (`g_gameMode527F6C != 3`)**:
     - Initial best rank is set to `g_NumRacers + 1`.
     - Scans active racers (`racer->has_quit` at `+0x528 == 0`).
     - Finds the active racer with the minimum rank (`+0x39C < best_rank`).
     - Updates `best_rank = rank` and records `leader_idx = i`.
   - **Time Trial Mode (`g_gameMode527F6C == 3`)**:
     - Initial best rank is set to `1`.
     - Scans active racers (`+0x528 == 0`).
     - Finds the active racer with the maximum rank (`+0x39C > best_rank`).
     - Updates `best_rank = rank` and records `leader_idx = i`.
     - If `best_rank == 1`: resets `best_rank = g_NumRacers + 1`.
2. **20-Tick Debounce Filter**:
   - Compares candidate `leader_idx` against confirmed leader `g_leaderVehicle4949A4`:
     - If equal: resets debounce counter `g_leaderDebounceTimer4949A8 = 0`.
     - If different: increments `g_leaderDebounceTimer4949A8`. If the timer exceeds 20 ticks (`> 20`), confirms leader change: `g_leaderVehicle4949A4 = leader_idx`.
3. **Return Value**:
   - Returns `best_rank` in `EAX`.

---

## 4. Disassembly Analysis

```asm
0x00438050: sub      esp, 4
0x00438053: mov      eax, dword ptr [0x527f6c]      ; g_gameMode527F6C
0x00438058: cmp      eax, 3                         ; Time Trial mode?
0x0043805B: nop
0x0043805C: push     ebx
0x0043805D: push     esi
0x0043805E: push     edi
0x0043805F: je       0x4380f0                       ; if mode == 3, goto 0x4380f0
; Standard mode branch:
0x00438065: mov      eax, dword ptr [0x6192f0]      ; g_NumRacers
0x0043806A: xor      esi, esi                       ; i = 0
0x0043806C: inc      eax                            ; best_rank = g_NumRacers + 1
0x0043806D: mov      ecx, dword ptr [0x6192f0]
0x00438073: cmp      ecx, esi
0x00438075: jle      0x4380ae                       ; if (g_NumRacers <= 0) skip loop
0x00438077: mov      edx, dword ptr [0x5daffc]      ; g_pGameRacerStates
0x0043807D: mov      edi, dword ptr [esp + 0xc]     ; edi = default leader_idx
0x00438081: add      edx, 0x39c                     ; edx = &racer[0]->rank
0x00438087: xor      ebx, ebx
; Loop over racers:
0x00438089: mov      ecx, dword ptr [edx + 0x18c]   ; racer->has_quit (+0x528)
0x0043808F: test     ecx, ecx
0x00438091: jne      0x43809d                       ; if quit, continue
0x00438093: mov      ecx, dword ptr [edx]           ; racer->rank
0x00438095: cmp      ecx, eax                       ; rank < best_rank?
0x00438097: jge      0x43809d                       ; if rank >= best_rank, continue
0x00438099: mov      eax, ecx                       ; best_rank = rank
0x0043809B: mov      edi, esi                       ; leader_idx = i
0x0043809D: add      edx, 0x484c                    ; next racer
0x004380A3: inc      esi
0x004380A4: cmp      dword ptr [0x6192f0], esi
0x004380AA: jg       0x438089
0x004380AC: jmp      0x4380b2
0x004380AE: mov      edi, dword ptr [esp + 0xc]
; Debounce logic:
0x004380B2: mov      ecx, dword ptr [0x4949a4]      ; g_leaderVehicle4949A4
0x004380B8: cmp      edi, ecx                       ; leader_idx == g_leaderVehicle4949A4?
0x004380BA: je       0x4380df                       ; if equal, reset debounce timer
0x004380BC: mov      ecx, dword ptr [0x4949a8]      ; g_leaderDebounceTimer4949A8
0x004380C2: inc      ecx                            ; timer++
0x004380C3: mov      dword ptr [0x4949a8], ecx
0x004380C9: cmp      ecx, 0x14                      ; timer > 20?
0x004380CC: jle      0x438178                       ; if timer <= 20, return
0x004380D2: mov      dword ptr [0x4949a4], edi      ; g_leaderVehicle4949A4 = leader_idx
0x004380D8: pop      edi
0x004380D9: pop      esi
0x004380DA: pop      ebx
0x004380DB: add      esp, 4
0x004380DE: ret
0x004380DF: mov      dword ptr [0x4949a8], 0        ; g_leaderDebounceTimer4949A8 = 0
0x004380E9: pop      edi
0x004380EA: pop      esi
0x004380EB: pop      ebx
0x004380EC: add      esp, 4
0x004380EF: ret
; Time Trial mode branch:
0x004380F0: mov      eax, 1                         ; best_rank = 1
0x004380F5: xor      esi, esi                       ; i = 0
0x004380F7: cmp      dword ptr [0x6192f0], esi
0x004380FD: jle      0x438136
0x004380FF: mov      edx, dword ptr [0x5daffc]
0x00438105: mov      edi, dword ptr [esp + 0xc]
0x00438109: add      edx, 0x39c
0x0043810F: xor      ebx, ebx
; Loop over racers (Time Trial):
0x00438111: mov      ecx, dword ptr [edx + 0x18c]   ; racer->has_quit
0x00438117: test     ecx, ecx
0x00438119: jne      0x438125
0x0043811B: mov      ecx, dword ptr [edx]           ; racer->rank
0x0043811D: cmp      ecx, eax                       ; rank > best_rank?
0x0043811F: jle      0x438125
0x00438121: mov      eax, ecx                       ; best_rank = rank
0x00438123: mov      edi, esi                       ; leader_idx = i
0x00438125: add      edx, 0x484c
0x0043812B: inc      esi
0x0043812C: cmp      dword ptr [0x6192f0], esi
0x00438132: jg       0x438111
0x00438134: jmp      0x43813a
0x00438136: mov      edi, dword ptr [esp + 0xc]
0x0043813A: cmp      eax, 1                         ; best_rank == 1?
0x0043813D: jne      0x438145
0x0043813F: mov      eax, dword ptr [0x6192f0]
0x00438144: inc      eax                            ; best_rank = g_NumRacers + 1
; Debounce logic (Time Trial):
0x00438145: mov      ecx, dword ptr [0x4949a4]
0x0043814B: cmp      edi, ecx
0x0043814D: je       0x43816e
0x0043814F: mov      ecx, dword ptr [0x4949a8]
0x00438155: inc      ecx
0x00438156: mov      dword ptr [0x4949a8], ecx
0x0043815C: cmp      ecx, 0x14
0x0043815F: jle      0x438178
0x00438161: mov      dword ptr [0x4949a4], edi
0x00438167: pop      edi
0x00438168: pop      esi
0x00438169: pop      ebx
0x0043816A: add      esp, 4
0x0043816D: ret
0x0043816E: mov      dword ptr [0x4949a8], 0
0x00438178: pop      edi
0x00438179: pop      esi
0x0043817A: pop      ebx
0x0043817B: add      esp, 4
0x0043817E: ret
```

---

## 5. Reconstruction

```c
int32_t g_leaderVehicle4949A4 = 0; /* VA 0x004949A4 */
int32_t g_leaderDebounceTimer4949A8 = 0; /* VA 0x004949A8 */

/*
 * @original Race_UpdateLeader (IGN_WIN.EXE @ 0x00438050, race.c)
 * @fidelity EXACT
 */
int32_t Race_UpdateLeader(void) {
    int32_t best_rank;
    int32_t leader_idx;
    int32_t i;
    int32_t rank;
    uint8_t *racer;

    if (g_gameMode527F6C == 3) {
        best_rank = 1;
        leader_idx = 0;
        for (i = 0; i < g_NumRacers; i++) {
            racer = g_pGameRacerStates + i * 0x484C;
            if (*(int32_t *)(racer + 0x528) == 0) {
                rank = *(int32_t *)(racer + 0x39C);
                if (rank > best_rank) {
                    best_rank = rank;
                    leader_idx = i;
                }
            }
        }
        if (best_rank == 1) {
            best_rank = g_NumRacers + 1;
        }
    } else {
        best_rank = g_NumRacers + 1;
        leader_idx = 0;
        for (i = 0; i < g_NumRacers; i++) {
            racer = g_pGameRacerStates + i * 0x484C;
            if (*(int32_t *)(racer + 0x528) == 0) {
                rank = *(int32_t *)(racer + 0x39C);
                if (rank < best_rank) {
                    best_rank = rank;
                    leader_idx = i;
                }
            }
        }
    }

    if (leader_idx == g_leaderVehicle4949A4) {
        g_leaderDebounceTimer4949A8 = 0;
    } else {
        g_leaderDebounceTimer4949A8++;
        if (g_leaderDebounceTimer4949A8 > 20) {
            g_leaderVehicle4949A4 = leader_idx;
        }
    }

    return best_rank;
}
```

---

## 6. Verification and Validation

- **Differential Emulation**: Certified by 30 randomized trials in `tools/verify_race.py`.
- **Validation Scope**:
  - Championship and single race modes (`g_gameMode527F6C in {0, 1, 2}`) selecting minimum rank.
  - Time Trial mode (`g_gameMode527F6C == 3`) selecting maximum rank with fallback to `g_NumRacers + 1`.
  - Quitting racer exclusion (`racer + 0x528 != 0`).
  - Debounce reset (`leader_idx == g_leaderVehicle4949A4` setting `timer = 0`).
  - Debounce advance (`timer <= 20` incrementing counter without leader switch).
  - Debounce switch (`timer > 20` committing new `g_leaderVehicle4949A4`).
  - Preserved registers (`ebx`, `esi`, `edi`, `ebp`) verified intact.
  - Return value `EAX == best_rank` verified against authentic binary.

## Source-built instruction matching

The pinned VC++ 4.2 race translation unit now emits the complete 303-byte
leader routine using its native symbolic register schedule. The previous
C body emitted 220 bytes. All four exits and the 15-byte prologue agree
with the original FPO fields `(303, 1, 0, 783)`. Authenticated Ghidra
identifies the caller at `0x4372e8` in Race_RenderViewport. Both scans,
the separate mode-three path, and the debounce writes remain in their
original order.

The production link verifies relative entry spacing from
Race_ExecuteRasterCommands through Race_UpdateLeader and
Race_MirrorViewportH to Race_DrawTransitionWave. This includes an
exactly adjacent entry and two gaps containing four INT3 bytes.
