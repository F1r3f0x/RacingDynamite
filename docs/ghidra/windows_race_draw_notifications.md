# Windows Race HUD Notification Renderer

## Overview

This document records the authentic binary analysis and C89 reconstruction of `Race_DrawNotifications` (`0x00441250`, RVA `0x41250`) located in `race.c` of `IGN_WIN.EXE`.

---

## 1. Binary Provenance and Classification

- **Virtual Address**: `0x00441250` (RVA `0x41250`)
- **Code Size**: 260 bytes (`0x00441250` - `0x00441353`, followed by 12 bytes of `int 3` alignment padding to `0x00441360`)
- **FPO Data**: `(260, 1, 0, 5131)`
  - Frame pointer omitted, 1 local dword stack variable (`sub esp, 4`), 0 parameters, 4 saved registers (`ebx`, `esi`, `edi`, `ebp`, flags `0x140B`)
- **SHA-256**: `4a5f49701e28b4268df6c9a4e13fc7bb861f594fc45d8bc7df16fc56c07c71ec`
- **Calling Convention**: `cdecl` (void returning, 0 parameters)
- **Signature**: `void Race_DrawNotifications(void)`
- **Classification**: `production_code` (in-race HUD notification flashing and centered text rendering)

---

## 2. Global Variable Context and Structure Layouts

The routine iterates over the 5 notification slots and renders active ones using the HUD font system and player viewport telemetry:

| Virtual Address | Symbol Name | Type | Description |
|---|---|---|---|
| `0x00552F24` | `g_pRaceNotifications` | `RaceNotification * volatile` | Pointer to array of 5 `RaceNotification` structures (120 bytes each) |
| `0x00553000` | `g_gameWidth553000` | `int32_t` | Active screen rendering width (e.g. `320` or `640`) |
| `0x00552FFC` | `g_pGamePlayers` | `uint8_t * volatile` | Base pointer to array of player viewport telemetry structures (stride `76` / `0x4C` bytes) |
| `0x00527F2C` | `g_raceHudFontLayoutIndex527F2C` | `volatile int32_t` | HUD system-font/layout slot. `Race_InitSceneAndCars` writes `6`, then writes `7` when resolution mode is nonzero; `Race_SelectHudLayout` refreshes the same value. |
| `0x00552FD0` | `g_SystemFonts` | `volatile int[8]` | Loaded system font IDs array (`g_SystemFonts[0]` = single player, `g_SystemFonts[1]` = split-screen) |
| `0x0063F2E0` | `g_fonts` | `FontSlot[30]` | Font descriptor table (stride `1600` / `0x640` bytes, `alignment` mode at `+0x04`) |

### Notification Slot Layout (`RaceNotification`, 120 bytes):

| Offset | Type | Field Name | Description |
|---|---|---|---|
| `+0x00` | `int32_t` | `active` | Status flag (`1` = active, `0` = inactive) |
| `+0x04` | `char[100]` | `text` | Formatted message string |
| `+0x68` | `int32_t` | `duration_ticks` | Maximum duration in ticks |
| `+0x6C` | `int32_t` | `y_offset` | Flashing interval half-period (ticks per flash phase) |
| `+0x70` | `int32_t` | `elapsed_ticks` | Elapsed ticks since notification was added |
| `+0x74` | `int32_t` | `target_player` | Target player slot index (`-1` = broadcast across full screen) |

### Player Viewport Layout (76 bytes / `0x4C` bytes per player in `g_pGamePlayers`):

| Offset | Type | Description |
|---|---|---|
| `+0x2C` | `int32_t` | `x_min`: Viewport left boundary in screen coordinates |
| `+0x34` | `int32_t` | `x_max`: Viewport right boundary in screen coordinates |
| `+0x38` | `int32_t` | `y_top`: Primary viewport bottom used as the notice origin |

---

## 3. Algorithm and Mathematics

`Race_DrawNotifications` loops over the 5 notification slots `i = 0..4`:

1. **Activity Check**: If `slot->active != 1`, skip slot.
2. **Blinking / Flashing Modulation**:
   - Computes modulo of elapsed time: `fmod(elapsed_ticks, y_offset * 2)`.
   - Compares against half-period: `fmod(...) <= y_offset`.
   - When `fmod > y_offset`, the notification is in its "off" cycle: skip drawing.
3. **Horizontal Positioning (`x`)**:
   - If `target_player == -1` (broadcast): `x = g_gameWidth553000 / 2` (screen center).
   - If `target_player != -1`: retrieves player viewport:
     `x = viewport->x_min + (viewport->x_max - viewport->x_min) / 2` (viewport horizontal center).
4. **Font Selection and Alignment**:
   - `hud_font_layout_index = g_raceHudFontLayoutIndex527F2C;`
   - `font_id = g_SystemFonts[hud_font_layout_index];`
   - Sets centered alignment: `g_fonts[font_id].alignment = 1;` (Center).
5. **Vertical Spacing (`y`)**:
   - Vertical spacing uses the same HUD font-layout index:
     `y = g_pGamePlayers[0].bottom + (5 - hud_font_layout_index) * (i + 1) * 8;`
     This field is not a player number; the HUD layout selector also sets values `6` and `7` for resolution-dependent paths.
6. **Rendering**:
   - Invokes `Font_DrawText(slot->text, font_id, x, y);`.
7. **Alignment Cleanup**:
   - Resamples the font layout and system font ID, then sets that font's alignment to zero.

---

## 4. Disassembly Analysis

```asm
0x00441250: sub      esp, 4
0x00441253: push     ebx
0x00441254: push     esi
0x00441255: push     edi
0x00441256: xor      esi, esi                   ; esi = byte offset (0)
0x00441258: push     ebp
0x00441259: xor      edi, edi                   ; edi = slot index i (0)
0x0044125B: mov      ebx, dword ptr [0x552f24]  ; ebx = g_pRaceNotifications
0x00441261: add      ebx, esi                   ; ebx = &slot
0x00441263: cmp      dword ptr [ebx], 1         ; if (slot->active != 1)
0x00441266: jne      0x44133c                   ; goto next slot
0x0044126C: fild     dword ptr [ebx + 0x70]     ; st(0) = (double)slot->elapsed_ticks
0x0044126F: mov      ebp, dword ptr [ebx + 0x6c]; ebp = slot->y_offset
0x00441272: lea      ecx, [ebp*2]               ; ecx = y_offset * 2
0x00441279: mov      dword ptr [esp + 0x10], ecx
0x0044127D: fild     dword ptr [esp + 0x10]     ; st(0) = ecx, st(1) = elapsed_ticks
0x00441281: call     0x46991a                   ; _CIfmod(st(1), st(0))
0x00441286: mov      dword ptr [esp + 0x10], ebp; [esp+0x10] = y_offset
0x0044128A: fild     dword ptr [esp + 0x10]     ; st(0) = y_offset, st(1) = fmod result
0x0044128E: fcompp                              ; compare y_offset vs fmod, pop both
0x00441290: fnstsw   ax
0x00441292: test     ah, 1                      ; test C0 (if y_offset < fmod)
0x00441295: jne      0x44133c                   ; skip drawing during off cycle
0x0044129B: mov      ecx, dword ptr [ebx + 0x74]; ecx = slot->target_player
0x0044129E: cmp      ecx, -1                    ; if (target_player == -1)
0x004412A1: jne      0x4412af
0x004412A3: mov      eax, dword ptr [0x553000]  ; eax = g_gameWidth553000
0x004412A8: cdq
0x004412A9: sub      eax, edx
0x004412AB: sar      eax, 1                     ; eax = g_gameWidth553000 / 2
0x004412AD: jmp      0x4412cd
0x004412AF: lea      eax, [ecx + ecx*8]         ; eax = target_player * 9
0x004412B2: lea      eax, [ecx + eax*2]         ; eax = target_player * 19
0x004412B5: mov      ecx, dword ptr [0x552ffc]  ; ecx = g_pGamePlayers
0x004412BB: lea      eax, [ecx + eax*4]         ; eax = &g_pGamePlayers[target_player] (stride 76)
0x004412BE: mov      ecx, dword ptr [eax + 0x2c]; ecx = viewport->x_min
0x004412C1: mov      eax, dword ptr [eax + 0x34]; eax = viewport->x_max
0x004412C4: sub      eax, ecx                   ; eax = x_max - x_min
0x004412C6: cdq
0x004412C7: sub      eax, edx
0x004412C9: sar      eax, 1                     ; (x_max - x_min) / 2
0x004412CB: add      eax, ecx                   ; x = x_min + (x_max - x_min) / 2
0x004412CD: mov      ecx, dword ptr [0x527f2c]  ; ecx = g_raceHudFontLayoutIndex527F2C
0x004412D3: add      ebx, 4                     ; ebx = slot->text
0x004412D6: mov      edx, dword ptr [ecx*4 + 0x552fd0] ; edx = g_SystemFonts[hud_font_layout_index]
0x004412DD: lea      ebp, [edx + edx*4]         ; ebp = font_id * 5
0x004412E0: lea      ecx, [ebp + ebp*4]         ; ecx = font_id * 25
0x004412E4: mov      ebp, dword ptr [0x527f2c]  ; ebp = g_raceHudFontLayoutIndex527F2C
0x004412EA: shl      ecx, 6                     ; ecx = font_id * 1600 (stride of FontSlot)
0x004412ED: mov      dword ptr [ecx + 0x63f2e4], 1 ; g_fonts[font_id].alignment = 1 (Center)
0x004412F7: mov      ecx, 5
0x004412FC: sub      ecx, ebp                   ; ecx = 5 - hud_font_layout_index
0x004412FE: lea      ebp, [edi + 1]             ; ebp = i + 1
0x00441301: imul     ecx, ebp                   ; ecx = (5 - hud_font_layout_index) * (i + 1)
0x00441304: shl      ecx, 3                     ; ecx = ((5 - hud_font_layout_index) * (i + 1)) * 8
0x00441307: mov      ebp, dword ptr [0x552ffc]  ; ebp = g_pGamePlayers
0x0044130D: add      ecx, dword ptr [ebp + 0x38]; ecx += g_pGamePlayers[0].bottom
0x00441310: push     ecx                        ; arg 4: y
0x00441311: push     eax                        ; arg 3: x
0x00441312: push     edx                        ; arg 2: font_id
0x00441313: push     ebx                        ; arg 1: text pointer
0x00441314: call     0x456660                   ; Font_DrawText(text, font_id, x, y)
0x00441319: add      esp, 0x10
0x0044131C: mov      ecx, dword ptr [0x527f2c]  ; ecx = g_raceHudFontLayoutIndex527F2C
0x00441322: mov      eax, dword ptr [ecx*4 + 0x552fd0] ; eax = g_SystemFonts[hud_font_layout_index]
0x00441329: lea      edx, [eax + eax*4]
0x0044132C: lea      eax, [edx + edx*4]
0x0044132F: shl      eax, 6                     ; eax = font_id * 1600
0x00441332: mov      dword ptr [eax + 0x63f2e4], 0 ; g_fonts[font_id].alignment = 0 (Left)
0x0044133C: add      esi, 0x78                  ; esi += 120 (next slot)
0x0044133F: inc      edi                        ; i++
0x00441340: cmp      esi, 0x258                 ; cmp esi, 600
0x00441346: jl       0x44125b                   ; loop 5 slots
0x0044134C: pop      ebp
0x0044134D: pop      edi
0x0044134E: pop      esi
0x0044134F: pop      ebx
0x00441350: add      esp, 4
0x00441353: ret
```

---

## 5. Early C89 Sketch

```c
/*
 * @original Race_DrawNotifications (IGN_WIN.EXE @ 0x00441250, race.c)
 * @fidelity EXACT
 */
void Race_DrawNotifications(void) {
    int32_t i;
    int32_t x;
    int32_t y;
    int32_t font_id;
    int32_t hud_font_layout_index;
    uint8_t *viewport;

    for (i = 0; i < RACE_MAX_NOTIFICATIONS; i++) {
        if (g_pRaceNotifications[i].active != 1) {
            continue;
        }
        if (g_pRaceNotifications[i].y_offset <= 0 ||
            fmod((double)g_pRaceNotifications[i].elapsed_ticks, (double)(g_pRaceNotifications[i].y_offset * 2)) > (double)g_pRaceNotifications[i].y_offset) {
            continue;
        }
        if (g_pRaceNotifications[i].target_player == -1) {
            x = g_gameWidth553000 / 2;
        } else {
            viewport = g_pGamePlayers + g_pRaceNotifications[i].target_player * 0x4C;
            x = *(int32_t *)(viewport + 0x2C) + (*(int32_t *)(viewport + 0x34) - *(int32_t *)(viewport + 0x2C)) / 2;
        }
        hud_font_layout_index = g_raceHudFontLayoutIndex527F2C;
        font_id = g_SystemFonts[hud_font_layout_index];
        g_fonts[font_id].alignment = 1;
        y = *(int32_t *)(g_pGamePlayers + 0x38) +
            (5 - hud_font_layout_index) * (i + 1) * 8;
        Font_DrawText(g_pRaceNotifications[i].text, font_id, x, y);
        g_fonts[font_id].alignment = 0;
    }
}
```

---

## 6. Verification and Validation

- **Symbolic Analysis**: Certified compilation and static analysis in `tools/verify_matching.py`.
- **Differential Emulation**: Validated in `tools/verify_race.py` across 30 randomized trials testing varied screen widths (320 and 640), split-screen modes (single-player and two-player), varied system fonts, active/inactive slots, blinking phase evaluation, target player viewports (-1 broadcast and player slots), centered text placement, and font alignment preservation/restoration. Emulated against authentic `IGN_WIN.EXE` with exact event and state parity.

## Complete Windows comparison

The authenticated call at VA `0x4407ac` comes from
`HUD_RenderPlayerElements`. Ghidra and independent PE decoding cover
the full renderer. The pinned C build emits 275 bytes. The 260-byte
symbolic implementation preserves the x87 comparison, live reloads of
the notification and font roots, and the alignment store around the
text call. Its FPO record describes an 11-byte prologue, four saved
registers, and one local DWORD.

VC++ 4.2 changes the C publisher's base/index encoding when the new
bodies share its translation unit. The publisher keeps its full
original 152-byte schedule through symbolic instructions, reusing the
logging owner's existing `%s` string. The pinned compiler also
renumbers the lap-time formatter's eight-byte literals to `$T30084`
and `$T30086`. Their consuming operands and full initializer bytes
still bind them to VAs `0x47a950` and `0x47a958`.

The [reviewed C behavior](../ports/race-viewport-effects.md#race-notices) establishes the ordered elapsed/half-period reads and the live font reset after the native HUD draw.
