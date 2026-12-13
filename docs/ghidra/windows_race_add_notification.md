# Windows Race HUD Notification Adder

## Overview

This document records the authentic binary analysis and C89 reconstruction of `Race_AddNotification` (`0x00441170`, RVA `0x41170`) located in `race.c` of `IGN_WIN.EXE`.

---

## 1. Binary Provenance and Classification

- **Virtual Address**: `0x00441170` (RVA `0x41170`)
- **Code Size**: 152 bytes (`0x00441170` - `0x00441208`, followed by `int 3` alignment padding to `0x00441210`)
- **FPO Data**: `(152, 0, 4, 521)`
  - Frame pointer omitted, 0 locals, 4 parameters (16 bytes), 2 saved registers (`esi`, `edi`, flags `0x0209`)
- **SHA-256**: `d14bff44937561f6edbdef4733358dd6e46564e179bd3ba15f1be6bb48aed827`
- **Calling Convention**: `cdecl` (returns `int32_t`, 4 parameters)
- **Signature**: `int32_t Race_AddNotification(const char *text, int32_t duration_ticks, int32_t y_offset, int32_t target_player)`
- **Classification**: `production_code` (in-race HUD notification queue allocation and formatting)

---

## 2. Global Variable Context and Structure Layout

The routine manages notification slots in the global array pointed to by `g_pRaceNotifications`:

| Virtual Address | Symbol Name | Type | Description |
|---|---|---|---|
| `0x00552F24` | `g_pRaceNotifications` | `RaceNotification * volatile` | Pointer to 5-element array of `RaceNotification` structures (120 bytes each, 600 bytes total) |
| `0x004920E8` | String literal | `const char[3]` | Format string `"%s"` in `.rdata` |

### Notification Slot Structure (`RaceNotification`, 120 bytes / `0x78` bytes):

| Offset | Type | Field Name | Description |
|---|---|---|---|
| `+0x00` | `int32_t` | `active` | Active flag (`1` = active, `0` = free slot) |
| `+0x04` | `char[100]` | `text` | Formatted message string buffer |
| `+0x68` | `int32_t` | `duration_ticks` | Maximum duration before auto-expiration |
| `+0x6C` | `int32_t` | `y_offset` | HUD vertical offset |
| `+0x70` | `int32_t` | `elapsed_ticks` | Current elapsed ticks (initialized to 0) |
| `+0x74` | `int32_t` | `target_player` | Target player slot index (`-1` = broadcast to all players) |

---

## 3. Algorithm Walkthrough

1. Scans `g_pRaceNotifications[0..4]` for the first slot with `active == 0`.
2. If no free slot is found (all 5 slots are active, `i == 5`), returns `-1`.
3. If a free slot `i` is found:
   - Sets `slot->active = 1`.
   - Copies `text` into `slot->text` via `sprintf(slot->text, "%s", text)`.
   - Stores `duration_ticks` into `slot->duration_ticks` (`+0x68`).
   - Stores `y_offset` into `slot->y_offset` (`+0x6C`).
   - Sets `slot->elapsed_ticks = 0` (`+0x70`).
   - Stores `target_player` into `slot->target_player` (`+0x74`).
   - Returns slot index `i` (`0` to `4`).

---

## 4. Disassembly Analysis

```asm
0x00441170: push     esi
0x00441171: mov      eax, dword ptr [0x552f24]  ; eax = g_pRaceNotifications
0x00441176: push     edi
0x00441177: xor      esi, esi                   ; i = 0
0x00441179: mov      ecx, dword ptr [eax]       ; ecx = slot->active
0x0044117B: test     ecx, ecx
0x0044117D: je       0x441188                   ; if (active == 0) found free slot!
0x0044117F: add      eax, 0x78                  ; advance to next slot (+120 bytes)
0x00441182: inc      esi
0x00441183: cmp      esi, 5
0x00441186: jl       0x441179                   ; loop up to 5 slots
0x00441188: cmp      esi, 5
0x0044118B: jne      0x441195                   ; found slot < 5
0x0044118D: mov      eax, 0xffffffff            ; return -1
0x00441192: pop      edi
0x00441193: pop      esi
0x00441194: ret
0x00441195: lea      eax, [esi*8]               ; eax = 8*i
0x0044119C: lea      ecx, [eax + eax*2]         ; ecx = 24*i
0x0044119F: mov      eax, dword ptr [0x552f24]
0x004411A4: lea      edi, [ecx + ecx*4]         ; edi = 120*i = sizeof(RaceNotification)*i
0x004411A7: mov      ecx, dword ptr [esp + 0xc] ; text argument
0x004411AB: push     ecx                        ; arg 3: text
0x004411AC: push     0x4920e8                   ; arg 2: "%s"
0x004411B1: mov      dword ptr [eax + edi], 1   ; slot->active = 1
0x004411B8: mov      eax, dword ptr [0x552f24]
0x004411BD: add      eax, edi
0x004411BF: add      eax, 4                     ; eax = &slot->text
0x004411C2: push     eax                        ; arg 1: dest buffer
0x004411C3: call     0x4695c0                   ; sprintf(slot->text, "%s", text)
0x004411C8: mov      edx, dword ptr [esp + 0x1c]; duration_ticks
0x004411CC: mov      eax, dword ptr [esp + 0x20]; y_offset
0x004411D0: add      esp, 0xc                   ; clean up 3 pushed args (12 bytes)
0x004411D3: mov      ecx, dword ptr [0x552f24]
0x004411D9: mov      dword ptr [ecx + edi + 0x68], edx ; slot->duration_ticks = duration_ticks
0x004411DD: mov      ecx, dword ptr [0x552f24]
0x004411E3: mov      dword ptr [ecx + edi + 0x6c], eax ; slot->y_offset = y_offset
0x004411E7: mov      ecx, dword ptr [0x552f24]
0x004411ED: mov      dword ptr [ecx + edi + 0x70], 0   ; slot->elapsed_ticks = 0
0x004411F5: mov      ecx, dword ptr [0x552f24]
0x004411FB: mov      eax, dword ptr [esp + 0x18]; target_player
0x004411FF: mov      dword ptr [ecx + edi + 0x74], eax ; slot->target_player = target_player
0x00441203: mov      eax, esi                   ; return allocated slot index i
0x00441205: pop      edi
0x00441206: pop      esi
0x00441207: ret
```

---

## 5. Reconstruction

```c
/*
 * @original Race_AddNotification (IGN_WIN.EXE @ 0x00441170, race.c)
 * @fidelity EXACT
 */
int32_t Race_AddNotification(const char *text, int32_t duration_ticks, int32_t y_offset, int32_t target_player) {
    int32_t i;
    for (i = 0; i < RACE_MAX_NOTIFICATIONS; i++) {
        if (g_pRaceNotifications[i].active == 0) {
            break;
        }
    }
    if (i == RACE_MAX_NOTIFICATIONS) {
        return -1;
    }
    g_pRaceNotifications[i].active = 1;
    sprintf(g_pRaceNotifications[i].text, "%s", text);
    g_pRaceNotifications[i].duration_ticks = duration_ticks;
    g_pRaceNotifications[i].y_offset = y_offset;
    g_pRaceNotifications[i].elapsed_ticks = 0;
    g_pRaceNotifications[i].target_player = target_player;
    return i;
}
```

---

## 6. Verification and Parity

- **Compilation**: Verified under GCC direct C89 compilation into `build/decomp/windows/race_validation.dll`.
- **Differential Emulation**: 30 randomized-seed trials in `tools/verify_race.py` comparing `IGN_WIN.EXE` against `race_validation.dll` in Unicorn emulation.
- **Assertions**:
  - Exact return value parity across free slot indices `0..4` and exhaustion `-1`.
  - Byte-for-byte 600-byte buffer state parity after allocation.
  - Sprintf formatting calls and arguments verified.
  - Preserved register integrity (`EBX`, `ESI`, `EDI`, `EBP`) verified across all trials.

## Preservation in the revised HUD owner

The original scans the active words, publishes the chosen slot before
formatting, and reloads the notification root separately for each
remaining field. The revised native symbolic body preserves the
original effective-address encodings and both return paths. It uses
the shared `g_logStringFormat` binding at VA `0x4920e8`. Code-order
validation checks the original frame fields and linked gaps through
the publisher, updater, renderer, and palette restore entry.
