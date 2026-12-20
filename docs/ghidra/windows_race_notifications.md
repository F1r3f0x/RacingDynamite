# Windows Race HUD Notification Updater

## Overview

This document records the authentic binary analysis and C89 reconstruction of `Race_UpdateNotifications` (`0x00441210`, RVA `0x41210`) located in `race.c` of `IGN_WIN.EXE`.

---

## 1. Binary Provenance and Classification

- **Virtual Address**: `0x00441210` (RVA `0x41210`)
- **Code Size**: 54 bytes (`0x00441210` - `0x00441246`, followed by `int 3` alignment padding to `0x00441250`)
- **FPO Data**: `(54, 0, 0, 259)`
  - Frame pointer omitted, 0 locals, 0 parameters, 1 saved register (`ebx`, flags `0x0103`)
- **SHA-256**: `c929a2a8de204dc925b2ee1d94bfd98f5a8a93003f9e6241eed58c946fd74f79`
- **Calling Convention**: `cdecl` (void returning, 0 parameters)
- **Signature**: `void Race_UpdateNotifications(void)`
- **Classification**: `production_code` (in-race HUD notification lifecycle and expiration)

---

## 2. Global Variable Context and Structure Layout

The routine manages an array of 5 HUD notification slots referenced via a global pointer:

| Virtual Address | Symbol Name | Type | Description |
|---|---|---|---|
| `0x00552F24` | `g_pRaceNotifications` | `RaceNotification * volatile` | Pointer to dynamically allocated array of 5 `RaceNotification` structures (600 bytes total, allocated via `Mem_Calloc` in `Race_LoadStage3` at `0x00418D11`) |

### Notification Slot Structure (`RaceNotification`, 120 bytes / `0x78` bytes):

| Offset | Type | Field Name | Description |
|---|---|---|---|
| `+0x00` | `int32_t` | `active` | Status flag (`1` = active/rendering, `0` = inactive/free) |
| `+0x04` | `char[100]` | `text` | Formatted notification message string |
| `+0x68` | `int32_t` | `duration_ticks` | Maximum display duration in ticks |
| `+0x6C` | `int32_t` | `y_offset` | Vertical rendering offset on HUD |
| `+0x70` | `int32_t` | `elapsed_ticks` | Elapsed duration ticks since creation |
| `+0x74` | `int32_t` | `target_player` | Target player slot index (`-1` = broadcast to all players) |

Total array size: `5 * 120 = 600` bytes (`0x258` bytes).

---

## 3. Algorithm Walkthrough

`Race_UpdateNotifications` iterates through each of the 5 notification slots:

1. Checks if `g_pRaceNotifications[i].active == 1`.
2. If active:
   - Increments `g_pRaceNotifications[i].elapsed_ticks`.
   - Compares `g_pRaceNotifications[i].duration_ticks` against `elapsed_ticks`.
   - If `duration_ticks < elapsed_ticks`, the notification has expired: sets `g_pRaceNotifications[i].active = 0`.
3. Advances by `120` bytes (`0x78`) to the next slot.
4. Stops when all 5 slots have been processed (stride reaches `600` / `0x258`).

---

## 4. Disassembly Analysis

```asm
0x00441210: push     ebx
0x00441211: xor      edx, edx                   ; byte offset = 0
0x00441213: mov      eax, dword ptr [0x552f24]  ; eax = g_pRaceNotifications
0x00441218: add      eax, edx                   ; eax = &g_pRaceNotifications[i]
0x0044121A: cmp      dword ptr [eax], 1         ; if (slot->active == 1)
0x0044121D: jne      0x441239                   ; else skip to next slot
0x0044121F: inc      dword ptr [eax + 0x70]     ; slot->elapsed_ticks++
0x00441222: mov      eax, dword ptr [0x552f24]
0x00441227: add      eax, edx
0x00441229: mov      ecx, dword ptr [eax + 0x70] ; ecx = slot->elapsed_ticks
0x0044122C: mov      ebx, dword ptr [eax + 0x68] ; ebx = slot->duration_ticks
0x0044122F: cmp      ebx, ecx                   ; cmp duration, elapsed
0x00441231: jge      0x441239                   ; if (duration >= elapsed) keep active
0x00441233: mov      dword ptr [eax], 0         ; else slot->active = 0 (expire)
0x00441239: add      edx, 0x78                  ; edx += sizeof(RaceNotification) (120)
0x0044123C: cmp      edx, 0x258                 ; cmp edx, 600
0x00441242: jl       0x441213                   ; loop for 5 slots
0x00441244: pop      ebx
0x00441245: ret
```

---

## 5. Reconstruction

```c
/*
 * @original Race_UpdateNotifications (IGN_WIN.EXE @ 0x00441210, race.c)
 * @fidelity EXACT
 */
void Race_UpdateNotifications(void) {
    int32_t i;
    for (i = 0; i < RACE_MAX_NOTIFICATIONS; i++) {
        if (g_pRaceNotifications[i].active == 1) {
            g_pRaceNotifications[i].elapsed_ticks++;
            if (g_pRaceNotifications[i].duration_ticks < g_pRaceNotifications[i].elapsed_ticks) {
                g_pRaceNotifications[i].active = 0;
            }
        }
    }
}
```

---

## 6. Verification and Parity

- **Compilation**: Verified under GCC direct C89 compilation into `build/decomp/windows/race_validation.dll`.
- **Differential Emulation**: 30 randomized-seed trials in `tools/verify_race.py` comparing `IGN_WIN.EXE` against `race_validation.dll` in Unicorn emulation.
- **Assertions**:
  - Full 600-byte notification buffer byte-for-byte parity across all active/inactive slot configurations and tick counts.
  - Active notifications tick properly and expire when `elapsed_ticks > duration_ticks`.
  - Inactive slots remain untouched.
  - Preserved register integrity (`EBX`, `ESI`, `EDI`, `EBP`) verified across all trials.
