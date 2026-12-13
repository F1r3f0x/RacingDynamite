# Windows Color: Color_FindNearestColor (0x004028A0)

## Binary Provenance

- **Executable**: `Ignition/Ignition/IGN_WIN.EXE`
- **SHA-256**: `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`
- **Virtual Address**: `0x004028A0`
- **Relative Virtual Address (RVA)**: `0x28A0`
- **Byte Size**: `155` bytes
- **FPO Record**: `(155, 2, 3, 5147)` -> 155 bytes, 2 locals (8 bytes), 2 parameters (8 bytes), flags 0x141B (preserves EBX, ESI, EDI, EBP)
- **SHA-256 Digest**: `eea2a8707f03b4368d24e3451693e0b599b83cdf05bdbeed40825bc6aee7d3ec`
- **Fidelity**: `EXACT`

## Architecture & Subsystem Role

`Color_FindNearestColor` (`0x004028A0`) scans a 256-color palette (768 bytes) to find the color index whose Euclidean distance squared `(r - r_pal)^2 + (g - g_pal)^2 + (b - b_pal)^2` to the target RGB color is minimal.
It leverages the precomputed `g_tableOfSquares` (VA `0x0047C67C`) initialized by `Color_InitTableOfSquares` to evaluate component differences without multiplication, with hierarchical early-rejection thresholds after each color channel.
Callers include `0x00402320`, `0x00402450`, and `0x004026C0` in the palette mapping and shading table pipelines.

### Disassembly Analysis

```x86
0x004028a0: sub esp, 8                     ; 2 local dwords (best_dist, target[0])
0x004028a3: xor edx, edx                   ; byte offset in palette (0, 3, 6, ...)
0x004028a5: xor ecx, ecx                   ; color index (0..255)
0x004028a7: mov dword ptr [esp], 0x7f000000; best_dist = 0x7f000000
0x004028af: push ebx                       ; save EBX
0x004028b0: push esi                       ; save ESI
0x004028b1: mov ebx, dword ptr [esp+0x14]  ; target_rgb pointer
0x004028b5: push edi                       ; save EDI
0x004028b6: mov esi, dword ptr [esp+0x1c]  ; palette pointer
0x004028ba: push ebp                       ; save EBP
0x004028bb: mov eax, dword ptr [ebx]       ; target[0] (red)
0x004028bd: mov dword ptr [esp+0x14], eax  ; store local target[0]
0x004028c1: mov eax, dword ptr [esp+0x10]  ; initial best_index = 0x7f000000
; Loop over 256 palette entries:
0x004028c5: mov ebp, dword ptr [esp+0x14]  ; ebp = target[0]
0x004028c9: xor ebx, ebx
0x004028cb: mov bl, byte ptr [edx+esi]     ; palette red
0x004028ce: mov edi, dword ptr [0x47c67c]  ; g_tableOfSquares
0x004028d4: sub ebp, ebx                   ; dr = target[0] - palette red
0x004028d6: mov ebx, dword ptr [esp+0x10]  ; best_dist
0x004028da: mov edi, dword ptr [edi+ebp*4] ; dist = g_tableOfSquares[dr]
0x004028dd: cmp ebx, edi                   ; if (best_dist <= dist)
0x004028df: jle 0x00402927                 ;   early exit 1
0x004028e1: mov ebx, dword ptr [esp+0x1c]  ; target pointer
0x004028e5: mov ebp, dword ptr [ebx+4]     ; target[1] (green)
0x004028e8: xor ebx, ebx
0x004028ea: mov bl, byte ptr [edx+esi+1]   ; palette green
0x004028ee: sub ebp, ebx                   ; dg = target[1] - palette green
0x004028f0: mov ebx, dword ptr [0x47c67c]  ; g_tableOfSquares
0x004028f6: add edi, dword ptr [ebx+ebp*4] ; dist += g_tableOfSquares[dg]
0x004028f9: mov ebx, dword ptr [esp+0x10]  ; best_dist
0x004028fd: cmp ebx, edi                   ; if (best_dist <= dist)
0x004028ff: jle 0x00402927                 ;   early exit 2
0x00402901: mov ebx, dword ptr [esp+0x1c]  ; target pointer
0x00402905: mov ebp, dword ptr [ebx+8]     ; target[2] (blue)
0x00402908: xor ebx, ebx
0x0040290a: mov bl, byte ptr [edx+esi+2]   ; palette blue
0x0040290e: sub ebp, ebx                   ; db = target[2] - palette blue
0x00402910: mov ebx, dword ptr [0x47c67c]  ; g_tableOfSquares
0x00402916: add edi, dword ptr [ebx+ebp*4] ; dist += g_tableOfSquares[db]
0x00402919: mov ebx, dword ptr [esp+0x10]  ; best_dist
0x0040291d: cmp ebx, edi                   ; if (best_dist <= dist)
0x0040291f: jle 0x00402927                 ;   early exit 3
0x00402921: mov eax, ecx                   ; best_index = ecx
0x00402923: mov dword ptr [esp+0x10], edi  ; best_dist = dist
0x00402927: add edx, 3                     ; advance byte offset by 3
0x0040292a: inc ecx                        ; advance index
0x0040292b: cmp ecx, 0x100                 ; 256 colors checked?
0x00402931: jl 0x004028c5                  ; loop
0x00402933: pop ebp                        ; restore EBP
0x00402934: pop edi                        ; restore EDI
0x00402935: pop esi                        ; restore ESI
0x00402936: pop ebx                        ; restore EBX
0x00402937: add esp, 8                     ; clean locals
0x0040293a: ret                            ; return best_index in EAX
```

### Signature & Calling Convention

```c
int32_t Color_FindNearestColor(const int32_t *target_rgb, const uint8_t *palette);
```

- **Calling Convention**: `__cdecl`
- **Parameters**:
  - `target_rgb`: Pointer to 3 32-bit signed integers `[R, G, B]`.
  - `palette`: Pointer to 256 RGB triplets (768 bytes).
- **Return Value**: Palette index `0..255` of closest color.
