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
- **Calling Convention**: `cdecl` (0 parameters, preserves the upload result in EAX)
- **Signature**: `int32_t Race_RestorePalette(void)`
- **Classification**: `production_code` (in-race display state restoration, track palette upload, and Lisa render packet command setup)

---

## 2. Global Variable Context and Memory Layout

The routine interacts with track resource pointers, software rendering state, and Lisa 3D draw command tables:

| Virtual Address | Symbol Name | Type | Description |
|---|---|---|---|
| `0x0054F900` | `g_pTrackCOL` | `uint8_t * volatile` | Pointer to loaded track `.COL` palette resource file buffer |
| `0x00563BE4` | `g_pActiveTAB` | `uint8_t * volatile` | Pointer to loaded track `.TAB` lookup table |
| `0x0063C5BC` | `g_lisaDrawCommands` | `uint32_t * volatile` | Active Lisa 3D draw command list buffer |
| `0x0049873C` | `g_menuRenderPacketWord3` | `uint8_t * volatile` | Active render packet lookup pointer |
| `0x00498730` | `g_menuRenderPacketWord0` | `volatile int32_t` | Active render packet command queue pointer |

---

## 3. Algorithm and Calling Relationships

`Race_RestorePalette` restores the hardware/software graphics palette to match the active track's 256-color palette and reconnects the Lisa 3D render packet pointers:

1. Loads track `.COL` file pointer `g_pTrackCOL`.
2. Adds `8` bytes to skip the COL file header, obtaining the 768-byte (256 * RGB) palette data.
3. Calls `Gfx_SetPaletteNative(g_pTrackCOL + 8)` (`0x00456C40`).
4. Reads the active lookup table, then the draw command pointer.
5. Writes the saved lookup pointer at raster context offset 12, then the saved commands at offset 0.
6. Returns the value left in EAX by the palette callback. The four identified callers ignore it.

### Downstream Call
- `Gfx_SetPaletteNative` (`0x00456C40`, RVA `0x56C40`) in [graphics_dispatch.c](../../decomp/src/graphics_dispatch.c).

### Callers
- Called by `Race_DrawLoadingScreen` at `0x00418680` after graphics display mode transitions.
- Called by `Race_ConfigureScreenResolution` at `0x0043DF65`, `0x0043E099`, and `0x0043E1CE`.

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
0x0044137D: mov      dword ptr [0x49873c], ecx  ; g_menuRenderPacketWord3 = g_pActiveTAB
0x00441383: mov      dword ptr [0x498730], edx  ; g_menuRenderPacketWord0 = g_lisaDrawCommands
0x00441389: ret
```

---

## Reviewed Windows behavior

[Race_RestorePalette in race.c](../../decomp/src/race.c) uses volatile local
snapshots. The first C trial let VC4.2 publish the lookup pointer before
reading the command list. A change to the list during that store would then
reach the second store. The original always publishes the earlier value.

The [differential tests](../../tests/race_palette/contract.py) compare call
arguments, return bits, shared memory accesses and the entire context. They
substitute a palette callback and include changes at the first store.
The [native driver](../../tests/race_palette/caller.c) advances the live
resolution mode from the weather palette callback to exercise all three
resolution branches. It checks the new pointers before accepting the faded
palette. The test stops at graphics dispatch. It does not check device
behavior or the rest of scene initialization.
See the [review](../../tracking/behavior/0x41360.json).
