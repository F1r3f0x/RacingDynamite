# Windows Race Palette Fading and Tinting Engine

## Overview

This document records the authentic binary analysis and C89 reconstruction of `Race_FadePalette` (`0x00445F20`, RVA `0x45F20`) located in `race.c` of `IGN_WIN.EXE`.

---

## 1. Binary Provenance and Classification

- **Virtual Address**: `0x00445F20` (RVA `0x45F20`)
- **Code Size**: 278 bytes (`0x00445F20` - `0x00446036` exclusive, followed by 10 bytes of alignment padding to `0x00446040`)
- **FPO Data**: `(278, 1, 7, 5134)`
  - Frame pointer omitted, 1 local dword stack variable (`sub esp, 4`), 7 parameter dwords (28 bytes: pointer `src_palette`, `int32_t target_r`, `int32_t target_g`, `int32_t target_b`, 8-byte `double factor`, pointer `mask`), 4 saved registers (`ebx`, `esi`, `edi`, `ebp`, flags `0x140E`)
- **SHA-256**: `af685b05cee846605931f41a5e83136dcd96a6742f4d499e897aa1e54bc8a085`
- **Calling Convention**: `cdecl` (`uint8_t *Race_FadePalette(...)`)
- **Signature**: `uint8_t *Race_FadePalette(const uint8_t *src_palette, int32_t target_r, int32_t target_g, int32_t target_b, double factor, const int32_t *mask)`
- **Classification**: `production_code` (in-race screen transitions, lightning flash effects, night/weather tinting, and palette blending)

---

## 2. Global Context and Buffers

| Virtual Address | Symbol / Literal | Type | Description |
|---|---|---|---|
| `0x004CD8A8` | `g_raceFadedPalette4CD8A8` | `uint8_t[768]` | Static output buffer holding 256 RGB color triplets (768 bytes total) |

---

## 3. Algorithm Walkthrough

`Race_FadePalette` performs smooth linear interpolation of a 256-color palette (RGB triplets) towards a target RGB color with a floating-point blend factor and optional color preservation mask:

1. **Source Palette Copy**:
   - Copies 768 bytes (`0x300` bytes = 256 colors × 3 bytes) from `src_palette` into the static destination buffer `g_raceFadedPalette4CD8A8`.
2. **Color Channel Linear Interpolation**:
   - Loops through all 256 color entries (`i = 0..255`).
   - If `mask != NULL` and `mask[i] != 0`: skips color `i` without modification, preserving the copied triplet.
   - For each channel (`channel in {R, G, B}`):
     - Computes a signed difference with 32-bit wraparound, `diff = target_channel - current_channel`.
     - Multiplies by floating-point factor: `delta = (int32_t)((double)diff * factor)` using the low bits of the signed 64-bit `_ftol` result.
     - Writes blended color: `new_channel = (uint8_t)(current_channel + delta)`.
3. **Return Value**:
   - Returns pointer to `g_raceFadedPalette4CD8A8` (which is typically passed directly to `Gfx_SetPaletteNative`).

---

## 4. Disassembly Analysis

```asm
0x00445F20: mov      ecx, dword ptr [esp + 4]       ; ecx = src_palette
0x00445F24: sub      esp, 4                         ; allocate 1 local dword
0x00445F27: xor      eax, eax
0x00445F29: nop
0x00445F2A: push     ebx
0x00445F2B: push     esi
0x00445F2C: push     edi
0x00445F2D: push     ebp
; 768-byte copy loop:
0x00445F2E: mov      dl, byte ptr [eax + ecx]       ; load src byte
0x00445F31: inc      eax
0x00445F32: cmp      eax, 0x300                     ; 768 bytes
0x00445F37: nop
0x00445F38: mov      byte ptr [eax + 0x4cd8a7], dl  ; store into g_raceFadedPalette4CD8A8
0x00445F3E: jl       0x445f2e
0x00445F40: fld      qword ptr [esp + 0x28]         ; st(0) = factor
0x00445F44: mov      edi, 0x4cd8a8                  ; edi = g_raceFadedPalette4CD8A8
0x00445F49: mov      ebp, dword ptr [esp + 0x30]    ; ebp = mask
0x00445F4D: mov      esi, ebp                       ; esi = mask
0x00445F4F: test     ebp, ebp                       ; if (mask == NULL)
0x00445F51: je       0x445fb4                       ; goto unmasked loop
; Masked branch:
0x00445F53: mov      eax, dword ptr [esi]           ; if (*mask != 0)
0x00445F55: test     eax, eax
0x00445F57: jne      0x446015                       ; skip color blending
0x00445F5D: mov      bl, byte ptr [edi]             ; current red
0x00445F5F: mov      ecx, dword ptr [esp + 0x1c]    ; target_r
0x00445F63: xor      eax, eax
0x00445F65: mov      al, bl
0x00445F67: sub      ecx, eax                       ; target_r - red
0x00445F69: mov      dword ptr [esp + 0x10], ecx
0x00445F6D: fild     dword ptr [esp + 0x10]
0x00445F71: fmul     st(1)                          ; (double)diff * factor
0x00445F73: call     0x46950c                       ; _ftol
0x00445F78: add      al, bl                         ; red + delta
0x00445F7A: mov      ecx, dword ptr [esp + 0x20]    ; target_g
0x00445F7E: mov      byte ptr [edi], al             ; store new red
0x00445F80: xor      eax, eax
0x00445F82: mov      bl, byte ptr [edi + 1]         ; current green
0x00445F85: mov      al, bl
0x00445F87: sub      ecx, eax                       ; target_g - green
0x00445F89: mov      dword ptr [esp + 0x10], ecx
0x00445F8D: fild     dword ptr [esp + 0x10]
0x00445F91: fmul     st(1)
0x00445F93: call     0x46950c                       ; _ftol
0x00445F98: add      al, bl
0x00445F9A: mov      ecx, dword ptr [esp + 0x24]    ; target_b
0x00445F9E: mov      byte ptr [edi + 1], al         ; store new green
0x00445FA1: xor      eax, eax
0x00445FA3: mov      bl, byte ptr [edi + 2]         ; current blue
0x00445FA6: mov      al, bl
0x00445FA8: sub      ecx, eax                       ; target_b - blue
0x00445FAA: mov      dword ptr [esp + 0x10], ecx
0x00445FAE: fild     dword ptr [esp + 0x10]
0x00445FB2: jmp      0x446009
; Unmasked branch:
0x00445FB4: mov      bl, byte ptr [edi]
0x00445FB6: mov      ecx, dword ptr [esp + 0x1c]
0x00445FBA: xor      eax, eax
0x00445FBC: mov      al, bl
0x00445FBE: sub      ecx, eax
0x00445FC0: mov      dword ptr [esp + 0x10], ecx
0x00445FC4: fild     dword ptr [esp + 0x10]
0x00445FC8: fmul     st(1)
0x00445FCA: call     0x46950c
0x00445FCF: add      al, bl
0x00445FD1: mov      ecx, dword ptr [esp + 0x20]
0x00445FD5: mov      byte ptr [edi], al
0x00445FD7: xor      eax, eax
0x00445FD9: mov      bl, byte ptr [edi + 1]
0x00445FDC: mov      al, bl
0x00445FDE: sub      ecx, eax
0x00445FE0: mov      dword ptr [esp + 0x10], ecx
0x00445FE4: fild     dword ptr [esp + 0x10]
0x00445FE8: fmul     st(1)
0x00445FEA: call     0x46950c
0x00445FEF: add      al, bl
0x00445FF1: mov      ecx, dword ptr [esp + 0x24]
0x00445FF5: mov      byte ptr [edi + 1], al
0x00445FF8: xor      eax, eax
0x00445FFA: mov      bl, byte ptr [edi + 2]
0x00445FFD: mov      al, bl
0x00445FFF: sub      ecx, eax
0x00446001: mov      dword ptr [esp + 0x10], ecx
0x00446005: fild     dword ptr [esp + 0x10]
; Common blue finish:
0x00446009: fmul     st(1)
0x0044600B: call     0x46950c                       ; _ftol
0x00446010: add      al, bl
0x00446012: mov      byte ptr [edi + 2], al         ; store new blue
0x00446015: add      edi, 3                         ; advance RGB triplet
0x00446018: add      esi, 4                         ; advance mask pointer
0x0044601B: cmp      edi, 0x4cdba8                  ; 256 colors processed?
0x00446021: jb       0x445f4f                       ; loop back
0x00446027: fstp     st(0)                          ; pop factor
0x00446029: mov      eax, 0x4cd8a8                  ; return g_raceFadedPalette4CD8A8
0x0044602E: pop      ebp
0x0044602F: pop      edi
0x00446030: pop      esi
0x00446031: pop      ebx
0x00446032: add      esp, 4
0x00446035: ret
```

---

## Reviewed Windows behavior

The [C implementation](../../decomp/src/race.c) copies each byte forward
before reading any mask word. For example, a source starting one byte below
the output propagates the first byte through the whole palette. A nonzero
mask word skips a whole triplet. There is no saturation. For a source of
35 and a target of 34 at factor 0.5, the step truncates to zero and the
channel stays at 35.

The [comparison](../../tests/race_palette/contract.py) checks ordered access
and conversion traces, boundary faults, aliases, mask changes, unusual targets
and masked x87 modes. It checks the conversion helper against both the original
and the pinned runtime. With seven incoming x87 values and only one free slot,
both runs in Unicorn lose the same live slot. This stress case makes no claim
about physical hardware or unmasked exceptions. See the earlier
[analysis of the live factor](windows_palette_particle.md) for background.

The original has six calls from the lightning update at `0x430300`, two from
`0x434840` and three from `Race_ConfigureScreenResolution`. The
[native driver](../../tests/race_palette/caller.c) exercises all three modes through the resolution caller
with one active rain viewport and a mesh value of 100. The second upload in
each mode must point to the shared result and match all 768 bytes for
a half fade toward (34, 34, 49). No display hardware or lightning animation
is exercised by this driver. See the [review](../../tracking/behavior/0x45f20.json).
