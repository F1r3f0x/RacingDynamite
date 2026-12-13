# Windows Color: Color_AverageRGBPair (0x00402810)

## Binary Provenance

- **Executable**: `Ignition/Ignition/IGN_WIN.EXE`
- **SHA-256**: `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`
- **Virtual Address**: `0x00402810`
- **Relative Virtual Address (RVA)**: `0x2810`
- **Byte Size**: `59` bytes
- **FPO Record**: `(59, 0, 3, 781)` -> 59 bytes, 0 locals, 3 parameters (12 bytes), flags 0x030d (preserves EBX, ESI, EDI)
- **SHA-256 Digest**: `c5cf96021b3a7ef3131185ee5dda8a10e19733ee31c6aa6925763ebe5e68f0e2`
- **Fidelity**: `EXACT`

## Architecture & Subsystem Role

`Color_AverageRGBPair` (`0x00402810`) computes the component-wise average (50% blend) of two RGB colors `(rgb1[i] + rgb2[i]) / 2`, clamped at an upper bound of 265 (`0x109`). The three resulting channel intensities are written to an array of 32-bit signed integers `out_rgb`.
It is invoked by shading table generation routines `0x00402320` and `0x004023B0` to generate midpoint color coordinates before querying `Color_FindNearestColor` (`0x004028A0`) for the optimal palette entry.

### Disassembly Analysis

```x86
0x00402810: push ebx                     ; save callee-saved register EBX
0x00402811: xor ecx, ecx                 ; ecx = 0 (channel index: 0..2)
0x00402813: mov ebx, dword ptr [esp+0x10]; ebx = out_rgb
0x00402817: push esi                     ; save callee-saved register ESI
0x00402818: mov esi, dword ptr [esp+0xc] ; esi = rgb1
0x0040281c: push edi                     ; save callee-saved register EDI
0x0040281d: mov edi, dword ptr [esp+0x14]; edi = rgb2
; loop:
0x00402821: xor eax, eax                 ; eax = 0
0x00402823: xor edx, edx                 ; edx = 0
0x00402825: mov al, byte ptr [ecx+edi]   ; al = rgb2[ecx]
0x00402828: mov dl, byte ptr [ecx+esi]   ; dl = rgb1[ecx]
0x0040282b: add eax, edx                 ; eax = rgb2[ecx] + rgb1[ecx]
0x0040282d: cdq                          ; sign-extend eax into edx:eax
0x0040282e: sub eax, edx                 ; subtract edx (for negative truncation)
0x00402830: sar eax, 1                   ; eax = (rgb1[ecx] + rgb2[ecx]) / 2
0x00402832: cmp eax, 0x109               ; compare with 265
0x00402837: jle 0x40283e                 ; if <= 265, skip clamp
0x00402839: mov eax, 0x109               ; clamp to 265
0x0040283e: mov dword ptr [ebx+ecx*4], eax; out_rgb[ecx] = eax
0x00402841: inc ecx                      ; ecx++
0x00402842: cmp ecx, 3                   ; ecx < 3?
0x00402845: jl 0x402821                  ; loop for R, G, B channels
0x00402847: pop edi                      ; restore EDI
0x00402848: pop esi                      ; restore ESI
0x00402849: pop ebx                      ; restore EBX
0x0040284a: ret                          ; return
```

### Signature & Calling Convention

```c
void Color_AverageRGBPair(const uint8_t *rgb1, const uint8_t *rgb2, int32_t *out_rgb);
```

- **Calling Convention**: `__cdecl`
- **Parameters**:
  - `rgb1`: Pointer to first RGB triplet (`const uint8_t *`).
  - `rgb2`: Pointer to second RGB triplet (`const uint8_t *`).
  - `out_rgb`: Pointer to output array of 3 integers (`int32_t *`).
- **Return Value**: `void`.
