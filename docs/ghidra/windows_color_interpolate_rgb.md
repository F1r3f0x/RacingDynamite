# Windows Color: Color_InterpolateRGB (0x00402850)

## Binary Provenance

- **Executable**: `Ignition/Ignition/IGN_WIN.EXE`
- **SHA-256**: `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`
- **Virtual Address**: `0x00402850`
- **Relative Virtual Address (RVA)**: `0x2850`
- **Byte Size**: `76` bytes
- **FPO Record**: `(76, 0, 4, 5137)` -> 76 bytes, 0 locals, 4 parameters (16 bytes), flags 0x1411 (preserves EBX, ESI, EDI, EBP)
- **SHA-256 Digest**: `10ead6889bae13d707c2b3c96f08f472272805ccd1615509f36197e2e7ff09f0`
- **Fidelity**: `EXACT`

## Architecture & Subsystem Role

`Color_InterpolateRGB` (`0x00402850`) performs linear blending between two 24-bit RGB colors using an integer blending factor `alpha` in `[0, 256]`:
`out[i] = (rgb2[i] * alpha + rgb1[i] * (256 - alpha)) / 256`.
The result is written as 3 consecutive 32-bit signed integers into `out_rgb`.
It is called by `0x00402450` during 256x256 blend table generation to compute interpolated color values before nearest-palette-entry matching.

### Disassembly Analysis

```x86
0x00402850: push ebx                     ; save callee-saved register EBX
0x00402851: mov ecx, 0x100               ; ecx = 256
0x00402856: mov eax, dword ptr [esp+0x14]; load param 4: alpha
0x0040285a: push esi                     ; save ESI
0x0040285b: push edi                     ; save EDI
0x0040285c: xor esi, esi                 ; esi = 0 (channel index 0..2)
0x0040285e: push ebp                     ; save EBP (total 16 bytes pushed)
0x0040285f: sub ecx, eax                 ; ecx = 256 - alpha
0x00402861: mov edi, dword ptr [esp+0x14]; edi = param 1: rgb1
0x00402865: mov ebx, dword ptr [esp+0x18]; ebx = param 2: rgb2
0x00402869: mov ebp, dword ptr [esp+0x1c]; ebp = param 3: out_rgb
0x0040286d: xor eax, eax                 ; loop start: clear eax
0x0040286f: xor edx, edx                 ; clear edx
0x00402871: mov al, byte ptr [ebx+esi]   ; al = rgb2[channel]
0x00402874: mov dl, byte ptr [edi+esi]   ; dl = rgb1[channel]
0x00402877: imul eax, dword ptr [esp+0x20] ; eax = rgb2[channel] * alpha
0x0040287c: imul edx, ecx                ; edx = rgb1[channel] * (256 - alpha)
0x0040287f: add eax, edx                 ; eax = sum
0x00402881: inc esi                      ; advance channel index
0x00402882: cdq                          ; sign-extend eax into edx
0x00402883: and edx, 0xff                ; signed rounding bias
0x00402889: add eax, edx
0x0040288b: sar eax, 8                   ; divide by 256
0x0040288e: cmp esi, 3                   ; loop over 3 channels (R, G, B)
0x00402891: mov dword ptr [ebp+esi*4-4], eax ; out_rgb[channel] = eax
0x00402895: jl 0x0040286d
0x00402897: pop ebp                      ; restore EBP
0x00402898: pop edi                      ; restore EDI
0x00402899: pop esi                      ; restore ESI
0x0040289a: pop ebx                      ; restore EBX
0x0040289b: ret                          ; return
```

### Signature & Calling Convention

```c
void Color_InterpolateRGB(const uint8_t *rgb1, const uint8_t *rgb2, int32_t *out_rgb, int32_t alpha);
```

- **Calling Convention**: `__cdecl`
- **Parameters**:
  - `rgb1`: Pointer to 3 unsigned bytes `[R1, G1, B1]`.
  - `rgb2`: Pointer to 3 unsigned bytes `[R2, G2, B2]`.
  - `out_rgb`: Pointer to 3 32-bit signed integers `[outR, outG, outB]`.
  - `alpha`: Blending factor `0..256`.
- **Return Value**: None (`void`).
