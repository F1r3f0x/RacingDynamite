# Windows Race Track Palette and Render Command Restoration

## Overview

This document records the authentic binary analysis and C89 reconstruction of `Race_RestorePalette` (`0x00441360`, RVA `0x41360`) located in `race.c` of `IGN_WIN.EXE`.

---

## 1. Binary Provenance and Classification

- **Virtual Address**: `0x00441360` (RVA `0x41360`)
- **Code Size**: 42 bytes (`0x00441360` - `0x0044138A`, followed by `int 3` alignment padding to `0x00441390`)
- **FPO Data**: `(42, 0, 0, 0)`
  - Frame pointer omitted, 0 locals, 0 parameters, 0 saved registers
- **SHA-256**: `1991efe112ae28293696d0aa8a929151ddb36bad496622f5b70accf484070a67`
- **Calling Convention**: `cdecl` (void returning, 0 parameters)
- **Signature**: `void Race_RestorePalette(void)`
- **Classification**: `production_code` (in-race display state restoration, track palette upload, and Lisa render packet command setup)

---

## 2. Global Variable Context and Memory Layout

The routine interacts with track resource pointers, software rendering state, and Lisa 3D draw command tables:

| Virtual Address | Symbol Name | Type | Description |
|---|---|---|---|
| `0x0054F900` | `g_pTrackCOL` | `uint8_t * volatile` | Pointer to loaded track `.COL` palette resource file buffer |
| `0x00563BE4` | `g_pActiveTAB` | `uint8_t * volatile` | Pointer to loaded track `.TAB` model definition table |
| `0x0063C5BC` | `g_lisaDrawCommands` | `uint32_t * volatile` | Active Lisa 3D draw command list buffer |
| `0x0049873C` | `g_menuRenderPacket49873c` | `uint8_t * volatile` | Active render packet model table pointer |
| `0x00498730` | `g_menuRenderPacket498730` | `volatile int32_t` | Active render packet command queue pointer |

---

## 3. Algorithm and Calling Relationships

`Race_RestorePalette` restores the hardware/software graphics palette to match the active track's 256-color palette and reconnects the Lisa 3D render packet pointers:

1. Loads track `.COL` file pointer `g_pTrackCOL`.
2. Adds `8` bytes to skip the COL file header, obtaining the 768-byte (256 * RGB) palette data.
3. Calls `Gfx_SetPaletteNative(g_pTrackCOL + 8)` (`0x00456C40`).
4. Copies `g_pActiveTAB` into `g_menuRenderPacket49873c`.
5. Copies `g_lisaDrawCommands` into `g_menuRenderPacket498730`.
6. Returns to caller.

### Downstream Call
- `Gfx_SetPaletteNative` (`0x00456C40`, RVA `0x56C40`) in `geputget.c` / `surface.c`.

### Callers
- Called by `sub_00418650` at `0x00418680` after graphics display mode transitions.
- Called by in-race visual overlay restoration routines at `0x0043DF65`, `0x0043E099`, and `0x0043E1CE`.

---

## 4. Disassembly Analysis

```asm
0x00441360: mov      eax, dword ptr [0x54f900]  ; eax = g_pTrackCOL
0x00441365: add      eax, 8                     ; eax = g_pTrackCOL + 8 (skip COL header)
0x00441368: push     eax                        ; push rgb pointer
0x00441369: call     0x456c40                   ; Gfx_SetPaletteNative(g_pTrackCOL + 8)
0x0044136E: add      esp, 4                     ; cdecl caller cleanup
0x00441371: mov      ecx, dword ptr [0x563be4]  ; ecx = g_pActiveTAB
0x00441377: mov      edx, dword ptr [0x63c5bc]  ; edx = g_lisaDrawCommands
0x0044137D: mov      dword ptr [0x49873c], ecx  ; g_menuRenderPacket49873c = g_pActiveTAB
0x00441383: mov      dword ptr [0x498730], edx  ; g_menuRenderPacket498730 = g_lisaDrawCommands
0x00441389: ret
```

---

## 5. Reconstruction

```c
/*
 * @original Race_RestorePalette (IGN_WIN.EXE @ 0x00441360, race.c)
 * @fidelity EXACT
 */
void Race_RestorePalette(void) {
    Gfx_SetPaletteNative(g_pTrackCOL + 8);
    g_menuRenderPacket49873c = g_pActiveTAB;
    g_menuRenderPacket498730 = (int32_t)(uintptr_t)g_lisaDrawCommands;
}
```

---

## 6. Verification and Parity

- **Compilation**: Verified under GCC direct C89 compilation into `build/decomp/windows/race_validation.dll`.
- **Differential Emulation**: 30 randomized-seed trials in `tools/verify_race.py` comparing `IGN_WIN.EXE` against `race_validation.dll` in Unicorn emulation.
- **Assertions**:
  - `Gfx_SetPaletteNative` call target verified byte-for-byte with correct `g_pTrackCOL + 8` pointer and 768-byte palette data payload.
  - Global pointer transfers `g_menuRenderPacket49873c = g_pActiveTAB` and `g_menuRenderPacket498730 = g_lisaDrawCommands` verified across all trials.
  - Preserved register integrity (`EBX`, `ESI`, `EDI`, `EBP`) verified across all trials.
